#ifndef QELOQUENT_RELATION_H
#define QELOQUENT_RELATION_H

#include <QEloquent/global.h>
#include <QEloquent/entity.h>
#include <QEloquent/itemproxy.h>
#include <QEloquent/listproxy.h>
#include <QEloquent/serializable.h>
#include <QEloquent/relationbuilder.h>
#include <QEloquent/datamap.h>
#include <QEloquent/error.h>
#include <QEloquent/relation_data.h>
#include <QEloquent/relation_base_impl.h>

#include <QList>

namespace QEloquent {

class MetaObject;

/**
 * @brief User-facing class for managing model relationships.
 * 
 * Relationships are accessed as methods on the model:
 * @code
 * Relation<Stock> stock = product.stock();
 * if (stock) {
 *     qDebug() << stock->quantity;
 * }
 * @endcode
 * 
 * @tparam Model The type of the related model.
 */
template<typename Model>
class Relation : public Entity,
                 public Serializable,
                 public AbstractItemProxy<Model>,
                 public AbstractListProxy<Model>,
                 public Queryable<Relation<Model>>
{
    using ParentModel = QEloquent::Model;
    using RelatedModel = Model;

public:
    /** @brief Default constructor (uninitialized) */
    Relation() : parent(nullptr), data(RelationData::make()) {}
    /** @brief Internal constructor used by Model factory methods */
    Relation(const RelationBuilder &builder) : parent(builder.parent()), data(RelationData::make(builder)) { ensureLoaded(); }
    /** @brief Copy constructor */
    Relation(const Relation &other) = default;
    /** @brief Move constructor */
    Relation(Relation &&other) = default;
    /** @brief Copy assignment operator */
    Relation<Model> &operator=(const Relation &other) = default;
    /** @brief Move assignment operator */
    Relation<Model> &operator=(Relation &&other) = default;

    /** @brief Returns true if related models exist in the database (triggers load) */
    bool exists() override { return (parent == nullptr ? false : data->impl->checkExists(parent)); }

    /** @brief Check if associated metadata exists at a given index */
    bool hasPivotData(int index, const QString &name) const
    { return data->pivotData[index].contains(name); }

    /** @brief Retrieve associated metadata */
    QVariant pivotData(int index, const QString &name) const
    { return data->pivotData[index].value(name); }

    /** @brief Set associated metadata */
    void setPivotData(int index, const QString &name, const QVariant &value)
    { data->pivotData[index].insert(name, value); }

    /** @brief Returns the last executed query on the relation */
    QueryView lastQuery() const { return data->lastQuery; }

    /** @brief Returns the last error that occured on the relation */
    Error lastError() const { return data->lastError; }

    QString serializationContext() const override final {
        if (parent == nullptr) return data->impl->serializationContext();
        const Serializable *p = data->serializable(parent);
        return p->serializationContext() + '.' + data->impl->serializationContext();
    }
    bool isListSerializable() const override final { return data->impl->isListSerializable(); }
    QList<DataMap> serialize(bool all) const override final { return data->impl->serialize(all); }

    /** @brief Disconnect from the model data source */
    void isolate() { data.detach(); parent = nullptr; }

    /** @brief Disconnect from the model data source
     *  @return An object that hold copy of the data on this relation but can't perform query anymore.
     */
    Relation isolated() const { Relation r(*this); r.isolate(); return r; }

private:
    bool doGet() override { return (parent == nullptr ? false : data->impl->doGet(parent)); }
    bool doInsert() override { return (parent == nullptr ? false : data->impl->doSave(parent)); }
    bool doUpdate() override { return (parent == nullptr ? false : data->impl->doSave(parent)); }
    bool doDelete() override { return (parent == nullptr ? false : data->impl->doDelete(parent)); }

    /** @internal @brief Internal helper to trigger lazy loading if needed */
    bool ensureLoaded() const {
        if (data->loaded)
            return true;

        if (parent != nullptr && data->impl->doGet(parent)) {
            data->loaded = true;
            return true;
        }

        return false;
    }

    const RelatedModel *constItem() const override {
        ensureLoaded();
        const QList<RelatedModel> *list = this->constList();
        return (list->isEmpty() ? this->defaultItem() : &list->first());
    }

    RelatedModel *mutableItem() override {
        ensureLoaded();
        QList<RelatedModel> *list = this->mutableList();
        return (list->isEmpty() ? this->defaultItem() : &list->first());
    }

    RelatedModel *defaultItem() const {
        static RelatedModel m;
        m = RelatedModel(); // We clear each time
        return &m;
    }

    const QList<RelatedModel> *constList() const override {
        ensureLoaded();
        auto d = static_cast<Relationships::Data<RelatedModel> *>(data.get());
        return &d->relatedModels;
    }

    QList<RelatedModel> *mutableList() override {
        ensureLoaded();
        auto d = static_cast<Relationships::Data<RelatedModel> *>(data.get());
        return &d->relatedModels;
    }

    Query &internalQuery() override {
        return data->getQuery;
    }

    ParentModel *parent = nullptr;
    RelationDataPointer data;
};

} // namespace QEloquent

template<>
inline QEloquent::RelationData *QExplicitlySharedDataPointer<QEloquent::RelationData>::clone()
{ return d->clone(); }

Q_DECLARE_SEQUENTIAL_CONTAINER_METATYPE(QEloquent::Relation)

#endif // QELOQUENT_RELATION_H
