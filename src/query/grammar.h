#ifndef QELOQUENT_GRAMMAR_H
#define QELOQUENT_GRAMMAR_H

#include <QEloquent/global.h>
#ifdef QELOQUENT_MIGRATIONS_SUPPORT
#   include <QEloquent/columndata.h>
#endif

#include <QString>
#include <QVariantList>

class QSqlDriver;

namespace QEloquent {

class QueryView;
class QueryValue;
class QueryJoin;
class QueryFilter;

class StatementData : public QSharedData
{
public:
    QString query;
    QVariantList bindings;
};

class QELOQUENT_EXPORT Statement {
public:
    QString query() const;
    QVariantList binding() const;

private:
    QSharedDataPointer<StatementData> d;
};

class QELOQUENT_EXPORT Statements : public QList<Statement>
{
public:
    QString query() const;
    QVariantList binding() const;
};

using Clause = Statement;
using Clauses = Statements;

class QELOQUENT_EXPORT Grammar
{
public:
    enum GrammarFeature {
        NumberSignSupport,
        FullAlterColumnDefinitionSupport,
    };

    Q_DECLARE_FLAGS(GrammarFeatures, GrammarFeature);

    enum IdentifierType {
        FieldName,
        TableName
    };

    virtual ~Grammar() = default;

    virtual bool hasFeature(GrammarFeature feature) const = 0;

    virtual Statement selectStatement(const QueryView &query) const;
    virtual Statement insertStatement(const QueryView &query) const;
    virtual Statement updateStatement(const QueryView &query) const;
    virtual Statement deleteStatement(const QueryView &query) const;

    virtual Clause joinClause(const QueryJoin &join) const;
    virtual Clause whereClause(const QList<QueryFilter> &filters) const;
    virtual Clause groupByClause(const QString &column) const;
    virtual Clause havingClause(const QList<QueryFilter> &filters) const;
    virtual Clause orderByClause(const QString &column, Qt::SortOrder sort) const;
    virtual Clause limitClause(int limit) const;
    virtual Clause offsetClause(int offset) const;

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
    using ColumnType = ColumnData::ColumnType;
    using NumberSign = ColumnData::NumberSign;

    virtual QPair<ColumnType, NumberSign> primaryKeyType() const = 0;
    virtual QString autoIncrementKeyword() const = 0;
    virtual ColumnData::Constraints inlineConstraints() const;
    virtual ColumnData::Constraints namedConstraints() const;

    virtual Statements createTableStatements(const TableBlueprint &blueprint) const;
    virtual Statements alterTableStatements(const TableBlueprint &blueprint) const;
    virtual Statements renameTableStatements(const QString &from, const QString &to) const;
    virtual Statements dropTableStatements(const QString &table, bool ifExists) const;

    QString columnDefinition(const ColumnData &column, bool full) const;
    virtual QString columnType(ColumnType type, int length = -1, int precision = -1) const;

    QStringList constraintsDefinitions(const ColumnData &column, ColumnData::Constraints supported, bool named) const;

    virtual QStringList addColumnStatements(const ColumnData &column) const;
    virtual QStringList renameColumnStatements(const QString &from, const QString &to, const QString &table) const;
    virtual QStringList dropColumnStatements(const QString &column, const QString &table) const;

    virtual QStringList createIndexStatements(const QString &index, const QStringList &columns, const QString &table, bool unique) const;
    virtual QStringList dropIndexStatements(const QString &index, const QString &table) const;
#endif

    virtual QString escapeIdentifier(const QString &identifier, IdentifierType type) const = 0;
    virtual QString formatValue(const QueryValue &value) const = 0;

    static Grammar *fromQtDriver(const QSqlDriver *driver);
};

} // namespace QEloquent

#endif // QELOQUENT_GRAMMAR_H
