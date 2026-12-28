#include "statement.h"

namespace QEloquent {

class StatementData : public QSharedData
{
public:
    QString query;
    QVariantList bindings;
    QList<Clause> clauses;
};

class ClauseData : public QSharedData
{
public:
    QString query;
    QVariantList bindings;
    bool enclosed = false;
};

Statement::Statement()
    : data(new StatementData())
{}

Statement::Statement(const QString &str)
    : data(new StatementData())
{
    data->query = str;
}

Statement::Statement(const Statement &other) = default;
Statement::Statement(Statement &&other) = default;
Statement &Statement::operator=(const Statement &other) = default;
Statement &Statement::operator=(Statement &&other) = default;
Statement::~Statement() = default;

QString Statement::query() const
{
    return data->query;
}

void Statement::setQuery(const QString &newQuery)
{
    data->query = newQuery;
}

QVariantList Statement::bindings() const
{
    return data->bindings;
}

void Statement::setBindings(const QVariantList &newBindings)
{
    data->bindings = newBindings;
}

void Statement::addClause(const Clause &clause)
{
    if (clause.isValid())
        data->clauses.append(clause);
}

void Statement::addClauses(const QList<Clause> &clauses)
{
    for (const Clause &c : clauses)
        if (c.isValid())
            data->clauses.append(c);
}

bool Statement::isValid() const
{
    return !data->query.isEmpty();
}

Clause::Clause()
    : data(new ClauseData())
{}

Clause::Clause(const QString &str)
    : data(new ClauseData())
{
    data->query = str;
}

Clause::Clause(const Clause &other) = default;
Clause::Clause(Clause &&other) = default;
Clause::~Clause() = default;

QString Clause::query() const
{
    return data->query;
}

void Clause::setQuery(const QString &newQuery)
{
    data->query = newQuery;
}

QVariantList Clause::bindings() const
{
    return data->bindings;
}

void Clause::setBindings(const QVariantList &newBindings)
{
    data->bindings = newBindings;
}

bool Clause::isEnclosed() const
{
    return data->enclosed;
}

void Clause::setEnclosed(bool e)
{
    data->enclosed = e;
}

bool Clause::isValid() const
{
    return !data->query.isEmpty();
}

} // namespace QEloquent