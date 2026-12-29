#ifndef QELOQENT_QUERYVIEW_H
#define QELOQENT_QUERYVIEW_H

#include <QEloquent/global.h>

#include <QSharedData>

namespace QEloquent {

class Query;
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
    QList<QueryColumn> columns() const;

    bool hasRawSql() const;
    QString rawSql() const;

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

#endif // QELOQENT_QUERYVIEW_H
