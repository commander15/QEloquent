#include "query.h"

#include <QEloquent/connection.h>
#include <QEloquent/driver.h>

#include <QVariant>
#include <QSqlDriver>
#include <QSqlField>

namespace QEloquent {

class ModelQueryData : public QSharedData
{
public:
    struct Filter {
        bool inclusive = true;
        QString field;
        QString op;
        QVariant value;
        QString expression;
    };

    struct Sort {
        QString field;
        Qt::SortOrder order = Qt::DescendingOrder;
    };

    struct Join {
        QString table;
        QString first;
        QString op;
        QString second;
        QString type;
    };

    ModelQueryData() : connectionName(Connection::defaultConnection().name()) {}

    QString tableName;
    QStringList relations;
    QString rawSqlStatement;

    QList<Filter> filters;
    QStringList groups;
    QList<Sort> sorts;
    QList<Join> joins;

    int limit = -1;
    int offset = -1;

    QString connectionName;
};

/*!
 * \class QEloquent::Query
 * \brief Fluent SQL query builder.
 *
 * Query provides a chainable API to build SELECT, INSERT, UPDATE, and DELETE
 * statements without writing raw SQL.
 *
 * \note Query use field names instead of property names.
 */

/*!
 * \brief Constructs an empty query.
 */
Query::Query()
    : data(new ModelQueryData)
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

/*!
 * \brief Adds a JOIN clause.
 */
Query &Query::join(const QString &table, const QString &first, const QString &op, const QString &second, const QString &type)
{
    ModelQueryData::Join j;
    j.table = table;
    j.first = first;
    j.op = op;
    j.second = second;
    j.type = type;
    data->joins.append(j);
    return *this;
}

/*!
 * \brief Adds an AND WHERE clause with a custom operator.
 */
Query &Query::andWhere(const QString &name, const QString &op, const QVariant &value)
{
    ModelQueryData::Filter f;
    f.inclusive = true;
    f.field = name;
    f.op = (value.isNull() ? "IS" : op);
    f.value = value;
    data->filters.append(f);
    return *this;
}

/*!
 * \brief Adds a raw AND WHERE expression.
 */
Query &Query::andWhereRaw(const QString &expression)
{
    ModelQueryData::Filter f;
    f.inclusive = true;
    f.expression = expression;
    data->filters.append(f);
    return *this;
}

/*!
 * \brief Adds an OR WHERE clause with a custom operator.
 */
Query &Query::orWhere(const QString &field, const QString &op, const QVariant &value)
{
    ModelQueryData::Filter f;
    f.inclusive = false;
    f.field = field;
    f.op = (value.isNull() ? "IS" : op);
    f.value = value;
    data->filters.append(f);
    return *this;
}

/*!
 * \brief Adds a raw OR WHERE expression.
 */
Query &Query::orWhereRaw(const QString &expression)
{
    ModelQueryData::Filter f;
    f.inclusive = false;
    f.expression = expression;
    data->filters.append(f);
    return *this;
}

/*!
 * \brief Adds a GROUP BY clause.
 */
Query &Query::groupBy(const QString &field)
{
    data->groups.append(field);
    return *this;
}

/*!
 * \brief Adds an ORDER BY clause.
 */
Query &Query::orderBy(const QString &field, Qt::SortOrder order)
{
    ModelQueryData::Sort s;
    s.field = field;
    s.order = order;
    data->sorts.append(s);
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
 * \brief Returns the connection used by this query.
 */
Connection Query::connection() const
{
    return Connection::connection(data->connectionName);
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
    data->connectionName = connectionName;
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
        QString joinClause = join.type + " JOIN " + driver->escapeIdentifier(join.table);
        joinClause += " ON " + driver->escapeIdentifier(join.first);
        joinClause += " " + join.op + " " + driver->escapeIdentifier(join.second);
        clauses.append(joinClause);
    }

    return clauses.join(' ');
}

/*!
 * \brief Returns true if the query has WHERE clauses.
 */
bool Query::hasWhere() const
{
    return !data->filters.isEmpty();
}

/*!
 * \brief Returns the generated WHERE clause string.
 */
QString Query::whereClause() const
{
    return whereClause(Connection::connection(data->connectionName).driver());
}

QString Query::whereClause(const Connection &connection) const
{
    return whereClause(connection.driver());
}

/*!
 * \brief Returns the generated WHERE clause string for a specific driver.
 */
QString Query::whereClause(const Driver *driver) const
{
    static const QList<QMetaType> listTypes = {
        QMetaType::fromType<QVariantList>(),
        QMetaType::fromType<QStringList>(),
    };

    if (driver == nullptr)
        return QString();

    QStringList expressions;

    bool first = true;
    for (const ModelQueryData::Filter &filter : data->filters) {
        QString logicalOperator;
        if (first)
            first = false;
        else
            logicalOperator = (filter.inclusive ? "AND " : "OR ");

        QString expression;
        if (!filter.expression.isEmpty())
            expression = logicalOperator + filter.expression;
        else if (!filter.field.isEmpty()) {
            expression = logicalOperator + driver->escapeIdentifier(filter.field);
            expression.append(' ' + (filter.op.isEmpty() ? "=" : filter.op));
            if (filter.value.isNull()) {
                expression.append(" NULL");
            } else if (listTypes.contains(filter.value.metaType())) {
                const QVariantList raw = filter.value.toList();
                QStringList values;
                std::transform(raw.begin(), raw.end(), std::back_inserter(values), [driver](const QVariant &value) {
                    return driver->formatValue(value);
                });
                expression.append(" (" + values.join(", ") + ")");
            } else {
                expression.append(' ' + driver->formatValue(filter.value));
            }
        }

        if (!expression.isEmpty())
            expressions.append(expression);
    }

    return (expressions.isEmpty() ? QString() : "WHERE " + expressions.join(' '));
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
        return driver->escapeIdentifier(group);
    });
    return (groups.isEmpty() ? QString() : "GROUP BY " + groups.join(", "));
}

