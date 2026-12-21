#ifndef QELOQUENT_METAOBJECT_P_H
#define QELOQUENT_METAOBJECT_P_H

#include "metaobject.h"
#include "metaproperty.h"
#include "metanamespace.h"

#include <QMap>
#include <QMetaType>

namespace QEloquent {

class MetaObjectPrivate : public QSharedData
{
public:
    virtual ~MetaObjectPrivate() = default;

    QString tableName;

    int primaryPropertyIndex = -1;
    int labelPropertyIndex = -1;
    int creationTimestampIndex = -1;
    int updateTimestampIndex = -1;
    int deletionTimestampIndex = -1;
    QList<MetaProperty> properties;
    MetaProperty foreignProperty;
    QStringList relations;
    QString connectionName;

    QString namingConvention = QStringLiteral("Laravel");
    const MetaNamespace *metaNamespace = nullptr;

    const QMetaObject *qtMetaObject = nullptr;
};

}

#endif // QELOQUENT_METAOBJECT_P_H
