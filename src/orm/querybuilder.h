#ifndef QELOQUENT_QUERYBUILDER_H
#define QELOQUENT_QUERYBUILDER_H

#include <QEloquent/queryable.h>
#include <QEloquent/querygenerator.h>
#include <QEloquent/queryrunner.h>
#include <QEloquent/modelmaker.h>
#include <QEloquent/result.h>
#include <QEloquent/collection.h>

#include <QSqlQuery>
#include <QSqlRecord>

#include <source_location>

namespace QEloquent {

/**
 * @brief Fluent query builder and execution proxy for QEloquent models.
 *
 * @tparam Model The model class type being queried (e.g., `User`, `Product`).
 * @tparam Maker The factory policy class used to instantiate models and fetch metadata (defaults to `ModelMaker<Model>`).
 *
 * The `QueryHelper` class serves as the backbone of QEloquent's fluent query API.
 * It forwards query constraints (such as `where`, `join`, `orderBy`, etc.) down to
 * the underlying `Query` builder while exposing execution methods (`get`, `first`, `count`,
 * `paginate`, `deleteData`) that map database rows directly back into strongly typed model instances
 * with automatic relationship loading.
 */
template<typename Model, typename Maker = ModelMaker<Model>>
class QueryBuilder : public Queryable<QueryBuilder<Model, ModelMaker<Model>>>
{
public:
    /**
     * @brief Constructs a default query helper initialized with model table bindings.
     */
    QueryBuilder() : Queryable<QueryBuilder<Model, ModelMaker<Model>>>(m_query) { fixQuery(m_query); }

    /**
     * @brief Constructs a query helper wrapping an existing lvalue query.
     * @param query The `Query` configuration object to wrap.
     */
    QueryBuilder(const Query &query) : Queryable<QueryBuilder<Model, ModelMaker<Model>>>(m_query) { m_query = std::move(query); fixQuery(m_query); }

    /**
     * @brief Constructs a query helper wrapping an existing rvalue query.
     * @param query The rvalue `Query` configuration object to move from.
     */
    QueryBuilder(Query &&query) : Queryable<QueryBuilder<Model, ModelMaker<Model>>>(m_query) { m_query = std::move(query); fixQuery(m_query); }

    /**
     * @brief Allow interactions with soft deleted records.
     * @return QueryBuilder& A reference to this query helper for method chaining.
     */
    QueryBuilder &trashed() { m_trashed = true; return *this; }

    QueryBuilder &select(const QString &field) { m_fields = { field }; return *this; }
    QueryBuilder &select(const QStringList &fields) { m_fields = fields; return *this; }

    // --- Execution & Conversion Operators ---

    /**
     * @brief Executes the query and dumps the resulting model collection to debug output.
     * @return QueryBuilder& A reference to this query helper for method chaining.
     */
    QueryBuilder &dump() {
        auto result = this->get();
        if (result) {
            for (int i(0); i < result->count(); ++i) {
                qDebug().noquote() << result->at(i) << (i < result->count() - 1 ? "\n" : "");
            }
        } else {
            qCritical() << "Query failed during dump:" << result.error().message();
        }
        return *this;
    }

    /**
     * @brief Dumps the query results and halts application execution with file and line precision.
     * @param loc The source code location capturing file name and line number automatically.
     */
    void dumpAndDie(const std::source_location &loc = std::source_location::current()) {
        dump();
        qFatal("\nExecution halted via QEloquent dumpAndDie() at %s, line %d.", loc.file_name(), loc.line());
    }

    /**
     * @brief Counts the total records matching the current query constraints.
     * @return Result<int, Error> The row count on success, or an Error object on failure.
     */
    Result<int, Error> count() {
        const Query query = prepareGet();
        const QString statement = QueryGenerator::selectStatement("COUNT(1)", query);

        auto result = QueryRunner::exec(statement, query.connectionName());
        if (result)
            return (result->next() ? result->value(0).toInt() : 0);
        else
            return failWith(Error::fromSqlError("SQL: " + statement, result.error()));
    }

    /**
     * @brief Retrieves the first record matching the query criteria.
     * @return Result<Model, Error> The matching model instance on success, or an Error object on failure.
     */
    Result<Model, Error> first() {
        Query query = prepareGet();
        query.limit(1);

        QString stmt;
        auto results = doGet(query, &stmt);
        if (results) {
            if (results->count() > 0)
                return results->constFirst();
            else
                return failWith(Error(Error::NotFoundError, "No record(s), SQL: " + stmt));
        } else {
            return failWith(results.error());
        }
    }

    /*!
        Returns the first matching @c Model, or @p defaultValue if @c first()
        fails or yields no record.
    */
    Model firstOr(const Model &defaultValue) {
        Result<Model, Error> result = first();
        return result.value_or(defaultValue);
    }

    /*!
        Returns the first matching @c Model, or invokes @p callback and returns
        its result if @c first() fails or yields no record.
    */
    Model firstOr(const std::function<Model()> &callback) {
        Result<Model, Error> result = first();
        return (result.has_value() ? result.value() : callback());
    }

    /**
     * @brief Paginates the query results based on page number and items per page.
     * @param page The 1-indexed page number.
     * @param itemsPerPage The maximum number of items per page.
     * @return Result<Collection<Model>, Error> A list of models for the requested page, or an Error on failure.
     */
    Result<Collection<Model>, Error> paginate(int page = 1, int itemsPerPage = 20) {
        Query query = prepareGet();
        query.limit(itemsPerPage).offset((page - 1) * itemsPerPage);
        return doGet(query);
    }

    /*!
        Returns page @p page (with @p itemsPerPage items per page) of matching
        @c Model instances, or @p defaultValue if @c paginate() fails.
    */
    Collection<Model> paginateOr(const Collection<Model> &defaultValue, int page = 1, int itemsPerPage = 20) {
        Result<Collection<Model>, Error> result = paginate(page, itemsPerPage);
        return result.value_or(defaultValue);
    }

