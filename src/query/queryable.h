#ifndef QELOQUENT_QUERYABLE_H
#define QELOQUENT_QUERYABLE_H

#include <QEloquent/query.h>
#include <QEloquent/datamap.h>
#include <QEloquent/type_traits.h>

#include <QVariant>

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
    /*!
        Destroys the @c Queryable instance.
    */
    virtual ~Queryable() = default;

    /*!
        Returns a copy of the underlying @c Query object.
    */
    Query query() const { return const_cast<Queryable<T> *>(this)->internalQuery(); }

    T& raw(const QString &statement) { internalQuery().raw(statement); return self(); }

    /**
     * @brief Adds an INNER JOIN clause to the query.
     * @param table The target table name to join.
     * @param first The local or reference column.
     * @param op The comparison operator (typically "=").
     * @param second The foreign column to join on.
     * @return T& A reference to this query helper for method chaining.
     */
    T &innerJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        return join(table, first, op, second, "INNER");
    }

    /**
     * @brief Adds a LEFT JOIN clause to the query.
     * @param table The target table name to join.
     * @param first The local or reference column.
     * @param op The comparison operator (typically "=").
     * @param second The foreign column to join on.
     * @return T& A reference to this query helper for method chaining.
     */
    T &leftJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        return join(table, first, op, second, "LEFT");
    }

    /**
     * @brief Adds a RIGHT JOIN clause to the query.
     * @param table The target table name to join.
     * @param first The local or reference column.
     * @param op The comparison operator (typically "=").
     * @param second The foreign column to join on.
     * @return T& A reference to this query helper for method chaining.
     */
    T &rightJoin(const QString &table, const QString &first, const QString &op, const QString &second) {
        return join(table, first, op, second, "RIGHT");
    }

    /**
     * @brief Adds a customized SQL JOIN clause to the query.
     * @param table The target table name.
     * @param first The first column.
     * @param op The comparison operator.
     * @param second The second column.
     * @param type The join type (e.g., "INNER", "LEFT", "RIGHT").
     * @return T& A reference to this query helper for method chaining.
     */
    T &join(const QString &table, const QString &first, const QString &op, const QString &second, const QString &type = "INNER") {
        internalQuery().join(table, first, op, second, type);
        return self();
    }

    /**
     * @brief Adds a basic WHERE equality clause to the query.
     * @param field The database column or property name.
     * @param value The value to match.
     * @return T& A reference to this query helper for method chaining.
     */
    T &where(const QString &field, const QVariant &value) { internalQuery().basicWhere(field, "=", value, { .link = "and" }); return self(); }

    /**
     * @brief Adds a WHERE clause with a custom comparison operator.
     * @param field The database column or property name.
     * @param op The comparison operator (e.g., ">", "LIKE", "!=").
     * @param value The value to compare against.
     * @return T& A reference to this query helper for method chaining.
     */
    T &where(const QString &field, const QString &op, const QVariant &value) { internalQuery().andWhere(field, op, value); return self(); }

    T &where(const DataMap &map) {
        if (map.isEmpty()) return self();

        Query &q = internalQuery();
        for (const auto &entry : map)
            q.andWhere(entry.first, "=", entry.second);

        return self();
    }

    // T &whereNot(const QueryCallback &callback);

    T &whereAny(const QStringList &fields, const QString &op, const QVariant &value) {
        internalQuery().andWhere([&fields, &op, &value](Query &q) {
            for (const QString &field : fields)
                q.orWhere(field, op, value);
        });
        return self();
    }

    T &whereAll(const QStringList &fields, const QString &op, const QVariant &value) {
        internalQuery().andWhere([&fields, &op, &value](Query &q) {
            for (const QString &field : fields)
                q.andWhere(field, op, value);
        });
        return self();
    }

    //T &whereNone(const QStringList &fields, const QString &op, const QVariant &value);

    T &whereLike(const QString &field, const QVariant &value) { internalQuery().andWhere(field, "LIKE", value); return self(); }

    //T &whereExists(const QueryCallback &callback) {  }

    //T &whereColumn(const QString &field1, const QString &field2) { internalQuery(); return self(); }

    /*!
        Adds a @c WHERE @p field @c IN (@p values) condition to the underlying
        query and returns a reference to this @c T for chaining.
    */
    T &whereIn(const QString &field, const QVariantList &values) { internalQuery().andWhere(field, "IN", values); return self(); }

    T &whereBetween(const QString &field, const QVariant &min, const QVariant &max) { internalQuery().andWhere(field, "BETWEEN", { min, max }); }

    T &where(const std::function<void(Query &)> &callback) { internalQuery().andWhere(callback); return self(); }

    /**
     * @brief Adds a raw SQL WHERE expression string to the query.
     * @param expression The raw SQL condition snippet.
     * @return T& A reference to this query helper for method chaining.
     */
    T &whereRaw(const QString &expression) { internalQuery().andWhereRaw(expression); return self(); }

    /**
     * @brief Appends an AND WHERE equality clause to the query.
     * @param field The column name.
     * @param value The value to match.
     * @return T& A reference to this query helper for method chaining.
     */
    T &andWhere(const QString &field, const QVariant &value) { internalQuery().andWhere(field, value); return self(); }

    /**
     * @brief Appends an AND WHERE clause with a custom operator.
     * @param field The column name.
     * @param op The comparison operator.
     * @param value The value to compare against.
     * @return T& A reference to this query helper for method chaining.
     */
    T &andWhere(const QString &field, const QString &op, const QVariant &value) { internalQuery().andWhere(field, op, value); return self(); }

    T &andWhere(const std::function<void(Query &)> &callback) { internalQuery().andWhere(callback); return self(); }

    /*!
        Adds a @c WHERE @p field @c IN (@p values) condition to the underlying
        query and returns a reference to this @c T for chaining.
    */
    T &andWhereIn(const QString &field, const QVariantList &values) { internalQuery().andWhere(field, "IN", values); return self(); }

    /**
     * @brief Appends a raw SQL AND expression to the query.
     * @param expression The raw SQL expression.
     * @return T& A reference to this query helper for method chaining.
     */
    T &andWhereRaw(const QString &expression) { internalQuery().andWhereRaw(expression); return self(); }

    /**
     * @brief Appends an OR WHERE equality clause to the query.
     * @param field The column name.
     * @param value The value to match.
     * @return T& A reference to this query helper for method chaining.
     */
    T &orWhere(const QString &field, const QVariant &value) { internalQuery().orWhere(field, value); return self(); }

    /**
     * @brief Appends an OR WHERE clause with a custom operator.
     * @param field The column name.
     * @param op The comparison operator.
     * @param value The value to compare against.
     * @return T& A reference to this query helper for method chaining.
     */
    T &orWhere(const QString &field, const QString &op, const QVariant &value) { internalQuery().orWhere(field, op, value); return self(); }

    T &orWhere(const std::function<void(Query &)> &callback) { internalQuery().orWhere(callback); return self(); }

    /**
     * @brief Appends a raw SQL OR expression to the query.
     * @param expression The raw SQL expression.
     * @return T& A reference to this query helper for method chaining.
     */
    T &orWhereRaw(const QString &expression) { internalQuery().orWhereRaw(expression); return self(); }

    /**
     * @brief Adds a GROUP BY clause to the query.
     * @param field The column name to group results by.
     * @return T& A reference to this query helper for method chaining.
     */
    T &groupBy(const QString &field) { internalQuery().groupBy(field); return self(); }

    T &orderByDesc(const QString &field) { internalQuery().orderBy(field, Qt::DescendingOrder); return self(); }
    T &orderByAsc(const QString &field) { internalQuery().orderBy(field, Qt::AscendingOrder); return self(); }

    /**
     * @brief Adds an ORDER BY clause to the query.
     * @param field The column name to sort by.
     * @param order The sort direction (`Qt::AscendingOrder` or `Qt::DescendingOrder`).
     * @return T& A reference to this query helper for method chaining.
     */
    T &orderBy(const QString &field, Qt::SortOrder order = Qt::DescendingOrder) { internalQuery().orderBy(field, order); return self(); }

    T &latest(const QString &field) { internalQuery().orderBy(field, Qt::AscendingOrder); return self(); }

    T &older(const QString &field) { internalQuery().orderBy(field, Qt::DescendingOrder); return self(); }

    //T &reorder(const QString &field = QString()) { }

    /**
     * @brief Limits the maximum number of records returned by the query.
     * @param limit The maximum row count.
     * @return T& A reference to this query helper for method chaining.
     */
    T &limit(int limit) { internalQuery().limit(limit); return self(); }

    /**
     * @brief Sets the row offset for result pagination.
     * @param offset The number of rows to skip.
     * @return T& A reference to this query helper for method chaining.
     */
    T &offset(int offset) { internalQuery().offset(offset); return self(); }

    /**
     * @brief Eager loads a single relation for the model results.
     * @param relation The name of the relation to load.
     * @return T& A reference to this query helper for method chaining.
     */
    T &with(const QString &relation) { internalQuery().with(relation); return self(); }

    /**
     * @brief Eager loads multiple relations for the model results.
     * @param relations A string list of relation names to load.
     * @return T& A reference to this query helper for method chaining.
     */
    T &with(const QStringList &relations) { internalQuery().with(relations); return self(); }

    template<typename Filter>
    T &tap(Filter &&f) { std::forward<Filter>(f)(internalQuery()); return self(); }

    template<typename V>
    T &when(const V &value, const std::function<void(Queryable &, V)> &callback) {
        bool mustRun = is_value_true<V>(value);
        if (mustRun) callback (*this, value);
        return self();
    }

protected:
    virtual Query &internalQuery() = 0;

private:
    T &self() { return *static_cast<T *>(this); }
};

} // namespace QEloquent

#endif // QELOQUENT_QUERYABLE_H