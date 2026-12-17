#include "relationbuilder.h"

#include <QEloquent/metaobject.h>

namespace QEloquent {

RelationBuilder RelationBuilder::make(const ParentModel *parent, const std::source_location &location, const std::function<RelationPrivate *()> &callback)
{
    RelationBuilderData *data = new RelationBuilderData();
    data->parent = const_cast<ParentModel *>(parent);
    data->location = location;
    data->callback = callback;

    const MetaObject meta;
    data->query.connection(meta.connectionName())
        .table(meta.tableName());

    return RelationBuilder(data);
}

} // namespace QEloquent