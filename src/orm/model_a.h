#ifndef QELOQUENT_MODEL_A_H
#define QELOQUENT_MODEL_A_H

#include <QEloquent/global.h>
#include <QEloquent/entity.h>
#include <QEloquent/serializable.h>
#include <QEloquent/deserializable.h>
#include <QEloquent/result.h>
#include <QEloquent/relationbuilder.h>

#include <QObject>
#include <QSharedDataPointer>

#include <source_location>

class QSqlRecord;
class QSqlQuery;
class QSqlError;

namespace QEloquent {

class MetaObject;
class MetaProperty;
class Query;
class Statement;
class Error;
class Connection;


class QELOQUENT_EXPORT ModelData : public QSharedData
{
public:
    virtual ~ModelData() = default;

    virtual ModelData *clone() const
    { return new ModelData(*this); }
};

class QELOQUENT_EXPORT Model : public Entity,
                               public Serializable,
                               public Deserializable
{
    Q_GADGET

public:
    Model();
    Model(const Model &);
    Model(Model &&);
    Model &operator=(const Model &);
    Model &operator=(Model &&);
    virtual ~Model();

    QVariant primary() const;
    void setPrimary(const QVariant &value);

    QVariant label() const;
    void setLabel(const QVariant &value);

    bool isNull(const QString &name) const;

    QVariant property(const QString &name) const;
    void setProperty(const QString &name, const QVariant &value);
    void setProperty(const MetaProperty &property, const QVariant &value);
    bool updateProperty(const QString &name, const QVariant &value);
    bool updateProperty(const MetaProperty &property, const QVariant &value);

    QVariant field(const QString &name) const;
    void setField(const QString &name, const QVariant &value);
    bool updateField(const QString &name, const QVariant &value);

    bool exists() override;
    bool deletePermanently();

    bool load(const QString &relation);
    bool load(const QStringList &relations);

    QueryView lastQuery() const;
    Error lastError() const;

    virtual const MetaObject *metaObject() const;
    Connection connection() const;

    QString serializationContext() const override final;
    bool isListSerializable() const override final;
    QList<DataMap> serialize(bool all) const override final;
    void deserialize(const QList<DataMap> &serialized, bool all = false) override final;

    DataMap fullDataMap() const;

protected:
    Model(ModelData *data);

    bool doGet() override;
    bool doInsert() override;
    bool doUpdate() override;
    bool doDelete() override;

    static const MetaObject *buildMetaObject(const QMetaObject *qtMetaObject);

    template<typename T>
    RelationBuilder hasOne(const QString &foreignKey = QString(), const QString &localKey = QString(),
                       const std::source_location &location = std::source_location::current()) const;

    template<typename T>
    RelationBuilder hasMany(const QString &foreignKey = QString(), const QString &localKey = QString(),
                        const std::source_location &location = std::source_location::current()) const;

    template<typename T, typename Through>
    RelationBuilder hasManyThrough(const QString &foreignKey = QString(), const QString &localKey = QString(),
                               const QString &throughForeignKey = QString(), const QString &throughLocalKey = QString(),
                               const std::source_location &location = std::source_location::current()) const;

    template<typename T>
    RelationBuilder belongsTo(const QString &foreignKey = QString(), const QString &ownerKey = QString(),
                          const std::source_location &location = std::source_location::current()) const;

    template<typename T>
    RelationBuilder belongsToMany(const QString &table = QString(), const QString &foreignPivotKey = QString(),
                              const QString &relatedPivotKey = QString(), const QString &parentKey = QString(),
                              const QString &relatedKey = QString(),
                              const std::source_location &location = std::source_location::current()) const;

    template<typename T, typename Through>
    RelationBuilder belongsToManyThrough(const QString &table = QString(), const QString &foreignPivotKey = QString(),
                                     const QString &relatedPivotKey = QString(), const QString &parentKey = QString(),
                                     const QString &relatedKey = QString(),
                                     const std::source_location &location = std::source_location::current()) const;

    QSharedDataPointer<ModelData> data;

private:
    using StatementGenerator = std::function<Statement (Query &)>;
    using StatementGenerator2 = std::function<Statement (DataMap &, Query &)>;

    Query newQuery(const StatementGenerator &statementGenerator, bool filter) const;
    Result<::QSqlQuery, Error> exec(const StatementGenerator &statementGenerator, bool filter);
    Result<QSqlQuery, Error> execWithTimestamp(const StatementGenerator2 &statementGenerator,
                                                   const MetaProperty &timestamp, bool filter);

    friend class MetaObject;
    friend class MetaProperty;
    friend class RelationData;
};

} // namespace QEloquent

#include <QEloquent/relation_has_impl.h>
#include <QEloquent/relation_belongsto_impl.h>

