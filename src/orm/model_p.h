#ifndef QLOQUENT_ORM_MODEL_P_H
#define QLOQUENT_ORM_MODEL_P_H

#include "model_a.h"

#include <QEloquent/datamap.h>
#include <QEloquent/query.h>
#include <QEloquent/error.h>
#include <QEloquent/metaobject.h>
#include <QEloquent/queryrunner.h>
#include <QEloquent/connection.h>

#include <QVariant>
#include <QMetaProperty>
#include <QSqlQuery>

#define MODEL_DATA(Class) Class##Private *data = static_cast<Class##Private *>(Model::data.get());

namespace QEloquent {

class ModelPrivate : public ModelData
{
public:
    virtual ~ModelPrivate() = default;

    DataMap dynamicProperties;
    QMap<QString, QExplicitlySharedDataPointer<RelationPrivate>> relationData;

    Query lastQuery;
    Error lastError;

    MetaObject metaObject;

    Result<::QSqlQuery, ::QSqlError> exec(const QString &statement, Query query, Model *model)
    {
        query
            .raw(statement)
            .table(metaObject.tableName())
            .connection(metaObject.connectionName());

        auto result = QueryRunner::exec(statement, query.connection());
        lastQuery = query.raw(statement);
        if (!result)
            lastError = Error::fromSqlError(result.error());
        return result;
    }

    virtual ModelPrivate *clone() const override
    { return new ModelPrivate(*this); }
};

} // namespace QELoquent

#endif // QLOQUENT_ORM_MODEL_P_H
