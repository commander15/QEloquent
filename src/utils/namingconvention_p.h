#ifndef QELOQUENT_NAMINGCONVENTION_P_H
#define QELOQUENT_NAMINGCONVENTION_P_H

#include "namingconvention.h"

#include <QEloquent/dictionary.h>

#define NAMING_LARAVEL "Laravel"
#define NAMING_ONE_ONE "One One"

namespace QEloquent {

class LaravelNamingConvention final : public NamingConvention
{
public:
    QString conventionName() const override
    { return QStringLiteral(NAMING_LARAVEL); }

    QString propertyName(const QString &fieldName, const QString &) const override
    { return camelFromSnake(fieldName); }

    QString tableName(const QString &className) const override
    {
        QStringList namespaces = stripClassName(className);
        if (namespaces.isEmpty())
            return snakeFromPascal(Dictionary::plural(className));

        const QString cls = Dictionary::plural(stripNamespaces(className));
        return snakeFromPascal(namespaces.join('.') + '.' + cls);
    }

    QString primaryFieldName(const QString &) const override
    { return QStringLiteral("id"); }

    QString foreignFieldName(const QString &primaryFieldName, const QString &tableName) const override
    { return Dictionary::singular(tableName) + '_' + primaryFieldName; }

    QString fieldName(const QString &propertyName, const QString &) const override
    { return snakeFromCamel(propertyName); }

    QString pivotTableName(const QString &table1, const QString &table2) const override
    { QStringList tables = { table1, table2 }; tables.sort(); return tables.join("_"); }
};

class OneOneNamingConvention final : public NamingConvention
{
public:
    QString conventionName() const override
    { return QStringLiteral(NAMING_ONE_ONE); }

    QString propertyName(const QString &fieldName, const QString &) const override
    { return fieldName; }

    QString tableName(const QString &className) const override
    {
        QStringList namespaces = stripClassName(className);
        if (namespaces.isEmpty())
            return Dictionary::plural(className);

        const QString cls = Dictionary::plural(stripNamespaces(className));
        return namespaces.join('.') + '.' + cls;
    }

    QString primaryFieldName(const QString &) const override
    { return QStringLiteral("id"); }

    QString foreignFieldName(const QString &primaryFieldName, const QString &tableName) const override
    { return tableName + '_' + primaryFieldName; }

    QString fieldName(const QString &propertyName, const QString &) const override
    { return propertyName; }

    QString pivotTableName(const QString &table1, const QString &table2) const override
    { return table1 + '_' + table2; }
};

} // QEloquent namespace

#endif // QELOQUENT_NAMINGCONVENTION_P_H
