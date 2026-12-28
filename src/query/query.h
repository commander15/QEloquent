#ifndef QELOQUENT_QUERY_H
#define QELOQUENT_QUERY_H

#include <QEloquent/global.h>

#include <QSharedDataPointer>

namespace QEloquent {

class Connection;
class Driver;

using QueryCallback = std::function<void(class Query &)>;

class QueryData;
class QELOQUENT_EXPORT Query
{
public:
    enum ClauseFlag : quint32 {
        None            = 0,
        JoinClause      = 1u << 0,
        WhereClause     = 1u << 1,
        GroupByClause   = 1u << 2,
        HavingClause    = 1u << 3,
        OrderByClause   = 1u << 4,
        LimitClause     = 1u << 5,
        OffsetClause    = 1u << 6,

        SelectClauses   = JoinClause | WhereClause | GroupByClause | HavingClause | OrderByClause | LimitClause | OffsetClause,
        InsertClauses   = None,
        UpdateClauses   = WhereClause,
        DeleteClauses   = WhereClause,

        AllClauses      = JoinClause | WhereClause | GroupByClause | HavingClause | OrderByClause | LimitClause | OffsetClause
    };
    Q_DECLARE_FLAGS(Clauses, ClauseFlag)

    Query();
    Query(const Query &);
    Query(Query &&);
    Query &operator=(const Query &);
    Query &operator=(Query &&);
    ~Query();

    Query &table(const QString &tableName);
    Query &raw(const QString &statement);
    Query &sql(const QString &statement);

    inline Query &innerJoin(const QString &table, const QString &first, const QString &op, const QString &second) { return join(table, first, op, second, "INNER"); }
    inline Query &leftJoin(const QString &table, const QString &first, const QString &op, const QString &second) { return join(table, first, op, second, "LEFT"); }
    inline Query &rightJoin(const QString &table, const QString &first, const QString &op, const QString &second) { return join(table, first, op, second, "RIGHT"); }
    Query &join(const QString &table, const QString &first, const QString &op, const QString &second, const QString &type = "INNER");

    inline Query &where(const QString &column, const QVariant &value) { return constructWhereValue(column, "=", value, andOnly()); }
    inline Query &where(const QString &column, const QString &op, const QVariant &value) { return constructWhereValue(column, op, value, andOnly()); }
    inline Query &where(const QueryCallback &callback) { return constructWhereCallback(callback, andOnly()); }
    inline Query &whereColumn(const QString &column1, const QString &column2) { return constructWhereColumn(column1, "=", column2, andOnly()); }
    inline Query &whereColumn(const QString &column1, const QString &op, const QString &column2) { return constructWhereColumn(column1, op, column2, andOnly()); }
    inline Query &whereRaw(const QString &expression) { return constructWhereRaw(expression, andOnly()); }
    inline Query &whereNot(const QString &column, const QVariant &value); // keep existing declarations unchanged
    inline Query &whereNot(const QueryCallback &callback) { return constructWhereCallback(callback, andNegate()); }

    inline Query &andWhere(const QString &column, const QVariant &value) { return constructWhereValue(column, "=", value, andOnly()); }
    inline Query &andWhere(const QString &column, const QString &op, const QVariant &value) { return constructWhereValue(column, op, value, andOnly()); }
    inline Query &andWhere(const QueryCallback &callback) { return constructWhereCallback(callback, andOnly()); }
    inline Query &andWhereColumn(const QString &column1, const QString &column2) { return constructWhereColumn(column1, "=", column2, andOnly()); }
    inline Query &andWhereColumn(const QString &column1, const QString &op, const QString &column2) { return constructWhereColumn(column1, op, column2, andOnly()); }
    inline Query &andWhereRaw(const QString &expression) { return constructWhereRaw(expression, andOnly()); }
    inline Query &andWhereNot(const QueryCallback &callback) { return constructWhereCallback(callback, andNegate()); }

