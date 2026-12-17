#ifndef QELOQUENT_MODEL_A_H
#define QELOQUENT_MODEL_A_H

#include <QEloquent/global.h>
#include <QEloquent/entity.h>
#include <QEloquent/serializable.h>
#include <QEloquent/deserializable.h>
#include <QEloquent/result.h>
#include <QEloquent/relation.h>
#include <QEloquent/relationbuilder.h>

#include <QObject>
#include <QSharedDataPointer>
#include <QDateTime>

#include <source_location>

class QSqlRecord;
class QSqlQuery;
class QSqlError;

namespace QEloquent {

class MetaObject;
class Query;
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

    bool isNull(const QString &name) const;

    QVariant property(const QString &name) const;
    void setProperty(const QString &name, const QVariant &value);

    QVariant field(const QString &name) const;
    void setField(const QString &name, const QVariant &value);

    bool exists() override;
    bool deletePermanently();

    bool load(const QString &relation);
    bool load(const QStringList &relations);

    Query lastQuery() const;
    Error lastError() const;

    MetaObject metaObject() const;
    Connection connection() const;

    QString serializationContext() const override final;
    bool isListSerializable() const override final;
    QList<DataMap> serialize(bool all) const override final;
    void deserialize(const QList<DataMap> &serialized, bool all = false) override final;

    DataMap fullDataMap() const;

protected:
    template<typename T, std::enable_if<std::is_base_of<Model, T>::value>::type* = nullptr>
    inline Model(T *self, ModelData *data = nullptr) : Model(T::staticMetaObject, data) {}

    Model(const QMetaObject &metaObject, ModelData *d = nullptr);
    Model(ModelData *data);

    bool doGet() override;
    bool doInsert() override;
    bool doUpdate() override;
    bool doDelete() override;

    QDateTime now() const;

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
    Query newQuery(const std::function<QString (const Query &)> &statementGenerator, bool filter) const;
    Result<::QSqlQuery, QSqlError> exec(const std::function<QString (const Query &)> &statementGenerator, bool filter);

    friend class MetaObject;
    friend class MetaProperty;
    friend class RelationPrivate;
};

/*!
 * \brief Construct a Model instance and use the QMetaObject of 'self' as base for meta functions.
 * \note Typically, you must use QEloquent::Model(this) on your model classes.
 */


} // namespace QEloquent

#include <QEloquent/private/relation_impl.h>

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
        auto d = new Relationships::HasBase<T>(true);
        d->foreignKey = foreignKey;
        d->localKey = localKey;
        return d;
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
        auto d = new Relationships::HasBase<T>(false);
        d->foreignKey = foreignKey;
        d->localKey = localKey;
        return d;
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
        auto d = new Relationships::HasManyThrough<T, Through>();
        d->foreignKey = foreignKey;
        d->localKey = localKey;
        d->throughForeignKey = throughForeignKey;
        d->throughLocalKey = throughLocalKey;
        return d;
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
        auto d = new Relationships::BelongsTo<T>();
        d->foreignKey = foreignKey;
        d->ownerKey = ownerKey;
        return d;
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
        auto d = new Relationships::BelongsToMany<T>();
        d->table = table;
        d->foreignPivotKey = foreignPivotKey;
        d->relatedPivotKey = relatedPivotKey;
        d->parentKey = parentKey;
        d->relatedKey = relatedKey;
        return d;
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
        auto d = new Relationships::BelongsToManyThrough<T, Through>();
        d->table = table;
        d->foreignPivotKey = foreignPivotKey;
        d->relatedPivotKey = relatedPivotKey;
        d->parentKey = parentKey;
        d->relatedKey = relatedKey;
        return d;
    });
}

} // namespace QEloquent


template<>
inline QEloquent::ModelData *QSharedDataPointer<QEloquent::ModelData>::clone()
{ return d->clone(); }

#endif // QELOQUENT_MODEL_A_H
