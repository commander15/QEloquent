#ifndef QELOQUENT_RELATION_HAS_IMPL_H
#define QELOQUENT_RELATION_HAS_IMPL_H

#include <QEloquent/relation_base_impl.h>
#include <QEloquent/querybuilder.h>

namespace QEloquent {
namespace Relationships {

/* This class handle both HasOne and HasMany relationships */
template<typename RelatedModel>
class HasBase : public Base<RelatedModel>
{
public:
    HasBase(bool single) : m_multiple(!single) {}
    virtual ~HasBase() = default;

    void init(const MetaObject *primaryObject) override
    {
        if (foreignKey.isEmpty())
            foreignKey = primaryObject->foreignProperty().fieldName();

        if (localKey.isEmpty())
            localKey = primaryObject->primaryProperty().fieldName();
    }

    bool doGet(Model *parent) override
    {
        QueryBuilder<RelatedModel> q(this->d->getQuery);
        q.where(foreignKey, this->readField(localKey, parent));
        if (!this->isListSerializable()) q.limit(1);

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

    bool isListSerializable() const override { return m_multiple; }

    QString foreignKey;
    QString localKey;

private:
    bool m_multiple;
};

template<typename RelatedModel, typename ThroughModel>
class HasManyThrough final : public Base<RelatedModel>
{
public:
    void init(const MetaObject *primaryObject) override
    {
        const MetaObject *through = MetaObject::from<ThroughModel>();

        if (localKey.isEmpty())
            localKey = primaryObject->primaryProperty().fieldName();

        if (throughForeignKey.isEmpty()) {
            RelatedModel m;
            throughForeignKey = m.metaObject()->foreignProperty().fieldName();
        }

        if (throughLocalKey.isEmpty()) {
            throughLocalKey = through->primaryProperty().fieldName();
        }

        if (foreignKey.isEmpty()) {
            foreignKey = through->foreignProperty().fieldName();
        }
    }

    bool doGet(Model *parent) override
    {
        // SELECT related.* FROM related
        // INNER JOIN through ON related.through_foreign_key = through.through_local_key
        // WHERE through.foreign_key = parent.local_key

        const MetaObject *through = MetaObject::from<ThroughModel>();

        QueryBuilder<RelatedModel> q(this->d->getQuery);
        q.join(through->tableName(),
               this->d->relatedObject->tableName() + "." + throughForeignKey,
               "=",
               through->tableName() + "." + throughLocalKey);

        q.where(through->tableName() + "." + foreignKey, this->readField(localKey, parent));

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

    QString foreignKey;
    QString localKey;
    QString throughForeignKey;
    QString throughLocalKey;
};

} // namespace Relationships
} // namespace QEloquent

#endif // QELOQUENT_RELATION_HAS_IMPL_H
