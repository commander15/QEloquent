#ifndef QELOQUENT_RELATION_DATA_H
#define QELOQUENT_RELATION_DATA_H

#include <QEloquent/global.h>
#include <QEloquent/serializable.h>
#include <QEloquent/datamap.h>
#include <QEloquent/query.h>
#include <QEloquent/queryview.h>
#include <QEloquent/error.h>
#include <QEloquent/metaobject.h>

#include <QSharedData>

namespace QEloquent {

class RelationBuilder;
class Model;

namespace Relationships {
class Impl;
}

using RelationDataPointer = QExplicitlySharedDataPointer<class RelationData>;

class QELOQUENT_EXPORT RelationData : public QSharedData
{
public:
    virtual ~RelationData() = default;

    virtual RelationData *clone() const = 0;

    QString name;
    QMap<int, DataMap> pivotData;

    Query getQuery;
    QueryView lastQuery;
    Error lastError;

    bool loaded = false;
    Relationships::Impl *impl = nullptr;

    static RelationDataPointer make();
    static RelationDataPointer make(const RelationBuilder &builder);

    static QVariant readField(const QString &field, const Model *model);
    static bool writeField(const QString &field, const QVariant &value, Model *model);

    static const Serializable *serializable(const Model *model);
};

namespace Relationships {

void QELOQUENT_EXPORT deleteImpl(Relationships::Impl *impl);

template<typename RelatedModel>
class Data final : public RelationData
{
    static_assert(std::is_base_of<Model, RelatedModel>::value, "RelatedModel must inherits QEloquent::Model");

public:
    Data(const std::function<Impl *(Data *)> &factory, const std::function<void(Impl *)> &deleter)
        : relatedObject(MetaObject::from<RelatedModel>())
        , m_implFactory(factory)
        , m_implDeleter(deleter)
        { impl = factory(this); }

    Data(const Data &o)
        : RelationData(o)
        , relatedObject(o.relatedObject)
        , relatedModels(o.relatedModels)
        , m_implFactory(o.m_implFactory)
        , m_implDeleter(o.m_implDeleter)
        { impl = m_implFactory(this); }

    ~Data() { m_implDeleter(impl); }

    Data *clone() const override { return new Data(*this); }

    template<typename Impl, typename... Args>
    static Data *makeWith(Args &&...args)
    {
        auto captured = std::make_shared<std::tuple<std::decay_t<Args>...>>(
            std::forward<Args>(args)...);

        auto implFactory = [captured](Data *self) {
            auto *i = std::apply([](auto &...a) {
                return new Impl(a...);
            }, *captured);
            i->d = self;
            return static_cast<Relationships::Impl *>(i);
        };

        auto implDeleter = [](Relationships::Impl *impl) {
            deleteImpl(impl);
        };

        return new Data(implFactory, implDeleter);
    }

    const MetaObject *relatedObject;
    QList<RelatedModel> relatedModels;

private:
    std::function<Impl *(Data *)> m_implFactory;
    std::function<void (Impl *)> m_implDeleter;
};

} // namespace Relationships

} // namespace QEloquent

#endif // QELOQUENT_RELATION_DATA_H
