#include "metaregistry.h"
#include "metaobject.h"
#include "metanamespace.h"

namespace QEloquent {

bool MetaRegistry::hasMetaNamespace(QByteArrayView namespaceName)
{
    QReadLocker locker(&s_lock);
    return s_metaNamespaces.contains(namespaceName);
}

const MetaNamespace *MetaRegistry::metaNamespace(QByteArrayView namespaceName)
{
    QReadLocker locker(&s_lock);
    if (s_metaNamespaces.contains(namespaceName))
        return s_metaNamespaces.value(namespaceName).get();
    return nullptr;
}

const MetaNamespace *MetaRegistry::metaNamespace(const QMetaObject *qtMetaObject)
{
    if (qtMetaObject == nullptr)
        return nullptr;

    const char *className = qtMetaObject->className();
    if (className == nullptr)
        return nullptr;

    QReadLocker locker(&s_lock);
    const auto it = s_metaNamespaces.constFind(QByteArrayView(className));
    return (it != s_metaNamespaces.cend()) ? it.value().get() : nullptr;
}

bool MetaRegistry::hasMetaObject(QByteArrayView className)
{
    QReadLocker locker(&s_lock);
    return s_metaObjects.contains(className);
}

const MetaObject *MetaRegistry::metaObject(QByteArrayView className)
{
    QReadLocker locker(&s_lock);
    if (s_metaObjects.contains(className))
        return s_metaObjects.value(className).get();
    return nullptr;
}

const MetaObject *MetaRegistry::metaObject(const QMetaObject *qtMetaObject)
{
    if (qtMetaObject == nullptr)
        return nullptr;

    const char *className = qtMetaObject->className();
    if (className == nullptr)
        return nullptr;

    QReadLocker locker(&s_lock);
    const auto it = s_metaObjects.constFind(QByteArrayView(className));
    return (it != s_metaObjects.cend()) ? it.value().get() : nullptr;
}

const MetaNamespace *MetaRegistry::registerMetaNamespace(MetaNamespace *metaNamespace)
{
    if (!metaNamespace->isValid())
        return nullptr;

    auto ptr = Pointer<MetaNamespace>(metaNamespace);

    QWriteLocker locker(&s_lock);
    return s_metaNamespaces.insert(metaNamespace->namespaceName(), ptr)->get();
}

const MetaObject *MetaRegistry::registerMetaObject(MetaObject *metaObject)
{
    if (!metaObject->isValid())
        return nullptr;

    auto ptr = Pointer<MetaObject>(metaObject);

    QWriteLocker locker(&s_lock);
    return s_metaObjects.insert(metaObject->className(), ptr)->get();
}

QHash<QByteArray, std::shared_ptr<MetaNamespace>> MetaRegistry::s_metaNamespaces;
QHash<QByteArray, std::shared_ptr<MetaObject>> MetaRegistry::s_metaObjects;
QReadWriteLock MetaRegistry::s_lock;

} // namespace QEloquent
