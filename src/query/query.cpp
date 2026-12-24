#include "query.h"
#include "query_p.h"

#include <QEloquent/connection.h>
#include <QEloquent/driver.h>

#include <QVariant>
#include <QSqlDriver>
#include <QSqlField>

namespace QEloquent {

/*!
 * \class QEloquent::Query
 * \brief Fluent SQL query builder.
 *
 * Query provides a chainable API to build SELECT, INSERT, UPDATE, and DELETE
 * statements without writing raw SQL.
 *
 * \note Query use field(column) names instead of property names.
 */

/*!
    \enum Query::ClauseFlag
    \brief Bitmask flags identifying SQL clauses supported by a query.

    Use these flags to specify which trailing clauses are included when
    formatting or validating a SQL query.

    \var Query::None
    No clauses selected.

    \var Query::JoinClause
    `JOIN` clause.

    \var Query::WhereClause
    `WHERE` clause.

    \var Query::GroupByClause
    `GROUP BY` clause.

    \var Query::HavingClause
    `HAVING` clause.

    \var Query::OrderByClause
    `ORDER BY` clause.

    \var Query::LimitClause
    `LIMIT` clause.

    \var Query::OffsetClause
    `OFFSET` clause.

    \var Query::SelectClauses
    Clause mask for `SELECT` statements.

    \var Query::InsertClauses
    Clause mask for `INSERT` statements.

    \var Query::UpdateClauses
    Clause mask for `UPDATE` statements.

    \var Query::DeleteClauses
    Clause mask for `DELETE` statements.
*/

/*!
    \typedef Query::Clauses
    \brief Combination of ClauseFlag values.

    \sa ClauseFlag
*/

/*!
 * \brief Constructs an empty query.
 */
Query::Query()
    : data(new QueryData)
{
}

/*!
 * \brief Copy constructor.
 */
Query::Query(const Query &rhs)
    : data{rhs.data}
{
}

/*!
 * \brief Move constructor.
 */
Query::Query(Query &&rhs)
    : data{std::move(rhs.data)}
{
}

/*!
 * \brief Copy assignment operator.
 */
Query &Query::operator=(const Query &rhs)
{
    if (this != &rhs)
        data = rhs.data;
    return *this;
}

/*!
 * \brief Move assignment operator.
 */
Query &Query::operator=(Query &&rhs)
{
    if (this != &rhs)
        data = std::move(rhs.data);
    return *this;
}

/*!
 * \brief Destructor.
 */
Query::~Query()
{
}

/*!
 * \brief Returns the table name configured for this query.
 */
QString Query::tableName() const
{
    return data->tableName;
}

/*!
 * \brief Configures the table name for the query.
 */
Query &Query::table(const QString &tableName)
{
    data->tableName = tableName;
    return *this;
}

Query &Query::raw(const QString &statement)
{
    data->rawSqlStatement = statement;
    return *this;
}

Query &Query::sql(const QString &statement)
{
    data->rawSqlStatement = statement;
    return *this;
}

/*!
 * \brief Adds a JOIN clause.
 */
Query &Query::join(const QString &table, const QString &first, const QString &op, const QString &second, const QString &type)
{
    QueryJoin j;
    j.table = table;
    j.first = first;
    j.op = op;
    j.second = second;
    j.type = type;
    data->joins.append(j);
    return *this;
}

/*!
 * \brief Adds a GROUP BY clause.
 */
Query &Query::groupBy(const QString &column)
{
    data->groups.append(column);
    return *this;
}

/*!
 * \brief Adds an ORDER BY clause.
 */
Query &Query::orderBy(const QString &column, Qt::SortOrder order)
{
    QuerySort s;
    s.column = column;
    s.order = order;
    data->orders.append(s);
    return *this;
}

/*!
 * \brief Adds a LIMIT clause.
 */
Query &Query::limit(int limit)
{
    data->limit = limit;
    return *this;
}

/*!
 * \brief Adds an OFFSET clause.
 */
Query &Query::offset(int offset)
{
    data->offset = offset;
    return *this;
}

/*!
 * \brief Adds a relationship for eager loading.
 */
Query &Query::with(const QString &relation)
{
    data->relations.append(relation);
    return *this;
}

/*!
 * \brief Adds multiple relationships for eager loading.
 */
Query &Query::with(const QStringList &relations)
{
    data->relations.append(relations);
    return *this;
}

bool Query::hasRawSql() const
{
    return data->rawSqlStatement.length() > 0;
}

QString Query::rawSql() const
{
    return data->rawSqlStatement;
}

bool Query::hasJoins() const
{
    return !data->joins.isEmpty();
}

QString Query::joinClauses() const
{
    return joinClauses(Connection::connection(data->connectionName).driver());
}

QString Query::joinClauses(const Connection &connection) const
{
    return joinClauses(connection.driver());
}

QString Query::joinClauses(const Driver *driver) const
{
    if (driver == nullptr)
        return QString();

    QStringList clauses;

    for (const auto &join : data->joins) {
        static const QString joinBase = QStringLiteral("%1 JOIN %3 ON %4 %2 %5");
        const QString joinClause = joinBase.arg(
            join.type, join.op,
            driver->escapeIdentifier(join.table, Driver::TableName),
            driver->escapeIdentifier(join.first, Driver::FieldName),
            driver->escapeIdentifier(join.second, Driver::FieldName));
        clauses.append(joinClause);
    }

    return clauses.join(' ');
}

/*!
 * \brief Returns true if the query has WHERE clauses.
 */
bool Query::hasWhere() const
{
    return !data->wheres.isEmpty();
}

/*!
 * \brief Returns the generated WHERE clause string.
 */
QString Query::whereClause() const
{
    return whereClause(Connection::connection(data->connectionName).driver());
}

/*!
 * \brief Returns the generated WHERE clause string using connection's driver.
 */
QString Query::whereClause(const Connection &connection) const
{
    return whereClause(connection.driver());
}

/*!
 * \brief Returns the generated WHERE clause string for a specific driver.
 */
QString Query::whereClause(const Driver *driver) const
{
    return filterClause(whereKeyword, data->wheres, driver);
}

/*!
 * \brief Returns true if the query has GROUP BY clauses.
 */
bool Query::hasGroupBy() const
{
    return !data->groups.isEmpty();
}

/*!
 * \brief Returns the generated GROUP BY clause string.
 */
QString Query::groupByClause() const
{
    return groupByClause(Connection::connection(data->connectionName).driver());
}

QString Query::groupByClause(const Connection &connection) const
{
    return groupByClause(connection.driver());
}

/*!
 * \brief Returns the generated GROUP BY clause string for a specific driver.
 */
QString Query::groupByClause(const Driver *driver) const
{
    if (driver == nullptr)
        return QString();

    QStringList groups = data->groups;
    std::transform(groups.begin(), groups.end(), groups.begin(), [driver](const QString &group) {
        return driver->escapeIdentifier(group, Driver::FieldName);
    });
    return (groups.isEmpty() ? QString() : "GROUP BY " + groups.join(", "));
}

/*!
 * \brief Returns true if the query has HAVING clauses.
 */
bool Query::hasHaving() const
{
    return !data->havings.isEmpty();
}

/*!
 * \brief Returns the generated HAVING clause string.
 */
QString Query::havingClause() const
{
    return havingClause(connection().driver());
}

/*!
 * \brief Returns the generated HAVING clause string using connection's driver.
 */
QString Query::havingClause(const Connection &connection) const
{
    return havingClause(connection.driver());
}

/*!
 * \brief Returns the generated HAVING clause string for a specific driver.
 */
QString Query::havingClause(const Driver *driver) const
{
    return filterClause(havingKeyword, data->havings, driver);
}

/*!
 * \brief Returns true if the query has ORDER BY clauses.
 */
bool Query::hasOrderBy() const
{
    return !data->orders.isEmpty();
}

/*!
 * \brief Returns the generated ORDER BY clause string.
 */
QString Query::orderByClause() const
{
    return orderByClause(Connection::connection(data->connectionName).driver());
}

QString Query::orderByClause(const Connection &connection) const
{
    return orderByClause(connection.driver());
}

/*!
 * \brief Returns the generated ORDER BY clause string for a specific driver.
 */
QString Query::orderByClause(const Driver *driver) const
{
    if (driver == nullptr)
        return QString();

    QStringList sorts;
    std::transform(data->orders.begin(), data->orders.end(), std::back_inserter(sorts), [driver](const QuerySort &sort) {
        return driver->escapeIdentifier(sort.column, Driver::FieldName) + ' ' + (sort.order == Qt::AscendingOrder ? "ASC" : "DESC");
    });
    return (sorts.isEmpty() ? QString() : "ORDER BY " + sorts.join(", "));
}

bool Query::hasLimitClause() const
{
    return data->limit > 0;
}

/*!
 * \brief Returns the generated LIMIT clause string.
 */
QString Query::limitClause() const
{
    return (data->limit > 0 ? "LIMIT " + QString::number(data->limit) : QString());
}

bool Query::hasOffsetClause() const
{
    return data->offset > 0;
}

/*!
 * \brief Returns the generated OFFSET clause string.
 */
QString Query::offsetClause() const
{
    return (data->offset > 0 ? "OFFSET " + QString::number(data->offset) : QString());
}

/*!
 * \brief Returns the full SQL statement (SELECT).
 */
QString Query::toString(Clauses clauses) const
{
    return toString(Connection::connection(data->connectionName).driver(), clauses);
}

QString Query::toString(const Connection &connection, Clauses clauses) const
{
    return toString(connection.driver(), clauses);
}

/*!
    \brief Returns the SQL clause fragment for \a driver filtered by \a clauses.

    If a raw SQL statement is set, it is returned as-is regardless of \a clauses.
    Otherwise, only clauses enabled in \a clauses and non-empty are joined with
    a single space.

    \sa Clauses, ClauseFlag
*/
QString Query::toString(const Driver *driver, Clauses clauses) const
{
    if (!data->rawSqlStatement.isEmpty())
        return data->rawSqlStatement;

    QStringList sqlClauses;

    const auto appendIfEnabled = [&clauses, &sqlClauses](ClauseFlag flag, const QString &clause) {
        if (clauses.testFlag(flag) && !clause.isEmpty())
            sqlClauses.append(clause);
    };

    appendIfEnabled(JoinClause, this->joinClauses(driver));
    appendIfEnabled(WhereClause, this->whereClause(driver));
    appendIfEnabled(GroupByClause, this->groupByClause(driver));
    appendIfEnabled(HavingClause, this->havingClause(driver));
    appendIfEnabled(OrderByClause, this->orderByClause(driver));
    appendIfEnabled(LimitClause, this->limitClause());
    appendIfEnabled(OffsetClause, this->offsetClause());

    return sqlClauses.join(QLatin1Char(' '));
}

/*!
 * \brief Returns the list of relations to be eager loaded.
 */
QStringList Query::relations() const
{
    return data->relations;
}

/*!
 * \brief Returns the connection used by this query.
 */
Connection Query::connection() const
{
    return Connection::connection(connectionName());
}

/*!
 * \brief Returns the name of the connection.
 */
QString Query::connectionName() const
{
    return data->connectionName;
}

/*!
 * \brief Configures the connection name for the query.
 */
Query &Query::connection(const QString &connectionName)
{
    if (connectionName.isEmpty())
        data->connectionName = Connection::defaultConnectionName();
    else
        data->connectionName = connectionName;
    return *this;
}

Query &Query::constructFilterColumn(const QLatin1StringView &type, const FilteringOptions &options,
                                    const QString &column1, const QString &op, const QString &column2)
{
    QueryFilter f;
    f.column = column1;
    f.op = op;
    f.value = QueryValue(column2, QueryValue::ColumnValue);
    f.options = options;
    return appendFilter(type, f);
}

Query &Query::constructFilterValue(const QLatin1StringView &type, const FilteringOptions &options,
                                   const QString &column, const QString &op, const QVariant &value)
{
    QueryFilter f;
    f.column = column;
    f.op = op;
    f.value = QueryValue(value);
    f.options = options;
    return appendFilter(type, f);
}

Query &Query::constructFilterCallback(const QLatin1StringView &type, const FilteringOptions &options,
                                      const QueryCallback &callback)
{
    Query subQuery;
    subQuery.table(data->tableName)
        .connection(connectionName());
    callback(subQuery);

    QList<QueryFilter> *filters = nullptr;
    ClauseFlag clauseType = None;
    if (type == whereKeyword) {
        clauseType = WhereClause;
        filters = &subQuery.data->wheres;
    } else if (type == havingKeyword) {
        clauseType = HavingClause;
        filters = &subQuery.data->havings;
    } else {
        return *this;
    }

    if (filters->isEmpty())
        return *this;

    QueryFilter f;
    f.value = QueryValue(subQuery, clauseType);
    f.options = options;
    return appendFilter(type, f);
}

Query &Query::constructFilterRaw(const QLatin1StringView &type, const FilteringOptions &options,
                                 const QString &expression)
{
    QueryFilter f;
    f.value = QueryValue(expression, QueryValue::ExpressionValue);
    f.options = options;
    return appendFilter(type, f);
}

Query &Query::appendFilter(const QLatin1StringView &type, const QueryFilter &filter)
{
    if (type == whereKeyword) {
        data->wheres.append(filter);
        return *this;
    }

    if (type == havingKeyword) {
        data->havings.append(filter);
        return *this;
    }

    return *this;
}

QString Query::filterClause(const QLatin1StringView &type, const QList<QueryFilter> &filters, const Driver *driver) const
{
    if (driver == nullptr || type.isEmpty())
        return QString();

    ClauseFlag clauseFlag = None;
    if (type == whereKeyword)
        clauseFlag = WhereClause;
    else if (type == havingKeyword)
        clauseFlag = HavingClause;
    else
        return QString();

    QStringList expressions;

    bool first = true;
    for (const QueryFilter &filter : filters) {
        QStringList expression;
        QString logicalOperator;
        bool enclosed = false;

        if (first)
            first = false;
        else
            logicalOperator = filter.options.link + ' ';

        switch (filter.value.type()) {
        case QueryValue::ColumnValue:
        case QueryValue::VariantValue:
        {
            QueryValue column(filter.column, QueryValue::ColumnValue);
            expression.append(filter.op.operation(column, filter.value, driver));
            break;
        }

        case QueryValue::ExpressionValue:
            expression.append(filter.value.formatedValue(driver));
            break;

        case QueryValue::SubQueryValue:
        {
            Query q = filter.value.query();
            QString clause = q.toString(driver, clauseFlag);
            if (clause.startsWith(type))
                clause.remove(0, type.size() + 1); // Strip 'WHERE/HAVING '

            if (!clause.isEmpty()) {
                expression.append('(' + clause + ')');
                enclosed = true;
            }
            break;
        }

        case QueryValue::UnknownValue:
            continue;
        }

        if (filter.options.negate) {
            if (enclosed)
                expressions.append(logicalOperator + "NOT " + expression.join(' '));
            else
                expressions.append(logicalOperator + "NOT (" + expression.join(' ') + ")");
        } else {
            expressions.append(logicalOperator + expression.join(' '));
        }
    }

    return (expressions.isEmpty() ? QString() : type + " " + expressions.join(' '));
}

} // namespace QEloquent
