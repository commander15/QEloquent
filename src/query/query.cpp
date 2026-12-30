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

Query &Query::select(const QString &column)
{
    return select(QStringList() << column);
}

Query &Query::select(const QPair<QString, QString> &column)
{
    return select(QList<QPair<QString, QString>>() << column);
}

Query &Query::select(const QStringList &columns)
{
    data->columnNames.clear();
    for (const QString &col : columns) {
        QueryColumn column;
        column.name = col;
        data->columnNames.append(column);
    }

    return *this;
}

Query &Query::select(const QList<QPair<QString, QString> > &columns)
{
    data->columnNames.clear();
    for (const QPair<QString, QString> &col : columns) {
        QueryColumn column;
        column.name = col.first;
        column.alias = col.second;
        data->columnNames.append(column);
    }

    return *this;
}

Query &Query::selectRaw(const QString &raw)
{
    data->columnNames = { QueryColumn{.raw = raw} };
    return *this;
}

/*!
 * \brief Configures the table name for the query.
 */
Query &Query::table(const QString &tableName)
{
    data->tableName = tableName;
    return *this;
}

Query &Query::raw(const Statement &statement)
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

    if (options.link == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (options.link == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;

    data->appendFilter(type, f);
    return *this;
}

Query &Query::constructFilterValue(const QLatin1StringView &type, const FilteringOptions &options,
                                   const QString &column, const QString &op, const QVariant &value)
{
    QueryFilter f;
    f.column = QueryColumn::parse(column);
    f.op = op;
    f.value = QueryValue(value);

    if (options.link == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (options.link == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;

    data->appendFilter(type, f);
    return *this;
}

Query &Query::constructFilterNull(const QLatin1StringView &type, const FilteringOptions &options, const QString &column, bool null)
{
    QueryFilter f;
    f.column = QueryColumn::parse(column);
    f.op = "IS";
    f.value = QueryValue(null ? "NULL" : "NOT NULL", QueryValue::RawValue);

    if (options.link == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (options.link == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;

    data->appendFilter(type, f);
    return *this;
}

Query &Query::constructFilterCallback(const QLatin1StringView &type, const FilteringOptions &options,
                                      const QueryCallback &callback)
{
    Query subQuery;
    subQuery.table(data->tableName)
        .connection(data->connectionName);
    callback(subQuery);

    QueryValue::ValueType valType = QueryValue::UnknownValue;
    QList<QueryFilter> *filters = nullptr;
    if (type == whereKeyword) {
        valType = QueryValue::WhereValue;
        filters = &subQuery.data->wheres;
    } else if (type == havingKeyword) {
        valType = QueryValue::HavingValue;
        filters = &subQuery.data->havings;
    }

    if (filters == nullptr || filters->isEmpty())
        return *this;

    QueryFilter f;
    f.value = QueryValue(*filters, valType);
    if (options.link == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (options.link == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;
    data->appendFilter(type, f);
    return *this;
}

Query &Query::constructFilterRaw(const QLatin1StringView &type, const FilteringOptions &options,
                                 const QString &expression)
{
    QueryFilter f;
    f.value = QueryValue(expression, QueryValue::ExpressionValue);
    if (options.link == andKeyword)
        f.logicOp = LogicalOperator::AND;
    else if (options.link == orKeyword)
        f.logicOp = LogicalOperator::OR;
    else
        f.logicOp = LogicalOperator::AND;
    f.negated = options.negate;
    data->appendFilter(type, f);
    return *this;
}

} // namespace QEloquent
