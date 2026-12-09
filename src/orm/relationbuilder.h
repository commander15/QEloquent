#ifndef QELOQUENT_RELATIONBUILDER_H
#define QELOQUENT_RELATIONBUILDER_H

#include <QEloquent/global.h>
#include <QEloquent/queryable.h>

#include <source_location>
#include <functional>

namespace QEloquent {

class Model;
class RelationData;

class RelationBuilderData : public QSharedData
{
public:
    Query query;
    std::source_location location;
    const Model *parent = nullptr;
    std::function<RelationData *()> callback = nullptr;
};

class QELOQUENT_EXPORT RelationBuilder : public Queryable<RelationBuilder>
{
    using ParentModel = QEloquent::Model;

public:
    static RelationBuilder make(const ParentModel *parent, const std::source_location &location, const std::function<RelationData *()> &callback)
    {
        RelationBuilderData *data = new RelationBuilderData();
        data->location = location;
        data->parent = parent;
        data->callback = callback;
        return RelationBuilder(data);
    }

private:
    RelationBuilder(RelationBuilderData *d) : Queryable<RelationBuilder>(d->query), data(d) {}

    QSharedDataPointer<RelationBuilderData> data;

    template<typename Model>
    friend class Relation;
};

} // namespace QEloquent

#endif // QELOQUENT_RELATIONBUILDER_H
