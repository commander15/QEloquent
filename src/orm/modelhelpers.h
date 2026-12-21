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
#define QELOQUENT_MODEL_HELPERS_X(Class, ...) \
public: \
    static Class make(const QJsonObject &object = QJsonObject()) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::make(object); } \
    static ::QEloquent::Collection<Class> make(const QList<QJsonObject> &objects) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::make(objects); } \
    static ::QEloquent::Result<Class, ::QEloquent::Error> create(const QJsonObject &object) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::create(object); } \
    static ::QEloquent::Result<::QEloquent::Collection<Class>, ::QEloquent::Error> create(const QList<QJsonObject> &objects) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::create(objects); } \
    static ::QEloquent::Result<Class, ::QEloquent::Error> find(const QVariant &primary) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::find(primary); } \
    static ::QEloquent::Result<int, ::QEloquent::Error> count() \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::count(); } \
    static ::QEloquent::Result<::QEloquent::Collection<Class>, ::QEloquent::Error> all() \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::all(); } \
    static ::QEloquent::QueryBuilder<Class, ##__VA_ARGS__> where(const QString &field, const QVariant &value) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::where(field, value); } \
    static ::QEloquent::QueryBuilder<Class, ##__VA_ARGS__> where(const QString &field, const QString &op, const QVariant &value) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::where(field, op, value); } \
    static ::QEloquent::QueryBuilder<Class, ##__VA_ARGS__> whereRaw(const QString &expression) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::whereRaw(expression); } \
    static ::QEloquent::QueryBuilder<Class, ##__VA_ARGS__> with(const QString &relation) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::with(relation); } \
    static ::QEloquent::QueryBuilder<Class, ##__VA_ARGS__> with(const QStringList &relations) \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::with(relations); } \
    static ::QEloquent::QueryBuilder<Class, ##__VA_ARGS__> query() \
    { return ::QEloquent::ModelHelpers<Class, ##__VA_ARGS__>::query(); } \
private:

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
