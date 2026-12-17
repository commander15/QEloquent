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

#include <QList>

namespace QEloquent {

class MetaObject;

using RelationDataPointer = QExplicitlySharedDataPointer<RelationPrivate>;

class QELOQUENT_EXPORT RelationPrivate : public QSharedData, public Serializable
{
public:
    virtual ~RelationPrivate() = default;

    virtual void init(const MetaObject &primaryMetaObject) = 0;

    virtual bool checkExists(Model *parent) { return false; }
    virtual bool doGet(Model *parent) = 0;
    virtual bool doSave(Model *parent) { return false; }
    virtual bool doDelete(Model *parent) { return false; }

    template<typename T>
    const QList<T> &relatedModels() const
    { return *static_cast<const QList<T> *>(constRelatedList()); }

    template<typename T>
    QList<T> &relatedModels()
    { return *static_cast<QList<T> *>(relatedList()); }

    virtual RelationPrivate *clone() const = 0;

    QString name;
    QMap<int, DataMap> pivotData;

    Query getQuery;
    Query lastQuery;
    Error lastError;

    bool loaded = false;

    static RelationDataPointer make();
    static RelationDataPointer make(const RelationBuilder &builder);

    static QVariant readField(const QString &field, const Model *model);
    static bool writeField(const QString &field, const QVariant &value, Model *model);

protected:
    virtual const void *constRelatedList() const = 0;
    virtual void *relatedList() = 0;
};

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
                 public AbstractItemProxy<Model>,
                 public AbstractListProxy<Model>,
                 public Serializable,
                 public Queryable<Relation<Model>>
{
    using ParentModel = QEloquent::Model;
    using RelatedModel = Model;

public:
    /** @brief Default constructor (uninitialized) */
    Relation() : parent(nullptr), data(RelationPrivate::make()) {}
    /** @brief Internal constructor used by Model factory methods */
    Relation(const RelationBuilder &builder) : parent(builder.parent()), data(RelationPrivate::make(builder)) {}
    /** @brief Copy constructor */
    Relation(const Relation &other) = default;
    /** @brief Move constructor */
    Relation(Relation &&other) = default;
    /** @brief Copy assignment operator */
    Relation<Model> &operator=(const Relation &other) = default;
    /** @brief Move assignment operator */
    Relation<Model> &operator=(Relation &&other) = default;

    /** @brief Check if associated metadata exists at a given index */
    bool hasPivotData(int index, const QString &name) const
    { return data->pivotData.value(index).contains(name); }

    /** @brief Retrieve associated metadata */
    QVariant pivotData(int index, const QString &name) const
    { return data->pivotData.value(index).value(name); }

    /** @brief Set associated metadata */
    void setPivotData(int index, const QString &name, const QVariant &value)
    { data->pivotData[index].insert(name, value); }

    /** @brief Returns true if related models exist in the database (triggers load) */
    bool exists() override { return (parent == nullptr ? false : data->checkExists(parent)); }

    /** @brief Explicitly returns the list of related models */
    QList<RelatedModel> related() const { ensureLoaded(); return data->relatedModels<RelatedModel>(); }

    QString serializationContext() const override final { return data->serializationContext(); }
    bool isListSerializable() const override final { return data->isListSerializable(); }
    QList<DataMap> serialize(bool all) const override final { return data->serialize(all); }

    /** @brief Returns the last executed query on the relation */
    Query lastQuery() const { return data->lastQuery; }

    /** @brief Returns the last error that occured on the relation */
    Error lastError() const { return data->lastError; }

private:
    /** @internal @brief Manually fetches related models from the database */
    bool doGet() override { return ensureLoaded(); }
    /** @internal @brief Unsupported for relations directly */
    bool doInsert() override { return (parent == nullptr ? false : data->doSave(parent)); }
    /** @internal @brief Unsupported for relations directly */
    bool doUpdate() override { return (parent == nullptr ? false : data->doSave(parent)); }
    /** @internal @brief Unsupported for relations directly */
    bool doDelete() override { return (parent == nullptr ? false : data->doDelete(parent)); }

    /** @internal @brief Internal helper to trigger lazy loading if needed */
    bool ensureLoaded() const {
        if (data->loaded)
            return true;

        if (parent != nullptr && data->doGet(parent)) {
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
        return &data->relatedModels<RelatedModel>();
    }

    QList<RelatedModel> *mutableList() override {
        ensureLoaded();
        return &data->relatedModels<RelatedModel>();
    }

    Query &internalQuery() override {
        return data->getQuery;
    }

    ParentModel *parent = nullptr;
    RelationDataPointer data;
};

} // namespace QEloquent

template<>
inline QEloquent::RelationPrivate *QExplicitlySharedDataPointer<QEloquent::RelationPrivate>::clone()
{ return d->clone(); }

Q_DECLARE_SEQUENTIAL_CONTAINER_METATYPE(QEloquent::Relation)

#endif // QELOQUENT_RELATION_H
