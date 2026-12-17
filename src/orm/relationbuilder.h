#ifndef QELOQUENT_RELATIONBUILDER_H
#define QELOQUENT_RELATIONBUILDER_H

#include <QEloquent/global.h>
#include <QEloquent/queryable.h>

#include <source_location>
#include <functional>

namespace QEloquent {

class Model;
class RelationPrivate;

class QELOQUENT_EXPORT RelationBuilderData : public QSharedData
{
public:
    Model *parent = nullptr;
    std::source_location location;
    std::function<RelationPrivate *()> callback = nullptr;
    Query query;
};

class QELOQUENT_EXPORT RelationBuilder : public Queryable<RelationBuilder>
{
    using ParentModel = QEloquent::Model;

public:
    ParentModel *parent() const
    { return data->parent; }

    static RelationBuilder make(const ParentModel *parent, const std::source_location &location, const std::function<RelationPrivate *()> &callback);

private:
    RelationBuilder(RelationBuilderData *d) : data(d) {}

    Query &internalQuery() override { return data->query; }

    QSharedDataPointer<RelationBuilderData> data;

    template<typename Model>
    friend class Relation;

    friend class RelationPrivate;
};

} // namespace QEloquent

#endif // QELOQUENT_RELATIONBUILDER_H
