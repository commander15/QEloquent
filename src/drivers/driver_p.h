#ifndef QELOQUENT_DRIVER_P_H
#define QELOQUENT_DRIVER_P_H

#include "driver.h"

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
#   include <QEloquent/private/grammar_p.h>
#endif

#include <QSqlDatabase>

namespace QEloquent {

class QtDatabase : public QSqlDatabase
{
public:
    QtDatabase() {}
    QtDatabase(const QString &type) : QSqlDatabase(type) {}
    QtDatabase(QSqlDriver *driver) : QSqlDatabase(driver) {}
};

class QtDriver : public Driver
{
public:
    struct DriverContainer { QString type; QSqlDriver *instance = nullptr; };

    QtDriver(const DriverContainer &driver);
    virtual ~QtDriver();

    void init(const QString &connectionName) override final;

    QVariant getOption(Option option) const override;
    bool setOption(Option option, const QVariant &val) override;

    bool isOpen() const override final;
    bool open() override final;
    void close() override final;

    bool beginTransaction() override final;
    bool commitTransaction() override final;
    bool rollbackTransaction() override final;

    QSqlQuery newQuery() const override final;

    QStringList tables(TableTypes types = Tables) const override final;
    QSqlIndex index(const QString &table, IndexType type) const override final;
    QSqlRecord record(const QString &table) const override final;

    QSqlError lastError() const override final;

    QEloquent::Result<QDateTime, Error> now() const override;

    bool isValid() const override;

    Grammar *grammar() const override final { return m_grammar.get(); }

    static bool setupDatabaseFromUrl(QSqlDatabase &db, const QUrl &url);

protected:
    virtual Grammar *makeGrammar(QSqlDriver *driver) const { return new QtGrammar(driver); }

    QtDatabase db;

private:
    QScopedPointer<Grammar> m_grammar;
};

}

#endif // QELOQUENT_DRIVER_P_H
