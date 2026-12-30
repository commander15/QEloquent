#ifndef QELOQUENT_SQLITEDRIVER_P_H
#define QELOQUENT_SQLITEDRIVER_P_H

#include <QEloquent/private/driver_p.h>
#include <QEloquent/private/grammar_p.h>

namespace QEloquent {

class SQLiteDriver final : public QtDriver
{
public:
    SQLiteDriver() : QtDriver({.type = qtDrivers.constFirst()}) {}

    QEloquent::Result<QDateTime, Error> now() const override;

    Grammar *makeGrammar(QSqlDriver *driver) const override;

    static inline const QString driverType = "sqlite";
    static inline const QStringList qtDrivers = { "QSQLITE" };

    // Driver interface
public:
    bool setOption(Option option, const QVariant &val) override;
};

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

inline Grammar *SQLiteDriver::makeGrammar(QSqlDriver *driver) const
{ return new SQLiteGrammar(driver); }

} // namespace QEloquent

#endif // QELOQUENT_SQLITEDRIVER_P_H
