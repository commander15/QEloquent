#ifndef QELOQUENT_QUERYABLE_H
#define QELOQUENT_QUERYABLE_H

#include <QEloquent/query.h>
#include <QEloquent/datamap.h>
#include <QEloquent/type_traits.h>

#include <QVariant>
#include <QVariantList>

namespace QEloquent {

/*!
    @class Queryable
    @brief CRTP base class providing fluent query-building methods for derived query types.
    @tparam T The derived class type returned by fluent builder methods.
*/
template<typename T>
class Queryable
{
public:
    constexpr static const auto andOnly = Query::andOnly;
    constexpr static const auto andNegate = Query::andNegate;
    constexpr static const auto orOnly = Query::orOnly;
    constexpr static const auto orNegate = Query::orNegate;

    /*!
        Destroys the @c Queryable instance.
    */
    virtual ~Queryable() = default;

    /*!
        Returns a copy of the underlying @c Query object.
        @return A copy of the current @c Query state.
    */
    Query query() const { return const_cast<Queryable<T> *>(this)->internalQuery(); }

    /*!
        Appends a raw SQL statement to the underlying query.
        @param statement The raw SQL statement to execute.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &raw(const QString &statement) { internalQuery().raw(statement); return self(); }

    /*!
        @brief Adds an @c INNER @c JOIN clause to the query.
        @param table The target table name to join.
        @param first The local or reference column.
        @param op The comparison operator (typically `"="`).
        @param second The foreign column to join on.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &innerJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        return join(table, first, op, second, "INNER");
    }

    /*!
        @brief Adds a @c LEFT @c JOIN clause to the query.
        @param table The target table name to join.
        @param first The local or reference column.
        @param op The comparison operator (typically `"="`).
        @param second The foreign column to join on.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &leftJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        return join(table, first, op, second, "LEFT");
    }

    /*!
        @brief Adds a @c RIGHT @c JOIN clause to the query.
        @param table The target table name to join.
        @param first The local or reference column.
        @param op The comparison operator (typically `"="`).
        @param second The foreign column to join on.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &rightJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        return join(table, first, op, second, "RIGHT");
    }

    /*!
        @brief Adds a customized SQL @c JOIN clause to the query.
        @param table The target table name.
        @param first The first column.
        @param op The comparison operator.
        @param second The second column.
        @param type The join type (e.g., `"INNER"`, `"LEFT"`, `"RIGHT"`).
        @return A reference to the derived query builder @c T for chaining.
    */
    T &join(const QString &table, const QString &first, const QString &op, const QString &second, const QString &type = "INNER") {
        internalQuery().join(table, first, op, second, type);
        return self();
    }

    // -------------------------------------------------------------------------
    // WHERE (delegates shortest path to andWhere*)
    // -------------------------------------------------------------------------

