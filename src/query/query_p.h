#ifndef QELOQUENT_QUERY_P_H
#define QELOQUENT_QUERY_P_H

#include "query.h"
#include "query_types.h"

#include <QEloquent/connection.h>

namespace QEloquent {

class QueryData : public QSharedData
{
public:
    QString tableName;
    QList<QueryColumn> columnNames;
    QString rawSqlStatement;

    QList<QueryJoin> joins;
    QList<QueryFilter> wheres;
    QStringList groups;
    QList<QueryFilter> havings;
    QList<QuerySort> orders;
    int limit = -1;
    int offset = -1;

    QStringList relations;
    QString connectionName = Connection::defaultConnectionName();
};

} // namespace QEloquent

#endif // QELOQUENT_QUERY_P_H
