#ifndef QELOQUENT_RELATION_IMPL_H
#define QELOQUENT_RELATION_IMPL_H

#include <QEloquent/relation.h>
#include <QEloquent/namingconvention.h>
#include <QEloquent/querybuilder.h>

namespace QEloquent {

namespace Relationships {

template<typename RelatedModel>
class Base : public RelationData
{
public:
    Base() { relatedObject = MetaObject::from<RelatedModel>(); }
    virtual ~Base() = default;

    /** @brief Returns true if any related models have been fetched */
    bool exists() override final { return related.count() > 0; }

    const void *constRelatedList() const override final { return this->related; }
    void *relatedList() override final { return this->related; }

    QList<DataMap> serialize(bool all) const override final {
        QList<DataMap> maps;

        std::transform(related.begin(), related.end(), std::back_inserter(maps), [&all](const Serializable &model) {
            const QList<DataMap> maps = model.serialize(all);
            // Model always return a single map
            return maps.first();
        });

        return maps;
    }

    void log(const Query &query) { this->lastQuery = query; }
    void log(const Error &error) { }
    void log(const Query &query, const Error &error) { this->lastQuery = query; }

    MetaObject primaryObject;
    MetaObject relatedObject;

    QList<RelatedModel> related;

protected:
    // We allow impl miss for mutating operations
    virtual bool doSave() { return false; }
    bool doInsert() override final { return doSave(); }
    bool doUpdate() override final { return doSave(); }
    bool doDelete() override { return false; }
};

/* This class handle both HasOne and HasMany relationships */
template<typename RelatedModel>
class HasBase : public Base<RelatedModel>
{
public:
    HasBase(bool multiple) : m_multiple(multiple) {}
    virtual ~HasBase() = default;

    void init() override
    {
        if (foreignKey.isEmpty())
            foreignKey = this->primaryObject.foreignProperty().fieldName();

        if (localKey.isEmpty())
            localKey = this->primaryObject.primaryProperty().fieldName();
    }

