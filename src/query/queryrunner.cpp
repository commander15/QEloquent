#include "queryrunner.h"

#include <QEloquent/query.h>
#include <QEloquent/querygenerator.h>
#include <QEloquent/connection.h>

#include <QSqlQuery>
#include <QSqlError>

namespace QEloquent {

/*!
    \class QEloquent::QueryRunner
    \brief Executes SQL statements against a target Connection.

    QueryRunner provides convenience overloads to run raw SQL strings on the
    default connection, a named connection, or an explicit Connection instance.
*/

Result<QSqlQuery, QSqlError> QueryRunner::select(const Query &query)
{
    const QString statement = QueryGenerator::selectStatement(query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, QSqlError> QueryRunner::select(const QList<QPair<QString, QString> > &columns, const Query &query)
{
    const QString statement = QueryGenerator::selectStatement(columns, query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, QSqlError> QueryRunner::select(const QStringList columns, const Query &query)
{
    const QString statement = QueryGenerator::selectStatement(columns, query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, QSqlError> QueryRunner::select(const QString &columns, const Query &query)
{
    const QString statement = QueryGenerator::selectStatement(columns, query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, QSqlError> QueryRunner::count(const Query &query)
{
    const QString statement = QueryGenerator::selectStatement(QStringLiteral("COUNT(1)"), query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, QSqlError> QueryRunner::insert(const DataMap &data, const Query &query)
{
    const QString statement = QueryGenerator::insertStatement(data, query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, QSqlError> QueryRunner::update(const DataMap &data, const Query &query)
{
    const QString statement = QueryGenerator::updateStatement(data, query);
    return exec(statement, query.connection());
}

Result<QSqlQuery, QSqlError> QueryRunner::deleteData(const Query &query)
{
    const QString statement = QueryGenerator::deleteStatement(query);
    return exec(statement, query.connection());
}

/*!
    Executes SQL @p statement using the default @c Connection.

    Returns the resulting @c QSqlQuery on success or a @c QSqlError on failure.
*/
Result<QSqlQuery, QSqlError> QueryRunner::exec(const QString &statement)
{
    return exec(statement, Connection::defaultConnection());
}

/*!
    Executes SQL @p statement using the @c Connection named @p connectionName.

    Returns the resulting @c QSqlQuery on success or a @c QSqlError on failure.
*/
Result<QSqlQuery, QSqlError> QueryRunner::exec(const QString &statement, const QString &connectionName)
{
    return exec(statement, Connection::connection(connectionName));
}

/*!
    Executes SQL @p statement on @p connection without transaction wrapping.

    Returns the resulting @c QSqlQuery on success or a @c QSqlError on failure.
*/
Result<QSqlQuery, QSqlError> QueryRunner::exec(const QString &statement, const Connection &connection)
{
    return connection.exec(statement, false);
}

} // namespace QEloquent
