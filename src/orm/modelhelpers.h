#ifndef QELOQUENT_MODELHELPERS_H
#define QELOQUENT_MODELHELPERS_H

#include <QEloquent/model_a.h>
#include <QEloquent/modelmaker.h>
#include <QEloquent/querybuilder.h>
#include <QEloquent/connection.h>

#include <QSqlQuery>
#include <QSqlRecord>
#include <QJsonObject>

#define __QELOQUENT_MODEL_HELPERS_GET_MACRO(_1, _2, NAME, ...) NAME

#define QELOQUENT_MODEL_HELPERS(...) __QELOQUENT_MODEL_HELPERS_GET_MACRO(__VA_ARGS__, QELOQUENT_MODEL_HELPERS_X, QELOQUENT_MODEL_HELPERS_A)(__VA_ARGS__)
#define QELOQUENT_MODEL_HELPERS_A(Class) QELOQUENT_MODEL_HELPERS_X(Class, QEloquent::ModelMaker<Class>)
#define QELOQUENT_MODEL_HELPERS_X(Class, Maker) \
public: \
    static Class make(const QJsonObject &object = {}) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::make(object); } \
    static ::QEloquent::Collection<Class> make(const QList<QJsonObject> &objects) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::make(objects); } \
    static ::QEloquent::Result<Class, ::QEloquent::Error> create(const QJsonObject &object) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::create(object); } \
    static ::QEloquent::Result<::QEloquent::Collection<Class>, ::QEloquent::Error> create(const QList<QJsonObject> &objects) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::create(objects); } \
    static ::QEloquent::Result<Class, ::QEloquent::Error> find(const QVariant &primary) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::find(primary); } \
    static ::QEloquent::Result<int, ::QEloquent::Error> count() \
    { return ::QEloquent::ModelHelpers<Class, Maker>::count(); } \
    static ::QEloquent::Result<::QEloquent::Collection<Class>, ::QEloquent::Error> all() \
    { return ::QEloquent::ModelHelpers<Class, Maker>::all(); } \
    static ::QEloquent::QueryBuilder<Class, Maker> select(const QString &column) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::select(QStringList{column}); } \
    static ::QEloquent::QueryBuilder<Class, Maker> select(const QStringList &columns) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::select(columns); } \
    static ::QEloquent::QueryBuilder<Class, Maker> selectRaw(const QString &raw) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::selectRaw(raw); } \
    static ::QEloquent::QueryBuilder<Class, Maker> where(const QString &field, const QVariant &value) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::where(field, value); } \
    static ::QEloquent::QueryBuilder<Class, Maker> where(const QString &field, const QString &op, const QVariant &value) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::where(field, op, value); } \
    static ::QEloquent::QueryBuilder<Class, Maker> whereRaw(const QString &expression) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::whereRaw(expression); } \
    static ::QEloquent::QueryBuilder<Class, Maker> with(const QString &relation) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::with(relation); } \
    static ::QEloquent::QueryBuilder<Class, Maker> with(const QStringList &relations) \
    { return ::QEloquent::ModelHelpers<Class, Maker>::with(relations); } \
    static ::QEloquent::QueryBuilder<Class, Maker> query() \
    { return ::QEloquent::ModelHelpers<Class, Maker>::query(); }

namespace QEloquent {

/**
 * @brief Provides static CRUD and query helpers for Model types.
 * 
 * This class is intended to be used via multiple inheritance in your models:
 * @code
 * struct User : public Model, public ModelHelpers<User> { ... };
 * @endcode
 * 
 * @tparam Model The model type.
 * @tparam Maker Creation strategy (defaults to ModelMaker<Model>).
 */
template<typename Model, typename Maker = ModelMaker<Model>>
class ModelHelpers
{
public:
    /** @brief Creates a model instance with optional JSON data */
    static Model make(const QJsonObject &object = QJsonObject());
    /** @brief Creates a list of model instances from a list of JSON objects */
    static Collection<Model> make(const QList<QJsonObject> &objects);

