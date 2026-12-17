#ifndef QELOQUENT_RELATION_IMPL_H
#define QELOQUENT_RELATION_IMPL_H

#include <QEloquent/relation.h>
#include <QEloquent/namingconvention.h>
#include <QEloquent/querybuilder.h>

namespace QEloquent {

namespace Relationships {

template<typename RelatedModel>
class Base : public RelationPrivate
{
public:
    Base() { relatedObject = MetaObject::from<RelatedModel>(); }
    virtual ~Base() = default;

    bool checkExists(Model *parent) override final
    { return !relatedModels.isEmpty(); }

    const void *constRelatedList() const override final { return &this->relatedModels; }
    void *relatedList() override final { return &this->relatedModels; }

    QString serializationContext() const override final
    { return QString("QEloquent::Relation<%1>").arg(typeid(RelatedModel).name()); }

    QList<DataMap> serialize(bool all) const override final {
        QList<DataMap> maps;

        std::transform(relatedModels.begin(), relatedModels.end(), std::back_inserter(maps), [&all](const Serializable &model) {
            const QList<DataMap> maps = model.serialize(all);
            // Model always return a single map
            return maps.first();
        });

        return maps;
    }

    void log(const Query &query) { this->lastQuery = query; }
    void log(const Error &error) { this->lastError = error; }
    void log(const Query &query, const Error &error)
    { this->lastQuery = query; this->lastError = error; }

    MetaObject relatedObject;
    QList<RelatedModel> relatedModels;
};

/* This class handle both HasOne and HasMany relationships */
template<typename RelatedModel>
class HasBase : public Base<RelatedModel>
{
public:
    HasBase(bool single) : m_multiple(!single) {}
    virtual ~HasBase() = default;

    void init(const MetaObject &primaryObject) override
    {
        if (foreignKey.isEmpty())
            foreignKey = primaryObject.foreignProperty().fieldName();

        if (localKey.isEmpty())
            localKey = primaryObject.primaryProperty().fieldName();
    }

    bool doGet(Model *parent) override
    {
        QueryBuilder<RelatedModel> q(this->getQuery);
        q.where(foreignKey, this->readField(localKey, parent));
        if (!this->isListSerializable()) q.limit(1);

        auto result = q.get();
        if (result) {
            this->relatedModels = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return m_multiple; }
    HasBase *clone() const override { return new HasBase(*this); }

    QString foreignKey;
    QString localKey;

private:
    bool m_multiple;
};

template<typename RelatedModel, typename ThroughModel>
class HasManyThrough final : public Base<RelatedModel>
{
public:
    void init(const MetaObject &primaryObject) override
    {
        const MetaObject through = MetaObject::from<ThroughModel>();

        if (localKey.isEmpty())
            localKey = primaryObject.primaryProperty().fieldName();

        if (throughForeignKey.isEmpty()) {
            RelatedModel m;
            throughForeignKey = m.metaObject().foreignProperty().fieldName();
        }

        if (throughLocalKey.isEmpty()) {
            throughLocalKey = through.primaryProperty().fieldName();
        }

        if (foreignKey.isEmpty()) {
            foreignKey = through.foreignProperty().fieldName();
        }
    }

    bool doGet(Model *parent) override
    {
        // SELECT related.* FROM related
        // INNER JOIN through ON related.through_foreign_key = through.through_local_key
        // WHERE through.foreign_key = parent.local_key

        const MetaObject through = MetaObject::from<ThroughModel>();

        QueryBuilder<RelatedModel> q(this->getQuery);
        q.join(through.tableName(),
               this->relatedObject.tableName() + "." + throughForeignKey,
               "=",
               through.tableName() + "." + throughLocalKey);

        q.where(through.tableName() + "." + foreignKey, this->readField(localKey, parent));

        auto result = q.get();
        if (result) {
            this->relatedModels = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return true; }
    HasManyThrough *clone() const override { return new HasManyThrough(*this); }

    QString foreignKey;
    QString localKey;
    QString throughForeignKey;
    QString throughLocalKey;
};

template<typename RelatedModel>
class BelongsTo final : public Base<RelatedModel>
{
public:
    void init(const MetaObject &) override
    {
        if (foreignKey.isEmpty())
            foreignKey = this->relatedObject.foreignProperty().fieldName();

        if (ownerKey.isEmpty())
            ownerKey = this->relatedObject.primaryProperty().fieldName();
    }

