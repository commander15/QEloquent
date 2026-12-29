#ifndef QELOQUENT_QUERYVIEW_H
#define QELOQUENT_QUERYVIEW_H

#include <QEloquent/global.h>
#include <QEloquent/query_types.h>

#include <QList>
#include <QSharedData>

namespace QEloquent {

class Query;
class Statement;
class QueryColumn;
class QueryJoin;
class QueryFilter;
class QuerySort;
class Grammar;
class Connection;

class QueryData;
class QELOQUENT_EXPORT QueryView
{
public:
    QueryView();
    QueryView(const Query &query);
    QueryView(Query &&query);
    QueryView(const QueryView &other);
    QueryView(QueryView &&other);
    QueryView &operator=(const Query &query);
    QueryView &operator=(Query &&query);
    QueryView &operator=(const QueryView &other);
    QueryView &operator=(QueryView &&other);
    ~QueryView();

    QString tableName() const;

    bool hasRawSql() const;
    Statement rawSql() const;

    bool hasColumns() const;
    QList<QueryColumn> columns() const;

    bool hasJoins() const;
    QList<QueryJoin> joins() const;

    bool hasWhere() const;
    QList<QueryFilter> where() const;

    bool hasGroupBy() const;
    QStringList goupBy() const;

    bool hasHaving() const;
    QList<QueryFilter> having() const;

    bool hasOrderBy() const;
    QList<QuerySort> orderBy() const;

    bool hasLimit() const;
    int limit() const;

    bool hasOffset() const;
    int offset() const;

    bool hasRelations() const;
    QStringList relations() const;

private:
    Grammar *grammar() const;
    Connection connection() const;

    QSharedDataPointer<QueryData> data;

    friend class Query;
    friend class QueryGenerator;
    friend class QueryRunner;
};

} // namespace QEloquent

QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::QueryView &view);

#endif // QELOQUENT_QUERYVIEW_H
