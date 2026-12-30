#ifndef QELOQUENT_QUERY_H
#define QELOQUENT_QUERY_H

#include <QEloquent/global.h>

#include <QSharedDataPointer>

namespace QEloquent {

class QueryView;
class Statement;
class Connection;
class Driver;

using QueryCallback = std::function<void(class Query &)>;

class QueryData;
class QELOQUENT_EXPORT Query
{
public:
    Query();
    Query(QueryView view);
    Query(const Query &);
    Query(Query &&);
    Query &operator=(const Query &);
    Query &operator=(Query &&);
    ~Query();

    Query &select(const QString &column);
    Query &select(const QPair<QString, QString> &column);
    Query &select(const QStringList &columns);
    Query &select(const QList<QPair<QString, QString>> &columns);
    Query &selectRaw(const QString &raw);

    Query &table(const QString &tableName);
    Query &raw(const Statement &statement);

    inline Query &innerJoin(const QString &table, const QString &first, const QString &op, const QString &second) { return join(table, first, op, second, "INNER"); }
    inline Query &leftJoin(const QString &table, const QString &first, const QString &op, const QString &second) { return join(table, first, op, second, "LEFT"); }
    inline Query &rightJoin(const QString &table, const QString &first, const QString &op, const QString &second) { return join(table, first, op, second, "RIGHT"); }
    Query &join(const QString &table, const QString &first, const QString &op, const QString &second, const QString &type = "INNER");

    inline Query &where(const QString &column, const QVariant &value) { return constructWhereValue(column, "=", value, andOnly()); }
    inline Query &where(const QString &column, const QString &op, const QVariant &value) { return constructWhereValue(column, op, value, andOnly()); }
    inline Query &where(const QueryCallback &callback) { return constructWhereCallback(callback, andOnly()); }
    inline Query &whereColumn(const QString &column1, const QString &column2) { return constructWhereColumn(column1, "=", column2, andOnly()); }
    inline Query &whereColumn(const QString &column1, const QString &op, const QString &column2) { return constructWhereColumn(column1, op, column2, andOnly()); }
    inline Query &whereNull(const QString &column) { return constructWhereNull(column, true, andOnly()); }
    inline Query &whereNotNull(const QString &column) { return constructWhereNull(column, false, andOnly()); }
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
    inline Query &constructWhereNull(const QString &column, bool null, const FilteringOptions &options)
    { return constructFilterNull(whereKeyword, options, column, null); }
    inline Query &constructWhereCallback(const QueryCallback &callback, const FilteringOptions &options)
    { return constructFilterCallback(whereKeyword, options, callback); }
    inline Query &constructWhereRaw(const QString &expression, const FilteringOptions &options)
    { return constructFilterRaw(whereKeyword, options, expression); }

    inline Query &constructHavingColumn(const QString &column1, const QString &op, const QString &column2, const FilteringOptions &options)
    { return constructFilterColumn(havingKeyword, options, column1, op, column2); }
    inline Query &constructHavingValue(const QString &column, const QString &op, const QVariant &value, const FilteringOptions &options)
    { return constructFilterValue(havingKeyword, options, column, op, value); }
    inline Query &constructHavingNull(const QString &column, bool null, const FilteringOptions &options)
    { return constructFilterNull(havingKeyword, options, column, null); }
    inline Query &constructHavingCallback(const QueryCallback &callback, const FilteringOptions &options)
    { return constructFilterCallback(havingKeyword, options, callback); }
    inline Query &constructHavingRaw(const QString &expression, const FilteringOptions &options)
    { return constructFilterRaw(havingKeyword, options, expression); }

    Query &constructFilterColumn(const QLatin1StringView &type, const FilteringOptions &options,
                                 const QString &column1, const QString &op, const QString &column2);
    Query &constructFilterValue(const QLatin1StringView &type, const FilteringOptions &options,
                                const QString &column, const QString &op, const QVariant &value);
    Query &constructFilterNull(const QLatin1StringView &type, const FilteringOptions &options,
                               const QString &column, bool null);
    Query &constructFilterCallback(const QLatin1StringView &type, const FilteringOptions &options,
                                   const QueryCallback &callback);
    Query &constructFilterRaw(const QLatin1StringView &type, const FilteringOptions &options,
                              const QString &expression);

    QSharedDataPointer<QueryData> data;

    friend class QueryData;
    friend class QueryView;
    //friend class QueryFilter;
    template<typename>
    friend class Queryable;
};

} // namespace QEloquent

#endif // QELOQUENT_QUERY_H
