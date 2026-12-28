#ifndef QELOQUENT_STATEMENT_H
#define QELOQUENT_STATEMENT_H

#include <QEloquent/global.h>

#include <QSharedData>
#include <QList>

namespace QEloquent {

class Clause;

class StatementData;
class QELOQUENT_EXPORT Statement
{
public:
    Statement();
    Statement(const QString &str);
    Statement(const Statement &other);
    Statement(Statement &&other);
    Statement &operator=(const Statement &other);
    Statement &operator=(Statement &&other);
    ~Statement();

    QString query() const;
    void setQuery(const QString &newQuery);

    QVariantList bindings() const;
    void setBindings(const QVariantList &newBindings);

    void addClause(const Clause &clause);
    void addClauses(const QList<Clause> &clauses);

    bool isValid() const;

private:
    QSharedDataPointer<StatementData> data;
};

class ClauseData;
class QELOQUENT_EXPORT Clause
{
public:
    Clause();
    Clause(const QString &str);
    Clause(const Clause &other);
    Clause(Clause &&other);
    Clause &operator=(const QList<Clause> &clauses);
    Clause &operator=(const Clause &other);
    Clause &operator=(Clause &&other);
    ~Clause();

    QString query() const;
    void setQuery(const QString &newQuery);

    QVariantList bindings() const;
    void setBindings(const QVariantList &newBindings);

    bool isEnclosed() const;
    void setEnclosed(bool e = true);

    bool isValid() const;

private:
    QSharedDataPointer<ClauseData> data;
};

} // namespace QEloquent

#endif // QELOQUENT_STATEMENT_H
