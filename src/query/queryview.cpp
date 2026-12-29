#include "queryview.h"
#include "query_p.h"

#include <QDebug>

namespace QEloquent {

QueryView::QueryView()
    : data(new QueryData())
{}

QueryView::QueryView(const Query &query)
    : data(query.data)
{}

QueryView::QueryView(Query &&query)
    : data(std::move(query.data))
{}

QueryView::QueryView(const QueryView &other) = default;
QueryView::QueryView(QueryView &&other) = default;

QueryView &QueryView::operator=(const Query &query)
{
    data = query.data;
    return *this;
}

QueryView &QueryView::operator=(Query &&query)
{
    data.swap(query.data);
    return *this;
}

QueryView &QueryView::operator=(const QueryView &) = default;
QueryView &QueryView::operator=(QueryView &&) = default;
QueryView::~QueryView() = default;

QString QueryView::tableName() const
{
    return data->tableName;
}

QList<QueryColumn> QueryView::columns() const
{
    if (data->columnNames.isEmpty())
        return { QueryColumn{.raw = "*"} };
    return data->columnNames;
}

bool QueryView::hasRawSql() const
{
    return data->rawSqlStatement.isValid();
}

Statement QueryView::rawSql() const
{
    return data->rawSqlStatement;
}

bool QueryView::hasColumns() const
{
    return !data->columnNames.isEmpty();
}

bool QueryView::hasJoins() const
{
    return !data->joins.isEmpty();
}

QList<QueryJoin> QueryView::joins() const
{
    return data->joins;
}

bool QueryView::hasWhere() const
{
    return !data->wheres.isEmpty();
}

QList<QueryFilter> QueryView::where() const
{
    return data->wheres;
}

bool QueryView::hasGroupBy() const
{
    return !data->groups.isEmpty();
}

QStringList QueryView::goupBy() const
{
    return data->groups;
}

bool QueryView::hasHaving() const
{
    return !data->havings.isEmpty();
}

QList<QueryFilter> QueryView::having() const
{
    return data->havings;
}

bool QueryView::hasOrderBy() const
{
    return !data->orders.isEmpty();
}

QList<QuerySort> QueryView::orderBy() const
{
    return data->orders;
}

bool QueryView::hasLimit() const
{
    return data->limit > 0;
}

int QueryView::limit() const
{
    return data->limit;
}

bool QueryView::hasOffset() const
{
    return data->offset > 0;
}

int QueryView::offset() const
{
    return data->offset;
}

bool QueryView::hasRelations() const
{
    return !data->relations.isEmpty();
}

QStringList QueryView::relations() const
{
    return data->relations;
}

Grammar *QueryView::grammar() const
{
    Connection con = connection();
    return con.grammar();
}

Connection QueryView::connection() const
{
    using C = Connection;
    auto conName = (data->connectionName.isEmpty() ? C::defaultConnectionName() : data->connectionName);
    return Connection::connection(conName);
}

} // namespace QEloquent

QDebug operator<<(QDebug debug, const QEloquent::QueryView &view)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "QEloquent::QueryView(";

    if (view.hasRawSql()) {
        debug << "rawSql=" << view.rawSql();
        debug << ')';
        return debug;
    }

    debug << "table=" << view.tableName();

    const auto cols = view.columns();
    if (!cols.isEmpty()) {
        debug << ", columns=" << cols;
    }

    if (view.hasJoins()) {
        debug << ", joins=" << view.joins();
    }

    if (view.hasWhere()) {
        debug << ", where=" << view.where();
    }

    const auto groups = view.goupBy();
    if (view.hasGroupBy() && !groups.isEmpty()) {
        debug << ", groupBy=" << groups;
    }

    if (view.hasHaving()) {
        debug << ", having=" << view.having();
    }

    if (view.hasOrderBy()) {
        debug << ", orderBy=" << view.orderBy();
    }

    if (view.hasLimit()) {
        debug << ", limit=" << view.limit();
    }

    if (view.hasOffset()) {
        debug << ", offset=" << view.offset();
    }

    if (view.hasRelations()) {
        debug << ", relations=" << view.relations();
    }

    debug << ')';
    return debug;
}
