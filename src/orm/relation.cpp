#include "relation.h"

#include <QEloquent/model_a.h>
#include <QEloquent/private/model_p.h>

namespace QEloquent {

RelationDataPointer RelationData::make(const RelationBuilder &builder)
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
    auto finalize = [&parent](RelationDataPointer &pointer) {
        pointer->parent = parent; // we update the parent model
        return pointer;
    };

    if (parentData->relationData.contains(name))
        return finalize(parentData->relationData[name]);

    // 3. Create a new relation data instance and register it on the parent model
    RelationDataPointer data(builder.data->callback());
    data->name = name;
    data->parent = parent;
    //p->primaryObject = parentData->metaObject;
    data->getQuery = builder.data->query;
    data->init();
    parentData->relationData.insert(name, data);
    return data;
}

QString RelationData::serializationContext() const
{
    return parent->serializationContext() + '.' + name;
}

} // namespace QEloquent
