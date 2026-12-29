#include "query.h"
#include "query_p.h"

#include <QEloquent/queryview.h>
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

Query::Query(QueryView view)
    : data(view.data)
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
    j.on.append(QueryFilter{ .column = QueryColumn{.name = first}, .op = op, .value = QueryValue(second, QueryValue::ColumnValue) });

    if (type == "INNER")
        j.type = JoinType::InnerJoin;
    else if (type == "LEFT")
        j.type = JoinType::LeftJoin;
    else if (type == "RIGHT")
        j.type = JoinType::RightJoin;
    else if (type == "FULL")
        j.type = JoinType::FullJoin;
    else if (type == "CROSS")
        j.type = JoinType::CrossJoin;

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
    f.column = QueryColumn::parse(column1);
    f.op = op;
    f.value = QueryValue(column2, QueryValue::ColumnValue);

    if (type == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (type == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;

    return appendFilter(type, f);
}

Query &Query::constructFilterValue(const QLatin1StringView &type, const FilteringOptions &options,
                                   const QString &column, const QString &op, const QVariant &value)
{
    QueryFilter f;
    f.column = QueryColumn::parse(column);
    f.op = op;
    f.value = QueryValue(value);

    if (type == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (type == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;

    return appendFilter(type, f);
}

Query &Query::constructFilterCallback(const QLatin1StringView &type, const FilteringOptions &options,
                                      const QueryCallback &callback)
{
    Query subQuery;
    subQuery.table(data->tableName)
        .connection(data->connectionName);
    callback(subQuery);

    QList<QueryFilter> *filters = nullptr;
    if (type == whereKeyword)
        filters = &data->wheres;
    else if (type == havingKeyword)
        filters = &data->havings;

    if (filters == nullptr || filters->isEmpty())
        return *this;

    QueryFilter f;
    f.value = QueryValue(subQuery);
    if (type == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (type == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;
    return appendFilter(type, f);
}

Query &Query::constructFilterRaw(const QLatin1StringView &type, const FilteringOptions &options,
                                 const QString &expression)
{
    QueryFilter f;
    f.value = QueryValue(expression, QueryValue::ExpressionValue);
    if (type == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (type == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;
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
} // namespace QEloquent
