#include "metaobjectgeneration_p.h"

#include "../metaobject_p.h"
#include "../metaproperty_p.h"

#include <QEloquent/private/debug_p.h>
#include <QEloquent/namingconvention.h>
#include <QEloquent/data.h>

#include <QMetaObject>
#include <QMetaProperty>
#include <QMetaMethod>

#define warning() qCDebug(qeloquentMetaObject).nospace().noquote()

namespace QEloquent {
static const QList<MetaInfoValidator> s_metaObjectInfosvalidators = {
    META_TABLE,
    META_PRIMARY,
    META_LABEL,
    META_FOREIGN,
    META_CREATED_AT,
    META_UPDATED_AT,
    META_DELETED_AT,
    { META_DYNAMIC },
    { META_COMPUTED },
    { META_FILLABLE },
    { META_HIDDEN },
    { META_MAPPED },
    { META_GENERATED },
    { META_WITH },
    { META_PROPERTY_FIELD, "^(.+)Field$" },
    { META_PROPERTY_TIMEZONE, "^(.+)TimeZone$" },
    META_NAMING,
    META_CONNECTION
};

MetaObjectGeneration::MetaObjectGeneration(const QMetaObject *qtMetaObject)
    : data(nullptr)
    , qtMetaObject(qtMetaObject)
    , infos(s_metaObjectInfosvalidators)
{}

MetaObject *MetaObjectGeneration::generate()
{
    const QString className = QString(qtMetaObject->className());
    infos.cacheInfos(qtMetaObject);

    data = new MetaObjectPrivate();
    {
        QString namespaceName = className.section("::", 0, -2);
        const MetaNamespace *ns = nullptr;

        while (!namespaceName.isEmpty()) {
            if ((ns = MetaNamespace::fromName(namespaceName.toLatin1())) != nullptr)
                break;

            const int sep = namespaceName.lastIndexOf("::");
            namespaceName = (sep >= 0) ? namespaceName.left(sep) : QString();
        }

        data->metaNamespace = (ns != nullptr) ? ns : MetaNamespace::defaultNamespace();
    }

    data->connectionName = infos.get(META_CONNECTION);
    data->qtMetaObject = qtMetaObject;

    NamingConvention *convention = NamingConvention::convention(infos.get(META_NAMING, data->metaNamespace->namingConventionName()));
    data->namingConvention = convention->conventionName();

    const QString defaultTableName = convention->tableName(className.section("::", -1));
    data->tableName = infos.get(META_TABLE, defaultTableName);

    // Discovering properties
    discoverProperties();
    QStringList propertyNames;
    using Type = MetaProperty::PropertyType;
    for (const MetaPropertyData *prop : std::as_const(m_properties))
        if (prop->propertyType == Type::StandardProperty || prop->propertyType == Type::DynamicProperty)
            propertyNames.append(prop->propertyName);
    m_propertyAttributes = propertyAttributes(propertyNames);

    // Run pending tasks
    for (const auto &task : std::as_const(m_pendingTasks))
        task();
    m_pendingTasks.clear();

    std::transform(m_properties.begin(), m_properties.end(), std::back_inserter(data->properties), [this, &className, &convention](MetaPropertyData *d) {
        if (d->attributes.testFlag(MetaProperty::PrimaryProperty)) {
            QString name;
            QString defaultFieldName;

            if (infos.has(META_FOREIGN)) {
                name = infos.get(META_FOREIGN);
                defaultFieldName = convention->fieldName(name, data->tableName);
            } else {
                name = convention->foreignPropertyName(d->propertyName, className);
                defaultFieldName = convention->foreignFieldName(d->fieldName, data->tableName);
            }

            MetaPropertyData *foreign = addProperty(name, d->propertyType, { .metaType = d->metaType, .mappable = false, .attributes = d->attributes }, false);
            foreign->fieldName = infos.get(QString(META_PROPERTY_FIELD).arg(name), defaultFieldName);
            foreign->attributes.setFlag(MetaProperty::PrimaryProperty, false);
            foreign->metaProperty = d->metaProperty;
            foreign->getter = d->getter;
            foreign->setter = d->setter;
            data->foreignProperty = MetaProperty(foreign);
        }

        return MetaProperty(d);
    });

    // Run pending tasks (again)
    for (const auto &task : std::as_const(m_pendingTasks))
        task();

    bool warn = (std::strcmp(qtMetaObject->className(), "QEloquent::Model"));

    if (warn && data->primaryPropertyIndex < 0) {
        warning() << qtMetaObject->className() << " model didn't have a primary key";
    }

    return new MetaObject(data);
}

QMap<MetaProperty::PropertyAttributeFlag, QStringList> MetaObjectGeneration::propertyAttributes(const QStringList &properties) const
{
    using Attr = MetaProperty::PropertyAttributeFlag;
    QMap<Attr, QStringList> map;

    struct Value {
        Value(const char *str) : string(str) {}
        Value(const QStringList &lst) : list(lst) {}

        QString string;
        QStringList list;
    };

    struct Entry {
        Attr attribute;
        QString info;
        Value defaultValue;
        bool list = true;
    };

    const QList<Entry> entries = {
        Entry{ Attr::PrimaryProperty, META_PRIMARY, "id", false },
        Entry{ Attr::LabelProperty, META_LABEL, "", false },
        Entry{ Attr::GeneratedProperty, META_GENERATED, "", true },
        Entry{ Attr::CreationTimestamp, META_CREATED_AT, "createdAt", false },
        Entry{ Attr::UpdateTimestamp, META_UPDATED_AT, "updatedAt", false },
        Entry{ Attr::DeletionTimestamp, META_DELETED_AT, "deletedAt", false },
        Entry{ Attr::HiddenProperty, META_HIDDEN, "", true },
        Entry{ Attr::FillableProperty, META_FILLABLE, properties, true },
        Entry{ Attr::DatabaseField, META_MAPPED, properties, true },
    };

    for (const Entry &entry : entries) {
        QStringList values;

        if (entry.list) {
            values = infos.getList(entry.info, entry.defaultValue.list);
        } else {
            const QString value = infos.get(entry.info, entry.defaultValue.string);
            if (!value.isEmpty())
                values.append(value);
        }

        if (!values.isEmpty())
            map.insert(entry.attribute, values);
    }

    return map;
}

void MetaObjectGeneration::discoverProperties()
{
    using Attr = MetaProperty::PropertyAttributeFlag;
    using Type = MetaProperty::PropertyType;

    QStringList potentialDynamicProperties;
    potentialDynamicProperties.append(infos.getList(META_DYNAMIC));
    potentialDynamicProperties.append(infos.getList(META_FILLABLE));
    potentialDynamicProperties.append(infos.getList(META_HIDDEN));
    potentialDynamicProperties.append(infos.getList(META_MAPPED));
    potentialDynamicProperties.removeDuplicates();

    // Standard properties
    for (int i(0); i < qtMetaObject->propertyCount(); ++i) {
        const QMetaProperty property = qtMetaObject->property(i);
        PropertyOptions options = { .metaType = property.metaType(), .mappable = true };
        if (property.isUser())
            options.attributes.setFlag(Attr::LabelProperty, true);

        MetaPropertyData *prop = addProperty(property.name(), Type::StandardProperty, options);
        prop->metaProperty = property;

        // Data prop detection
        const QMetaObject *propMetaObject = options.metaType.metaObject();
        if (propMetaObject != nullptr)
            prop->dataProp = propMetaObject->inherits(&AbstractData::staticMetaObject);

        potentialDynamicProperties.removeOne(prop->propertyName);
    }

    // Computed/Relation properties
    for (int i(0); i < qtMetaObject->methodCount(); ++i) {
        const QMetaMethod method = qtMetaObject->method(i);
        PropertyOptions options = { .metaType = method.returnMetaType(), .mappable = false };

        Type type;
        QString returnType(method.returnMetaType().name());
        if (returnType.contains("Relation<"))
            type = Type::RelationProperty;
        else
            type = Type::ComputedProperty;

        // Only explicitly set computed properties can be accepted
        if (type == Type::ComputedProperty) {
            if (!infos.getList(META_COMPUTED).contains(method.name()))
                continue;
        }

        MetaPropertyData *prop = addProperty(method.name(), type, options);
        prop->getter = method;
        prop->attributes.setFlag(Attr::FillableProperty, false);

        potentialDynamicProperties.removeOne(prop->propertyName);
    }

    // Dynamic properties
    for (const QString &name : std::as_const(potentialDynamicProperties)) {
        PropertyOptions options = { .metaType = QMetaType::fromType<QVariant>(), .mappable = true };
        MetaPropertyData *prop = addProperty(name, Type::DynamicProperty, options);
        Q_UNUSED(prop)
    }
}

MetaPropertyData *MetaObjectGeneration::addProperty(const QString &name, MetaProperty::PropertyType type, const PropertyOptions &options, bool save)
{
    // index
    int propertyIndex = m_properties.count();

    MetaPropertyData *property = new MetaPropertyData();
    property->propertyName = name;
    property->metaType = options.metaType;
    property->propertyType = type;
    property->attributes = options.attributes;
    property->metaObjectData = data;

    // Field name
    NamingConvention *convention = NamingConvention::convention(data->namingConvention);
    property->fieldName = infos.get(QString(META_PROPERTY_FIELD).arg(name), convention->fieldName(name, data->tableName));
    property->timeZone = QTimeZone(infos.get(QString(META_PROPERTY_TIMEZONE).arg(name), "UTC").toUtf8());
    if (!property->timeZone.isValid())
        property->timeZone = QTimeZone::utc();

    using Attr = MetaProperty::PropertyAttributeFlag;

    auto finalize = [this, name, property, propertyIndex, options, save]() {
        for (const auto &i : std::as_const(m_propertyAttributes).asKeyValueRange())
            if (i.second.contains(name))
                property->attributes.setFlag(i.first, true);

        auto is = [&property](Attr a) { return property->attributes.testFlag(a); };
        auto set = [&property](Attr a, bool on) { property->attributes.setFlag(a, on); };
        auto index = [&property, &propertyIndex](Attr a, int &index) {
            if (property->attributes.testAnyFlag(a))
                index = propertyIndex;
        };

        if (is(Attr::PrimaryProperty)) {
            set(Attr::PrimaryProperty, true);
            set(Attr::GeneratedProperty, true);
            set(Attr::FillableProperty, false);
        }

        if (is(Attr::CreationTimestamp)) {
            set(Attr::FillableProperty, false);
            set(Attr::GeneratedProperty, false);
        }

        if (is(Attr::UpdateTimestamp)) {
            set(Attr::FillableProperty, false);
            set(Attr::GeneratedProperty, false);
        }

        if (is(Attr::DeletionTimestamp)) {
            set(Attr::FillableProperty, false);
            set(Attr::GeneratedProperty, false);
        }

        if (!options.mappable)
            set(Attr::DatabaseField, false);

        if (save) {
            index(Attr::PrimaryProperty, data->primaryPropertyIndex);
            index(Attr::LabelProperty, data->labelPropertyIndex);
            index(Attr::CreationTimestamp, data->creationTimestampIndex);
            index(Attr::UpdateTimestamp, data->updateTimestampIndex);
            index(Attr::DeletionTimestamp, data->deletionTimestampIndex);
        }
    };

    if (save)
        m_properties.append(property);

    m_pendingTasks.append(finalize);

    return property;
}

const QString MetaObjectGeneration::s_propertyAll("__all_properties__");

} // namespace QEloquent