    /** @brief Creates and persists a new model from JSON data */
    static Result<Model, Error> create(const QJsonObject &object);
    /** @brief Creates and persists multiple models from JSON data */
    static Result<Collection<Model>, Error> create(const QList<QJsonObject> &objects);

    /** @brief Finds a model by its primary key */
    static Result<Model, Error> find(const QVariant &primary);

    /** @brief Finds all models */
    static Result<Collection<Model>, Error> all() { return query().get(); }

    /** @brief Counts the total number of records matching the model's table criteria. */
    static Result<int, Error> count() { return query().count(); }

    /** @brief Starts a query selecting a single column. */
    static QueryBuilder<Model, Maker> select(const QString &column) { return query().select(QStringList{column}); }
    /** @brief Starts a query selecting multiple columns. */
    static QueryBuilder<Model, Maker> select(const QStringList &columns) { return query().select(columns); }
    /** @brief Starts a query using a raw SELECT projection. */
    static QueryBuilder<Model, Maker> selectRaw(const QString &raw) { return query().selectRaw(raw); }

    /** \brief Adds a basic where clause to the query with an implicit equality operator. */
    static QueryBuilder<Model, Maker> where(const QString &field, const QVariant &value) { return query().where(field, value); }
    /** \brief Adds a conditional where clause to the query using a custom operator. */
    static QueryBuilder<Model, Maker> where(const QString &field, const QString &op, const QVariant &value) { return query().where(field, op, value); }
    /** \brief Adds a raw SQL expression directly to the query filter. */
    static QueryBuilder<Model, Maker> whereRaw(const QString &expression) { return query().whereRaw(expression); }

    /** @brief Eager loads a single relationship for the query results. */
    static QueryBuilder<Model, Maker> with(const QString &relation) { return query().with(QStringList() << relation); }
    /** @brief Eager loads multiple relationships for the query results. */
    static QueryBuilder<Model, Maker> with(const QStringList &relations) { return query().with(relations); }

    /** @brief Returns a new Query object initialized for this model's table */
    static QueryBuilder<Model, Maker> query() { return QueryBuilder<Model, Maker>(); }
};

template<typename Model, typename Maker>
inline Model ModelHelpers<Model, Maker>::make(const QJsonObject &object)
{
    Model m = Maker::make();
    QueryBuilder<Model, Maker>::safeModel(m).fill(object);
    return m;
}

template<typename Model, typename Maker>
inline Collection<Model> ModelHelpers<Model, Maker>::make(const QList<QJsonObject> &objects)
{
    Collection<Model> models;
    for (const QJsonObject &object : objects) {
        Model m = Maker::make();
        QueryBuilder<Model, Maker>::safeModel(m).fill(object);
        models.append(m);
    }
    return models;
}

template<typename Model, typename Maker>
inline Result<Model, Error> ModelHelpers<Model, Maker>::find(const QVariant &primary)
{
    return query()
        .where(Maker::metaObject()->primaryProperty().fieldName(), primary)
        .first();
}

template<typename Model, typename Maker>
inline Result<Model, Error> ModelHelpers<Model, Maker>::create(const QJsonObject &object)
{
    Model model = Maker::make();
    QueryBuilder<Model, Maker>::safeModel(model).fill(object);
    if (QueryBuilder<Model, Maker>::safeModel(model).save())
        return model;
    else
        return failWith(QueryBuilder<Model, Maker>::safeModel(model).lastError());
}

template<typename Model, typename Maker>
inline Result<Collection<Model>, Error> ModelHelpers<Model, Maker>::create(const QList<QJsonObject> &objects)
{
    Collection<Model> models;

    for (const QJsonObject &object : objects) {
        auto result = create(object);
        if (result)
            models.append(result.value());
        else
            return failWith(result.error());
    }

    return models;
}

} // namespace QEloquent

#endif // QELOQUENT_MODELHELPERS_H
