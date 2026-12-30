#ifndef QELOQUENT_GRAMMAR_P_H
#define QELOQUENT_GRAMMAR_P_H

#include "grammar.h"

#include <QEloquent/query_types.h>
#include <QEloquent/query.h>
#include <QEloquent/queryview.h>

#include <QSqlDriver>
#include <QSqlField>

namespace QEloquent {

class QtGrammar : public Grammar
{
public:
    QtGrammar(const QSqlDriver *driver) : m_driver(driver) {}
    virtual ~QtGrammar() = default;

    bool hasFeature(GrammarFeature) const override
    { return false; }

    QPair<ColumnType, NumberSign> primaryKeyType() const override
    { return { ColumnType::BigInteger, NumberSign::Unsigned }; }

    QString autoIncrementKeyword() const override
    { return QString(); }

protected:
    bool isIdentifierEscaped(const QString &identifier, IdentifierType type) const override
    { return m_driver->isIdentifierEscaped(identifier, convertIdentifier(type)); }

    QString escapeIdentifier(const QString &identifier, IdentifierType type) const override
    { return m_driver->escapeIdentifier(identifier, convertIdentifier(type)); }

    QString stripDelimiters(const QString &identifier, IdentifierType type) const override
    { return m_driver->stripDelimiters(identifier, convertIdentifier(type)); }

    QString formatVariantValue(const QVariant &value) const override
    {
        QSqlField field((QString()), value.metaType());
        field.setValue(value);
        return m_driver->formatValue(field, false);
    }

    static QSqlDriver::IdentifierType convertIdentifier(Grammar::IdentifierType t)
    {
        switch (t) {
        case Grammar::ColumnName:
            return QSqlDriver::FieldName;

        case Grammar::TableName:
        case Grammar::SchemaName:
            return QSqlDriver::TableName;
        }

        return QSqlDriver::FieldName;
    }

    const QSqlDriver *m_driver;
};

} // namespace QEloquent

#endif // QELOQUENT_GRAMMAR_P_H
