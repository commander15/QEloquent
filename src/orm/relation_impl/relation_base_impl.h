#ifndef QELOQUENT_RELATION_BASE_IMPL_H
#define QELOQUENT_RELATION_BASE_IMPL_H

#include <QEloquent/relation_data.h>

#include <QList>

namespace QEloquent {
namespace Relationships {

class Impl : public Serializable
{
public:
    virtual ~Impl() = default;

    virtual void init(const MetaObject &primaryMetaObject) = 0;

    virtual bool checkExists(Model *parent) = 0;
    virtual bool doGet(Model *parent) = 0;
    virtual bool doSave(Model *parent) { return false; }
    virtual bool doDelete(Model *parent) { return false; }

    static QVariant readField(const QString &field, const Model *model)
    { return RelationData::readField(field, model); }
    static bool writeField(const QString &field, const QVariant &value, Model *model)
    { return RelationData::writeField(field, value, model); }
};

template<typename RelatedModel>
class Base : public Impl
{
    static_assert(std::is_base_of<Model, RelatedModel>::value, "RelatedModel must inherits QEloquent::Model");

public:
    virtual ~Base() = default;

    bool checkExists(Model *) override
    { return !d->relatedModels.isEmpty(); }

    QString serializationContext() const override final { return d->name; }

    QList<DataMap> serialize(bool all) const override final {
        QList<DataMap> maps;

        std::transform(d->relatedModels.begin(), d->relatedModels.end(), std::back_inserter(maps), [&all](const Serializable &model) {
            const QList<DataMap> maps = model.serialize(all);
            // Model always return a single map
            return maps.first();
        });

        return maps;
    }

    void log(const Query &query) { d->lastQuery = query; }
    void log(const Error &error) { d->lastError = error; }
    void log(const Query &query, const Error &error)
    { d->lastQuery = query; d->lastError = error; }

    Data<RelatedModel> *d = nullptr;
};

template<typename RelatedModel, typename ThroughModel = void>
struct RelationMaker
{
    template<template<typename, typename> class Impl>
    struct Make
    {
        using ImplType = Impl<RelatedModel, ThroughModel>;

        explicit Make(ImplType *impl)
            : m_impl(impl)
            , m_data(impl ? impl->d : nullptr)
        {}

        Make(const Make &) = delete;
        Make &operator=(const Make &) = delete;
        Make(Make &&) = default;
        Make &operator=(Make &&) = default;

        ImplType *operator->() const { return m_impl; }
        Data<RelatedModel> *data() const { return m_data; }

    private:
        ImplType *m_impl = nullptr;
        Data<RelatedModel> *m_data = nullptr;
    };

    template<template<typename, typename> class Impl, typename... Args>
    static Make<Impl> make(Args &&...args)
    {
        auto *d = Data<RelatedModel>::template makeWith<Impl<RelatedModel, ThroughModel>>(
            std::forward<Args>(args)...);
        return Make<Impl>(static_cast<Impl<RelatedModel, ThroughModel> *>(d->impl));
    }
};

template<typename RelatedModel>
struct RelationMaker<RelatedModel, void>
{
    template<template<typename> class Impl>
    struct Make
    {
        using ImplType = Impl<RelatedModel>;

        explicit Make(ImplType *impl)
            : m_impl(impl)
            , m_data(impl ? impl->d : nullptr)
        {}

        Make(const Make &) = delete;
        Make &operator=(const Make &) = delete;
        Make(Make &&) = default;
        Make &operator=(Make &&) = default;

        ImplType *operator->() const { return m_impl; }
        Data<RelatedModel> *data() const { return m_data; }

    private:
        ImplType *m_impl = nullptr;
        Data<RelatedModel> *m_data = nullptr;
    };

    template<template<typename> class Impl, typename... Args>
    static Make<Impl> make(Args &&...args)
    {
        auto *d = Data<RelatedModel>::template makeWith<Impl<RelatedModel>>(
            std::forward<Args>(args)...);
        return Make<Impl>(static_cast<Impl<RelatedModel> *>(d->impl));
    }
};

} // namespace Relationships
} // namespace QEloquent

#endif // QELOQUENT_RELATION_BASE_IMPL_H