    /*!
        Returns page @p page (with @p itemsPerPage items per page) of matching
        @c Model instances, or invokes @p callback and returns its result if
        @c paginate() fails.
    */
    Collection<Model> paginateOr(const std::function<Collection<Model>()> &callback, int page = 1, int itemsPerPage = 20) {
        Result<Collection<Model>, Error> result = paginate(page, itemsPerPage);
        return (result.has_value() ? result.value() : callback());
    }

    /**
     * @brief Executes the query and retrieves all matching model records with eager-loaded relations.
     * @return Result<Collection<Model>, Error> A list of populated model instances on success, or an Error object on failure.
     */
    Result<Collection<Model>, Error> get() {
        Query query = prepareGet();
        return doGet(query);
    }

    /*!
        Returns all matching @c Model instances from @c get(), or
        @p defaultValue if @c get() fails.
    */
    Collection<Model> getOr(const Collection<Model> &defaultValue) {
        Result<Collection<Model>, Error> result = get();
        return result.value_or(defaultValue);
    }

    /*!
        Returns all matching @c Model instances from @c get(), or invokes
        @p callback and returns its result if @c get() fails.
    */
    Collection<Model> getOr(const std::function<Collection<Model>()> &callback) {
        Result<Collection<Model>, Error> result = get();
        return (result.has_value() ? result.value() : callback());
    }

    QVariantList pluck(const QString &field) {
        Result<Collection<Model>, Error> result = get();
        if (!result.has_value()) return {};

        QVariantList list;
        std::transform(result->cbegin(), result->cend(), std::back_inserter(list), [&field](const Model &model) {
            return safeModel(model).field(field);
        });
        return list;
    }

    /**
     * @brief Deletes database records matching the query constraints.
     * @return Result<int, Error> The number of affected rows on success, or an Error object on failure.
     */
    Result<int, Error> deleteData() {
        const MetaObject metaObject = Maker::metaObject();

        Query query(m_query);
        if (!m_trashed && metaObject.hasDeletionTimestamp())
            query.where(metaObject.deletionTimestamp().fieldName(), QVariant());
        const QString statement = QueryGenerator::deleteStatement(query);

        auto result = QueryRunner::exec(statement, m_query.connectionName());
        if (result)
            return result->numRowsAffected();
        else
            return failWith(Error::fromSqlError("SQL: " + statement, result.error()));
    }

    /**
     * @brief Implicit conversion operator to extract a single Model instance.
     */
    operator Model() {
        if (!m_executed)
            get();
        return (m_models.isEmpty() ? Maker::make() : m_models.first());
    }

    /**
     * @brief Implicit conversion operator to extract a list of Model instances.
     */
    operator Collection<Model>() {
        if (!m_executed)
            get();
        return m_models;
    }

    /**
     * @brief Implicit conversion operator to extract the underlying Query configuration object.
     */
    operator Query() const
    { return m_query; }

    /**
     * @brief Casts any child model instance to its base `QEloquent::Model` reference.
     * @param instance The concrete model instance.
     * @return QEloquent::Model& A reference to the base model.
     */
    static QEloquent::Model &safeModel(Model &instance)
    { return static_cast<QEloquent::Model &>(instance); }

    /**
     * @brief Casts any child model instance to its base `QEloquent::Model` const reference.
     * @param instance The concrete model instance.
     * @return const QEloquent::Model& A const reference to the base model.
     */
    static const QEloquent::Model &safeModel(const Model &instance)
    { return static_cast<const QEloquent::Model &>(instance); }

    /**
     * @brief Configures and initializes default query properties based on model metadata.
     * @param query The query to fix.
     * @return Query& A reference to the configured query.
     */
    static Query &fixQuery(Query &query);

private:
    Query prepareGet() const {
        Query query(m_query);
        const MetaObject metaObject = Maker::metaObject();

        if (!m_trashed && metaObject.hasDeletionTimestamp()) {
            const MetaProperty deletedAt = metaObject.deletionTimestamp();
            if (deletedAt.hasAttribute(MetaProperty::DatabaseField))
                query.where(deletedAt.fieldName(), QVariant());
        }

        return query;
    }

    Result<Collection<Model>, Error> doGet(Query &query, QString *statement = nullptr) {
        const MetaObject metaObject = Maker::metaObject();

        QString stmt;
        if (m_fields.isEmpty())
            stmt = QueryGenerator::selectStatement(query);
        else
            stmt = QueryGenerator::selectStatement(m_fields, query);

        if (statement != nullptr)
            *statement = stmt;

        auto result = QueryRunner::exec(stmt, m_query.connectionName());
        if (result) {
            Collection<Model> models;

            QStringList relations = metaObject.relations() + m_query.relations();
            relations.removeDuplicates();

            while (result->next()) {
                Model m = Maker::make();
                safeModel(m).fill(result->record());
                if (safeModel(m).load(relations))
                    models.append(m);
                else
                    return failWith(safeModel(m).lastError());
            }

            m_executed = true;
            return models;
        } else {
            return failWith(Error::fromSqlError("SQL: " + stmt, result.error()));
        }
    }

    Query m_query;
    QStringList m_fields;
    Collection<Model> m_models;
    bool m_trashed = false;
    bool m_executed = false;
};

template<typename Model, typename Maker>
inline Query &QueryBuilder<Model, Maker>::fixQuery(Query &query)
{
    const MetaObject meta = Maker::metaObject();
    return query.connection(meta.connectionName())
        .table(meta.tableName())
        .raw(QString());
}

} // namespace QEloquent

#endif // QELOQUENT_QUERYBUILDER_H