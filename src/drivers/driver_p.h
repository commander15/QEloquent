#ifndef QELOQUENT_DRIVER_P_H
#define QELOQUENT_DRIVER_P_H

#include "driver.h"

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
#   include <QEloquent/private/grammar_p.h>
#endif

#include <QSqlDatabase>

namespace QEloquent {

class DefaultDriver : public BasicDriver
{
public:
    struct DriverContainer { QString type; QSqlDriver *instance = nullptr; };

    DefaultDriver(const DriverContainer &driver)
        : m_driver{driver} {}

    ~DefaultDriver()
    {
        if (m_grammar)
            QSqlDatabase::removeDatabase(m_connectionName);
    }

    void init(const QString &connectionName) override
    {
        QSqlDatabase db;
        if (m_driver.instance == nullptr)
            db = QSqlDatabase::addDatabase(m_driver.type, connectionName);
        else
            db = QSqlDatabase::addDatabase(m_driver.instance, connectionName);

        m_connectionName = connectionName;
        m_grammar.reset(makeGrammar(db.driver()));
    }

    Grammar *grammar() const override final { return m_grammar.get(); }
    QSqlDatabase database() const override final { return QSqlDatabase::database(m_connectionName, false); }

protected:
    virtual Grammar *makeGrammar(QSqlDriver *driver) const { return new QtGrammar(driver); }

private:
    QString m_connectionName;
    DriverContainer m_driver;
    QScopedPointer<Grammar> m_grammar;
};

}

#endif // QELOQUENT_DRIVER_P_H
