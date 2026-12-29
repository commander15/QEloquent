#ifndef RELATION_BELONGSTO_IMPL_H
#define RELATION_BELONGSTO_IMPL_H

#include <QEloquent/relation_base_impl.h>
#include <QEloquent/querybuilder.h>
#include <QEloquent/namingconvention.h>

namespace QEloquent {
namespace Relationships {

template<typename RelatedModel>
class BelongsTo final : public Base<RelatedModel>
{
public:
    void init(const MetaObject *) override
    {
        if (foreignKey.isEmpty())
            foreignKey = this->d->relatedObject->foreignProperty().fieldName();

        if (ownerKey.isEmpty())
            ownerKey = this->d->relatedObject->primaryProperty().fieldName();
    }

    bool doGet(Model *parent) override
    {
        QueryBuilder<RelatedModel> q(this->d->getQuery);
        q.where(ownerKey, this->readField(foreignKey, parent));

        auto result = q.get();
        if (result) {
            this->d->relatedModels = { result.value() };
            return true;
        }
        return false;
    }

    bool isListSerializable() const override { return false; }

    QString foreignKey;
    QString ownerKey;
};

template<typename RelatedModel>
class BelongsToMany final : public Base<RelatedModel>
{
public:
    void init(const MetaObject *primaryObject) override
    {
        if (table.isEmpty())
            table = primaryObject->namingConvention()->pivotTableName(primaryObject->tableName(), this->d->relatedObject->tableName());

        if (foreignPivotKey.isEmpty())
            foreignPivotKey = primaryObject->foreignProperty().fieldName();

        if (relatedPivotKey.isEmpty())
            relatedPivotKey = this->d->relatedObject->foreignProperty().fieldName();

        if (parentKey.isEmpty())
            parentKey = primaryObject->primaryProperty().fieldName();

        if (relatedKey.isEmpty())
            relatedKey = this->d->relatedObject->primaryProperty().fieldName();
    }

    bool doGet(Model *parent) override
    {
        // SELECT related.* FROM related
        // INNER JOIN pivot ON related.related_key = pivot.related_pivot_key
        // WHERE pivot.foreign_pivot_key = parent.parent_key

        QueryBuilder<RelatedModel> q(this->d->getQuery);
        q.innerJoin(table,
                    this->d->relatedObject->tableName() + "." + relatedKey,
                    "=",
                    table + "." + relatedPivotKey);

        q.where(table + "." + foreignPivotKey, this->readField(parentKey, parent));

        auto result = q.get();
        if (result) {
            this->d->relatedModels = result.value();
            this->log(q.lastExecutedQuery());
            return true;
        } else {
            this->log(q.lastExecutedQuery(), result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return true; }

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
    void init(const MetaObject *primaryObject) override
    {
        const MetaObject *through = MetaObject::from<ThroughModel>();

        if (table.isEmpty()) {
            table = primaryObject->namingConvention()->pivotTableName(through->tableName(), this->d->relatedObject->tableName());
        }

        if (foreignPivotKey.isEmpty())
            foreignPivotKey = through->foreignProperty().fieldName();

        if (relatedPivotKey.isEmpty())
            relatedPivotKey = this->d->relatedObject->foreignProperty().fieldName();

        if (parentKey.isEmpty())
            parentKey = through->foreignProperty().fieldName();

        if (relatedKey.isEmpty())
            relatedKey = this->d->relatedObject->primaryProperty().fieldName();
    }

    bool doGet(Model *parent) override
    {
        // SELECT related.* FROM related
        // INNER JOIN pivot ON related.related_key = pivot.related_pivot_key
        // WHERE pivot.foreign_pivot_key = parent.parent_key

        QueryBuilder<RelatedModel> q(this->d->getQuery);
        q.join(table,
               this->d->relatedObject->tableName() + "." + relatedKey,
               "=",
               table + "." + relatedPivotKey);

        q.where(table + "." + foreignPivotKey, this->d->readField(parentKey, parent));

        auto result = q.get();
        if (result) {
            this->d->relatedModels = result.value();
            this->log(q);
            return true;
        } else {
            this->log(q, result.error());
            return false;
        }
    }

    bool isListSerializable() const override { return true; }

    QString table;
    QString foreignPivotKey;
    QString relatedPivotKey;
    QString parentKey;
    QString relatedKey;
};

} // namespace Relationships
} // namespace QEloquent

#endif // RELATION_BELONGSTO_IMPL_H
