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

    DefaultDriver(const QString &connectionName, const DriverContainer &driver)
        : m_connectionName{connectionName}, m_driver{driver} {}

    ~DefaultDriver()
    {
        if (m_grammar)
            QSqlDatabase::removeDatabase(m_connectionName);
    }

    void init(const QString &connectionName) override
    {
        QSqlDatabase db;
        if (m_driver.instance == nullptr)
            db = QSqlDatabase::addDatabase(m_driver.type, m_connectionName);
        else
            db = QSqlDatabase::addDatabase(m_driver.instance, m_connectionName);
        m_grammar.reset(new QtGrammar(db.driver()));
    }

    Grammar *grammar() const override { return m_grammar.get(); }
    QSqlDatabase database() const override { return QSqlDatabase::database(m_connectionName, false); }

private:
    QString m_connectionName;
    DriverContainer m_driver;
    QScopedPointer<QtGrammar> m_grammar;
};

}

#endif // QELOQUENT_DRIVER_P_H
