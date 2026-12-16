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
    const Model *parent = nullptr;
    std::source_location location;
    std::function<RelationData *()> callback = nullptr;
    Query query;
};

class QELOQUENT_EXPORT RelationBuilder : public Queryable<RelationBuilder>
{
    using ParentModel = QEloquent::Model;

public:
    static RelationBuilder make(const ParentModel *parent, const std::source_location &location, const std::function<RelationData *()> &callback)
    {
        RelationBuilderData *data = new RelationBuilderData();
        data->parent = parent;
        data->location = location;
        data->callback = callback;
        return RelationBuilder(data);
    }

private:
    RelationBuilder(RelationBuilderData *d) : data(d) {}

    Query &internalQuery() override { return data->query; }

    QSharedDataPointer<RelationBuilderData> data;

    template<typename Model>
    friend class Relation;

    friend class RelationData;
};

} // namespace QEloquent

#endif // QELOQUENT_RELATIONBUILDER_H
