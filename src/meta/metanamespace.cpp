#include "metanamespace.h"
#include "metaregistry.h"
#include "generation/metainfoextractor_p.h"
#include "generation/metaobjectgeneration_p.h"

#include <QEloquent/namespace.h>
#include <QEloquent/namingconvention.h>
#include <QEloquent/connection.h>

#include <QMutex>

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

    QByteArray parentName;
    QAtomicPointer<const MetaNamespace> parent;

    QMutex mutex;
    const QMetaObject *qtMetaObject = nullptr;
};

MetaNamespace::MetaNamespace()
    : d(new MetaNamespaceData())
{}

MetaNamespace::MetaNamespace(const MetaNamespace &) = default;
MetaNamespace::MetaNamespace(MetaNamespace &&) = default;

MetaNamespace &MetaNamespace::operator=(const MetaNamespace &) = default;
MetaNamespace &MetaNamespace::operator=(MetaNamespace &&) = default;

MetaNamespace::MetaNamespace(MetaNamespaceData *data)
    : d(data)
{}

MetaNamespace::~MetaNamespace() = default;

bool MetaNamespace::operator==(const MetaNamespace &o)
{
    return d == o.d;
}

QByteArray MetaNamespace::namespaceName() const
{
    if (d->qtMetaObject == nullptr)
        return QByteArray();
    return QByteArray::fromRawData(d->qtMetaObject->className(), std::strlen(d->qtMetaObject->className()));
}

QString MetaNamespace::schemaName() const
{
    const MetaNamespace *p = parent();
    if (p == nullptr)
        return d->schema;

    const QString parentSchema = p->schemaName();
    return (parentSchema.isEmpty() ? d->schema : parentSchema + '.' + d->schema);
}

QString MetaNamespace::tablePrefix() const
{
    const MetaNamespace *p = parent();
    if (p == nullptr)
        return d->tablePrefix;

    const QString parentPrefix = p->tablePrefix();
    return (parentPrefix.isEmpty() ? d->tablePrefix : parentPrefix + d->tablePrefix);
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

const MetaNamespace *MetaNamespace::parent() const
{
    if (d->parentName.isEmpty())
        return nullptr;

    QMutexLocker locker(&d->mutex);
    if (d->parent == nullptr)
        return d->parent = MetaNamespace::fromName(d->parentName);
    return d->parent;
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
    return MetaRegistry::metaNamespace(name);
}

const MetaNamespace *MetaNamespace::fromQtMetaObject(const QMetaObject *metaObject)
{
    static const QList<MetaInfoValidator> validators = { META_SCHEMA, META_TABLE_PREFIX, META_NAMING, META_CONNECTION };

    if (MetaRegistry::hasMetaNamespace(metaObject->className()))
        return MetaRegistry::metaNamespace(metaObject);

    MetaInfoExtractor infos(validators);
    infos.cacheInfos(metaObject);

    MetaNamespaceData *data = new MetaNamespaceData();
    data->schema = infos.get(META_SCHEMA);
    data->tablePrefix = infos.get(META_TABLE_PREFIX);
    data->namingConvention = infos.get(META_NAMING);
    data->connectionName = infos.get(META_CONNECTION);
    data->qtMetaObject = metaObject;

    QStringList namespaces = QString(metaObject->className()).split("::");
    namespaces.removeLast();

    if (namespaces.isEmpty()) {
        if (metaObject != &QEloquent::staticMetaObject) {
            const char *cls = QEloquent::staticMetaObject.className();
            data->parentName = QByteArray::fromRawData(cls, std::strlen(cls));
        }
    } else {
        auto ns = MetaRegistry::metaNamespace(namespaces.join("::").toLatin1());
        if (ns != nullptr) data->parentName = ns->namespaceName();
    }

    return MetaRegistry::registerMetaNamespace(new MetaNamespace(data));
}

} // namespace QEloquent
