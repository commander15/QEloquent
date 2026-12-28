#ifndef QELOQUENT_SQLITEDRIVER_P_H
#define QELOQUENT_SQLITEDRIVER_P_H

#include <QEloquent/private/driver_p.h>
#ifdef QELOQUENT_MIGRATIONS_SUPPORT
#   include <QEloquent/private/grammar_p.h>
#endif

namespace QEloquent {

class SQLiteGrammar final : public QtGrammar
{
public:
    SQLiteGrammar(const QSqlDriver *driver);

    bool hasFeature(GrammarFeature feature) const override;


#ifdef QELOQUENT_MIGRATIONS_SUPPORT
    QPair<ColumnType, NumberSign> primaryKeyType() const override;
    QString autoIncrementKeyword() const override;
    QString columnType(ColumnType type, int, int) const override;

    ColumnData::Constraints inlineConstraints() const override;
    ColumnData::Constraints namedConstraints() const override;
#endif

};

class SQLiteDriver final : public DefaultDriver
{
public:
    SQLiteDriver(const QString &connectionName)
        : DefaultDriver(connectionName, {.type = qtDrivers.constFirst()})
        , m_grammar(this)
    {}

    Grammar *grammar() const override
    { return &m_grammar; }

    mutable SQLiteGrammar m_grammar;

    static inline const QString driverType = "sqlite";
    static inline const QStringList qtDrivers = { "QSQLITE" };
};

} // namespace QEloquent

#endif // QELOQUENT_SQLITEDRIVER_P_H
