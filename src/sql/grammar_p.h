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
    QtGrammar(const QSqlDriver *driver) : sql(driver) {}
    virtual ~QtGrammar() = default;

    bool hasFeature(GrammarFeature) const override
    { return false; }

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
    QPair<ColumnType, NumberSign> primaryKeyType() const override
    { return { ColumnType::BigInteger, NumberSign::Unsigned }; }

    QString autoIncrementKeyword() const override
    { return QString(); }
#endif

protected:
    bool isIdentifierEscaped(const QString &identifier, IdentifierType type) const override
    { return sql->isIdentifierEscaped(identifier, convertIdentifier(type)); }

    QString escapeIdentifier(const QString &identifier, IdentifierType type) const override
    { return sql->escapeIdentifier(identifier, convertIdentifier(type)); }

    QString stripDelimiters(const QString &identifier, IdentifierType type) const override
    { return sql->stripDelimiters(identifier, convertIdentifier(type)); }

    QString formatVariantValue(const QVariant &value) const override
    {
        QSqlField field((QString()), value.metaType());
        field.setValue(value);
        return sql->formatValue(field, false);
    }

    static QSqlDriver::IdentifierType convertIdentifier(Grammar::IdentifierType t)
    {
        switch (t) {
        case Grammar::ColumnName:
            return QSqlDriver::FieldName;

        case Grammar::TableName:
        case Grammar::SchemaName:
        default:
            return QSqlDriver::TableName;
        }
    }

    const QSqlDriver *sql;
};

} // namespace QEloquent

#endif // QELOQUENT_GRAMMAR_P_H
