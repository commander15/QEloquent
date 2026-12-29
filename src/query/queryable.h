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

    Methods are ordered to mirror @c Query and delegate along the shortest path
    to non-inlined @c Query entry points (such as @c join() and
    @c constructFilter*() via friendship) rather than inline convenience wrappers.
*/
template<typename T>
class Queryable
{
public:
    constexpr static const auto andOnly  = Query::andOnly();
    constexpr static const auto andNegate = Query::andNegate();
    constexpr static const auto orOnly   = Query::orOnly();
    constexpr static const auto orNegate = Query::orNegate();

    /*!
        @brief Destroys the @c Queryable instance.
    */
    virtual ~Queryable() = default;

    /*!
        @brief Returns a copy of the underlying @c Query object.
        @return A copy of the current @c Query state.
    */
    Query query() const { return const_cast<Queryable<T> *>(this)->internalQuery(); }

    operator Query() const { return const_cast<Queryable<T> *>(this)->internalQuery(); }

    T &select(const QString &column) { internalQuery().select(QStringList() << column); return self(); }
    T &select(const QStringList &columns) { internalQuery().select(columns); return self(); }
    T &selectRaw(const QString &raw) { internalQuery().selectRaw(raw); return self(); }

    /*!
        @brief Sets the target table name for the query.
        @param tableName The table name to query.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &table(const QString &tableName) { internalQuery().table(tableName); return self(); }

    /*!
        @brief Appends a raw SQL statement to the underlying query.
        @param statement The raw SQL statement to execute.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &raw(const QString &statement) { internalQuery().raw(statement); return self(); }

    /*!
        @brief Adds an @c INNER @c JOIN clause directly via @c Query::join().
        @param table The target table name to join.
        @param first The local or reference column.
        @param op The comparison operator (typically `"="`).
        @param second The foreign column to join on.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &innerJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        internalQuery().join(table, first, op, second, "INNER");
        return self();
    }

    /*!
        @brief Adds a @c LEFT @c JOIN clause directly via @c Query::join().
        @param table The target table name to join.
        @param first The local or reference column.
        @param op The comparison operator (typically `"="`).
        @param second The foreign column to join on.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &leftJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        internalQuery().join(table, first, op, second, "LEFT");
        return self();
    }

    /*!
        @brief Adds a @c RIGHT @c JOIN clause directly via @c Query::join().
        @param table The target table name to join.
        @param first The local or reference column.
        @param op The comparison operator (typically `"="`).
        @param second The foreign column to join on.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &rightJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        internalQuery().join(table, first, op, second, "RIGHT");
        return self();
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
    // WHERE
    // -------------------------------------------------------------------------

    /*!
        @brief Adds a @c WHERE equality clause to the query.
        @param column The column or column name.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &where(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, "=", value);
        return self();
    }

    /*!
        @brief Adds a @c WHERE clause with a custom comparison operator.
        @param column The column or column name.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &where(const QString &column, const QString &op, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, op, value);
        return self();
    }

    /*!
        @brief Adds a grouped @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &where(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::whereKeyword, andOnly, callback);
        return self();
    }

    /*!
        @brief Adds equality @c WHERE clauses for each entry in @p map.
        @param map Map of column names to values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &where(const DataMap &map) {
        if (map.isEmpty()) return self();
        Query &q = internalQuery();
        for (const auto &entry : map)
            q.constructFilterValue(Query::whereKeyword, andOnly, entry.first, "=", entry.second);
        return self();
    }

    /*!
        @brief Adds a @c WHERE equality comparison between two columns.
        @param column1 The left-hand column name.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereColumn(const QString &column1, const QString &column2) {
        internalQuery().constructFilterColumn(Query::whereKeyword, andOnly, column1, "=", column2);
        return self();
    }

    /*!
        @brief Adds a @c WHERE comparison between two columns with a custom operator.
        @param column1 The left-hand column name.
        @param op The comparison operator.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereColumn(const QString &column1, const QString &op, const QString &column2) {
        internalQuery().constructFilterColumn(Query::whereKeyword, andOnly, column1, op, column2);
        return self();
    }

    /*!
        @brief Adds a raw SQL @c WHERE expression to the query.
        @param expression The raw SQL condition snippet.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereRaw(const QString &expression) {
        internalQuery().constructFilterRaw(Query::whereKeyword, andOnly, expression);
        return self();
    }

    /*!
        @brief Adds a negated grouped @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereNot(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::whereKeyword, andNegate, callback);
        return self();
    }

    /*!
        @brief Adds a grouped @c WHERE clause matching any column in @p columns.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereAny(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructFilterCallback(Query::whereKeyword, andOnly, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, orOnly, column, op, value);
        });
        return self();
    }

    /*!
        @brief Adds a grouped @c WHERE clause requiring all @p columns to match.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereAll(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructFilterCallback(Query::whereKeyword, andOnly, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, andOnly, column, op, value);
        });
        return self();
    }

    /*!
        @brief Adds a negated grouped @c WHERE clause requiring none of @p columns to match.
        @param columns List of column names to test.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereNone(const QStringList &columns, const QString &op, const QVariant &value) {
        internalQuery().constructFilterCallback(Query::whereKeyword, andNegate, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, andOnly, column, op, value);
        });
        return self();
    }

    /*!
        @brief Adds a @c WHERE @p column @c LIKE @p value clause.
        @param column The column name.
        @param value The pattern value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereLike(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, "LIKE", value);
        return self();
    }

    /*!
        @brief Adds a @c WHERE @p column @c IN (@p values) condition.
        @param column The column name.
        @param values List of candidate values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereIn(const QString &column, const QVariantList &values) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, "IN", values);
        return self();
    }

    /*!
        @brief Adds a @c WHERE @p column @c BETWEEN @p min @c AND @p max condition.
        @param column The column name.
        @param min Lower bound value.
        @param max Upper bound value.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &whereBetween(const QString &column, const QVariant &min, const QVariant &max) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, "BETWEEN", QVariant::fromValue(QPair<QVariant, QVariant>{ min, max }));
        return self();
    }

    // -------------------------------------------------------------------------
    // AND WHERE
    // -------------------------------------------------------------------------

    /*!
        @brief Appends an @c AND @c WHERE equality clause to the query.
        @param column The column name.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhere(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, "=", value);
        return self();
    }

    /*!
        @brief Appends an @c AND @c WHERE clause with a custom operator.
        @param column The column name.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhere(const QString &column, const QString &op, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, op, value);
        return self();
    }

    /*!
        @brief Appends a grouped @c AND @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhere(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::whereKeyword, andOnly, callback);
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
            q.constructFilterValue(Query::whereKeyword, andOnly, entry.first, "=", entry.second);
        return self();
    }

    /*!
        @brief Appends an @c AND @c WHERE equality comparison between two columns.
        @param column1 The left-hand column name.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereColumn(const QString &column1, const QString &column2) {
        internalQuery().constructFilterColumn(Query::whereKeyword, andOnly, column1, "=", column2);
        return self();
    }

    /*!
        @brief Appends an @c AND @c WHERE comparison between two columns with a custom operator.
        @param column1 The left-hand column name.
        @param op The comparison operator.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereColumn(const QString &column1, const QString &op, const QString &column2) {
        internalQuery().constructFilterColumn(Query::whereKeyword, andOnly, column1, op, column2);
        return self();
    }

    /*!
        @brief Appends a raw SQL @c AND @c WHERE expression to the query.
        @param expression The raw SQL expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereRaw(const QString &expression) {
        internalQuery().constructFilterRaw(Query::whereKeyword, andOnly, expression);
        return self();
    }

    /*!
        @brief Appends a negated grouped @c AND @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereNot(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::whereKeyword, andNegate, callback);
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
        internalQuery().constructFilterCallback(Query::whereKeyword, andOnly, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, orOnly, column, op, value);
        });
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
        internalQuery().constructFilterCallback(Query::whereKeyword, andOnly, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, andOnly, column, op, value);
        });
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
        internalQuery().constructFilterCallback(Query::whereKeyword, andNegate, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, andOnly, column, op, value);
        });
        return self();
    }

    /*!
        @brief Appends an @c AND @c WHERE @p column @c LIKE @p value clause.
        @param column The column name.
        @param value The pattern value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereLike(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, "LIKE", value);
        return self();
    }

    /*!
        @brief Appends an @c AND @c WHERE @p column @c IN (@p values) condition.
        @param column The column name.
        @param values List of candidate values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereIn(const QString &column, const QVariantList &values) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, "IN", values);
        return self();
    }

    /*!
        @brief Appends an @c AND @c WHERE @p column @c BETWEEN @p min @c AND @p max condition.
        @param column The column name.
        @param min Lower bound value.
        @param max Upper bound value.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andWhereBetween(const QString &column, const QVariant &min, const QVariant &max) {
        internalQuery().constructFilterValue(Query::whereKeyword, andOnly, column, "BETWEEN", QVariant::fromValue(QPair<QVariant, QVariant>{ min, max }));
        return self();
    }

    // -------------------------------------------------------------------------
    // OR WHERE
    // -------------------------------------------------------------------------

    /*!
        @brief Appends an @c OR @c WHERE equality clause to the query.
        @param column The column name.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhere(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, orOnly, column, "=", value);
        return self();
    }

    /*!
        @brief Appends an @c OR @c WHERE clause with a custom operator.
        @param column The column name.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhere(const QString &column, const QString &op, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, orOnly, column, op, value);
        return self();
    }

    /*!
        @brief Appends a grouped @c OR @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhere(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::whereKeyword, orOnly, callback);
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
            q.constructFilterValue(Query::whereKeyword, orOnly, entry.first, "=", entry.second);
        return self();
    }

    /*!
        @brief Appends an @c OR @c WHERE equality comparison between two columns.
        @param column1 The left-hand column name.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereColumn(const QString &column1, const QString &column2) {
        internalQuery().constructFilterColumn(Query::whereKeyword, orOnly, column1, "=", column2);
        return self();
    }

    /*!
        @brief Appends an @c OR @c WHERE comparison between two columns with a custom operator.
        @param column1 The left-hand column name.
        @param op The comparison operator.
        @param column2 The right-hand column name.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereColumn(const QString &column1, const QString &op, const QString &column2) {
        internalQuery().constructFilterColumn(Query::whereKeyword, orOnly, column1, op, column2);
        return self();
    }

    /*!
        @brief Appends a raw SQL @c OR @c WHERE expression to the query.
        @param expression The raw SQL expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereRaw(const QString &expression) {
        internalQuery().constructFilterRaw(Query::whereKeyword, orOnly, expression);
        return self();
    }

    /*!
        @brief Appends a negated grouped @c OR @c WHERE condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereNot(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::whereKeyword, orNegate, callback);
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
        internalQuery().constructFilterCallback(Query::whereKeyword, orOnly, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, orOnly, column, op, value);
        });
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
        internalQuery().constructFilterCallback(Query::whereKeyword, orOnly, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, andOnly, column, op, value);
        });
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
        internalQuery().constructFilterCallback(Query::whereKeyword, orNegate, [&columns, &op, &value](Query &q) {
            for (const QString &column : columns)
                q.constructFilterValue(Query::whereKeyword, andOnly, column, op, value);
        });
        return self();
    }

    /*!
        @brief Appends an @c OR @c WHERE @p column @c LIKE @p value clause.
        @param column The column name.
        @param value The pattern value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereLike(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::whereKeyword, orOnly, column, "LIKE", value);
        return self();
    }

    /*!
        @brief Appends an @c OR @c WHERE @p column @c IN (@p values) condition.
        @param column The column name.
        @param values List of candidate values.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereIn(const QString &column, const QVariantList &values) {
        internalQuery().constructFilterValue(Query::whereKeyword, orOnly, column, "IN", values);
        return self();
    }

    /*!
        @brief Appends an @c OR @c WHERE @p column @c BETWEEN @p min @c AND @p max condition.
        @param column The column name.
        @param min Lower bound value.
        @param max Upper bound value.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orWhereBetween(const QString &column, const QVariant &min, const QVariant &max) {
        internalQuery().constructFilterValue(Query::whereKeyword, orOnly, column, "BETWEEN", QVariant::fromValue(QPair<QVariant, QVariant>{ min, max }));
        return self();
    }

    // -------------------------------------------------------------------------
    // GROUP BY
    // -------------------------------------------------------------------------

    /*!
        @brief Adds a @c GROUP @c BY clause to the query.
        @param column The column or column name to group results by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &groupBy(const QString &column) { internalQuery().groupBy(column); return self(); }

    // -------------------------------------------------------------------------
    // HAVING
    // -------------------------------------------------------------------------

    /*!
        @brief Adds a @c HAVING equality clause to the query.
        @param column The column or aggregate expression.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &having(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::havingKeyword, andOnly, column, "=", value);
        return self();
    }

    /*!
        @brief Adds a @c HAVING clause with a custom comparison operator.
        @param column The column or aggregate expression.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &having(const QString &column, const QString &op, const QVariant &value) {
        internalQuery().constructFilterValue(Query::havingKeyword, andOnly, column, op, value);
        return self();
    }

    /*!
        @brief Adds a grouped @c HAVING condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &having(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::havingKeyword, andOnly, callback);
        return self();
    }

    /*!
        @brief Adds a @c HAVING equality comparison between two columns/expressions.
        @param column1 Left-hand column or expression.
        @param column2 Right-hand column or expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &havingColumn(const QString &column1, const QString &column2) {
        internalQuery().constructFilterColumn(Query::havingKeyword, andOnly, column1, "=", column2);
        return self();
    }

    /*!
        @brief Adds a @c HAVING comparison between two columns/expressions.
        @param column1 Left-hand column or expression.
        @param op Comparison operator.
        @param column2 Right-hand column or expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &havingColumn(const QString &column1, const QString &op, const QString &column2) {
        internalQuery().constructFilterColumn(Query::havingKeyword, andOnly, column1, op, column2);
        return self();
    }

    /*!
        @brief Adds a raw SQL @c HAVING expression to the query.
        @param expression Raw SQL condition snippet.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &havingRaw(const QString &expression) {
        internalQuery().constructFilterRaw(Query::havingKeyword, andOnly, expression);
        return self();
    }

    /*!
        @brief Adds a negated grouped @c HAVING condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &havingNot(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::havingKeyword, andNegate, callback);
        return self();
    }

    // -------------------------------------------------------------------------
    // AND HAVING
    // -------------------------------------------------------------------------

    /*!
        @brief Appends an @c AND @c HAVING equality clause to the query.
        @param column The column or aggregate expression.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andHaving(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::havingKeyword, andOnly, column, "=", value);
        return self();
    }

    /*!
        @brief Appends an @c AND @c HAVING clause with a custom operator.
        @param column The column or aggregate expression.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andHaving(const QString &column, const QString &op, const QVariant &value) {
        internalQuery().constructFilterValue(Query::havingKeyword, andOnly, column, op, value);
        return self();
    }

    /*!
        @brief Appends a grouped @c AND @c HAVING condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andHaving(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::havingKeyword, andOnly, callback);
        return self();
    }

    /*!
        @brief Appends an @c AND @c HAVING equality comparison between two columns/expressions.
        @param column1 Left-hand column or expression.
        @param column2 Right-hand column or expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andHavingColumn(const QString &column1, const QString &column2) {
        internalQuery().constructFilterColumn(Query::havingKeyword, andOnly, column1, "=", column2);
        return self();
    }

    /*!
        @brief Appends an @c AND @c HAVING comparison between two columns/expressions.
        @param column1 Left-hand column or expression.
        @param op Comparison operator.
        @param column2 Right-hand column or expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andHavingColumn(const QString &column1, const QString &op, const QString &column2) {
        internalQuery().constructFilterColumn(Query::havingKeyword, andOnly, column1, op, column2);
        return self();
    }

    /*!
        @brief Appends a raw SQL @c AND @c HAVING expression to the query.
        @param expression Raw SQL condition snippet.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andHavingRaw(const QString &expression) {
        internalQuery().constructFilterRaw(Query::havingKeyword, andOnly, expression);
        return self();
    }

    /*!
        @brief Appends a negated grouped @c AND @c HAVING condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &andHavingNot(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::havingKeyword, andNegate, callback);
        return self();
    }

    // -------------------------------------------------------------------------
    // OR HAVING
    // -------------------------------------------------------------------------

    /*!
        @brief Appends an @c OR @c HAVING equality clause to the query.
        @param column The column or aggregate expression.
        @param value The value to match.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orHaving(const QString &column, const QVariant &value) {
        internalQuery().constructFilterValue(Query::havingKeyword, orOnly, column, "=", value);
        return self();
    }

    /*!
        @brief Appends an @c OR @c HAVING clause with a custom operator.
        @param column The column or aggregate expression.
        @param op The comparison operator.
        @param value The value to compare against.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orHaving(const QString &column, const QString &op, const QVariant &value) {
        internalQuery().constructFilterValue(Query::havingKeyword, orOnly, column, op, value);
        return self();
    }

    /*!
        @brief Appends a grouped @c OR @c HAVING condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orHaving(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::havingKeyword, orOnly, callback);
        return self();
    }

    /*!
        @brief Appends an @c OR @c HAVING equality comparison between two columns/expressions.
        @param column1 Left-hand column or expression.
        @param column2 Right-hand column or expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orHavingColumn(const QString &column1, const QString &column2) {
        internalQuery().constructFilterColumn(Query::havingKeyword, orOnly, column1, "=", column2);
        return self();
    }

    /*!
        @brief Appends an @c OR @c HAVING comparison between two columns/expressions.
        @param column1 Left-hand column or expression.
        @param op Comparison operator.
        @param column2 Right-hand column or expression.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orHavingColumn(const QString &column1, const QString &op, const QString &column2) {
        internalQuery().constructFilterColumn(Query::havingKeyword, orOnly, column1, op, column2);
        return self();
    }

    /*!
        @brief Appends a raw SQL @c OR @c HAVING expression to the query.
        @param expression Raw SQL condition snippet.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orHavingRaw(const QString &expression) {
        internalQuery().constructFilterRaw(Query::havingKeyword, orOnly, expression);
        return self();
    }

    /*!
        @brief Appends a negated grouped @c OR @c HAVING condition built by @p callback.
        @param callback Callback receiving a nested @c Query builder.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orHavingNot(const QueryCallback &callback) {
        internalQuery().constructFilterCallback(Query::havingKeyword, orNegate, callback);
        return self();
    }

    // -------------------------------------------------------------------------
    // ORDER BY, LIMIT, OFFSET, WITH & combinators
    // -------------------------------------------------------------------------

    /*!
        @brief Adds an @c ORDER @c BY clause to the query.
        @param column The column or column name to sort by.
        @param order The sort direction (@c Qt::AscendingOrder or @c Qt::DescendingOrder).
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orderBy(const QString &column, Qt::SortOrder order = Qt::DescendingOrder) {
        internalQuery().orderBy(column, order);
        return self();
    }

    /*!
        @brief Adds a descending @c ORDER @c BY clause to the query.
        @param column The column or column name to sort by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orderByDesc(const QString &column) { return orderBy(column, Qt::DescendingOrder); }

    /*!
        @brief Adds an ascending @c ORDER @c BY clause to the query.
        @param column The column or column name to sort by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &orderByAsc(const QString &column) { return orderBy(column, Qt::AscendingOrder); }

    /*!
        @brief Orders results by @p column in ascending order (earliest/oldest first).
        @param column The column or column name to sort by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &latest(const QString &column) { return orderBy(column, Qt::AscendingOrder); }

    /*!
        @brief Orders results by @p column in descending order (latest/newest first).
        @param column The column or column name to sort by.
        @return A reference to the derived query builder @c T for chaining.
    */
    T &older(const QString &column) { return orderBy(column, Qt::DescendingOrder); }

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
        @brief Conditionally invokes @p callback when @p value is truthy.
        @tparam V Value type checked for truthiness.
        @param value Candidate value evaluated before invoking @p callback.
        @param callback Callback receiving this @c Queryable and @p value.
        @return A reference to the derived query builder @c T for chaining.
    */
    template<typename V, typename Callback>
    T &when(const V &value, Callback &&callback) {
        if (is_truthy<V>(value))
            std::forward<Callback>(callback)(self(), value);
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

/*!
    @class QueryProxy
    @brief Lightweight CRTP adapter that exposes the @c Queryable fluent API over
           an existing non-owning @c Query reference.
    @tparam T The derived builder type returned by fluent @c Queryable methods.

    Use @c QueryProxy when a callback or helper needs to mutate a @c Query
    instance through @c Queryable's fluent interface without taking ownership
    or allocating a separate builder object.

    @warning The referenced @c Query must outlive the @c QueryProxy instance.
*/
template<typename T>
class QueryProxy : public Queryable<T>
{
public:
    /*!
        @brief Constructs a proxy bound to @p query.
        @param query Existing @c Query instance to mutate through @c Queryable.
    */
    explicit QueryProxy(Query &query) noexcept : m_query(query) {}

    QueryProxy(const QueryProxy &) noexcept = default;
    QueryProxy(QueryProxy &&) noexcept = default;
    QueryProxy &operator=(const QueryProxy &) = delete;
    QueryProxy &operator=(QueryProxy &&) = delete;

    /*!
        @brief Destroys the proxy without affecting the referenced @c Query.
    */
    ~QueryProxy() override = default;

protected:
    /*!
        @brief Returns the proxied @c Query instance for @c Queryable operations.
        @return Reference to the underlying @c Query.
    */
    Query &internalQuery() override { return m_query; }

    /*!
        @brief Non-owning reference to the target @c Query.
    */
    Query &m_query;
};

} // namespace QEloquent

#endif // QELOQUENT_QUERYABLE_H