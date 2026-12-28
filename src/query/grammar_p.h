#ifndef QELOQUENT_GRAMMAR_P_H
#define QELOQUENT_GRAMMAR_P_H

#include "grammar.h"

#include <QSqlDriver>
#include <QSqlField>

namespace QEloquent {

class BasicGrammar : public Grammar
{
public:
    BasicGrammar(const QSqlDriver *driver) : m_driver(driver) {}
    virtual ~BasicGrammar() = default;

public:
    QString escapeIdentifier(const QString &identifier, IdentifierType type) const override
    { return m_driver->escapeIdentifier(identifier, type); }

    QString formatValue(const QueryValue &value) const override
    {
        QSqlField field((QString()), QMetaType());
        field.setValue(value);
        return m_driver->formatValue(field, false);
    }

protected:
    const QSqlDriver *m_driver;
};

} // namespace QEloquent

#endif // QELOQUENT_GRAMMAR_P_H
