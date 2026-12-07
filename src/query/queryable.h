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
    /*!
        Destroys the @c Queryable instance.
    */
    virtual ~Queryable() = default;

    /*!
        Returns a copy of the underlying @c Query object.
    */
    Query query() const { return m_query; }

    /*!
        Adds an equality @c WHERE condition (@p field = @p value) to the query
        and returns a reference to the derived object for chaining.
    */
    T &where(const QString &field, const QVariant &value)
    {
        m_query.andWhere(field, "=", value);
        return static_cast<T &>(*this);
    }

    /*!
        Adds a @c WHERE condition (@p field @p op @p value) to the query and
        returns a reference to the derived object for chaining.
    */
    T &where(const QString &field, const QString &op, const QVariant &value)
    {
        return andWhere(field, op, value);
    }

    /*!
        Adds a @c WHERE @p field @c IN (@p values) condition to the underlying
        query and returns a reference to this @c QueryHelper for chaining.
    */
    T &whereIn(const QString &field, const QVariantList &values)
    {
        return andWhereIn(field, values);
    }

    /*!
        Adds a raw SQL @c WHERE @p expression to the query and returns a
        reference to the derived object for chaining.
    */
    T &whereRaw(const QString &expression)
    {
        return andWhereRaw(expression);
    }

    /*!
        Adds an equality @c AND @c WHERE condition (@p field = @p value) to the
        query and returns a reference to the derived object for chaining.
    */
    T &andWhere(const QString &field, const QVariant &value)
    {
        return andWhere(field, "=", value);
    }

    /*!
        Adds an @c AND @c WHERE condition (@p field @p op @p value) to the
        query and returns a reference to the derived object for chaining.
    */
    T &andWhere(const QString &field, const QString &op, const QVariant &value)
    {
        m_query.andWhere(field, op, value);
        return static_cast<T &>(*this);
    }

    /*!
        Adds a @c WHERE @p field @c IN (@p values) condition to the underlying
        query and returns a reference to this @c QueryHelper for chaining.
    */
    T &andWhereIn(const QString &field, const QVariantList &values)
    {
        m_query.where(field, "IN", values);
        return static_cast<T &>(*this);
    }

    /*!
        Adds a raw SQL @c AND @c WHERE @p expression to the query and returns a
        reference to the derived object for chaining.
    */
    T &andWhereRaw(const QString &expression)
    {
        m_query.andWhereRaw(expression);
        return static_cast<T &>(*this);
    }

    /*!
        Adds an equality @c OR @c WHERE condition (@p field = @p value) to the
        query and returns a reference to the derived object for chaining.
    */
    T &orWhere(const QString &field, const QVariant &value)
    {
        return orWhere(field, "=", value);
    }

    /*!
        Adds an @c OR @c WHERE condition (@p field @p op @p value) to the
        query and returns a reference to the derived object for chaining.
    */
    T &orWhere(const QString &field, const QString &op, const QVariant &value)
    {
        m_query.orWhere(field, op, value);
        return static_cast<T &>(*this);
    }

    /*!
        Adds a OR @c WHERE @p field @c IN (@p values) condition to the underlying
        query and returns a reference to this @c QueryHelper for chaining.
    */
    T &orWhereIn(const QString &field, const QVariantList &values)
    {
        m_query.orWhere(field, "IN", values);
        return static_cast<T &>(*this);
    }

    /*!
        Adds a raw SQL @c OR @c WHERE @p expression to the query and returns a
        reference to the derived object for chaining.
    */
    T &orWhereRaw(const QString &expression)
    {
        m_query.orWhereRaw(expression);
        return static_cast<T &>(*this);
    }

    /*!
        Adds a @c JOIN clause of type @p type on @p table matching @p first
        @p op @p second, and returns a reference to the derived object for
        chaining.
    */
    T &join(const QString &table,
            const QString &first,
            const QString &op,
            const QString &second,
            const QString &type = "INNER")
    {
        m_query.join(table, first, op, second, type);
        return static_cast<T &>(*this);
    }

    /*!
        Adds a @c GROUP @c BY clause on @p field and returns a reference to the
        derived object for chaining.
    */
    T &groupBy(const QString &field)
    {
        m_query.groupBy(field);
        return static_cast<T &>(*this);
    }

    /*!
        Adds an @c ORDER @c BY clause on @p field with sort @p order and
        returns a reference to the derived object for chaining.
    */
    T &orderBy(const QString &field, Qt::SortOrder order = Qt::DescendingOrder)
    {
        m_query.orderBy(field, order);
        return static_cast<T &>(*this);
    }

    /*!
        Sets the maximum number of records returned (@c LIMIT @p limit) and
        returns a reference to the derived object for chaining.
    */
    T &limit(int limit)
    {
        m_query.limit(limit);
        return static_cast<T &>(*this);
    }

    /*!
        Sets the starting record @c OFFSET and returns a reference to the
        derived object for chaining.
    */
    T &offset(int offset)
    {
        m_query.offset(offset);
        return static_cast<T &>(*this);
    }

    /*!
        Registers an eager-loaded @p relation name and returns a reference to
        the derived object for chaining.
    */
    T &with(const QString &relation)
    {
        m_query.with(relation);
        return static_cast<T &>(*this);
    }

    /*!
        Registers multiple eager-loaded @p relations and returns a reference to
        the derived object for chaining.
    */
    T &with(const QStringList &relations)
    {
        m_query.with(relations);
        return static_cast<T &>(*this);
    }

protected:
    /*!
        Underlying query representation accumulated by builder methods.
    */
    Query m_query;
};

} // namespace QEloquent

#endif // QELOQUENT_QUERYABLE_H