    inline Query &orWhere(const QString &column, const QVariant &value) { return constructWhereValue(column, "=", value, orOnly()); }
    inline Query &orWhere(const QString &column, const QString &op, const QVariant &value) { return constructWhereValue(column, op, value, orOnly()); }
    inline Query &orWhere(const QueryCallback &callback) { return constructWhereCallback(callback, orOnly()); }
    inline Query &orWhereColumn(const QString &column1, const QString &column2) { return constructWhereColumn(column1, "=", column2, orOnly()); }
    inline Query &orWhereColumn(const QString &column1, const QString &op, const QString &column2) { return constructWhereColumn(column1, op, column2, orOnly()); }
    inline Query &orWhereRaw(const QString &expression) { return constructWhereRaw(expression, orOnly()); }
    inline Query &orWhereNot(const QueryCallback &callback) { return constructWhereCallback(callback, orNegate()); }

    Query &groupBy(const QString &column);

    inline Query &having(const QString &column, const QVariant &value) { return constructHavingValue(column, "=", value, andOnly()); }
    inline Query &having(const QString &column, const QString &op, const QVariant &value) { return constructHavingValue(column, op, value, andOnly()); }
    inline Query &having(const QueryCallback &callback) { return constructHavingCallback(callback, andOnly()); }
    inline Query &havingColumn(const QString &column1, const QString &column2) { return constructHavingColumn(column1, "=", column2, andOnly()); }
    inline Query &havingColumn(const QString &column1, const QString &op, const QString &column2) { return constructHavingColumn(column1, op, column2, andOnly()); }
    inline Query &havingRaw(const QString &expression) { return constructHavingRaw(expression, andOnly()); }
    inline Query &havingNot(const QueryCallback &callback) { return constructHavingCallback(callback, andNegate()); }

    inline Query &andHaving(const QString &column, const QVariant &value) { return constructHavingValue(column, "=", value, andOnly()); }
    inline Query &andHaving(const QString &column, const QString &op, const QVariant &value) { return constructHavingValue(column, op, value, andOnly()); }
    inline Query &andHaving(const QueryCallback &callback) { return constructHavingCallback(callback, andOnly()); }
    inline Query &andHavingColumn(const QString &column1, const QString &column2) { return constructHavingColumn(column1, "=", column2, andOnly()); }
    inline Query &andHavingColumn(const QString &column1, const QString &op, const QString &column2) { return constructHavingColumn(column1, op, column2, andOnly()); }
    inline Query &andHavingRaw(const QString &expression) { return constructHavingRaw(expression, andOnly()); }
    inline Query &andHavingNot(const QueryCallback &callback) { return constructHavingCallback(callback, andNegate()); }

    inline Query &orHaving(const QString &column, const QVariant &value) { return constructHavingValue(column, "=", value, orOnly()); }
    inline Query &orHaving(const QString &column, const QString &op, const QVariant &value) { return constructHavingValue(column, op, value, orOnly()); }
    inline Query &orHaving(const QueryCallback &callback) { return constructHavingCallback(callback, orOnly()); }
    inline Query &orHavingColumn(const QString &column1, const QString &column2) { return constructHavingColumn(column1, "=", column2, orOnly()); }
    inline Query &orHavingColumn(const QString &column1, const QString &op, const QString &column2) { return constructHavingColumn(column1, op, column2, orOnly()); }
    inline Query &orHavingRaw(const QString &expression) { return constructHavingRaw(expression, orOnly()); }
    inline Query &orHavingNot(const QueryCallback &callback) { return constructHavingCallback(callback, orNegate()); }

    Query &orderBy(const QString &column, Qt::SortOrder order = Qt::DescendingOrder);
    Query &limit(int limit);
    Query &offset(int offset);

    Query &with(const QString &relation);
    Query &with(const QStringList &relations);

    QString tableName() const;
    bool hasRawSql() const;
    QString rawSql() const;

    bool hasJoins() const;
    QString joinClauses() const;
    QString joinClauses(const Connection &connection) const;
    QString joinClauses(const Driver *driver) const;

    bool hasWhere() const;
    QString whereClause() const;
    QString whereClause(const Connection &connection) const;
    QString whereClause(const Driver *driver) const;

    bool hasGroupBy() const;
    QString groupByClause() const;
    QString groupByClause(const Connection &connection) const;
    QString groupByClause(const Driver *driver) const;

