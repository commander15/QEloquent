#include "query_types.h"

#include <QEloquent/query.h>
#include <QEloquent/queryview.h>

#include <QVariant>
#include <QRegularExpression>

namespace QEloquent {

QString logicalOperatorSymbol(LogicalOperator op)
{
    switch (op) {
    case LogicalOperator::AND:
        return QStringLiteral("AND");

    case LogicalOperator::OR:
        return QStringLiteral("OR");
    }

    return QString();
}

QString QueryColumn::fullName() const
{
    QStringList parts;

    auto construct = [&parts](const QString &p) { if (!p.isEmpty()) parts.append(p); };
    construct(schema);
    construct(table);
    construct(name);

    return parts.join('.');
}

QueryColumn QueryColumn::parse(const QString &str)
{
    QueryColumn result;

    const QString trimmed = str.trimmed();
    if (trimmed.isEmpty()) {
        return result;
    }

    QString target = trimmed;

    // Match trailing " <expr> AS <alias>" (case-insensitive), avoiding quoted identifiers.
    static const QRegularExpression aliasRegex(
        QStringLiteral(R"(^(.*?)\s+[Aa][Ss]\s+([A-Za-z_][A-Za-z0-9_]*|\"[^\"]+\"|`[^`]+`|\[[^\]]+\])\s*$)"),
        QRegularExpression::UseUnicodePropertiesOption
        );

    const QRegularExpressionMatch match = aliasRegex.match(trimmed);
    if (match.hasMatch()) {
        target = match.captured(1).trimmed();
        QString alias = match.captured(2).trimmed();

        // Strip matching outer quotes if present.
        if (alias.size() >= 2) {
            const QChar first = alias.front();
            const QChar last = alias.back();
            if ((first == QLatin1Char('"') && last == QLatin1Char('"')) ||
                (first == QLatin1Char('`') && last == QLatin1Char('`')) ||
                (first == QLatin1Char('[') && last == QLatin1Char(']'))) {
                alias = alias.mid(1, alias.size() - 2);
            }
        }
        result.alias = alias;
    }

    // Split dotted path into parts.
    const QStringList parts = target.split(QLatin1Char('.'), Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        return result;
    }

    if (parts.size() == 1) {
        result.name = parts.at(0).trimmed();
    } else if (parts.size() == 2) {
        result.table = parts.at(0).trimmed();
        result.name = parts.at(1).trimmed();
    } else {
        result.name = parts.last().trimmed();
        result.table = parts.at(parts.size() - 2).trimmed();

        QStringList schemaParts;
        schemaParts.reserve(parts.size() - 2);
        for (qsizetype i = 0; i < parts.size() - 2; ++i) {
            schemaParts << parts.at(i).trimmed();
        }
        result.schema = schemaParts.join(QLatin1Char('.'));
    }

    return result;
}

QueryOperator::QueryOperator() : m_op("=") {}
QueryOperator::QueryOperator(const char *op) : m_op(fixOperator(op, true)) {}
QueryOperator::QueryOperator(const QString &op) : m_op(fixOperator(op, false)) {}
QString QueryOperator::symbol() const { return m_op; }
QString QueryOperator::symbol(const QueryValue &o2) const
{
    if (o2.isNull())
        return (m_op == "<>" ? "IS NOT" : "IS");

    return m_op;
}

QString QueryOperator::fixOperator(const QString &op, bool strict) {
    static const QStringList operators = {
        // Comparison
        "=", "!=", "<>", "<", ">", "<=", ">=", "<=>",
        // Null checks
        "IS", "IS NOT", "IS DISTINCT FROM", "IS NOT DISTINCT FROM",
        // Pattern matching
        "LIKE", "NOT LIKE", "ILIKE", "NOT ILIKE",
        "SIMILAR TO", "NOT SIMILAR TO", "REGEXP", "NOT REGEXP", "~", "~*", "!~", "!~*",
        // Set & range
        "IN", "NOT IN", "BETWEEN", "NOT BETWEEN",
        // JSON / containment (PostgreSQL / MySQL)
        "@>", "<@", "?", "?|", "?&", "->", "->>", "#>", "#>>"
    };

    if (op.isEmpty() || (strict && !operators.contains(op.toUpper())))
        return "=";

    return op;
}

class QueryValueData : public QSharedData
{
public:
    QVariant variant;
    QList<QueryFilter> filters;
    QueryValue::ValueType type = QueryValue::NullValue;
};

QueryValue::QueryValue()
    : data(new QueryValueData())
{}

QueryValue::QueryValue(const QVariant &value)
    : data(new QueryValueData())
{
    data->variant = value;
    data->type = VariantValue;
}

QueryValue::QueryValue(const QString &expr, ValueType type)
    : data(new QueryValueData())
{
    data->variant = expr;
    data->type = type;
}

QueryValue::QueryValue(const QList<QueryFilter> &filters, ValueType type)
    : data(new QueryValueData())
{
    data->filters = filters;
    data->type = type;
}

QueryValue::QueryValue(const QueryValue &) = default;
QueryValue::QueryValue(QueryValue &&) = default;
QueryValue &QueryValue::operator=(const QueryValue &) = default;
QueryValue::~QueryValue() = default;

QueryValue &QueryValue::operator=(QueryValue &&) = default;

bool QueryValue::isNull() const
{
    switch (data->type) {
    case ColumnValue:
        return false;

    case VariantValue:
        return data->variant.isNull();

    case RawValue:
        return data->variant.toString().isEmpty() || data->variant.toString() == "NULL";

    case WhereValue:
    case HavingValue:
        return data->filters.isEmpty();

    case NullValue:
    case ExpressionValue:
    case UnknownValue:
        break;
    }

    return true;
}

QString QueryValue::column() const
{
    return (data->type == ColumnValue ? data->variant.toString() : QString());
}

QVariant QueryValue::variant() const
{
    return (data->type == VariantValue ? data->variant : QVariant());
}

QString QueryValue::raw() const
{
    return (data->type == RawValue ? data->variant.toString() : QString());
}

QString QueryValue::expression() const
{
    return (data->type == ExpressionValue ? data->variant.toString() : QString());
}

QList<QueryFilter> QueryValue::filters() const
{
    return data->filters;
}

QueryValue::ValueType QueryValue::type() const
{
    return data->type;
}

} // namespace QEloquent

