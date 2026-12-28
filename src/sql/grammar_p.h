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

    QString escapeIdentifier(const QString &identifier, IdentifierType type) const override
    {
        switch (type) {
        case Grammar::ColumnName:
            return m_driver->escapeIdentifier(identifier, QSqlDriver::FieldName);

        case Grammar::TableName:
        case Grammar::SchemaName:
            return m_driver->escapeIdentifier(identifier, QSqlDriver::TableName);
        }

        return QString();
    }

    QString formatValue(const QueryValue &value) const override
    {
        switch (value.type()) {
        case QueryValue::ColumnValue:
            return escapeIdentifier(value.column(), ColumnName);

        case QueryValue::VariantValue:
        {
            QSqlField field((QString()), QMetaType());
            return m_driver->formatValue(field, false);
        }

        case QueryValue::ExpressionValue:
            return value.expression();

        case QueryValue::SubQueryValue:
            return QueryView(value.query()).rawSql();

        case QueryValue::UnknownValue:
            return QString();
        }

        return QString();
    }

protected:
    const QSqlDriver *m_driver;
};

} // namespace QEloquent

#endif // QELOQUENT_GRAMMAR_P_H
