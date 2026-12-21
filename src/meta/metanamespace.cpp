#include "metanamespace.h"
#include "metaregistry.h"
#include "generation/metainfoextractor_p.h"
#include "generation/metaobjectgeneration_p.h"

#include <QEloquent/namespace.h>
#include <QEloquent/namingconvention.h>
#include <QEloquent/connection.h>

#define META_SCHEMA       "schema"
#define META_TABLE_PREFIX "tablePrefix"

namespace QEloquent {

class MetaNamespaceData : public QSharedData
{
public:
    QString schema;
    QString tablePrefix;
    QString namingConvention;
    QString connectionName;
    const QMetaObject *qtMetaObject = nullptr;
};

MetaNamespace::MetaNamespace()
    : d(new MetaNamespaceData())
{}

MetaNamespace::~MetaNamespace() = default;

QByteArray MetaNamespace::namespaceName() const
{
    if (d->qtMetaObject == nullptr)
        return QByteArray();
    return QByteArray::fromRawData(d->qtMetaObject->className(), std::strlen(d->qtMetaObject->className()));
}

MetaNamespace::MetaNamespace(MetaNamespaceData *data)
    : d(data)
{}

QString MetaNamespace::schema() const
{
    return d->schema;
}

QString MetaNamespace::tablePrefix() const
{
    return d->tablePrefix;
}

QString MetaNamespace::namingConventionName() const
{
    return d->namingConvention;
}

NamingConvention *MetaNamespace::namingConvention() const
{
    return NamingConvention::convention(d->namingConvention);
}

QString MetaNamespace::connectionName() const
{
    if (d->connectionName.isEmpty())
        return Connection::defaultConnectionName();
    return d->connectionName;
}

Connection MetaNamespace::connection() const
{
    if (d->connectionName.isEmpty())
        return Connection::defaultConnection();
    return Connection::connection(d->connectionName);
}

const QMetaObject *MetaNamespace::qtMetaObject() const
{
    return d->qtMetaObject;
}

bool MetaNamespace::isValid() const
{
    return d->qtMetaObject != nullptr;
}

const MetaNamespace *MetaNamespace::defaultNamespace()
{
    return fromQtMetaObject(&QEloquent::staticMetaObject);
}

const MetaNamespace *MetaNamespace::fromName(const QByteArrayView &name)
{
    return MetaRegistry::metaSchema(name);
}

const MetaNamespace *MetaNamespace::fromQtMetaObject(const QMetaObject *metaObject, bool cache)
{
    static const QList<MetaInfoValidator> validators = { META_SCHEMA, META_TABLE_PREFIX, META_NAMING, META_CONNECTION };

    if (cache && MetaRegistry::hasMetaSchema(metaObject->className()))
        return MetaRegistry::metaSchema(metaObject);

    MetaInfoExtractor infos(validators);
    infos.cacheInfos(metaObject);

    MetaNamespaceData *data = new MetaNamespaceData();
    data->schema = infos.get(META_SCHEMA);
    data->tablePrefix = infos.get(META_TABLE_PREFIX);
    data->namingConvention = infos.get(META_NAMING, "Laravel");
    data->connectionName = infos.get(META_CONNECTION);
    data->qtMetaObject = metaObject;

    if (cache)
        return MetaRegistry::registerMetaSchema(new MetaNamespace(data));
    else
        return new MetaNamespace(data);
}

} // namespace QEloquent