    bool hasHaving() const;
    QString havingClause() const;
    QString havingClause(const Connection &connection) const;
    QString havingClause(const Driver *driver) const;

    bool hasOrderBy() const;
    QString orderByClause() const;
    QString orderByClause(const Connection &connection) const;
    QString orderByClause(const Driver *driver) const;

    bool hasLimitClause() const;
    QString limitClause() const;

    bool hasOffsetClause() const;
    QString offsetClause() const;

    QString toString(Clauses clauses = AllClauses) const;
    QString toString(const Connection &connection, Clauses clauses = AllClauses) const;
    QString toString(const Driver *driver, Clauses clauses = AllClauses) const;

    QStringList relations() const;

    Connection connection() const;
    QString connectionName() const;
    Query &connection(const QString &connectionName);

private:
    static constexpr QLatin1StringView whereKeyword{"WHERE"};
    static constexpr QLatin1StringView havingKeyword{"HAVING"};
    static constexpr QLatin1StringView andKeyword{"AND"};
    static constexpr QLatin1StringView orKeyword{"OR"};

    struct FilteringOptions {
        QLatin1StringView link;
        bool negate = false;
        bool inclusive() const { return link == andKeyword; }
    };

    static constexpr FilteringOptions andOnly()   { return { andKeyword, false }; }
    static constexpr FilteringOptions andNegate() { return { andKeyword, true }; }
    static constexpr FilteringOptions orOnly()    { return { orKeyword,  false }; }
    static constexpr FilteringOptions orNegate()  { return { orKeyword,  true }; }

    inline Query &constructWhereColumn(const QString &column1, const QString &op, const QString &column2, const FilteringOptions &options)
    { return constructFilterColumn(whereKeyword, options, column1, op, column2); }
    inline Query &constructWhereValue(const QString &column, const QString &op, const QVariant &value, const FilteringOptions &options)
    { return constructFilterValue(whereKeyword, options, column, op, value); }
    inline Query &constructWhereCallback(const QueryCallback &callback, const FilteringOptions &options)
    { return constructFilterCallback(whereKeyword, options, callback); }
    inline Query &constructWhereRaw(const QString &expression, const FilteringOptions &options)
    { return constructFilterRaw(whereKeyword, options, expression); }

    inline Query &constructHavingColumn(const QString &column1, const QString &op, const QString &column2, const FilteringOptions &options)
    { return constructFilterColumn(havingKeyword, options, column1, op, column2); }
    inline Query &constructHavingValue(const QString &column, const QString &op, const QVariant &value, const FilteringOptions &options)
    { return constructFilterValue(havingKeyword, options, column, op, value); }
    inline Query &constructHavingCallback(const QueryCallback &callback, const FilteringOptions &options)
    { return constructFilterCallback(havingKeyword, options, callback); }
    inline Query &constructHavingRaw(const QString &expression, const FilteringOptions &options)
    { return constructFilterRaw(havingKeyword, options, expression); }

    Query &constructFilterColumn(const QLatin1StringView &type, const FilteringOptions &options,
                                 const QString &column1, const QString &op, const QString &column2);
    Query &constructFilterValue(const QLatin1StringView &type, const FilteringOptions &options,
                                const QString &column, const QString &op, const QVariant &value);
    Query &constructFilterCallback(const QLatin1StringView &type, const FilteringOptions &options,
                                   const QueryCallback &callback);
    Query &constructFilterRaw(const QLatin1StringView &type, const FilteringOptions &options,
                              const QString &expression);
    Query &appendFilter(const QLatin1StringView &type, const class QueryFilter &filter);

    QString filterClause(const QLatin1StringView &type, const QList<QueryFilter> &filters, const Driver *driver) const;

    QSharedDataPointer<QueryData> data;

    friend class QueryView;
    friend class QueryFilter;
    template<typename>
    friend class Queryable;
};

} // namespace QEloquent

Q_DECLARE_OPERATORS_FOR_FLAGS(QEloquent::Query::Clauses)

#endif // QELOQUENT_QUERY_H
