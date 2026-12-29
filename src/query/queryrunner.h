#ifndef QELOQUENT_QUERYRUNNER_H
#define QELOQUENT_QUERYRUNNER_H

#include <QEloquent/global.h>
#include <QEloquent/result.h>

class QSqlQuery;
class QSqlError;

namespace QEloquent {

class QueryView;
class Connection;
class DataMap;
class Statement;

class QELOQUENT_EXPORT QueryRunner
{
public:
    static Result<QSqlQuery, Error> select(QueryView query);
    static Result<QSqlQuery, Error> count(QueryView query);

    static Result<QSqlQuery, Error> insert(const DataMap &data, QueryView query);
    static Result<QSqlQuery, Error> update(const DataMap &data, QueryView query);
    static Result<QSqlQuery, Error> deleteData(QueryView query);

    static Result<QSqlQuery, Error> exec(const Statement &statement);
    static Result<QSqlQuery, Error> exec(const Statement &statement, const QString &connectionName);
    static Result<QSqlQuery, Error> exec(const Statement &statement, const Connection &connection);
    static Result<QSqlQuery, Error> exec(const Statement &statement, QueryView query);
};

} // namespace QEloquent

#endif // QELOQUENT_QUERYRUNNER_H