namespace QEloquent {

/*!
 * \fn QEloquent::Model::hasOne
 * \brief Defines a one-to-one relationship.
 * \param foreignKey The foreign key of the related model.
 * \param localKey The local key of the parent model.
 * \param location The source location, used to compute the function name to name relation.
 * \return A Relation object.
 */
template<typename T>
inline RelationBuilder Model::hasOne(const QString &foreignKey, const QString &localKey, const std::source_location &location) const
{
    return RelationBuilder::make(this, location, [=]() {
        using namespace Relationships;
        auto r = RelationMaker<T>::template make<HasBase>(true);
        r->foreignKey = foreignKey;
        r->localKey = localKey;
        return r.data();
    });
}

/*!
 * \fn QEloquent::Model::hasMany
 * \brief Defines a one-to-many relationship.
 * \param foreignKey The foreign key of the related model.
 * \param localKey The local key of the parent model.
 * \param location The source location, used to compute the function name to name relation.
 * \return A Relation object.
 */
template<typename T>
inline RelationBuilder Model::hasMany(const QString &foreignKey, const QString &localKey, const std::source_location &location) const
{
    return RelationBuilder::make(this, location, [=]() {
        using namespace Relationships;
        auto r = RelationMaker<T>::template make<HasBase>(false);
        r->foreignKey = foreignKey;
        r->localKey = localKey;
        return r.data();
    });
}

/*!
 * \brief Defines a has-many-through relationship.
 * \param foreignKey The foreign key of the intermediate model.
 * \param localKey The local key of the parent model.
 * \param throughForeignKey The foreignKey referenced on the through table.
 * \param throughLocalKey The localKey referenced on the through table.
 * \param location The source location, used to compute the function name to name relation.
 * \return A Relation object.
 */
template<typename T, typename Through>
inline RelationBuilder Model::hasManyThrough(const QString &foreignKey, const QString &localKey,
                                         const QString &throughForeignKey, const QString &throughLocalKey,
                                         const std::source_location &location) const
{
    return RelationBuilder::make(this, location, [=]() {
        using namespace Relationships;
        auto r = RelationMaker<T, Through>::template make<HasManyThrough>();
        r->foreignKey = foreignKey;
        r->localKey = localKey;
        r->throughForeignKey = throughForeignKey;
        r->throughLocalKey = throughLocalKey;
        return r.data();
    });
}

/*!
 * \fn QEloquent::Model::belongsTo
 * \brief Defines an inverse one-to-one or many-to-one relationship.
 * \param foreignKey The foreign key of the current model.
 * \param ownerKey The owner key of the related model.
 * \param location The source location, used to compute the function name to name relation.
 * \return A Relation object.
 */
template<typename T>
inline RelationBuilder Model::belongsTo(const QString &foreignKey, const QString &ownerKey, const std::source_location &location) const
{
    return RelationBuilder::make(this, location, [=]() {
        using namespace Relationships;
        auto r = RelationMaker<T>::template make<BelongsTo>();
        r->foreignKey = foreignKey;
        r->ownerKey = ownerKey;
        return r.data();
    });
}

/*!
 * \brief Defines a many-to-many relationship.
 * \param table The pivot table name.
 * \param foreignPivotKey The foreign key of the current model in the pivot table.
 * \param relatedPivotKey The foreign key of the related model in the pivot table.
 * \param parentKey The parent's field that must match.
 * \param relatedKey The related key that must match.
 * \param location The source location, used to compute the function name to name relation.
 * \return A Relation object.
 */
template<typename T>
inline RelationBuilder Model::belongsToMany(const QString &table,
                                        const QString &foreignPivotKey, const QString &relatedPivotKey,
                                        const QString &parentKey, const QString &relatedKey,
                                        const std::source_location &location) const
{
    return RelationBuilder::make(this, location, [=]() {
        using namespace Relationships;
        auto r = RelationMaker<T>::template make<BelongsToMany>();
        r->table = table;
        r->foreignPivotKey = foreignPivotKey;
        r->relatedPivotKey = relatedPivotKey;
        r->parentKey = parentKey;
        r->relatedKey = relatedKey;
        return r.data();
    });
}

/*!
 * \brief Defines a belongs-to-many-through relationship.
 * \param table The pivot table name.
 * \param foreignPivotKey The foreign key of the intermediate model in the pivot table.
 * \param relatedPivotKey The foreign key of the related model in the pivot table.
 * \param parentKey The parent's field that must match.
 * \param relatedKey The related key that must match.
 * \param location The source location, used to compute the function name to name relation.
 * \return A Relation object.
 */
template<typename T, typename Through>
inline RelationBuilder Model::belongsToManyThrough(const QString &table,
                                               const QString &foreignPivotKey, const QString &relatedPivotKey,
                                               const QString &parentKey, const QString &relatedKey,
                                               const std::source_location &location) const
{
    return RelationBuilder::make(this, location, [=]() {
        using namespace Relationships;
        auto r = RelationMaker<T, Through>::template make<BelongsToManyThrough>();
        r->table = table;
        r->foreignPivotKey = foreignPivotKey;
        r->relatedPivotKey = relatedPivotKey;
        r->parentKey = parentKey;
        r->relatedKey = relatedKey;
        return r.data();
    });
}

} // namespace QEloquent


template<>
inline QEloquent::ModelData *QSharedDataPointer<QEloquent::ModelData>::clone()
{ return d->clone(); }

#endif // QELOQUENT_MODEL_A_H
