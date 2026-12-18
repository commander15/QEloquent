#include "metaobjectregistry.h"

#include <QEloquent/metaobject.h>

namespace QEloquent {

bool MetaObjectRegistry::contains(const QString &className)
{
    QReadLocker locker(&s_lock);
    return s_metaObjects.contains(className.toUtf8());
}

const MetaObject &MetaObjectRegistry::metaObject(const QString &className)
{
    QReadLocker locker(&s_lock);
    const QByteArray cls = className.toUtf8();
    if (s_metaObjects.contains(cls))
        return *s_metaObjects[cls];
    else
        return s_defaultMetaObject;
}

const MetaObject &MetaObjectRegistry::metaObject(const QMetaObject &qtMetaObject)
{
    QReadLocker locker(&s_lock);
    const QByteArray cls(qtMetaObject.className());
    if (s_metaObjects.contains(cls))
        return *s_metaObjects[cls];
    else
        return s_defaultMetaObject;
}

const MetaObject &MetaObjectRegistry::metaObject(const std::function<bool (const MetaObject &)> &pred)
{
    QReadLocker locker(&s_lock);
    auto it = std::find_if(s_metaObjects.constBegin(), s_metaObjects.constEnd(), [&pred](const std::shared_ptr<MetaObject> &m) {
        return pred(*m);
    });
    return (it == s_metaObjects.constEnd() ? s_defaultMetaObject : **it);
}

const MetaObject &MetaObjectRegistry::registerMetaObject(const MetaObject &metaObject)
{
    if (!metaObject.isValid())
        return s_defaultMetaObject;

    auto ptr = std::make_shared<MetaObject>(metaObject);

    QWriteLocker locker(&s_lock);
    s_metaObjects.insert(metaObject.className().toUtf8(), ptr);
    return *s_metaObjects[metaObject.className().toUtf8()];
}

QHash<QByteArray, std::shared_ptr<MetaObject>> MetaObjectRegistry::s_metaObjects;
const MetaObject MetaObjectRegistry::s_defaultMetaObject;
QReadWriteLock MetaObjectRegistry::s_lock;

} // namespace QEloquent