    bool doGet() override
    {
        QueryBuilder<RelatedModel> q(*this->getQuery);
        q.where(foreignKey, this->parentField(localKey));
        if (!this->multiple()) q.limit(1);

        auto result = q.get();
        if (result) {
            this->related = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override
    { return m_multiple; }

    HasBase *clone() const override { return new HasBase(*this); }

    QString foreignKey;
    QString localKey;

private:
    bool m_multiple;
};

template<typename RelatedModel>
using HasOne = HasBase<RelatedModel>;

template<typename RelatedModel>
using HasMany = HasBase<RelatedModel>;

template<typename RelatedModel>
class HasOneRelationData final : public HasBase<RelatedModel>
{
public:
    HasOneRelationData *clone() const override { return new HasOneRelationData(*this); }
    bool multiple() const override { return false; }
};

template<typename RelatedModel>
class HasManyRelationData final : public HasBase<RelatedModel>
{
public:
    HasManyRelationData *clone() const override { return new HasManyRelationData(*this); }
    bool multiple() const override { return true; }
};

template<typename RelatedModel, typename ThroughModel>
class HasManyThroughRelationData final : public Base<RelatedModel>
{
public:
    void init() override
    {
        const MetaObject through = MetaObject::from<ThroughModel>();

        if (localKey.isEmpty())
            localKey = this->primaryObject.primaryProperty().fieldName();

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

    bool doGet() override
    {
        // SELECT related.* FROM related
        // INNER JOIN through ON related.through_foreign_key = through.through_local_key
        // WHERE through.foreign_key = parent.local_key

        const MetaObject through = MetaObject::from<ThroughModel>();

        QueryBuilder<RelatedModel> q(*this->getQuery);
        q.join(through.tableName(),
               this->relatedObject.tableName() + "." + throughForeignKey,
               "=",
               through.tableName() + "." + throughLocalKey);

        q.where(through.tableName() + "." + foreignKey, this->parentField(localKey));

        auto result = q.get();
        if (result) {
            this->related = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return true; }

    HasManyThroughRelationData *clone() const override { return new HasManyThroughRelationData(*this); }

    QString foreignKey;
    QString localKey;
    QString throughForeignKey;
    QString throughLocalKey;
};

template<typename RelatedModel>
class BelongsToRelationData final : public Base<RelatedModel>
{
public:
    void init() override
    {
        if (foreignKey.isEmpty())
            foreignKey = this->relatedObject.foreignProperty().fieldName();

        if (ownerKey.isEmpty())
            ownerKey = this->relatedObject.primaryProperty().fieldName();
    }

    bool doGet() override
    {
        QueryBuilder<RelatedModel> q(*this->getQuery);
        q.where(ownerKey, this->parentField(foreignKey));

        auto result = q.get();
        if (result) {
            this->related = { result.value() };
            return true;
        }
        return false;
    }

    bool isListSerializable() const override { return false; }

    BelongsToRelationData *clone() const override { return new BelongsToRelationData(*this); }

    QString foreignKey;
    QString ownerKey;
};

template<typename RelatedModel>
class BelongsToManyRelationData final : public Base<RelatedModel>
{
public:
    void init() override
    {
        if (table.isEmpty()) {
            QStringList tables = { this->primaryObject.tableName(), this->relatedObject.tableName() };
            tables.sort();
            table = this->primaryObject.namingConvention()->pivotTableName(tables.first(), tables.last());
        }

        if (foreignPivotKey.isEmpty())
            foreignPivotKey = this->primaryObject.foreignProperty().fieldName();

        if (relatedPivotKey.isEmpty())
            relatedPivotKey = this->relatedObject.foreignProperty().fieldName();

        if (parentKey.isEmpty())
            parentKey = this->primaryObject.primaryProperty().fieldName();

        if (relatedKey.isEmpty())
            relatedKey = this->relatedObject.primaryProperty().fieldName();
    }

    bool doGet() override
    {
        // SELECT related.* FROM related
        // INNER JOIN pivot ON related.related_key = pivot.related_pivot_key
        // WHERE pivot.foreign_pivot_key = parent.parent_key
        
        QueryBuilder<RelatedModel> q(*this->getQuery);
        q.join(table, 
               this->relatedObject.tableName() + "." + relatedKey,
               "=", 
               table + "." + relatedPivotKey);
        
        q.where(table + "." + foreignPivotKey, this->parentField(parentKey));

        auto result = q.get();
        if (result) {
            this->related = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return true; }

    BelongsToManyRelationData *clone() const override { return new BelongsToManyRelationData(*this); }

    QString table;
    QString foreignPivotKey;
    QString relatedPivotKey;
    QString parentKey;
    QString relatedKey;
};

template<typename RelatedModel, typename ThroughModel>
class BelongsToManyThroughRelationData final : public Base<RelatedModel>
{
public:
    void init() override
    {
        const MetaObject through = MetaObject::from<ThroughModel>();

        if (table.isEmpty()) {
            table = this->primaryObject.namingConvention()->pivotTableName(through.tableName(), this->relatedObject.tableName());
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

    bool doGet() override
    {
        // SELECT related.* FROM related
        // INNER JOIN pivot ON related.related_key = pivot.related_pivot_key
        // WHERE pivot.foreign_pivot_key = parent.parent_key
        
        QueryBuilder<RelatedModel> q(*this->getQuery);
        q.join(table, 
               this->relatedObject.tableName() + "." + relatedKey,
               "=", 
               table + "." + relatedPivotKey);
        
        q.where(table + "." + foreignPivotKey, this->parentField(parentKey));

        auto result = q.get();
        if (result) {
            this->related = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return true; }

    BelongsToManyThroughRelationData *clone() const override { return new BelongsToManyThroughRelationData(*this); }

    QString table;
    QString foreignPivotKey;
    QString relatedPivotKey;
    QString parentKey;
    QString relatedKey;
};

} // namespace Relationships

} // namespace QEloquent

#endif // QELOQUENT_RELATION_IMPL_H
