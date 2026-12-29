#include "queryrunner.h"

#include <QEloquent/query.h>
#include <QEloquent/queryview.h>
#include <QEloquent/querygenerator.h>
#include <QEloquent/grammar.h>
#include <QEloquent/connection.h>
#include <QEloquent/private/query_p.h>

#include <QSqlQuery>
#include <QSqlError>

namespace QEloquent {

/*!
    \class QEloquent::QueryRunner
    \brief Executes SQL statements against a target Connection.

    QueryRunner provides convenience overloads to run raw SQL strings on the
    default connection, a named connection, or an explicit Connection instance.
*/

Result<QSqlQuery, Error> QueryRunner::select(QueryView query)
{
    const Statement statement = QueryGenerator::selectStatement(query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, Error> QueryRunner::count(QueryView query)
{
    Query q(query);
    q.data->columnNames = { QueryColumn{.raw = QStringLiteral("COUNT(1)")} };

    const Statement statement = QueryGenerator::selectStatement(q);
    return exec(statement, query.connection());
}

Result<QSqlQuery, Error> QueryRunner::insert(const DataMap &data, QueryView query)
{
    const Statement statement = QueryGenerator::insertStatement(data, query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, Error> QueryRunner::update(const DataMap &data, QueryView query)
{
    const Statement statement = QueryGenerator::updateStatement(data, query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, Error> QueryRunner::deleteData(QueryView query)
{
    const Statement statement = QueryGenerator::deleteStatement(query);
    return exec(statement, query.connection());
}

/*!
    Executes SQL @p statement using the default @c Connection.

    Returns the resulting @c QSqlQuery on success or a @c QSqlError on failure.
*/
Result<QSqlQuery, Error> QueryRunner::exec(const Statement &statement)
{
    return exec(statement, Connection::defaultConnection());
}

/*!
    Executes SQL @p statement using the @c Connection named @p connectionName.

    Returns the resulting @c QSqlQuery on success or a @c QSqlError on failure.
*/
Result<QSqlQuery, Error> QueryRunner::exec(const Statement &statement, const QString &connectionName)
{
    return exec(statement, Connection::connection(connectionName));
}

/*!
    Executes SQL @p statement on @p connection without transaction wrapping.

    Returns the resulting @c QSqlQuery on success or a @c QSqlError on failure.
*/
Result<QSqlQuery, Error> QueryRunner::exec(const Statement &statement, const Connection &connection)
{
    return connection.exec(statement, false);
}

Result<QSqlQuery, Error> QueryRunner::exec(const Statement &statement, QueryView query)
{
    return query.connection().exec(statement, false);
}

} // namespace QEloquent
