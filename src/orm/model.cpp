#include "model_a.h"
#include "model_p.h"

#include <QEloquent/metaproperty.h>
#include <QEloquent/querygenerator.h>

#include <QVariant>
#include <QDateTime>
#include <QTimeZone>
#include <QJsonObject>
#include <QSqlRecord>

namespace QEloquent {

/*!
 * \class QEloquent::Model
 * \brief The Model class is the base class for all ORM models.
 *
 * It provides the core functionality for attribute management, persistence,
 * and relationship definition. Models are typically defined using Q_GADGET
 * and Q_PROPERTY macros to enable reflection and database mapping.
 */

/*!
 * \brief Constructs a default Model instance.
 */
Model::Model()
    : data(new ModelPrivate())
{}

/*!
 * \internal
 * \brief Constructs a Model instance from an existing ModelData pointer.
 *
 * Takes ownership of the provided ModelData pointer. This constructor is
 * intended for internal use or when reusing pre-initialized model data->
 *
 * \param data Pointer to an already initialized ModelData object.
 *             The Model takes ownership of this pointer.
 */
Model::Model(ModelData *data)
    : data(data)
{}

/*!
 * \brief Copy constructor.
 */

Model::Model(const Model &rhs) = default;

/*!
 * \brief Move constructor.
 */
Model::Model(Model &&rhs) = default;

/*!
 * \brief Copy assignment operator.
 */
Model &Model::operator=(const Model &rhs)
{
    if (this == &rhs)
        return *this;

    if (metaObject() == rhs.metaObject()) {
        data = rhs.data;
        return *this;
    }

    const MetaObject *meta = rhs.metaObject();
    if (meta == nullptr)
        return *this;

    auto props = MetaObject::StandardProperties | MetaObject::AppendedProperties | MetaObject::RelationProperties;
    DataMap map = meta->read(&rhs, MetaProperty::NoAttibutes, props);
    deserialize({ map }, true);
    return *this;
}

/*!
 * \brief Move assignment operator.
 */
Model &Model::operator=(Model &&rhs)
{
    return operator=(rhs);
}

/*!
 * \brief Virtual destructor.
 */
Model::~Model() = default;

/*!
 * \brief Returns the value of the primary key.
 */
QVariant Model::primary() const
{
    MODEL_DATA(const Model);
    return metaObject()->primaryProperty().read(this);
}

/*!
 * \brief Sets the primary key value.
 */
void Model::setPrimary(const QVariant &value)
{
    MODEL_DATA(Model);
    metaObject()->primaryProperty().write(this, value);
}

/*!
 * \return Returns the label field value
 */
QVariant Model::label() const
{
    MODEL_DATA(const Model);
    const MetaProperty property = metaObject()->labelProperty();
    return (property.isValid() ? property.read(this) : QVariant());
}

/*!
 * \brief Sets the label field value.
 */
void Model::setLabel(const QVariant &value)
{
    MODEL_DATA(Model);
    const MetaProperty property = metaObject()->labelProperty();
    property.write(this, value, true);
}

/*!
 * \brief Check if property value is NULL for database operations.
 * \param name The property name
 * \return Returns true if value is considered NULL, false otherwise.
 */
bool Model::isNull(const QString &name) const
{
    MODEL_DATA(const Model);
    const MetaProperty property = metaObject()->property(name, MetaObject::ResolveByPropertyName);
    return (property.isValid() ? property.isNull(this) : true);
}

/*!
 * \brief Returns a property value by name.
 */
QVariant Model::property(const QString &name) const
{
    MODEL_DATA(const Model);
    const MetaProperty property = metaObject()->property(name, MetaObject::ResolveByPropertyName);
    return (property.isValid() ? property.read(this) : data->dynamicProperties.value(name));
}

/*!
 * \brief Sets a property value by name.
 */
void Model::setProperty(const QString &name, const QVariant &value)
{
    const MetaProperty property = metaObject()->property(name);
    setProperty(property, value);
}

void Model::setProperty(const MetaProperty &property, const QVariant &value)
{
    MODEL_DATA(Model);
    if (property.isValid())
        property.write(this, value);
    else if (value.isNull() && data->dynamicProperties.contains(property.propertyName()))
        data->dynamicProperties.remove(property.propertyName());
    else
        data->dynamicProperties.insert(property.propertyName(), value);
}

bool Model::updateProperty(const QString &name, const QVariant &value)
{
    const MetaProperty property = metaObject()->property(name);
    return updateProperty(property, value);
}

bool Model::updateProperty(const MetaProperty &property, const QVariant &value)
{
    if (!property.isValid() || !property.isWritable() || !exists())
        return false;

    if (property.hasAttribute(MetaProperty::UpdateTimestamp) || property.hasAttribute(MetaProperty::DeletionTimestamp)) {
        return execWithTimestamp([](DataMap &data, const Query &query) {
                   return QueryGenerator::updateStatement(data, query);
               }, property, true).isOk();
    }

    const MetaProperty timestamp = metaObject()->updateTimestamp();
    bool dbSuccess = execWithTimestamp([&property, this](DataMap &map, const Query &query) {
                         return QueryGenerator::updateStatement(map, query);
                     }, timestamp, true).isOk();

    if (!dbSuccess)
        return false;

    property.write(this, value, false);
    return true;
}

/*!
 * \brief Returns a field value by name.
 */
QVariant Model::field(const QString &name) const
{
    MODEL_DATA(const Model);

    // First we check if it's known
    const MetaProperty property = metaObject()->property(name, MetaObject::ResolveByFieldName);
    if (property.isValid()) return property.read(this);

    // Fallback to dynamic properties
    const QString prop = metaObject()->namingConvention()->propertyName(name, metaObject()->tableName());
    return data->dynamicProperties.value(prop);
}

/*!
 * \brief Set field value by name.
 */
void Model::setField(const QString &name, const QVariant &value)
{
    const MetaProperty property = metaObject()->property(name, MetaObject::ResolveByFieldName);
    return setProperty(property, value);
}

bool Model::updateField(const QString &name, const QVariant &value)
{
    const MetaProperty property = metaObject()->property(name, MetaObject::ResolveByFieldName);
    return updateProperty(property, value);
}

/*!
 * \brief Returns true if the model exists in the database.
 */
bool Model::exists()
{
    MODEL_DATA(Model);

    const MetaProperty primary = metaObject()->primaryProperty();
    if (!primary.isValid() || primary.isNull(this))
        return false;

    const QVariant value = primary.read(this);
    if (value.isNull())
        return false;

    // If data had been fetched, we check the pk value
    if (!data->lastQuery.tableName().isEmpty()) {
        if (value.canConvert<qint64>())
            return value.value<qint64>() > 0;

        if (!value.canConvert<QString>())
            return !value.toString().isEmpty();
    }

    auto result = exec([&primary](const Query &query) {
        return QueryGenerator::selectStatement(primary.fieldName(), query);
    }, true);

    if (result && result->next()) {
        primary.write(this, result->value(0));
        return true;
    } else {
        return false;
    }
}

/*!
 * \brief Eagerly loads a relationship.
 */
bool Model::load(const QString &relation)
{
    return load(QStringList() << relation);
}

/*!
 * \brief Eagerly loads multiple relationships.
 */
bool Model::load(const QStringList &relations)
{
    MODEL_DATA(Model)

    for (const QString &relation : relations) {
        const MetaProperty property = metaObject()->property(relation);
        if (property.isValid()) {
            property.read(this); // We just read to init the relation
        }

        // We must make sure that the relation is initialized
        if (!data->relationData.contains(relation))
            continue;

        auto r = data->relationData.value(relation);
        if (!r->impl->doGet(this)) return false;
    }

    return true;
}

/*!
 * \brief Returns the last query executed by this model.
 */
Query Model::lastQuery() const
{
    MODEL_DATA(const Model);
    return data->lastQuery;
}

/*!
 * \brief Returns the last error encountered by this model.
 */
Error Model::lastError() const
{
    MODEL_DATA(const Model);
    return data->lastError;
}

/*!
 * \brief Returns the metadata object for this model.
 */
const MetaObject *Model::metaObject() const
{
    return MetaObject::fromQtMetaObject(&staticMetaObject, true);
}

/*!
 * \brief Returns the database connection used by this model.
 */
Connection Model::connection() const
{
    return metaObject()->connection();
}

QString Model::serializationContext() const
{
    const QString className = metaObject()->className();

    const QString id = primary().toString();
    const QString label = this->label().toString();
    if (id.isEmpty() && label.isEmpty())
        return className;

    QStringList context;
    if (!id.isEmpty()) context.append('#' + id);
    if (!label.isEmpty()) context.append(label);

    return className + '(' + context.join(", ") + ')';
}

bool Model::isListSerializable() const
{
    return false;
}

QList<DataMap> Model::serialize(bool all) const
{
    if (all) {
        return QList<DataMap>() << fullDataMap();
    }

    MODEL_DATA(const Model)

    const QList<MetaProperty> properties = metaObject()->properties([&data](const MetaProperty &prop) {
        if (prop.hasAttribute(MetaProperty::HiddenProperty))
            return false; // We hide hidden properties

        if (prop.propertyType() == MetaProperty::RelationProperty)
            return data->relationData.contains(prop.propertyName()); // Hide unloaded relations

        return true;
    });

    QList<MetaProperty> sortedProperties;
    QList<MetaProperty> standardProperties;

    MetaProperty primaryProp;
    MetaProperty labelProp;
    MetaProperty createdAtProp;
    MetaProperty updatedAtProp;
    MetaProperty deletedAtProp;

    bool hasPrimary = false;
    bool hasLabel = false;
    bool hasCreatedAt = false;
    bool hasUpdatedAt = false;
    bool hasDeletedAt = false;

    // 1. Categorize properties
    for (const MetaProperty &p : properties) {
        if (p.hasAttribute(MetaProperty::PrimaryProperty)) {
            primaryProp = p;
            hasPrimary = true;
        } else if (p.hasAttribute(MetaProperty::LabelProperty)) {
            labelProp = p;
            hasLabel = true;
        } else if (p.hasAttribute(MetaProperty::CreationTimestamp)) {
            createdAtProp = p;
            hasCreatedAt = true;
        } else if (p.hasAttribute(MetaProperty::UpdateTimestamp)) {
            updatedAtProp = p;
            hasUpdatedAt = true;
        } else if (p.hasAttribute(MetaProperty::DeletionTimestamp)) {
            deletedAtProp = p;
            hasDeletedAt = true;
        } else {
            standardProperties.append(p);
        }
    }

    // 2. Assemble in the desired order: Primary -> Label -> Standards -> Timestamps
    if (hasPrimary) sortedProperties.append(primaryProp);
    if (hasLabel)   sortedProperties.append(labelProp);

    sortedProperties.append(standardProperties);

    DataMap map = metaObject()->read(this, sortedProperties, MetaObject::ResolveByFieldName);

    // Dynamic
    DataMap dynamic = data->dynamicProperties;
    auto toHide = metaObject()->properties(MetaProperty::HiddenProperty);
    dynamic.removeIf([&toHide](const QPair<QString, QVariant> &item) {
        auto it = std::find_if(toHide.begin(), toHide.end(), [&item](const MetaProperty &prop) {
            return prop.propertyName() == item.first;
        });

        return (it != toHide.end());
    });
    map.insert(dynamic);

    // Timestamps
    sortedProperties.clear();
    if (hasCreatedAt) sortedProperties.append(createdAtProp);
    if (hasUpdatedAt) sortedProperties.append(updatedAtProp);
    if (hasDeletedAt) sortedProperties.append(deletedAtProp);
    DataMap timestamps = metaObject()->read(this, sortedProperties, MetaObject::ResolveByFieldName);
    if (!timestamps.isEmpty()) map.insert(timestamps);

    return { map };
}

void Model::deserialize(const QList<DataMap> &serialized, bool all)
{
    MODEL_DATA(Model);

    if (serialized.isEmpty())
        return;

    DataMap map = serialized.constFirst();
    if (map.isEmpty())
        return;

    QList<MetaProperty> properties;
    if (all) {
        properties = metaObject()->properties(MetaObject::AllProperties);
    } else {
        properties = metaObject()->properties(MetaProperty::FillableProperty, MetaObject::AllProperties);
    }

    for (const MetaProperty &property : std::as_const(properties)) {
        const QString fieldName = property.fieldName();
        if (map.contains(fieldName) && property.isWritable()) {
            property.write(this, map.value(fieldName), all ? false : true);
            map.remove(fieldName);
        }
    }

    // Insert the rest as dynamic props
    if (all)
        data->dynamicProperties.insert(map);
}

/*!
 * \brief Returns the full data map containing all fields (including hidden ones).
 */
DataMap Model::fullDataMap() const
{
    MODEL_DATA(const Model)

    DataMap map = metaObject()->read(this, MetaObject::ResolveByFieldName);
    map.insert(data->dynamicProperties);
    return map;
}

/*!
 * \internal
 * \brief Refreshes the model data from the database.
 */
bool Model::doGet()
{
    MODEL_DATA(Model);

    if (!primary().isValid()) {
        data->lastError = Error(Error::NotFoundError, "Primary key not provided");
        return false;
    }

    auto result = exec([](const Query &query) {
        return QueryGenerator::selectStatement(query);
    }, true);

    if (result) {
        if (result->next()) {
            fill(result->record());
            load(metaObject()->relations());
            return true;
        } else {
            data->lastError = Error(Error::NotFoundError, "Model not found");
        }
    } else {
        data->lastError = Error(Error::DatabaseError, QString(), result.error());
    }

    return false;
}
/*!
 * \internal
 * \brief Inserts the model into the database.
 */
bool Model::doInsert()
{
    MODEL_DATA(Model);

    const MetaObject *meta = metaObject();
    meta->generate(this, false);

    const MetaProperty timestamp = meta->creationTimestamp();
    auto result = execWithTimestamp([&meta, this](DataMap &map, const Query &query) {
        const MetaProperty primary = meta->primaryProperty();

        DataMap values = metaObject()->read(
            this,
            MetaProperty::DatabaseField,
            MetaObject::StandardProperties | MetaObject::DynamicProperties | MetaObject::DirtyPropertiesOnly,
            MetaObject::ResolveByFieldName);
        values.remove(primary.fieldName());
        values.insert(map);

        return QueryGenerator::insertStatement(values, query);
    }, timestamp, false);

    if (result) {
        setPrimary(result->lastInsertId());
        return true;
    } else {
        return false;
    }
}

/*!
 * \internal
 * \brief Updates the model in the database.
 */
bool Model::doUpdate()
{
    MODEL_DATA(Model);

    const MetaObject *meta = metaObject();
    const MetaProperty timestamp = meta->updateTimestamp();
    auto result = execWithTimestamp([&meta, this](DataMap &map, const Query &query) {
        const MetaProperty primary = meta->primaryProperty();

        DataMap values = meta->read(
            this,
            MetaProperty::DatabaseField,
            MetaObject::StandardProperties | MetaObject::DynamicProperties | MetaObject::DirtyPropertiesOnly,
            MetaObject::ResolveByFieldName);
        values.remove(primary.fieldName());
        values.insert(map);

        return QueryGenerator::updateStatement(values, query);
    }, timestamp, true);

    return (result ? result->numRowsAffected() > 0 : false);
}

/*!
 * \internal
 * \brief Deletes the model from the database.
 */
bool Model::doDelete()
{
    const MetaProperty timestamp = metaObject()->deletionTimestamp();
    return execWithTimestamp([](DataMap &map, const Query &query) {
               if (map.isEmpty())
                   return QueryGenerator::deleteStatement(query); // hard-delete
               else
                   return QueryGenerator::updateStatement(map, query); // soft-delete
    }, timestamp, true).isOk();
}

/*!
 * \brief Deletes the model record from DB.
 * \note This method delete the record and by-pass soft delete.
 */
bool Model::deletePermanently()
{
    auto result = exec([](const Query &query) {
        return QueryGenerator::deleteStatement(query);
    }, true);
    return (result ? result->numRowsAffected() > 0 : false);
}

const MetaObject *Model::buildMetaObject(const QMetaObject *qtMetaObject)
{
    return MetaObject::fromQtMetaObject(qtMetaObject, true);
}

/*!
 * \brief Build a Query set up for this model.
 * \param statementGenerator The callback used to generated the raw query.
 * \param filter Wheter or not, filtering for 'this' model linked record must be added to the query.
 */
Query Model::newQuery(const std::function<QString (const Query &)> &statementGenerator, bool filter = true) const
{
    MODEL_DATA(const Model);

    Query query;

    if (filter) {
        const MetaProperty primaryProperty = metaObject()->primaryProperty();
        const QVariant primary = primaryProperty.read(this);
        query.where(primaryProperty.fieldName(), primary);
    }

    return query
        .table(metaObject()->fullTableName())
        .connection(metaObject()->connectionName())
        .raw(statementGenerator(query));
}

Result<QSqlQuery, QSqlError> Model::execWithTimestamp(
    const std::function<QString(DataMap &, const Query &)> &statementGenerator,
    const MetaProperty &timestamp, bool filter)
{
    DataMap map;
    const bool hasTimestamp = timestamp.isValid();
    const QVariant newNow = hasTimestamp ? timestamp.generateValue(this) : QVariant{};

    if (hasTimestamp && timestamp.hasAttribute(MetaProperty::DatabaseField))
        map.insert(timestamp.fieldName(), newNow);

    auto result = exec([&statementGenerator, &map](const Query &query) {
        return statementGenerator(map, query);
    }, filter);

    if (!result)
        return result;

    if (hasTimestamp)
        timestamp.write(this, newNow, false);

    return result;
}

/*!
 * \brief Execute the statement provided by statementGenerator, filter parameter enable filtering or not to current record.
 */
Result<QSqlQuery, QSqlError> Model::exec(const std::function<QString (const Query &)> &statementGenerator, bool filter)
{
    MODEL_DATA(Model)

    data->lastQuery = newQuery(statementGenerator, filter);
    auto result = QueryRunner::exec(data->lastQuery.rawSql(), data->lastQuery.connection());
    if (!result)
        data->lastError = Error::fromSqlError("SQL: " + data->lastQuery.rawSql(), result.error());
    return result;
}

} // namespace QEloquent
