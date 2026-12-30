#ifndef QELOQUENT_GRAMMAR_H
#define QELOQUENT_GRAMMAR_H

#include <QEloquent/global.h>
#include <QEloquent/statement.h>
#ifdef QELOQUENT_MIGRATIONS_SUPPORT
#   include <QEloquent/columndata.h>
#endif

#include <QString>
#include <QVariantList>

class QSqlDriver;

namespace QEloquent {

class QueryView;
class QueryColumn;
class QueryValue;
class QueryJoin;
class QueryFilter;
class QuerySort;

class QELOQUENT_EXPORT Grammar
{
public:
    enum GrammarFeature {
        NumberSignSupport,
        FullAlterColumnDefinitionSupport,
    };

    Q_DECLARE_FLAGS(GrammarFeatures, GrammarFeature);

    enum IdentifierType {
        ColumnName,
        TableName,
        SchemaName
    };

    virtual ~Grammar() = default;

    virtual bool hasFeature(GrammarFeature feature) const = 0;

    virtual Statement selectStatement(QueryView query, bool withPlaceholders) const;
    virtual Statement insertStatement(const DataMap &map, QueryView query, bool withPlaceholders) const;
    virtual Statement updateStatement(const DataMap &map, QueryView query, bool withPlaceholders) const;
    virtual Statement deleteStatement(QueryView query, bool withPlaceholders) const;

    virtual Clause joinClause(const QueryJoin &join, bool withPlaceholders) const;
    virtual Clause whereClause(const QList<QueryFilter> &filters, bool withPlaceholders) const;
    virtual Clause groupByClause(const QStringList &columns) const;
    virtual Clause havingClause(const QList<QueryFilter> &filters, bool withPlaceholders) const;
    virtual Clause orderByClause(const QList<QuerySort> &orders) const;
    virtual Clause limitClause(int limit) const;
    virtual Clause offsetClause(int offset) const;

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
    using ColumnType = ColumnData::ColumnType;
    using NumberSign = ColumnData::NumberSign;

    virtual QPair<ColumnType, NumberSign> primaryKeyType() const = 0;
    virtual QString autoIncrementKeyword() const = 0;
    virtual ColumnData::Constraints inlineConstraints() const;
    virtual ColumnData::Constraints namedConstraints() const;

    virtual QList<Statement> createTableStatements(const TableBlueprint &blueprint) const;
    virtual QList<Statement> alterTableStatements(const TableBlueprint &blueprint) const;
    virtual QList<Statement> renameTableStatements(const QString &from, const QString &to) const;
    virtual QList<Statement> dropTableStatements(const QString &table, bool ifExists) const;

    virtual QList<Statement> addColumnStatements(const ColumnData &column) const;
    virtual QList<Statement> renameColumnStatements(const QString &from, const QString &to, const QString &table) const;
    virtual QList<Statement> dropColumnStatements(const QString &column, const QString &table) const;

    virtual QList<Statement> createIndexStatements(const QString &index, const QStringList &columns, const QString &table, bool unique) const;
    virtual QList<Statement> dropIndexStatements(const QString &index, const QString &table) const;

    QString columnDefinition(const ColumnData &column, bool full) const;
    virtual QString columnType(ColumnType type, int length = -1, int precision = -1) const;
    QStringList constraintsDefinitions(const ColumnData &column, ColumnData::Constraints supported, bool named) const;
#endif

    QString escapeQualifiedIdentifier(const QString &identifier, IdentifierType type) const;
    QString formatValue(const QueryValue &value, QVariantList *bindings = nullptr) const;

    static Grammar *fromQtDriver(const QSqlDriver *driver);

protected:
    QString escapeColumnName(const QueryColumn &column, bool withAlias) const;
    QString tableName(const QString &fullName) const;

    virtual bool isIdentifierEscaped(const QString &identifier, IdentifierType type) const = 0;
    virtual QString escapeIdentifier(const QString &identifier, IdentifierType type) const = 0;
    virtual QString stripDelimiters(const QString &identifier, IdentifierType type) const = 0;

    virtual QString formatVariantValue(const QVariant &value) const = 0;

    static DataMap filterMap(const DataMap &map, const QList<QueryColumn> &columns);

private:
    Clause filterClause(const QString &type, const QList<QueryFilter> &filters, bool withPlaceholders) const;
};

} // namespace QEloquent

#endif // QELOQUENT_GRAMMAR_H
