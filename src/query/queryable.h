#ifndef QELOQUENT_QUERYABLE_H
#define QELOQUENT_QUERYABLE_H

#include <QEloquent/query.h>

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
    Queryable(Query &query) : internalQuery(query) {}

    Queryable(const Queryable &o) = default;
    Queryable(Queryable &&o) = default;

    Queryable &operator=(const Queryable &o) { internalQuery = o.internalQuery; return *this; }
    Queryable &operator=(Queryable &&o) { internalQuery = o.internalQuery; return *this; }

    /*!
        Destroys the @c Queryable instance.
    */
    virtual ~Queryable() = default;

    /*!
        Returns a copy of the underlying @c Query object.
    */
    Query query() const { return internalQuery; }

    T& raw(const QString &statement) { internalQuery.raw(statement); return static_cast<T &>(*this); }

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
        internalQuery.join(table, first, op, second, type);
        return static_cast<T &>(*this);
    }

    /**
     * @brief Adds a basic WHERE equality clause to the query.
     * @param field The database column or property name.
     * @param value The value to match.
     * @return T& A reference to this query helper for method chaining.
     */
    T &where(const QString &field, const QVariant &value) { internalQuery.andWhere(field, value); return static_cast<T &>(*this); }

    /**
     * @brief Adds a WHERE clause with a custom comparison operator.
     * @param field The database column or property name.
     * @param op The comparison operator (e.g., ">", "LIKE", "!=").
     * @param value The value to compare against.
     * @return T& A reference to this query helper for method chaining.
     */
    T &where(const QString &field, const QString &op, const QVariant &value) { internalQuery.andWhere(field, op, value); return static_cast<T &>(*this); }

    /*!
        Adds a @c WHERE @p field @c IN (@p values) condition to the underlying
        query and returns a reference to this @c T for chaining.
    */
    T &whereIn(const QString &field, const QVariantList &values) { internalQuery.andWhere(field, "IN", values); return static_cast<T &>(*this); }

    /**
     * @brief Adds a raw SQL WHERE expression string to the query.
     * @param expression The raw SQL condition snippet.
     * @return T& A reference to this query helper for method chaining.
     */
    T &whereRaw(const QString &expression) { internalQuery.andWhereRaw(expression); return static_cast<T &>(*this); }

    /**
     * @brief Appends an AND WHERE equality clause to the query.
     * @param field The column name.
     * @param value The value to match.
     * @return T& A reference to this query helper for method chaining.
     */
    T &andWhere(const QString &field, const QVariant &value) { internalQuery.andWhere(field, value); return static_cast<T &>(*this); }

    /**
     * @brief Appends an AND WHERE clause with a custom operator.
     * @param field The column name.
     * @param op The comparison operator.
     * @param value The value to compare against.
     * @return T& A reference to this query helper for method chaining.
     */
    T &andWhere(const QString &field, const QString &op, const QVariant &value) { internalQuery.andWhere(field, op, value); return static_cast<T &>(*this); }

    /*!
        Adds a @c WHERE @p field @c IN (@p values) condition to the underlying
        query and returns a reference to this @c T for chaining.
    */
    T &andWhereIn(const QString &field, const QVariantList &values) { internalQuery.andWhere(field, "IN", values); return static_cast<T &>(*this); }

    /**
     * @brief Appends a raw SQL AND expression to the query.
     * @param expression The raw SQL expression.
     * @return T& A reference to this query helper for method chaining.
     */
    T &andWhereRaw(const QString &expression) { internalQuery.andWhereRaw(expression); return static_cast<T &>(*this); }

    /**
     * @brief Appends an OR WHERE equality clause to the query.
     * @param field The column name.
     * @param value The value to match.
     * @return T& A reference to this query helper for method chaining.
     */
    T &orWhere(const QString &field, const QVariant &value) { internalQuery.orWhere(field, value); return static_cast<T &>(*this); }

    /**
     * @brief Appends an OR WHERE clause with a custom operator.
     * @param field The column name.
     * @param op The comparison operator.
     * @param value The value to compare against.
     * @return T& A reference to this query helper for method chaining.
     */
    T &orWhere(const QString &field, const QString &op, const QVariant &value) { internalQuery.orWhere(field, op, value); return static_cast<T &>(*this); }

    /**
     * @brief Appends a raw SQL OR expression to the query.
     * @param expression The raw SQL expression.
     * @return T& A reference to this query helper for method chaining.
     */
    T &orWhereRaw(const QString &expression) { internalQuery.orWhereRaw(expression); return static_cast<T &>(*this); }

    /**
     * @brief Adds a GROUP BY clause to the query.
     * @param field The column name to group results by.
     * @return T& A reference to this query helper for method chaining.
     */
    T &groupBy(const QString &field) { internalQuery.groupBy(field); return static_cast<T &>(*this); }

    /**
     * @brief Adds an ORDER BY clause to the query.
     * @param field The column name to sort by.
     * @param order The sort direction (`Qt::AscendingOrder` or `Qt::DescendingOrder`).
     * @return T& A reference to this query helper for method chaining.
     */
    T &orderBy(const QString &field, Qt::SortOrder order = Qt::DescendingOrder) { internalQuery.orderBy(field, order); return static_cast<T &>(*this); }

    /**
     * @brief Limits the maximum number of records returned by the query.
     * @param limit The maximum row count.
     * @return T& A reference to this query helper for method chaining.
     */
    T &limit(int limit) { internalQuery.limit(limit); return static_cast<T &>(*this); }

    /**
     * @brief Sets the row offset for result pagination.
     * @param offset The number of rows to skip.
     * @return T& A reference to this query helper for method chaining.
     */
    T &offset(int offset) { internalQuery.offset(offset); return static_cast<T &>(*this); }

    /**
     * @brief Eager loads a single relation for the model results.
     * @param relation The name of the relation to load.
     * @return T& A reference to this query helper for method chaining.
     */
    T &with(const QString &relation) { internalQuery.with(relation); return static_cast<T &>(*this); }

    /**
     * @brief Eager loads multiple relations for the model results.
     * @param relations A string list of relation names to load.
     * @return T& A reference to this query helper for method chaining.
     */
    T &with(const QStringList &relations) { internalQuery.with(relations); return static_cast<T &>(*this); }

protected:
    Query &internalQuery;
};

} // namespace QEloquent

#endif // QELOQUENT_QUERYABLE_H