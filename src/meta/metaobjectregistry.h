#ifndef QELOQUENT_METAOBJECTREGISTRY_H
#define QELOQUENT_METAOBJECTREGISTRY_H

#include <QEloquent/global.h>

#include <QHash>
#include <QReadWriteLock>

class QMetaObject;

namespace QEloquent {

class MetaObject;

class QELOQUENT_EXPORT MetaObjectRegistry
{
public:
    static bool contains(const QString &className);
    static const MetaObject &metaObject(const QString &className);
    static const MetaObject &metaObject(const QMetaObject &qtMetaObject);
    static const MetaObject &metaObject(const std::function<bool(const MetaObject &)> &pred);

    template<typename T> static const MetaObject &metaObject()
        requires requires { { T::staticMetaObject } -> std::convertible_to<const QMetaObject&>; }
    { return metaObject(T::staticMetaObject); }

private:
    static const MetaObject &registerMetaObject(const MetaObject &metaObject);

    static QHash<QByteArray, std::shared_ptr<MetaObject>> s_metaObjects;
    static const MetaObject s_defaultMetaObject;
    static QReadWriteLock s_lock;

    friend class MetaObject;
};

} // namespace QEloquent

#endif // QELOQUENT_METAOBJECTREGISTRY_H
