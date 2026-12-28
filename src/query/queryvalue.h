#ifndef QELOQUENT_QUERYVALUE_H
#define QELOQUENT_QUERYVALUE_H

#include <QEloquent/global.h>

#include <QSharedData>

namespace QEloquent {

class Query;

class QueryValueData;
class QELOQUENT_EXPORT QueryValue
{
public:
    enum ValueType {
        ColumnValue,
        VariantValue,
        ExpressionValue,
        SubQueryValue,
        UnknownValue,
    };

    explicit QueryValue();
    explicit QueryValue(const QVariant &value);
    explicit QueryValue(const QString &expr, ValueType type);
    explicit QueryValue(const Query &query);
    QueryValue(const QueryValue &);
    QueryValue(QueryValue &&);
    QueryValue &operator=(const QueryValue &);
    QueryValue &operator=(QueryValue &&);

    bool isNull() const;
    QString column() const;
    QVariant value() const;
    QString expression() const;
    Query query() const;
    ValueType type() const;

private:
    QSharedDataPointer<QueryValueData> data;
};

} // namespace QEloquent

#endif // QUERYVALUE_H
