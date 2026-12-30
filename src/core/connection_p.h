#ifndef QELOQUENT_CONNECTION_P_H
#define QELOQUENT_CONNECTION_P_H

#include <QEloquent/driver.h>
#include <QEloquent/grammar.h>

#include <QSqlQuery>
#include <QSqlIndex>
#include <QSqlRecord>
#include <QDateTime>

namespace QEloquent {

class DummyDriver final : public Driver
{
public:
    void init(const QString &) override {}
    QVariant getOption(Option) const override { return QVariant(); }
    bool setOption(Option, const QVariant &) override { return false; }
    bool isOpen() const override { return false; }
    bool open() override { return false; }
    void close() override {}
    bool beginTransaction() override { return false; }
    bool commitTransaction() override { return false; }
    bool rollbackTransaction() override { return false; }
    QSqlQuery newQuery() const override { return QSqlQuery(); }
    QEloquent::Result<QDateTime, Error> now() const override { return QDateTime::currentDateTimeUtc(); }
    QStringList tables(TableTypes) const override { return QStringList(); }
    QSqlIndex index(const QString &, IndexType) const override { return QSqlIndex(); }
    QSqlRecord record(const QString &) const override { return QSqlRecord(); }
    QSqlError lastError() const override { return QSqlError(); }
    Grammar *grammar() const override;
    bool isValid() const override { return false; }
};

class DummyGrammar final : public Grammar
{
public:
    bool hasFeature(GrammarFeature) const override { return false; }

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
    QPair<ColumnType, NumberSign> primaryKeyType() const override { return { ColumnData::BigInteger, ColumnData::Unsigned }; }
    QString autoIncrementKeyword() const override { return QString(); }
#endif // QELOQUENT_MIGRATIONS_SUPPORT

protected:
    bool isIdentifierEscaped(const QString &, IdentifierType) const override { return true; }
    QString escapeIdentifier(const QString &identifier, IdentifierType) const override { return identifier; }
    QString stripDelimiters(const QString &identifier, IdentifierType) const override { return identifier; }
    QString formatVariantValue(const QVariant &value) const override { return value.toString(); }
};

inline Grammar *DummyDriver::grammar() const
{ static DummyGrammar grammar; return &grammar; }

} // namespace QEloquent

#endif // CONNECTION_P_H
