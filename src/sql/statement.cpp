#include "statement.h"

#include <QVariantList>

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
    QString name;
    QString expression;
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

bool Statement::operator==(const char *str) const
{
    return fullQuery() == QString(str);
}

bool Statement::operator==(const Statement &other) const
{
    if (this == &other || data == other.data)
        return true;

    return data->query == other.data->query
           && data->bindings == other.data->bindings
           && data->clauses == other.data->clauses;
}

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

void Statement::bind(const QVariant &value)
{
    data->bindings.append(value);
}

QList<Clause> Statement::clauses() const
{
    return data->clauses;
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

QString Statement::fullQuery(const QString &sep) const
{
    QStringList query = { data->query };
    for (const Clause &c : data->clauses)
        if (c.isValid())
            query.append({ c.name(), c.expression() });
    return query.join(sep.isEmpty() ? " " : sep);
}

QVariantList Statement::fullBinding() const
{
    QVariantList bindings = data->bindings;
    for (const Clause &c : data->clauses)
        if (c.isValid())
            bindings.append(c.bindings());
    return bindings;
}

bool Statement::isValid() const
{
    return !data->query.isEmpty();
}

Clause::Clause()
    : data(new ClauseData())
{}

Clause::Clause(const QString &name, const QString &expression)
    : data(new ClauseData())
{
    data->name = name;
    data->expression = expression;
}

Clause::Clause(const Clause &other) = default;
Clause::Clause(Clause &&other) = default;
Clause &Clause::operator=(const Clause &other) = default;
Clause &Clause::operator=(Clause &&other) = default;
Clause::~Clause() = default;

bool Clause::operator==(const char *str) const
{
    if (data->name.isEmpty())
        return data->expression == QString(str);
    else
        return data->name + ' ' + data->expression == QString(str);
}

QString Clause::name() const
{
    return data->name;
}

void Clause::setName(const QString &name)
{
    data->name = name;
}

bool Clause::operator==(const Clause &other) const
{
    if (this == &other || data == other.data)
        return true;

    return data->expression == other.data->expression
           && data->bindings == other.data->bindings;
}

QString Clause::expression() const
{
    return data->expression;
}

void Clause::expression(const QString &newQuery)
{
    data->expression = newQuery;
}

QVariantList Clause::bindings() const
{
    return data->bindings;
}

void Clause::setBindings(const QVariantList &newBindings)
{
    data->bindings = newBindings;
}

void Clause::bind(const QVariant &value)
{
    data->bindings.append(value);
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
    return !data->name.isEmpty() && !data->expression.isEmpty();
}

} // namespace QEloquent

QDebug operator<<(QDebug debug, const QEloquent::Clause &clause)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "Clause("
                    << "name=" << clause.name()
                    << ", expression=" << clause.expression()
                    << ", bindings=" << clause.bindings()
                    << ", enclosed=" << clause.isEnclosed()
                    << ')';
    return debug;
}

QDebug operator<<(QDebug debug, const QEloquent::Statement &statement)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "Statement("
                    << "query=" << statement.query()
                    << ", bindings=" << statement.bindings()
                    << ", clauses=" << statement.clauses()
                    << ')';
    return debug;
}