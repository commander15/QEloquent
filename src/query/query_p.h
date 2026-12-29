#ifndef QELOQUENT_QUERY_P_H
#define QELOQUENT_QUERY_P_H

#include "query.h"
#include "query_types.h"

#include <QEloquent/connection.h>
#include <QEloquent/statement.h>

namespace QEloquent {

class QueryData : public QSharedData
{
public:
    QString tableName;
    QList<QueryColumn> columnNames;
    Statement rawSqlStatement;

    QList<QueryJoin> joins;
    QList<QueryFilter> wheres;
    QStringList groups;
    QList<QueryFilter> havings;
    QList<QuerySort> orders;
    int limit = -1;
    int offset = -1;

    QStringList relations;
    QString connectionName = Connection::defaultConnectionName();

    void appendFilter(const QLatin1StringView &type, const QueryFilter &filter)
    {
        if (type == Query::whereKeyword) {
            wheres.append(filter);
            return;
        }

        if (type == Query::havingKeyword) {
            havings.append(filter);
            return;
        }
    }
};

} // namespace QEloquent

#endif // QELOQUENT_QUERY_P_H
