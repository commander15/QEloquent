#include "query_types.h"

#include <QEloquent/query.h>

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
    result.raw = str;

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
    static const QStringList operators = { "=", "<", ">", "<=", ">=", "<>", "LIKE", "IN", "BETWEEN" };

    if (op.isEmpty() || (strict && !operators.contains(op.toUpper())))
        return "=";

    return op;
}

class QueryValueData : public QSharedData
{
public:
    QVariant variant;
    Query query;
    QueryValue::ValueType type = QueryValue::UnknownValue;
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
    data->type = ExpressionValue;
}

QueryValue::QueryValue(const Query &query)
    : data(new QueryValueData())
{
    data->query = query;
    data->type = SubQueryValue;
}

QueryValue::QueryValue(const QueryValue &) = default;
QueryValue::QueryValue(QueryValue &&) = default;
QueryValue &QueryValue::operator=(const QueryValue &) = default;
QueryValue::~QueryValue() = default;

QueryValue &QueryValue::operator=(QueryValue &&) = default;

bool QueryValue::isNull() const
{
    if (data->type == UnknownValue)
        return true;

    return (data->type == VariantValue && data->variant.isNull());
}

QString QueryValue::column() const
{
    return (data->type == ColumnValue ? data->variant.toString() : QString());
}

QVariant QueryValue::value() const
{
    return (data->type == VariantValue ? data->variant : QVariant());
}

QString QueryValue::expression() const
{
    return (data->type == ExpressionValue ? data->variant.toString() : QString());
}

Query QueryValue::query() const
{
    return data->query;
}

QueryValue::ValueType QueryValue::type() const
{
    return data->type;
}

} // namespace QEloquent
