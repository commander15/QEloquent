#include "relation.h"
#include "relation_p.h"

#include <QEloquent/model_a.h>
#include <QEloquent/private/model_p.h>

namespace QEloquent {

RelationData::RelationData() = default;
RelationData::RelationData(const RelationData &other) = default;
RelationData::~RelationData() = default;

QString RelationData::serializationContext() const
{
    return parent->serializationContext() + '.' + name;
}

QExplicitlySharedDataPointer<RelationData> RelationData::create(Query &query, const RelationBuilderData *builder)
{
    QString name(builder->location.function_name());

    const QStringList parts = name.split(' ');
    for (const QString &part : parts) {
        if (!part.endsWith(')')) continue;

        name = part.section("::", -1);
        int i = name.indexOf('(');
        name.remove(i, name.length() - i);
    }

    Model *pa = const_cast<Model *>(builder->parent);
    ModelPrivate *d = static_cast<ModelPrivate *>(pa->data.get());
    if (d->relationData.contains(name)) {
        auto p = d->relationData.value(name);
        p->parent = pa; // we update the parent model
        return p;
    } else {
        auto p = QExplicitlySharedDataPointer<RelationData>(builder->callback());
        p->name = name;
        p->parent = pa;
        p->primaryObject = pa->metaObject();
        p->query = &query;
        p->init(d->metaObject.namingConvention());
        d->relationData.insert(name, p);
        return p;
    }
}

QVariant RelationData::parentPrimary() const
{
    return (parent == nullptr ? QVariant() : parent->primary());
}

void RelationData::setParentPrimary(const QVariant &value)
{
    if (parent != nullptr)
        parent->setPrimary(value);
}

QVariant RelationData::parentField(const QString &name) const
{
    return (parent == nullptr ? QVariant() : parent->field(name));
}

void RelationData::setParentField(const QString &name, const QVariant &value)
{
    if (parent != nullptr)
        parent->setField(name, value);
}

void RelationData::conserve(const Query &query)
{
}

void RelationData::conserve(const Query &query, const Error &error)
{
}

} // namespace QEloquent

template<>
QEloquent::RelationData *QExplicitlySharedDataPointer<QEloquent::RelationData>::clone()
{
    return d->clone();
}