/*!
 * \brief Returns true if the query has ORDER BY clauses.
 */
bool Query::hasOrderBy() const
{
    return !data->sorts.isEmpty();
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
    std::transform(data->sorts.begin(), data->sorts.end(), std::back_inserter(sorts), [driver](const ModelQueryData::Sort &sort) {
        return driver->escapeIdentifier(sort.field) + ' ' + (sort.order == Qt::AscendingOrder ? "ASC" : "DESC");
    });
    return (sorts.isEmpty() ? QString() : "ORDER BY " + sorts.join(", "));
}

/*!
 * \brief Returns the generated LIMIT clause string.
 */
QString Query::limitClause() const
{
    return (data->limit > 0 ? "LIMIT " + QString::number(data->limit) : QString());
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
QString Query::toString() const
{
    return toString(Connection::connection(data->connectionName).driver());
}

QString Query::toString(const Connection &connection) const
{
    return toString(connection.driver());
}

/*!
 * \brief Returns the full SQL statement for a specific driver.
 */
QString Query::toString(const Driver *driver) const
{
    if (!data->rawSqlStatement.isEmpty())
        return data->rawSqlStatement;

    QStringList clauses;

    const QString joinClausses = this->joinClauses(driver);
    if (!joinClausses.isEmpty())
        clauses.append(joinClausses);

    const QString whereClause = this->whereClause(driver);
    if (!whereClause.isEmpty())
        clauses.append(whereClause);

    const QString groupByClause = this->groupByClause(driver);
    if (!groupByClause.isEmpty())
        clauses.append(groupByClause);

    const QString orderByClause = this->orderByClause(driver);
    if (!orderByClause.isEmpty())
        clauses.append(orderByClause);

    const QString limit = this->limitClause();
    if (!limit.isEmpty())
        clauses.append(limit);

    const QString offset = this->offsetClause();
    if (!offset.isEmpty())
        clauses.append(offset);

    return clauses.join(' ');
}

/*!
 * \brief Returns the list of relations to be eager loaded.
 */
QStringList Query::relations() const
{
    return data->relations;
}

} // namespace QEloquent
