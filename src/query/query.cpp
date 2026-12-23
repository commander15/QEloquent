#include "query.h"

#include <QEloquent/connection.h>
#include <QEloquent/driver.h>

#include <QVariant>
#include <QSqlDriver>
#include <QSqlField>

namespace QEloquent {

class QueryOperator
{
public:
    QueryOperator() : m_op("=") {}
    QueryOperator(const char *op) : m_op(fixOperator(op, true)) {}
    QueryOperator(const QString &op) : m_op(fixOperator(op, false)) {}

    QString symbol() const { return m_op; }
    QString symbol(const class QueryValue &o2) const;
    QString operation(const QueryValue &o1, const QueryValue &o2, const Driver *driver = nullptr) const;

    static QString fixOperator(const QString &op, bool strict = false) {
        static const QStringList operators = { "=", "<", ">", "<=", ">=", "<>", "LIKE", "IN", "BETWEEN" };
        if (op.isEmpty() || (strict && !operators.contains(op.toUpper()))) return "=";
        return op;
    }

private:
    QString m_op;
};

class QueryValue
{
public:
    enum ValueType {
        ColumnValue,
        VariantValue,
        ExpressionValue,
        SubQueryValue,
        UnknownValue,
    };

    QueryValue() : m_type(UnknownValue) {}
    QueryValue(const QVariant &value) : m_variant(value), m_type(VariantValue) {}
    QueryValue(const QString &expr, ValueType type) : m_variant(expr), m_type(type) {}
    QueryValue(const Query &query) : m_query(query), m_type(SubQueryValue) {}
    QueryValue(const QueryValue &) = default;
    QueryValue(QueryValue &&) = default;
    QueryValue &operator=(const QueryValue &) = default;
    QueryValue &operator=(QueryValue &&) = default;

    bool isNull() const { return (m_type == VariantValue && m_variant.isNull()); }
    QString column() const { return (m_type == ColumnValue ? m_variant.toString() : QString()); }
    QVariant value() const { return (m_type == VariantValue ? m_variant : QVariant()); }
    QString expression() const { return (m_type == ExpressionValue ? m_variant.toString() : QString()); }
    Query query() const { return m_query; }
    ValueType type() const { return m_type; }

    QString formatedValue(const Driver *driver = nullptr) const {
        static const QList<QMetaType> listTypes = {
            QMetaType::fromType<QVariantList>(),
            QMetaType::fromType<QStringList>(),
        };

        if (driver == nullptr && !m_formated.isEmpty())
            return m_formated;

        switch (m_type) {
        case ColumnValue:
            return (driver == nullptr ? m_variant.toString() : driver->escapeIdentifier(m_variant.toString(), Driver::FieldName));

        case VariantValue:
            if (m_variant.isNull())
                return "NULL";
            if (listTypes.contains(m_variant.metaType())) {
                const QVariantList input = m_variant.toList();
                QStringList values;
                std::transform(input.begin(), input.end(), std::back_inserter(values), [&driver](const QVariant &val) {
                    return (driver == nullptr ? val.toString() : driver->formatValue(val));
                });
                return values.join(", ");
            }
            return (driver == nullptr ? m_variant.toString() : driver->formatValue(m_variant));

        case ExpressionValue:
            return m_variant.toString();

        case SubQueryValue:
            return (driver == nullptr ? m_query.toString() : m_query.toString(driver));

        case UnknownValue:
            break;
        }

        return QString();
    }

    void format(const Driver *driver = nullptr)
    { m_formated = (driver == nullptr ? QString() : formatedValue(driver)); }

private:
    QVariant m_variant;
    Query m_query;
    ValueType m_type;
    QString m_formated;
};

QString QueryOperator::symbol(const class QueryValue &o2) const
{
    if (o2.isNull())
        return (m_op == "<>" ? "IS NOT" : "IS");
    return m_op;
}

QString QueryOperator::operation(const QueryValue &o1, const QueryValue &o2, const Driver *driver) const
{ return o1.formatedValue(driver) + ' ' + symbol(o2) + ' ' + o2.formatedValue(driver);}

class QueryData : public QSharedData
{
public:
    struct Join {
        QString table;
        QString first;
        QString op;
        QString second;
        QString type;
    };

