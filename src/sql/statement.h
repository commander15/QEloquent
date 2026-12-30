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

    bool operator==(const char *str) const;
    bool operator==(const Statement &other) const;

    QString query() const;
    void setQuery(const QString &newQuery);

    QVariantList bindings() const;
    void setBindings(const QVariantList &newBindings);
    void bind(const QVariant &value);

    QList<Clause> clauses() const;
    void addClause(const Clause &clause);
    void addClauses(const QList<Clause> &clauses);

    QString fullQuery(const QString &sep = " ") const;
    QVariantList fullBinding() const;

    bool isValid() const;

private:
    QSharedDataPointer<StatementData> data;
};

class ClauseData;
class QELOQUENT_EXPORT Clause
{
public:
    Clause();
    Clause(const QString &name, const QString &expression);
    Clause(const Clause &other);
    Clause(Clause &&other);
    Clause &operator=(const Clause &other);
    Clause &operator=(Clause &&other);
    ~Clause();

    bool operator==(const char *str) const;
    bool operator==(const Clause &other) const;

    QString name() const;
    void setName(const QString &name);

    QString expression() const;
    void expression(const QString &newQuery);

    QVariantList bindings() const;
    void setBindings(const QVariantList &newBindings);
    void bind(const QVariant &value);

    bool isEnclosed() const;
    void setEnclosed(bool e = true);

    bool isValid() const;

private:
    QSharedDataPointer<ClauseData> data;
};

} // namespace QEloquent

QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::Clause &clause);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::Statement &statement);

#endif // QELOQUENT_STATEMENT_H
