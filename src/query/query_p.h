#ifndef QELOQUENT_QUERY_P_H
#define QELOQUENT_QUERY_P_H

#include "query.h"

#include <QEloquent/connection.h>
#include <QEloquent/driver.h>

#include <QStringList>
#include <QVariant>

namespace QEloquent {

class QueryOperator
{
public:
    QueryOperator() : m_op("=") {}
    QueryOperator(const char *op) : m_op(fixOperator(op, true)) {}
    QueryOperator(const QString &op) : m_op(fixOperator(op, false)) {}

    QString symbol() const { return m_op; }
    QString symbol(const class QueryValue &o2) const;
    QString operation(const QueryValue &o1, const QueryValue &o2, const Driver *driver = nullptr) const;

    static QString fixOperator(const QString &op, bool strict = false) {
        static const QStringList operators = { "=", "<", ">", "<=", ">=", "<>", "LIKE", "IN", "BETWEEN" };
        if (op.isEmpty() || (strict && !operators.contains(op.toUpper()))) return "=";
        return op;
    }

private:
    QString m_op;
};

class QueryValue
{
public:
    enum ValueType {
        ColumnValue,
        VariantValue,
        ExpressionValue,
        SubQueryValue,
        UnknownValue,
    };

    explicit QueryValue() : m_type(UnknownValue) {}
    explicit QueryValue(const QVariant &value) : m_variant(value), m_type(VariantValue) {}
    explicit QueryValue(const QString &expr, ValueType type) : m_variant(expr), m_type(type) {}
    explicit QueryValue(const Query &query, Query::Clauses clauses) : m_query(query), m_clauses(clauses), m_type(SubQueryValue) {}
    QueryValue(const QueryValue &) = default;
    QueryValue(QueryValue &&) = default;
    QueryValue &operator=(const QueryValue &) = default;
    QueryValue &operator=(QueryValue &&) = default;

    bool isNull() const { return (m_type == VariantValue && m_variant.isNull()); }
    QString column() const { return (m_type == ColumnValue ? m_variant.toString() : QString()); }
    QVariant value() const { return (m_type == VariantValue ? m_variant : QVariant()); }
    QString expression() const { return (m_type == ExpressionValue ? m_variant.toString() : QString()); }
    Query query() const { return m_query; }
    ValueType type() const { return m_type; }

    QString formatedValue(const Driver *driver = nullptr) const {
        static const QList<QMetaType> listTypes = {
            QMetaType::fromType<QVariantList>(),
            QMetaType::fromType<QStringList>(),
        };

        if (driver == nullptr && !m_formated.isEmpty())
            return m_formated;

        switch (m_type) {
        case ColumnValue:
            return (driver == nullptr ? m_variant.toString() : driver->escapeIdentifier(m_variant.toString(), Driver::FieldName));

        case VariantValue:
            if (m_variant.isNull())
                return "NULL";
            if (listTypes.contains(m_variant.metaType())) {
                const QVariantList input = m_variant.toList();
                QStringList values;
                std::transform(input.begin(), input.end(), std::back_inserter(values), [&driver](const QVariant &val) {
                    return (driver == nullptr ? val.toString() : driver->formatValue(val));
                });
                return '(' + values.join(", ") + ')';
            }
            if (m_variant.canConvert<QPair<QVariant, QVariant>>()) {
                QPair<QVariant, QVariant> pair = m_variant.value<QPair<QVariant, QVariant>>();
                if (driver == nullptr) {
                    return pair.first.toString() + " AND " + pair.second.toString();
                } else {
                    QString first = driver->formatValue(pair.first);
                    QString second = driver->formatValue(pair.second);
                    return first + " AND " + second;
                }
            }
            return (driver == nullptr ? m_variant.toString() : driver->formatValue(m_variant));

        case ExpressionValue:
            return m_variant.toString();

        case SubQueryValue:
            return (driver == nullptr ? m_query.toString(m_clauses) : m_query.toString(driver, m_clauses));

        case UnknownValue:
            break;
        }

        return QString();
    }

    void format(const Driver *driver = nullptr)
    { m_formated = (driver == nullptr ? QString() : formatedValue(driver)); }

private:
    QVariant m_variant;
    Query m_query;
    Query::Clauses m_clauses;
    ValueType m_type;

    QString m_formated;
};

QString QueryOperator::symbol(const class QueryValue &o2) const
{
    if (o2.isNull())
        return (m_op == "<>" ? "IS NOT" : "IS");

    return m_op;
}

QString QueryOperator::operation(const QueryValue &o1, const QueryValue &o2, const Driver *driver) const
{
    return o1.formatedValue(driver) + ' ' + symbol(o2) + ' ' + o2.formatedValue(driver);
}


struct QueryJoin {
    QString table;
    QString first;
    QString op;
    QString second;
    QString type;
};

struct QueryFilter {
    QString column;
    QueryOperator op;
    QueryValue value;
    Query::FilteringOptions options;
};

struct QuerySort {
    QString column;
    Qt::SortOrder order = Qt::DescendingOrder;
};

class QueryData : public QSharedData
{
public:
    QString tableName;
    QString rawSqlStatement;

    QList<QueryJoin> joins;
    QList<QueryFilter> wheres;
    QStringList groups;
    QList<QueryFilter> havings;
    QList<QuerySort> orders;
    int limit = -1;
    int offset = -1;

    QStringList relations;
    QString connectionName = Connection::defaultConnectionName();
};

} // namespace QEloquent

#endif // QELOQUENT_QUERY_P_H
