#ifndef QELOQUENT_QUERY_TYPES_H
#define QELOQUENT_QUERY_TYPES_H

#include <QEloquent/global.h>

#include <QString>
#include <QList>
#include <QSharedDataPointer>

namespace QEloquent {

class Query;

enum class JoinType {
    InnerJoin,
    LeftJoin,
    RightJoin,
    FullJoin,
    CrossJoin
};

enum class LogicalOperator {
    AND,
    OR
};

QELOQUENT_EXPORT QString logicalOperatorSymbol(LogicalOperator op);

class QELOQUENT_EXPORT QueryColumn
{
public:
    QString fullName() const;

    QString name;
    QString table;
    QString schema;
    QString alias;
    QString raw;

    static QueryColumn parse(const QString &str);
};

class QELOQUENT_EXPORT QueryOperator
{
public:
    QueryOperator();
    QueryOperator(const char *op);
    QueryOperator(const QString &op);

    QString symbol() const;
    QString symbol(const class QueryValue &o2) const;

    static QString fixOperator(const QString &op, bool strict = false);

private:
    QString m_op;
};

class QueryValueData;
class QELOQUENT_EXPORT QueryValue
{
public:
    enum ValueType {
        ColumnValue,
        VariantValue,
        RawValue,
        NullValue,
        ExpressionValue,
        WhereValue,
        HavingValue,
        UnknownValue,
    };

    explicit QueryValue();
    explicit QueryValue(const QVariant &value);
    explicit QueryValue(const QString &expr, ValueType type);
    explicit QueryValue(const QList<class QueryFilter> &filters, ValueType type);
    QueryValue(const QueryValue &);
    QueryValue(QueryValue &&);
    QueryValue &operator=(const QueryValue &);
    QueryValue &operator=(QueryValue &&);
    ~QueryValue();

    bool isNull() const;
    QString column() const;
    QVariant variant() const;
    QString raw() const;
    QString expression() const;
    QList<QueryFilter> filters() const;
    ValueType type() const;

private:
    QSharedDataPointer<QueryValueData> data;
};

class QELOQUENT_EXPORT QueryJoin
{
public:
    QString table;
    QList<class QueryFilter> on;
    JoinType type = JoinType::InnerJoin;
};

class QELOQUENT_EXPORT QueryFilter
{
public:
    QueryColumn column;
    QueryOperator op;
    QueryValue value;

    LogicalOperator logicOp = LogicalOperator::AND;
    bool negated = false;

    static QueryFilter andIf(const QString &column, const QueryOperator &op, const QueryValue &value);
    static QueryFilter andIfNot(const QString &column, const QueryOperator &op, const QueryValue &value);

    static QueryFilter orIf(const QString &column, const QueryOperator &op, const QueryValue &value);
    static QueryFilter orIfNot(const QString &column, const QueryOperator &op, const QueryValue &value);
};

class QELOQUENT_EXPORT QuerySort
{
public:
    QString column;
    Qt::SortOrder order = Qt::DescendingOrder;
};

} // namespace QEloquent

QELOQUENT_EXPORT QDebug operator<<(QDebug debug, QEloquent::JoinType type);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, QEloquent::LogicalOperator op);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::QueryColumn &data);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::QueryOperator &op);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::QueryFilter &filter);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::QueryJoin &join);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::QuerySort &sort);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::QueryColumn &col);
QELOQUENT_EXPORT QDebug operator<<(QDebug debug, const QEloquent::QueryValue &value);

#endif // QELOQUENT_QUERY_TYPES_H
