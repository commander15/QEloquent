#include "relation.h"

#include <QEloquent/model_a.h>
#include <QEloquent/private/model_p.h>

namespace QEloquent {

RelationDataPointer RelationPrivate::make()
{
    RelationDataPointer data(new Relationships::HasBase<Model>(true));
    data->init(MetaObject::from<Model>());
    return data;
}

RelationDataPointer RelationPrivate::make(const RelationBuilder &builder)
{
    // 1. Generate relation name from source_location
    QString name(builder.data->location.function_name());
    const QStringList parts = name.split(' ');
    for (const QString &part : parts) {
        if (!part.endsWith(')')) continue;

        name = part.section("::", -1);
        int i = name.indexOf('(');
        name.remove(i, name.length() - i);
    }

    // 2. Check if the parent model already have the relation data, if so we just return that
    auto parent = const_cast<Model *>(builder.data->parent);
    auto parentData = static_cast<ModelPrivate *>(parent->data.get());

    if (parentData->relationData.contains(name))
        return parentData->relationData[name];

    // 3. Create a new relation data instance and register it on the parent model
    RelationDataPointer data(builder.data->callback());
    data->name = name;
    data->getQuery = builder.data->query;
    data->init(parentData->metaObject);
    parentData->relationData.insert(name, data);
    return data;
}

QVariant RelationPrivate::readField(const QString &field, const Model *model)
{
    return (model == nullptr ? QVariant() : model->field(field));
}

bool RelationPrivate::writeField(const QString &field, const QVariant &value, Model *model)
{
    if (model == nullptr)
        return false;

    model->setField(field, value);
    return true;
}

} // namespace QEloquent