    bool doGet(Model *parent) override
    {
        QueryBuilder<RelatedModel> q(this->getQuery);
        q.where(ownerKey, this->readField(foreignKey, parent));

        auto result = q.get();
        if (result) {
            this->relatedModels = { result.value() };
            return true;
        }
        return false;
    }

    bool isListSerializable() const override { return false; }
    BelongsTo *clone() const override { return new BelongsTo(*this); }

    QString foreignKey;
    QString ownerKey;
};

template<typename RelatedModel>
class BelongsToMany final : public Base<RelatedModel>
{
public:
    void init(const MetaObject &primaryObject) override
    {
        if (table.isEmpty())
            table = primaryObject.namingConvention()->pivotTableName(primaryObject.tableName(), this->relatedObject.tableName());

        if (foreignPivotKey.isEmpty())
            foreignPivotKey = primaryObject.foreignProperty().fieldName();

        if (relatedPivotKey.isEmpty())
            relatedPivotKey = this->relatedObject.foreignProperty().fieldName();

        if (parentKey.isEmpty())
            parentKey = primaryObject.primaryProperty().fieldName();

        if (relatedKey.isEmpty())
            relatedKey = this->relatedObject.primaryProperty().fieldName();
    }

    bool doGet(Model *parent) override
    {
        // SELECT related.* FROM related
        // INNER JOIN pivot ON related.related_key = pivot.related_pivot_key
        // WHERE pivot.foreign_pivot_key = parent.parent_key
        
        QueryBuilder<RelatedModel> q(this->getQuery);
        q.innerJoin(table,
               this->relatedObject.tableName() + "." + relatedKey,
               "=", 
               table + "." + relatedPivotKey);
        
        q.where(table + "." + foreignPivotKey, this->readField(parentKey, parent));

        auto result = q.get();
        if (result) {
            this->relatedModels = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return true; }
    BelongsToMany *clone() const override { return new BelongsToMany(*this); }

    QString table;
    QString foreignPivotKey;
    QString relatedPivotKey;
    QString parentKey;
    QString relatedKey;
};

template<typename RelatedModel, typename ThroughModel>
class BelongsToManyThrough final : public Base<RelatedModel>
{
public:
    void init(const MetaObject &primaryObject) override
    {
        const MetaObject through = MetaObject::from<ThroughModel>();

        if (table.isEmpty()) {
            table = primaryObject.namingConvention()->pivotTableName(through.tableName(), this->relatedObject.tableName());
        }

        if (foreignPivotKey.isEmpty())
            foreignPivotKey = through.foreignProperty().fieldName();

        if (relatedPivotKey.isEmpty())
            relatedPivotKey = this->relatedObject.foreignProperty().fieldName();

        if (parentKey.isEmpty())
            parentKey = through.foreignProperty().fieldName();

        if (relatedKey.isEmpty())
            relatedKey = this->relatedObject.primaryProperty().fieldName();
    }

    bool doGet(Model *parent) override
    {
        // SELECT related.* FROM related
        // INNER JOIN pivot ON related.related_key = pivot.related_pivot_key
        // WHERE pivot.foreign_pivot_key = parent.parent_key
        
        QueryBuilder<RelatedModel> q(this->getQuery);
        q.join(table, 
               this->relatedObject.tableName() + "." + relatedKey,
               "=", 
               table + "." + relatedPivotKey);
        
        q.where(table + "." + foreignPivotKey, this->readField(parentKey, parent));

        auto result = q.get();
        if (result) {
            this->relatedModels = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return true; }
    BelongsToManyThrough *clone() const override { return new BelongsToManyThrough(*this); }

    QString table;
    QString foreignPivotKey;
    QString relatedPivotKey;
    QString parentKey;
    QString relatedKey;
};

} // namespace Relationships

} // namespace QEloquent

#endif // QELOQUENT_RELATION_IMPL_H
