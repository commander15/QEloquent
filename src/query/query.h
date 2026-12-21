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
    Query();
    Query(const Query &);
    Query(Query &&);
    Query &operator=(const Query &);
    Query &operator=(Query &&);
    ~Query();

    QString tableName() const;
    Query &table(const QString &tableName);

    Query &raw(const QString &statement);

    Query &join(const QString &table, const QString &first, const QString &op, const QString &second, const QString &type = "INNER");

    inline Query &where(const QString &column, const QVariant &value) { return basicWhere(column, "=", value, andOnly); }
    inline Query &where(const QString &column, const QString &op, const QVariant &value) { return basicWhere(column, op, value, andOnly); }
    inline Query &where(const QueryCallback &callback) { return basicWhere(callback, andOnly); }
    inline Query &whereColumn(const QString &column1, const QString &column2) { return basicWhereColumn(column1, "=", column2, andOnly); }
    inline Query &whereColumn(const QString &column1, const QString &op, const QString &column2) { return basicWhereColumn(column1, op, column2, andOnly); }
    inline Query &whereRaw(const QString &expression) { return basicWhereRaw(expression, andOnly); }
    inline Query &whereNot(const QueryCallback &callback) { return basicWhere(callback, andNegate); }

    inline Query &andWhere(const QString &column, const QVariant &value) { return basicWhere(column, "=", value, andOnly); }
    inline Query &andWhere(const QString &column, const QString &op, const QVariant &value) { return basicWhere(column, op, value, andOnly); }
    inline Query &andWhere(const QueryCallback &callback) { return basicWhere(callback, andOnly); }
    inline Query &andWhereColumn(const QString &column1, const QString &column2) { return basicWhereColumn(column1, "=", column2, andOnly); }
    inline Query &andWhereColumn(const QString &column1, const QString &op, const QString &column2) { return basicWhereColumn(column1, op, column2, andOnly); }
    inline Query &andWhereRaw(const QString &expression) { return basicWhereRaw(expression, andOnly); }
    inline Query &andWhereNot(const QueryCallback &callback) { return basicWhere(callback, andNegate); }

    inline Query &orWhere(const QString &column, const QVariant &value) { return basicWhere(column, "=", value, orOnly); }
    inline Query &orWhere(const QString &column, const QString &op, const QVariant &value) { return basicWhere(column, op, value, orOnly); }
    inline Query &orWhere(const QueryCallback &callback) { return basicWhere(callback, orOnly); }
    inline Query &orWhereColumn(const QString &column1, const QString &column2) { return basicWhereColumn(column1, "=", column2, orOnly); }
    inline Query &orWhereColumn(const QString &column1, const QString &op, const QString &column2) { return basicWhereColumn(column1, op, column2, orOnly); }
    inline Query &orWhereRaw(const QString &expression) { return basicWhereRaw(expression, orOnly); }
    inline Query &orWhereNot(const QueryCallback &callback) { return basicWhere(callback, orNegate); }

    Query &groupBy(const QString &field);
    Query &orderBy(const QString &field, Qt::SortOrder order = Qt::DescendingOrder);

    Query &limit(int limit);
    Query &offset(int offset);

    Query &with(const QString &relation);
    Query &with(const QStringList &relations);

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

    bool hasOrderBy() const;
    QString orderByClause() const;
    QString orderByClause(const Connection &connection) const;
    QString orderByClause(const Driver *driver) const;

    bool hasLimitClause() const;
    QString limitClause() const;

    bool hasOffsetClause() const;
    QString offsetClause() const;

    QString toString() const;
    QString toString(const Connection &connection) const;
    QString toString(const Driver *driver) const;

    QStringList relations() const;

    Connection connection() const;
    QString connectionName() const;
    Query &connection(const QString &connectionName);

private:
    struct FilteringOptions {
        QLatin1StringView link = QLatin1StringView("and"); bool negate = false;
        bool inclusive() const { return QString(link).toLower() == "and"; }
    };
    static constexpr FilteringOptions andOnly   { .link = QLatin1StringView("and"), .negate = false };
    static constexpr FilteringOptions andNegate { .link = QLatin1StringView("and"), .negate = true  };
    static constexpr FilteringOptions orOnly    { .link = QLatin1StringView("or"),  .negate = false };
    static constexpr FilteringOptions orNegate  { .link = QLatin1StringView("or"),  .negate = true  };

    Query &basicWhere(const QString &column, const QString &op, const QVariant &value, const FilteringOptions &options);
    Query &basicWhere(const QueryCallback &callback, const FilteringOptions &options);
    Query &basicWhereColumn(const QString &column1, const QString &op, const QString &column2, const FilteringOptions &options);
    Query &basicWhereRaw(const QString &expression, const FilteringOptions &options);

    QSharedDataPointer<QueryData> data;

    template<typename>
    friend class Queryable;
};

} // namespace QEloquent

#endif // QELOQUENT_QUERY_H
