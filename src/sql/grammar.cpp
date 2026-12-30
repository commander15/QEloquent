#include "grammar.h"
#include "grammar_p.h"

#include <QEloquent/queryview.h>
#include <QEloquent/query_types.h>
#include <QEloquent/query.h>
#include <QEloquent/datamap.h>
#include <QEloquent/tabledata.h>

namespace QEloquent {

Statement Grammar::selectStatement(QueryView query, bool withPlaceholders) const
{
    static const QString raw = QStringLiteral("SELECT %1 FROM %2");

    QStringList cols;
    const QList<QueryColumn> columns = query.columns();
    std::transform(columns.begin(), columns.end(), std::back_inserter(cols), [this](const QueryColumn &column) {
        return escapeColumnName(column, true);
    });

    Statement s;
    s.setQuery(raw.arg(cols.join(", "), escapeQualifiedIdentifier(query.tableName(), TableName)));

    for (const QueryJoin &join : query.joins())
        s.addClause(joinClause(join, withPlaceholders));

    s.addClause(whereClause(query.where(), withPlaceholders));
    s.addClause(groupByClause(query.goupBy()));
    s.addClause(orderByClause(query.orderBy()));
    s.addClause(havingClause(query.having(), withPlaceholders));
    s.addClause(limitClause(query.limit()));
    s.addClause(offsetClause(query.offset()));
    return s;
}

Statement Grammar::insertStatement(const DataMap &map, QueryView query, bool withPlaceholders) const
{
    static const QString raw = QStringLiteral("INSERT INTO %3 (%1) VALUES (%2)");

    QStringList columns;
    QStringList values;
    QVariantList bindings;

    const DataMap filtered = (query.hasColumns() ? filterMap(map, query.columns()) : map);
    for (const auto &entry : filtered) {
        columns.append(escapeQualifiedIdentifier(entry.first, ColumnName));
        values.append(formatValue(QueryValue(entry.second), withPlaceholders ? &bindings : nullptr));
    }

    Statement s;
    s.setQuery(raw.arg(columns.join(", "), values.join(", "), escapeQualifiedIdentifier(query.tableName(), TableName)));
    s.setBindings(bindings);
    return s;
}

Statement Grammar::updateStatement(const DataMap &map, QueryView query, bool withPlaceholders) const
{
    static const QString raw = QStringLiteral("UPDATE %2 SET %1");

    QStringList sets;
    QVariantList bindings;

    const DataMap filtered = (query.hasColumns() ? filterMap(map, query.columns()) : map);
    for (const auto &entry : filtered) {
        const QString col = escapeQualifiedIdentifier(entry.first, ColumnName);
        const QString val = formatValue(QueryValue(entry.second), withPlaceholders ? &bindings : nullptr);
        sets.append(col + " = " + val);
    }

    Statement s;
    s.setQuery(raw.arg(sets.join(", "), escapeQualifiedIdentifier(query.tableName(), TableName)));
    s.setBindings(bindings);
    s.addClause(whereClause(query.where(), withPlaceholders));
    return s;
}

Statement Grammar::deleteStatement(QueryView query, bool withPlaceholders) const
{
    static const QString raw = QStringLiteral("DELETE FROM %1");

    Statement s;
    s.setQuery(raw.arg(escapeQualifiedIdentifier(query.tableName(), TableName)));
    s.addClause(whereClause(query.where(), withPlaceholders));
    return s;
}

Clause Grammar::joinClause(const QueryJoin &join, bool withPlaceholders) const
{
    const QString escapedTable = escapeQualifiedIdentifier(join.table, TableName);

    if (join.type == JoinType::CrossJoin)
        return Clause(QStringLiteral("CROSS JOIN"), escapedTable);

    static const QString joinBase = QStringLiteral("%1 ON %2");
    static const QHash<JoinType, QString> types = {
        { JoinType::InnerJoin, "INNER" },
        { JoinType::LeftJoin, "LEFT" },
        { JoinType::RightJoin, "RIGHT" },
        { JoinType::FullJoin, "FULL" },
    };

    QStringList filters;
    QVariantList bindings;

    bool first = true;
    for (const QueryFilter &f : join.on) {
        static const QString filterBase = QStringLiteral("%2 %1 %3");

        const QString filter = filterBase.arg(
            f.op.symbol(f.value),
            escapeColumnName(f.column, false),
            formatValue(f.value, withPlaceholders ? &bindings : nullptr));

        if (first) {
            filters.append(filter);
            first = false;
        } else {
            filters.append(logicalOperatorSymbol(f.logicOp) + ' ' + filter);
        }
    }

    Clause clause(types[join.type] + " JOIN", joinBase.arg(escapedTable, filters.join(" ")));
    clause.setBindings(bindings);
    return clause;
}

Clause Grammar::whereClause(const QList<QueryFilter> &filters, bool withPlaceholders) const
{
    return filterClause(QStringLiteral("WHERE"), filters, withPlaceholders);
}

Clause Grammar::groupByClause(const QStringList &columns) const
{
    if (columns.isEmpty())
        return Clause();

    QStringList cols = columns;
    for (QString &col : cols)
        col = escapeIdentifier(col, ColumnName);

    return Clause("GROUP BY", cols.join(", "));
}

Clause Grammar::havingClause(const QList<QueryFilter> &filters, bool withPlaceholders) const
{
    return filterClause(QStringLiteral("HAVING"), filters, withPlaceholders);
}

Clause Grammar::orderByClause(const QList<QuerySort> &orders) const
{
    if (orders.isEmpty())
        return Clause();

    QStringList exprs;
    std::transform(orders.begin(), orders.end(), std::back_inserter(exprs), [this](const QuerySort &sort) {
        return escapeIdentifier(sort.column, ColumnName) + QChar(' ') + (sort.order == Qt::AscendingOrder ? "ASC" : "DESC");
    });

    return Clause("ORDER BY", exprs.join(", "));
}

Clause Grammar::limitClause(int limit) const
{
    if (limit <= 0)
        return Clause();
    return Clause("LIMIT", QString::number(limit));
}

Clause Grammar::offsetClause(int offset) const
{
    if (offset <= 0)
        return Clause();
    return Clause("OFFSET", QString::number(offset));
}

ColumnData::Constraints Grammar::inlineConstraints() const
{
    return ColumnData::Default | ColumnData::NotNull;
}

ColumnData::Constraints Grammar::namedConstraints() const
{
    return ColumnData::PrimaryKey | ColumnData::Unique | ColumnData::Check | ColumnData::ForeignKey;
}

QList<Statement> Grammar::createTableStatements(const TableBlueprint &blueprint) const
{
    const TableData &table = blueprint.table();
    QList<Statement> statements;

    {
        QStringList fields;
        QStringList constraints;

        // We create columns
        const QList<ColumnData> columns = table.columns();
        for (const ColumnData &column : columns) {
            fields.append(columnDefinition(column, true));

            static const ColumnData::Constraints outOfLineConstraints = namedConstraints();
            constraints.append(constraintsDefinitions(column, outOfLineConstraints, true));
        }

        const QString main = QStringLiteral("CREATE TABLE %1 (%2)")
                                 .arg(escapeIdentifier(table.tableName(), TableName), (fields + constraints).join(", "));
        statements.append(main);
    }

    // We create indexes for the table
    const QList<QPair<QString, QStringList>> indexes = table.indexes();
    for (const QPair<QString, QStringList> &index : indexes) {
        const QList<Statement> indexCreation = createIndexStatements(index.first, index.second, table.tableName(), false);
        statements.append(indexCreation);
    }

    return statements;
}

QList<Statement> Grammar::alterTableStatements(const TableBlueprint &blueprint) const
{
    const TableData &table = blueprint.table();
    QList<Statement> statements;

    // ...

    return statements;
}

QList<Statement> Grammar::renameTableStatements(const QString &from, const QString &to) const
{
    return {
        QStringLiteral("ALTER TABLE %1 RENAME TO %2")
        .arg(escapeIdentifier(from, TableName), escapeIdentifier(to, TableName))
    };
}

QList<Statement> Grammar::dropTableStatements(const QString &table, bool ifExists) const
{
    if (ifExists)
        return { QStringLiteral("DROP TABLE IF EXISTS %1").arg(escapeIdentifier(table, TableName)) };
    else
        return { QStringLiteral("DROP TABLE %1").arg(escapeIdentifier(table, TableName)) };
}

QList<Statement> Grammar::addColumnStatements(const ColumnData &column) const
{
    const QString main = QStringLiteral("ALTER TABLE %1 ADD COLUMN %2")
                             .arg(escapeIdentifier(column.tableName(), TableName), columnDefinition(column, hasFeature(FullAlterColumnDefinitionSupport)));

    return {main};
}

QList<Statement> Grammar::renameColumnStatements(const QString &from, const QString &to, const QString &table) const
{
    return {
        QStringLiteral("ALTER TABLE %1 RENAME %2 TO %3")
        .arg(escapeIdentifier(table, TableName),
             escapeIdentifier(from, ColumnName),
             escapeIdentifier(to, ColumnName))
    };
}

QList<Statement> Grammar::dropColumnStatements(const QString &column, const QString &table) const
{
    return {
        QStringLiteral("ALTER TABLE %1 DROP COLUMN %2")
        .arg(escapeIdentifier(table, TableName),
             escapeIdentifier(column, ColumnName))
    };
}

QList<Statement> Grammar::createIndexStatements(const QString &index, const QStringList &columns, const QString &table, bool unique) const
{
    QStringList fields;
    std::transform(columns.begin(), columns.end(), std::back_inserter(fields), [this](const QString &column) {
        return escapeIdentifier(column, ColumnName);
    });

    if (unique) {
        return {
            QStringLiteral("CREATE UNIQUE INDEX %1 ON %2(%3)")
            .arg(index, escapeIdentifier(table, TableName), fields.join(", "))
        };
    }

    return {
        QStringLiteral("CREATE INDEX %1 ON %2(%3)")
        .arg(index, escapeIdentifier(table, TableName), fields.join(", "))
    };
}

QList<Statement> Grammar::dropIndexStatements(const QString &index, const QString &table) const
{
    return { QStringLiteral("DROP INDEX %1").arg(index) };
}

QString Grammar::columnDefinition(const ColumnData &column, bool full) const
{
    QString type;
    switch (column.columnType()) {
    case ColumnType::Raw:
        return column.rawDefinition();

    case ColumnType::Float:
    case ColumnType::Double:
    case ColumnType::Decimal:
        type = columnType(column.columnType(), column.length(), column.decimalPlaces());
        break;

    case ColumnType::Char:
    case ColumnType::String:
        type = columnType(column.columnType(), column.length(), -1);
        break;

    default:
        type = columnType(column.columnType(), -1, -1);
        break;
    }

    if (hasFeature(NumberSignSupport) && column.numberSign() == NumberSign::Unsigned) {
        switch (column.columnType()) {
        case ColumnData::Integer:
        case ColumnData::BigInteger:
        case ColumnData::SmallInteger:
        case ColumnData::TinyInteger:
        case ColumnData::Float:
        case ColumnData::Double:
        case ColumnData::Decimal:
            type.prepend(QStringLiteral("UNSIGNED "));
            break;

        default:
            break;
        }
    }

    QStringList constraints;
    if (full) {
        constraints.append(constraintsDefinitions(column, inlineConstraints(), false));
    }

    const QString columnName = escapeIdentifier(column.columnName(), ColumnName);
    return columnName + ' ' + type + (constraints.isEmpty() ? "" : ' ' + constraints.join(' '));
}

QString Grammar::columnType(ColumnType type, int length, int precision) const
{
    switch (type) {
    case ColumnType::Boolean:
        return QStringLiteral("BOOLEAN");

    case ColumnType::Integer:
        return "INTEGER";

    case ColumnType::BigInteger:
        return "BIGINT";

    case ColumnType::SmallInteger:
        return "SMALLINT";

    case ColumnType::TinyInteger:
        return "TINYINT";

    case ColumnType::Float:
        return "FLOAT";

    case ColumnType::Double:
        return "DOUBLE";

    case ColumnType::Decimal:
        return QStringLiteral("DECIMAL(%1, %2)").arg(length).arg(precision);

    case ColumnType::Char:
        return QStringLiteral("CHAR(%1)").arg(length);

    case ColumnType::String:
        return QStringLiteral("VARCHAR(%1)").arg(length);

    case ColumnType::Text:
        return "TEXT";

    case ColumnType::MediumText:
        return "MEDIUMTEXT";

    case ColumnType::LongText:
        return "LONGTEXT";

    case ColumnType::Date:
        return "DATE";

    case ColumnType::Time:
        return "TIME";

    case ColumnType::DateTime:
        return "DATETIME";

    case ColumnType::Timestamp:
        return "TIMESTAMP";

    case ColumnType::Binary:
        return "BLOB";

    case ColumnType::Json:
        return "JSON";

    case ColumnType::Raw:
        QString();
    }

    return QString();
}

QStringList Grammar::constraintsDefinitions(const ColumnData &column, ColumnData::Constraints supported, bool named) const
{
    auto canProcess = [&column, &supported](ColumnData::ConstraintFlag flag) {
        return (supported.testFlag(flag) && column.hasConstraint(flag));
    };

    QStringList constraints;

    // ── PRIMARY KEY ───────────────────────────────────────────────────────
    if (canProcess(ColumnData::PrimaryKey)) {
        if (named) {
            QString pkDef = QStringLiteral("CONSTRAINT pk_%1 PRIMARY KEY(%2%3)")
            .arg(column.tableName(),
                 escapeIdentifier(column.columnName(), ColumnName),
                 column.hasConstraint(ColumnData::AutoIncrement)
                     ? ' ' + autoIncrementKeyword() : QString());
            constraints.append(pkDef);
        } else {
            constraints.append("PRIMARY KEY" + (column.hasConstraint(ColumnData::AutoIncrement) ? ' ' + autoIncrementKeyword() : ""));
        }
    }

    // ── UNIQUE ─────────────────────────────────────────────────────────────
    if (canProcess(ColumnData::Unique)) {
        if (named) {
            QString uniqueDef = QStringLiteral("CONSTRAINT un_%1_%2 UNIQUE(%3)")
            .arg(column.tableName(), column.columnName(),
                 escapeIdentifier(column.columnName(), ColumnName));
            constraints.append(uniqueDef);
        } else {
            constraints.append("UNIQUE");
        }
    }

    // ── DEFAULT ─────────────────────────────────────────────────────────────
    if (canProcess(ColumnData::Default) && !named) {
        constraints.append("DEFAULT " + column.defaultExpression(this));
    }

    // ── NOT NULL ─────────────────────────────────────────────────────────────
    if (canProcess(ColumnData::NotNull) && !named) {
        constraints.append("NOT NULL");
    }

    // ── CHECK ──────────────────────────────────────────────────────────────
    if (canProcess(ColumnData::Check)) {
        QString checkExpr = column.checks(this).join(" AND ");

        if (named) {
            QString checkDef = QStringLiteral("CONSTRAINT ck_%1_%2 CHECK(%3)")
            .arg(column.tableName(),
                 column.columnName(),
                 checkExpr);
            constraints.append(checkDef);
        } else {
            constraints.append("CHECK (" + checkExpr + ')');
        }
    }

    // ── FOREIGN KEY ────────────────────────────────────────────────────────
    if (canProcess(ColumnData::ForeignKey)) {
        static const auto actionText = [](ColumnData::ForeignKeyAction action) -> QString {
            switch (action) {
            case ColumnData::ForeignKeyAction::NoAction:   return QStringLiteral("NO ACTION");
            case ColumnData::ForeignKeyAction::Restrict:   return QStringLiteral("RESTRICT");
            case ColumnData::ForeignKeyAction::Cascade:    return QStringLiteral("CASCADE");
            case ColumnData::ForeignKeyAction::SetNull:    return QStringLiteral("SET NULL");
            case ColumnData::ForeignKeyAction::SetDefault: return QStringLiteral("SET DEFAULT");
            default:                                       return QStringLiteral("NO ACTION");
            }
        };

        QStringList escapedRefCols = column.refColumns();
        std::transform(escapedRefCols.begin(), escapedRefCols.end(), escapedRefCols.begin(),
                       [this](const QString &f) { return escapeIdentifier(f, ColumnName); });

        QString fkDef = QStringLiteral("FOREIGN KEY(%1) REFERENCES %2(%3)"
                                       " ON UPDATE %4 ON DELETE %5")
                            .arg(escapeIdentifier(column.columnName(), ColumnName),
                                 escapeIdentifier(column.refTable(), TableName),
                                 escapedRefCols.join(", "),
                                 actionText(column.onUpdate()),
                                 actionText(column.onDelete()));

        if (named) {
            QString name = QStringLiteral("fk_%1_%2")
            .arg(column.tableName(), column.columnName());
            constraints.append(QStringLiteral("CONSTRAINT %1 %2").arg(name, fkDef));
        } else {
            constraints.append(fkDef);
        }
    }

    return constraints;
}

QString Grammar::escapeQualifiedIdentifier(const QString &identifier, IdentifierType type) const
{
    if (identifier.isEmpty()) {
        return {};
    }

    const QStringList parts = identifier.split(QLatin1Char('.'), Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        return {};
    }

    if (parts.size() == 1) {
        const QString &part = parts.first();
        if (part == QLatin1String("*")) {
            return part;
        }
        return escapeIdentifier(part, type);
    }

    QStringList escaped;
    escaped.reserve(parts.size());

    for (qsizetype i = 0; i < parts.size(); ++i) {
        const QString &part = parts.at(i);

        if (part == QLatin1String("*")) {
            escaped.append(part);
            continue;
        }

        const bool isLeaf = (i == parts.size() - 1);
        IdentifierType partType;

        if (isLeaf) {
            partType = type;
        } else if (type == IdentifierType::TableName && i == parts.size() - 2) {
            // e.g. db.schema.table -> schema before table
            partType = IdentifierType::SchemaName;
        } else {
            partType = IdentifierType::SchemaName;
        }

        escaped.append(escapeIdentifier(part, partType));
    }

    return escaped.join(QLatin1Char('.'));
}

QString Grammar::formatValue(const QueryValue &value, QVariantList *bindings) const
{
    using FormatCallback = QString (*)(QVariant &, QVariantList *, const Grammar *);

    static const FormatCallback formatPair = [](QVariant &v, QVariantList *bindings, const Grammar *g) -> QString {
        auto pair = v.value<QPair<QVariant, QVariant>>();
        if (bindings == nullptr) {
            const QString first = g->formatVariantValue(pair.first);
            const QString second = g->formatVariantValue(pair.second);
            return first + " AND " + second;
        } else {
            bindings->append(pair.first);
            bindings->append(pair.second);
            return QStringLiteral("? AND ?");
        }
    };

    static const FormatCallback formatList = [](QVariant &v, QVariantList *bindings, const Grammar *g) {
        const QVariantList list = v.toList();
        if (list.isEmpty()) return '(' + g->formatVariantValue(QVariant()) + ')';

        QStringList formatted;

        if (bindings == nullptr) {
            for (const QVariant &v : list)
                formatted.append(g->formatVariantValue(v));
        } else {
            formatted.fill("?", list.size());
            bindings->append(list);
        }

        return '(' + formatted.join(", ") + ')';
    };

    static const QHash<QMetaType, FormatCallback> knownMetaTypes = {
        { QMetaType::fromType<QPair<QVariant, QVariant>>(), formatPair },
        { QMetaType::fromType<QStringList>(), formatList },
        { QMetaType::fromType<QVariantList>(), formatList },
    };

    switch (value.type()) {
    case QueryValue::ColumnValue:
        return escapeQualifiedIdentifier(value.column(), ColumnName);

    case QueryValue::VariantValue:{
        QVariant val = value.variant();
        QMetaType type = val.metaType();

        if (knownMetaTypes.contains(type)) {
            return knownMetaTypes[type](val, bindings, this);
        } else if (bindings == nullptr) {
            return formatVariantValue(val);
        } else {
            bindings->append(val);
            return "?";
        }
    }

    case QueryValue::RawValue:
        return value.raw();

    case QueryValue::NullValue:
        return QStringLiteral("NULL");

    case QueryValue::ExpressionValue:
        return value.expression();

    case QueryValue::WhereValue:
    case QueryValue::HavingValue:
    case QueryValue::UnknownValue:
        return QString();
    }

    return QString();
}

Grammar *Grammar::fromQtDriver(const QSqlDriver *driver)
{
    return new QtGrammar(driver);
}

QString Grammar::escapeColumnName(const QueryColumn &column, bool withAlias) const
{
    QStringList parts;

    if (column.raw.isEmpty()) {
        auto escape = [&parts, this](const QString &p, IdentifierType type) {
            if (p.isEmpty())
                return;

            parts.append(escapeQualifiedIdentifier(p, type));
        };

        escape(column.schema, SchemaName);
        escape(column.table, TableName);
        escape(column.name, ColumnName);
    } else {
        parts.append(column.raw);
    }

    if (withAlias && !column.alias.isEmpty())
        return parts.join('.') + " AS " + escapeIdentifier(column.alias, ColumnName);

    return parts.join('.');
}

QString Grammar::tableName(const QString &fullName) const
{
    if (!fullName.contains('.'))
        return escapeIdentifier(fullName, TableName);

    QStringList parts = fullName.split('.');
    for (int i(0); i < parts.size() - 1; ++i)
        parts[i] = escapeIdentifier(parts[i], SchemaName);
    parts.last() = escapeIdentifier(parts.constLast(), TableName);

    return parts.join('.');
}

DataMap Grammar::filterMap(const DataMap &map, const QList<QueryColumn> &columns)
{
    if (columns.isEmpty())
        return map;

    DataMap filtered;
    for (const QueryColumn &col : columns) {
        if (map.contains(col.name))
            filtered.insert(col.name, map.value(col.name));
    }
    return filtered;
}

Clause Grammar::filterClause(const QString &type, const QList<QueryFilter> &filters, bool withPlaceholders) const
{
    if (filters.isEmpty())
        return Clause();

    QStringList parts;
    QVariantList bindings;

    bool first = true;
    for (const QueryFilter &f : filters) {
        if (first)
            first = false;
        else
            parts.append(logicalOperatorSymbol(f.logicOp));

        if (f.negated)
            parts.append("NOT");

        switch (f.value.type()) {
        case QueryValue::ColumnValue:
        case QueryValue::VariantValue:
        case QueryValue::RawValue:
        {
            QStringList expr;
            expr.append(escapeColumnName(f.column, false));
            expr.append(f.op.symbol(f.value));
            expr.append(formatValue(f.value, withPlaceholders ? &bindings : nullptr));
            parts.append(expr.join(' '));
            break;
        }

        case QueryValue::NullValue:
        {
            QStringList expr;
            expr.append(escapeColumnName(f.column, false));
            expr.append("IS NULL");
            parts.append(expr.join(' '));
            break;
        }

        case QueryValue::ExpressionValue:
            parts.append(f.value.expression());
            break;

        case QueryValue::WhereValue:
        {
            const Clause subClause = filterClause("WHERE", f.value.filters(), withPlaceholders);
            if (subClause.isEnclosed())
                parts.append(subClause.expression());
            else
                parts.append('(' + subClause.expression() + ')');
            bindings.append(subClause.bindings());
            break;
        }

        case QueryValue::HavingValue:
        {
            const Clause subClause = filterClause("HAVING", f.value.filters(), withPlaceholders);
            if (subClause.isEnclosed())
                parts.append(subClause.expression());
            else
                parts.append('(' + subClause.expression() + ')');
            bindings.append(subClause.bindings());
            break;
        }

        case QueryValue::UnknownValue:
            break;
        }
    }

    Clause clause(type.toUpper(), parts.join(" "));
    clause.setBindings(bindings);
    return clause;
}

} // namespace QEloquent