    /*!
        @brief Adds a basic @c WHERE equality clause to the query.
        @param column The database column or property name.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &where(const QString &column, const QVariant &value) { return andWhere(column, "=", value); }

    /*!
        @brief Adds a @c WHERE clause with a custom comparison operator.
        @param column The database column or property name.
        @param op The comparison operator (e.g., `"="`, `">"`, `"LIKE"`, `"!="`).
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &where(const QString &column, const QString &op, const QVariant &value) { return andWhere(column, op, value); }

    /*!
        @brief Adds equality @c WHERE clauses for each entry in @p map.
        @param map Map of column names to values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &where(const DataMap &map) { return andWhere(map); }

    /*!
        @brief Adds a negated grouped @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereNot(const QueryCallback &callback) { return andWhereNot(callback); }

    /*!
        @brief Adds a grouped @c WHERE clause matching any column in @p columns with @p op and @p value.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereAny(const QStringList &columns, const QString &op, const QVariant &value) { return andWhereAny(columns, op, value); }

    /*!
        @brief Adds a grouped @c WHERE clause requiring all @p columns to match @p op and @p value.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereAll(const QStringList &columns, const QString &op, const QVariant &value) { return andWhereAll(columns, op, value); }

    /*!
        @brief Adds a negated grouped @c WHERE clause requiring none of @p columns to match @p op and @p value.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereNone(const QStringList &columns, const QString &op, const QVariant &value) { return andWhereNone(columns, op, value); }

    /*!
        @brief Adds a @c WHERE @p column @c LIKE @p value clause.
        @param column The database column or property name.
        @param value The pattern value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereLike(const QString &column, const QVariant &value) { return andWhereLike(column, value); }

    /*!
        @brief Adds a @c WHERE equality comparison between two columns.
        @param column1 The left-hand column name.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereColumn(const QString &column1, const QString &column2) { return andWhereColumn(column1, column2); }

    /*!
        @brief Adds a @c WHERE @p column @c IN (@p values) condition.
        @param column The database column or property name.
        @param values List of candidate values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereIn(const QString &column, const QVariantList &values) { return andWhereIn(column, values); }

    /*!
        @brief Adds a @c WHERE @p column @c BETWEEN @p min @c AND @p max condition.
        @param column The database column or property name.
        @param min Lower bound value.
        @param max Upper bound value.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereBetween(const QString &column, const QVariant &min, const QVariant &max) { return andWhereBetween(column, min, max); }

    /*!
        @brief Adds a grouped @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &where(const std::function<void(Query &)> &callback) { return andWhere(callback); }

    /*!
        @brief Adds a raw SQL @c WHERE expression to the query.
        @param expression The raw SQL condition snippet.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereRaw(const QString &expression) { return andWhereRaw(expression); }

    // -------------------------------------------------------------------------
    // AND WHERE (canonical implementations)
    // -------------------------------------------------------------------------

    /*!
        @brief Appends an @c AND @c WHERE equality clause to the query.
        @param column The column name.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhere(const QString &column, const QVariant &value) {
        return andWhere(column, "=", value);
    }

    /*!
        @brief Appends an @c AND @c WHERE clause with a custom operator.
        @param column The column name.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhere(const QString &column, const QString &op, const QVariant &value) {
        internalQuery().constructWhereValue(column, op, value, andOnly);
        return self();
    }

    /*!
        @brief Appends @c AND @c WHERE equality clauses for each entry in @p map.
        @param map Map of column names to values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhere(const DataMap &map) {
        if (map.isEmpty()) return self();

        Query &q = internalQuery();
        for (const auto &entry : map)
            q.constructWhereValue(entry.first, "=", entry.second, andOnly);

        return self();
    }

    /*!
        @brief Appends a negated grouped @c AND @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereNot(const QueryCallback &callback) {
        internalQuery().constructWhereCallback(callback, andNegate);
        return self();
    }

    /*!
        @brief Appends a grouped @c AND @c WHERE clause matching any column in @p columns.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereAny(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructWhereCallback([&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructWhereValue(column, op, value, orOnly);
        }, andOnly);
        return self();
    }

    /*!
        @brief Appends a grouped @c AND @c WHERE clause requiring all @p columns to match.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereAll(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructWhereColumn([&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructWhereValue(column, op, value, andOnly);
        }, andOnly);
        return self();
    }

    /*!
        @brief Appends a negated grouped @c AND @c WHERE clause requiring none of @p columns to match.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereNone(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructWhereCallback([&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructWhereValue(column, op, value, andOnly);
        }, andNegate);
        return self();
    }

    /*!
        @brief Appends an @c AND @c WHERE @p column @c LIKE @p value clause.
        @param column The column name.
        @param value The pattern value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereLike(const QString &column, const QVariant &value) {
        return andWhere(column, "LIKE", value);
    }

    /*!
        @brief Appends an @c AND @c WHERE equality comparison between two columns.
        @param column1 The left-hand column name.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereColumn(const QString &column1, const QString &column2) {
        internalQuery().constructWhereColumn(column1, "=", column2);
        return self();
    }

    /*!
        @brief Appends an @c AND @c WHERE @p column @c IN (@p values) condition.
        @param column The column name.
        @param values List of candidate values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereIn(const QString &column, const QVariantList &values) {
        return andWhere(column, "IN", values);
    }

    /*!
        @brief Appends an @c AND @c WHERE @p column @c BETWEEN @p min @c AND @p max condition.
        @param column The column name.
        @param min Lower bound value.
        @param max Upper bound value.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereBetween(const QString &column, const QVariant &min, const QVariant &max) {
        return andWhere(column, "BETWEEN", QVariantList{ min, max });
    }

    /*!
        @brief Appends a grouped @c AND @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhere(const std::function<void(Query &)> &callback) {
        internalQuery().constructWhereCallback(callback, andOnly);
        return self();
    }

    /*!
        @brief Appends a raw SQL @c AND @c WHERE expression to the query.
        @param expression The raw SQL expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereRaw(const QString &expression) {
        internalQuery().constructWhereRaw(expression, andOnly);
        return self();
    }

    // -------------------------------------------------------------------------
    // OR WHERE (mirrors andWhere* with OR / orNegate semantics)
    // -------------------------------------------------------------------------

    /*!
        @brief Appends an @c OR @c WHERE equality clause to the query.
        @param column The column name.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhere(const QString &column, const QVariant &value) {
        return orWhere(column, "=", value);
    }

    /*!
        @brief Appends an @c OR @c WHERE clause with a custom operator.
        @param column The column name.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhere(const QString &column, const QString &op, const QVariant &value) {
        internalQuery().constructWhereValue(column, op, value, orOnly);
        return self();
    }

    /*!
        @brief Appends @c OR @c WHERE equality clauses for each entry in @p map.
        @param map Map of column names to values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhere(const DataMap &map) {
        if (map.isEmpty()) return self();

        Query &q = internalQuery();
        for (const auto &entry : map)
            q.constructWhereValue(entry.first, "=", entry.second, orOnly);

        return self();
    }

    /*!
        @brief Appends a negated grouped @c OR @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereNot(const QueryCallback &callback) {
        internalQuery().constructWhereCallback(callback, orNegate);
        return self();
    }

    /*!
        @brief Appends a grouped @c OR @c WHERE clause matching any column in @p columns.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereAny(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructWhereCallback([&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructWhereValue(column, op, value, orOnly);
        }, orOnly);
        return self();
    }

    /*!
        @brief Appends a grouped @c OR @c WHERE clause requiring all @p columns to match.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereAll(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructWhereCallback([&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructWhereValue(column, op, value, andOnly);
        }, orOnly);
        return self();
    }

    /*!
        @brief Appends a negated grouped @c OR @c WHERE clause requiring none of @p columns to match.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereNone(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructWhereCallback([&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructWhereValue(column, op, value, andOnly);
        }, orNegate);
        return self();
    }

    /*!
        @brief Appends an @c OR @c WHERE @p column @c LIKE @p value clause.
        @param column The column name.
        @param value The pattern value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereLike(const QString &column, const QVariant &value) {
        return orWhere(column, "LIKE", value);
    }

    /*!
        @brief Appends an @c OR @c WHERE equality comparison between two columns.
        @param column1 The left-hand column name.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereColumn(const QString &column1, const QString &column2) {
        internalQuery().constructWhereColumn(column1, "=", column2);
        return self();
    }

    /*!
        @brief Appends an @c OR @c WHERE @p column @c IN (@p values) condition.
        @param column The column name.
        @param values List of candidate values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereIn(const QString &column, const QVariantList &values) {
        return orWhere(column, "IN", values);
    }

    /*!
        @brief Appends an @c OR @c WHERE @p column @c BETWEEN @p min @c AND @p max condition.
        @param column The column name.
        @param min Lower bound value.
        @param max Upper bound value.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereBetween(const QString &column, const QVariant &min, const QVariant &max) {
        return orWhere(column, "BETWEEN", QVariantList{ min, max });
    }

    /*!
        @brief Appends a grouped @c OR @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhere(const std::function<void(Query &)> &callback) {
        internalQuery().constructWhereCallback(callback, orOnly);
        return self();
    }

    /*!
        @brief Appends a raw SQL @c OR @c WHERE expression to the query.
        @param expression The raw SQL expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereRaw(const QString &expression) {
        internalQuery().constructWhereRaw(expression, orOnly);
        return self();
    }

    // -------------------------------------------------------------------------
    // Grouping, ordering, pagination, eager loading & combinators
    // -------------------------------------------------------------------------

    /*!
        @brief Adds a @c GROUP @c BY clause to the query.
        @param column The column name to group results by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &groupBy(const QString &column) { internalQuery().groupBy(column); return self(); }

    /*!
        @brief Adds a descending @c ORDER @c BY clause to the query.
        @param column The column name to sort by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orderByDesc(const QString &column) { internalQuery().orderBy(column, Qt::DescendingOrder); return self(); }

    /*!
        @brief Adds an ascending @c ORDER @c BY clause to the query.
        @param column The column name to sort by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orderByAsc(const QString &column) { internalQuery().orderBy(column, Qt::AscendingOrder); return self(); }

    /*!
        @brief Adds an @c ORDER @c BY clause to the query.
        @param column The column name to sort by.
        @param order The sort direction (@c Qt::AscendingOrder or @c Qt::DescendingOrder).
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orderBy(const QString &column, Qt::SortOrder order = Qt::DescendingOrder) { internalQuery().orderBy(column, order); return self(); }

    /*!
        @brief Orders results by @p column in ascending order (earliest/oldest first).
        @param column The column name to sort by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &latest(const QString &column) { internalQuery().orderBy(column, Qt::AscendingOrder); return self(); }

    /*!
        @brief Orders results by @p column in descending order (latest/newest first).
        @param column The column name to sort by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &older(const QString &column) { internalQuery().orderBy(column, Qt::DescendingOrder); return self(); }

    /*!
        @brief Limits the maximum number of records returned by the query.
        @param limit The maximum row count.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &limit(int limit) { internalQuery().limit(limit); return self(); }

    /*!
        @brief Sets the row offset for result pagination.
        @param offset The number of rows to skip.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &offset(int offset) { internalQuery().offset(offset); return self(); }

    /*!
        @brief Eager loads a single relation for the model results.
        @param relation The name of the relation to load.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &with(const QString &relation) { internalQuery().with(relation); return self(); }

    /*!
        @brief Eager loads multiple relations for the model results.
        @param relations List of relation names to load.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &with(const QStringList &relations) { internalQuery().with(relations); return self(); }

    /*!
        @brief Passes the underlying @c Query to @p f for side-effect configuration.
        @tparam Filter Callable accepting `Query &`.
        @param f Callback invoked with the underlying @c Query.
        @return A reference to the derived query builder @c T for chaining.
    */
    template<typename Filter>
    T &tap(Filter &&f) { std::forward<Filter>(f)(internalQuery()); return self(); }

    /*!
        @brief Conditionally invokes @p callback when @p value is truthy according to @c is_value_true.
        @tparam V Value type checked for truthiness.
        @param value Candidate value evaluated before invoking @p callback.
        @param callback Callback receiving this @c Queryable and @p value.
        @return A reference to the derived query builder @c T for chaining.
    */
    template<typename V>
    T &when(const V &value, const std::function<void(Queryable &, V)> &callback) {
        const bool mustRun = is_value_true<V>(value);
        if (mustRun) callback(*this, value);
        return self();
    }

protected:
    /*!
        @brief Returns a mutable reference to the underlying @c Query object.
        @return Reference to the owned or bound @c Query.
    */
    virtual Query &internalQuery() = 0;

private:
    /*!
        @brief Downcasts this CRTP base to the derived builder type @c T.
        @return Reference to `*this` as `T &`.
    */
    T &self() { return *static_cast<T *>(this); }
};

} // namespace QEloquent

#endif // QELOQUENT_QUERYABLE_H