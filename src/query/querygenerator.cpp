#include "querygenerator.h"

#include <QEloquent/query.h>
#include <QEloquent/connection.h>
#include <QEloquent/driver.h>
#include <QEloquent/datamap.h>
#ifdef QELOQUENT_MIGRATIONS_SUPPORT
#   include <QEloquent/schemagrammar.h>
#endif

#include <QFile>

namespace QEloquent {

/*!
    \class QEloquent::QueryGenerator
    \brief Builds SQL statements and parses SQL scripts using a connection's Driver.

    QueryGenerator translates Query definitions, DataMap records, TableBlueprint
    schemas, and identifier/value formatting requests into SQL strings tailored to
    the active Driver. It also provides helpers for splitting multi-statement SQL
    scripts from files, QIODevice instances, or raw UTF-8 byte arrays.
*/

/*!
    Builds a @c SELECT statement selecting all columns (@c *) for @p query.

    Returns an empty @c QString if @p query has no valid @c Driver.
*/
QString QueryGenerator::selectStatement(const Query &query)
{
    return selectStatement(QStringLiteral("*"), query);
}

/*!
    Builds a @c SELECT statement for @p columns paired with optional aliases.

    For each item, if the alias (@c second) is empty, escapes the column name;
    otherwise appends an @c AS alias using the query's @c Driver. Returns an
    empty @c QString if no driver is available.
*/
QString QueryGenerator::selectStatement(const QList<QPair<QString, QString>> &columns, const Query &query)
{
    const Driver *driver = query.connection().driver();
    if (driver == nullptr) return QString();

    QStringList merged;
    std::transform(columns.begin(), columns.end(), std::back_inserter(merged), [&driver](const QPair<QString, QString> &item) {
        if (item.second.isEmpty())
            return driver->escapeIdentifier(item.first, Driver::FieldName);
        else
            return item.first + " AS " + driver->escapeIdentifier(item.second, Driver::FieldName);
    });
    return selectStatement(merged.join(", "), query);
}

/*!
    Builds a @c SELECT statement escaping each column name in @p columns via the
    query's @c Driver.

    Returns an empty @c QString if no driver is available.
*/
QString QueryGenerator::selectStatement(const QStringList columns, const Query &query)
{
    const Driver *driver = query.connection().driver();
    if (driver == nullptr) return QString();

    QStringList escaped;
    std::transform(columns.begin(), columns.end(), std::back_inserter(escaped), [&driver](const QString &column) {
        return driver->escapeIdentifier(column, Driver::FieldName);;
    });
    return selectStatement(escaped.join(", "), query);
}

/*!
    Builds a @c SELECT statement from pre-formatted @p columns and @p query clauses.

    Escapes the target table name with the query's @c Driver and appends any
    serialized query clauses (such as joins, conditions, ordering, or limits).
    Returns an empty @c QString if no driver is available.
*/
QString QueryGenerator::selectStatement(const QString columns, const Query &query)
{
    const Driver *driver = query.connection().driver();
    if (driver == nullptr) return QString();

    QString statement = "SELECT " + columns + " FROM " + driver->escapeIdentifier(query.tableName(), Driver::TableName);
    const QString extra = query.toString(driver, Query::SelectClauses);
    if (!extra.isEmpty())
        statement.append(' ' + extra);
    return statement;
}

/*!
    Builds an @c INSERT statement from @p data targeting @p query's table.

    Escapes column names and formats bound values according to the query's
    @c Driver. Returns an empty @c QString if no driver is available.
*/
QString QueryGenerator::insertStatement(const DataMap &data, const Query &query)
{
    const Driver *driver = query.connection().driver();
    if (driver == nullptr) return QString();

    QStringList columns = data.keys();
    QStringList values;
    std::for_each(columns.begin(), columns.end(), [&driver, &values, &data](QString &column) {
        values.append(driver->formatValue(data.value(column)));
        column = driver->escapeIdentifier(column, Driver::FieldName);;
    });

    QString statement = "INSERT INTO " + driver->escapeIdentifier(query.tableName(), Driver::TableName);
    statement.append(" (" + columns.join(", ") + ") VALUES (" + values.join(", ") + ')');
    return statement;
}

/*!
    Builds an @c UPDATE statement applying @p data to @p query's table.

    Formats each column assignment using the query's @c Driver and appends a
    @c WHERE clause when @p query specifies conditions. Returns an empty
    @c QString if no driver is available.
*/
QString QueryGenerator::updateStatement(const DataMap &data, const Query &query)
{
    const Driver *driver = query.connection().driver();
    if (driver == nullptr) return QString();


    const QStringList columns = data.keys();
    QStringList values;
    std::transform(columns.begin(), columns.end(), std::back_inserter(values), [&driver, &data](const QString &column) {
        return driver->escapeIdentifier(column, Driver::FieldName) + " = " + driver->formatValue(data.value(column));
    });

    QString statement = "UPDATE " + driver->escapeIdentifier(query.tableName(), Driver::TableName);
    statement.append(" SET " + values.join(", "));

    if (query.hasWhere())
        statement.append(' ' + query.whereClause(driver));

    return statement;
}

/*!
    Builds a @c DELETE statement for @p query's table, including a @c WHERE
    clause if present.

    Returns an empty @c QString if no driver is available.
*/
QString QueryGenerator::deleteStatement(const Query &query)
{
    const Driver *driver = query.connection().driver();
    if (driver == nullptr) return QString();

    QString statement = "DELETE FROM " + driver->escapeIdentifier(query.tableName(), Driver::TableName);
    if (query.hasWhere())
        statement.append(' ' + query.whereClause(driver));
    return statement;
}

#ifdef QELOQUENT_MIGRATIONS_SUPPORT

/*!
    Generates SQL statements to create the table defined by @p blueprint on
    @p connection.

    Returns an empty @c QStringList if @p connection has no valid @c Driver.
*/
QStringList QueryGenerator::createTableStatements(const TableBlueprint &blueprint, const Connection &connection)
{
    const Driver *driver = connection.driver();
    if (driver == nullptr) return QStringList();
    SchemaGrammar *grammar = driver->schemaGrammar();
    return (grammar == nullptr ? QStringList() : grammar->createTableStatements(blueprint));
}

/*!
    Generates SQL statements to alter an existing table according to @p blueprint
    on @p connection.

    Returns an empty @c QStringList if @p connection has no valid @c Driver.
*/
QStringList QueryGenerator::alterTableStatements(const TableBlueprint &blueprint, const Connection &connection)
{
    const Driver *driver = connection.driver();
    if (driver == nullptr) return QStringList();
    SchemaGrammar *grammar = driver->schemaGrammar();
    return (grammar == nullptr ? QStringList() : grammar->alterTableStatements(blueprint));
}

#endif

/*!
    Escapes column or column identifier @p name using @p connection's @c Driver.

    Falls back to returning @p name unchanged when no driver is present.
*/
QString QueryGenerator::escapeColumnName(const QString &name, const Connection &connection)
{
    const Driver *driver = connection.driver();
    return (driver == nullptr ? name : driver->escapeIdentifier(name, Driver::FieldName));
}

/*!
    Escapes table identifier @p name using @p connection's @c Driver.

    Falls back to returning @p name unchanged when no driver is present.
*/
QString QueryGenerator::escapeTableName(const QString &name, const Connection &connection)
{
    const Driver *driver = connection.driver();
    return (driver == nullptr ? name : driver->escapeIdentifier(name, Driver::TableName));
}

/*!
    Formats @p value as a SQL literal using @p connection's @c Driver.

    Falls back to @c value.toString() when no driver is present.
*/
QString QueryGenerator::formatValue(const QVariant &value, const Connection &connection)
{
    return formatValue(value, value.metaType(), connection);
}

/*!
    Converts @p value to @p type before formatting it as a SQL literal using
    @p connection's @c Driver.

    Falls back to the original @p value.toString() when no driver is present.
*/
QString QueryGenerator::formatValue(const QVariant &value, const QMetaType &type, const Connection &connection)
{
    QVariant val(value);
    if (val.metaType() != type)
        val.convert(type);

    const Driver *driver = connection.driver();
    return (driver == nullptr ? value.toString() : driver->formatValue(val));
}

/*!
    Reads and splits SQL statements from the script file named @p fileName.

    Returns an empty @c QStringList if the file cannot be opened for reading.
*/
QStringList QueryGenerator::statementsFromScriptFile(const QString &fileName)
{
    QFile file(fileName);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        return statementsFromScriptContent(file.readAll());
    else
        return QStringList();
}

/*!
    Reads and splits SQL statements from a readable @p device.

    Returns an empty @c QStringList if @p device is not readable.
*/
QStringList QueryGenerator::statementsFromScriptDevice(QIODevice *device)
{
    if (device->isReadable())
        return statementsFromScriptContent(device->readAll());
    else
        return QStringList();
}

/*!
    Parses UTF-8 SQL script @p content into individual statement strings.

    Skips blank lines and @c -- comments, updates the active statement separator
    when a @c DELIMITER directive is encountered, splits statements on the
    current delimiter, and returns any trailing non-empty statement if no
    statements were delimited.
*/
QStringList QueryGenerator::statementsFromScriptContent(const QByteArray &content)
{
    QStringList statements;
    QStringList input = QString::fromUtf8(content.trimmed()).split('\n');

    QString statement;
    QString delimiter = ";";
    for (QString &line : input) {
        line = line.trimmed();

        // We skip empty lines
        if (line.isEmpty())
            continue;

        // We skip comments
        if (line.startsWith("--"))
            continue;

        // We change delimiter
        if (line.contains("DELIMITER", Qt::CaseInsensitive)) {
            line.remove("DELIMITER", Qt::CaseInsensitive);
            delimiter = line.trimmed();
        }

        // We append reading to the current statement
        statement.append(line);

        // If delimiter found, we complete the current statement and move to the next
        if (line.endsWith(delimiter)) {
            statement.remove(statement.size() - 1, 1); // We remove delimiter
            statements.append(statement);
            statement.clear();
        }
    }

    // If there is only one statement without delimiter
    if (statements.isEmpty() && !statement.isEmpty())
        statements.append(statement);

    return statements;
}

} // namespace QEloquent