    struct Filter {
        bool inclusive = true;
        QString field;
        QueryOperator op;
        QueryValue value;
        bool negate = false;
    };

    struct Sort {
        QString field;
        Qt::SortOrder order = Qt::DescendingOrder;
    };

    QueryData() : connectionName(Connection::defaultConnection().name()) {}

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
    QueryData::Join j;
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
    QueryData::Sort s;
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
    if (driver == nullptr)
        return QString();

    QStringList expressions;

    bool first = true;
    for (const QueryData::Filter &filter : data->filters) {
        QStringList expression;
        bool enclosed = false;

        if (first)
            first = false;
        else
            expression.append(filter.inclusive ? "AND" : "OR");

        switch (filter.value.type()) {
        case QueryValue::ColumnValue:
        case QueryValue::VariantValue:
        {
            QueryValue field(filter.field, QueryValue::ColumnValue);
            expression.append(filter.op.operation(field, filter.value, driver));
            break;
        }

        case QueryValue::ExpressionValue:
            expression.append(filter.value.formatedValue(driver));
            break;

        case QueryValue::SubQueryValue:
        {
            Query q = filter.value.query();
            QString clause = q.whereClause(driver);
            if (clause.startsWith("WHERE "))
                clause.remove(0, 6); // Strip 'WHERE '

            if (!clause.isEmpty()) {
                expression.append('(' + clause + ')');
                enclosed = true;
            }
            break;
        }

        case QueryValue::UnknownValue:
            continue;
        }

        if (filter.negate) {
            if (enclosed)
                expressions.append("NOT " + expression.join(' '));
            else
                expressions.append("NOT (" + expression.join(' ') + ")");
        } else {
            expressions.append(expression.join(' '));
        }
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
        return driver->escapeIdentifier(group, Driver::FieldName);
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
    std::transform(data->sorts.begin(), data->sorts.end(), std::back_inserter(sorts), [driver](const QueryData::Sort &sort) {
        return driver->escapeIdentifier(sort.field, Driver::FieldName) + ' ' + (sort.order == Qt::AscendingOrder ? "ASC" : "DESC");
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
    if (connectionName.isEmpty())
        data->connectionName = Connection::defaultConnectionName();
    else
        data->connectionName = connectionName;
    return *this;
}

Query &Query::constructWhereColumn(const QString &column1, const QString &op, const QString &column2, const FilteringOptions &options)
{
    QueryData::Filter f;
    f.inclusive = options.inclusive();
    f.field = column1;
    f.op = op;
    f.value = QueryValue(column2, QueryValue::ColumnValue);
    f.negate = options.negate;
    data->filters.append(f);
    return *this;
}

Query &Query::constructWhereValue(const QString &column, const QString &op, const QVariant &value, const FilteringOptions &options)
{
    QueryData::Filter f;
    f.inclusive = options.inclusive();
    f.field = column;
    f.op = op;
    f.value = value;
    f.negate = options.negate;
    data->filters.append(f);
    return *this;
}

Query &Query::constructWhereCallback(const QueryCallback &callback, const FilteringOptions &options)
{
    Query subQuery;
    callback(subQuery.connection(data->connectionName).table(data->tableName));

    if (subQuery.data->filters.isEmpty())
        return *this;

    QueryData::Filter f;
    f.inclusive = options.inclusive();
    f.value = subQuery;
    f.negate = options.negate;
    data->filters.append(f);
    return *this;
}

Query &Query::constructWhereRaw(const QString &expression, const FilteringOptions &options)
{
    QueryData::Filter f;
    f.inclusive = options.inclusive();
    f.value = QueryValue(expression, QueryValue::ExpressionValue);
    f.negate = options.negate;
    data->filters.append(f);
    return *this;
}

} // namespace QEloquent