using QEloquent::JoinType;
using QEloquent::LogicalOperator;
using QEloquent::QueryColumn;
using QEloquent::QueryFilter;
using QEloquent::QueryJoin;
using QEloquent::QueryOperator;
using QEloquent::QuerySort;
using QEloquent::QueryValue;

QDebug operator<<(QDebug debug, JoinType type)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "JoinType::";
    switch (type) {
    case JoinType::InnerJoin: return debug << "InnerJoin";
    case JoinType::LeftJoin:  return debug << "LeftJoin";
    case JoinType::RightJoin: return debug << "RightJoin";
    case JoinType::FullJoin:  return debug << "FullJoin";
    case JoinType::CrossJoin: return debug << "CrossJoin";
    }
    return debug << static_cast<int>(type);
}

QDebug operator<<(QDebug debug, LogicalOperator op)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "LogicalOperator::";
    switch (op) {
    case LogicalOperator::AND: return debug << "AND";
    case LogicalOperator::OR:  return debug << "OR";
    }
    return debug << static_cast<int>(op);
}

QDebug operator<<(QDebug debug, const QueryColumn &col)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "QueryColumn("
                    << "schema=" << col.schema
                    << ", table=" << col.table
                    << ", name=" << col.name
                    << ", alias=" << col.alias
                    << ", raw=" << col.raw
                    << ')';
    return debug;
}

QDebug operator<<(QDebug debug, const QueryOperator &op)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "QueryOperator(" << op.symbol() << ')';
    return debug;
}

QDebug operator<<(QDebug debug, const QueryFilter &filter)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "QueryFilter("
                    << "logic=" << filter.logicOp
                    << ", negated=" << filter.negated
                    << ", column=" << filter.column
                    << ", op=" << filter.op
                    << ", value=" << filter.value
                    << ')';
    return debug;
}

QDebug operator<<(QDebug debug, const QueryJoin &join)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "QueryJoin("
                    << "type=" << join.type
                    << ", table=" << join.table
                    << ", on=" << join.on
                    << ')';
    return debug;
}

QDebug operator<<(QDebug debug, const QuerySort &sort)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "QuerySort("
                    << "column=" << sort.column
                    << ", order=" << sort.order
                    << ')';
    return debug;
}

QDebug operator<<(QDebug debug, const QueryValue &value)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "QueryValue(";

    if (value.isNull()) {
        return debug << "null)";
    }

    switch (value.type()) {
    case QueryValue::ColumnValue:
        debug << "column=" << value.column();
        break;
    case QueryValue::VariantValue:
        debug << "value=" << value.variant();
        break;
    case QueryValue::ExpressionValue:
        debug << "expr=" << value.expression();
        break;
    case QueryValue::WhereValue:
        debug << "whereQuery=" << value.filters();
        break;
    case QueryValue::HavingValue:
        debug << "havingQuery=" << value.filters();
        break;
    case QueryValue::UnknownValue:
    default:
        debug << "unknown";
        break;
    }

    debug << ')';
    return debug;
}