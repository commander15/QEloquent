#ifndef QELOQUENT_METAREGISTRY_H
#define QELOQUENT_METAREGISTRY_H

#include <QEloquent/global.h>

#include <QHash>
#include <QReadWriteLock>

class QMetaObject;

namespace QEloquent {

class MetaNamespace;
class MetaObject;

// MSVC workaround
QELOQUENT_EXPORT void registerNamespace(const QMetaObject *);

class QELOQUENT_EXPORT MetaRegistry
{
public:
    static bool hasMetaNamespace(QByteArrayView namespaceName);
    static const MetaNamespace *metaNamespace(QByteArrayView namespaceName);
    static const MetaNamespace *metaNamespace(const QMetaObject*qtMetaObject);

    static bool hasMetaObject(QByteArrayView className);
    static const MetaObject *metaObject(QByteArrayView className);
    static const MetaObject *metaObject(const QMetaObject *qtMetaObject);

    template<typename Predicate>
    const MetaObject *metaObject(Predicate &&pred);

    template<typename T> static const MetaObject *metaObject()
        requires requires { { T::staticMetaObject } -> std::convertible_to<const QMetaObject&>; }
    { return metaObject(&T::staticMetaObject); }

private:
    template<typename T>
    using Pointer = std::shared_ptr<T>;

    static const MetaNamespace *registerMetaNamespace(MetaNamespace *metaNamespace);
    static const MetaObject *registerMetaObject(MetaObject *metaObject);

    static void lockForRead() { s_lock.lockForRead(); }
    static void lockForWrite() { s_lock.lockForWrite(); }
    static void unlock() { s_lock.unlock(); }

    static QHash<QByteArray, Pointer<MetaNamespace>> s_metaNamespaces;
    static QHash<QByteArray, Pointer<MetaObject>> s_metaObjects;
    static QReadWriteLock s_lock;

    friend class MetaNamespace;
    friend class MetaObject;
    friend void registerNamespace(const QMetaObject *);
};

} // namespace QEloquent

#endif // QELOQUENT_METAREGISTRY_H
