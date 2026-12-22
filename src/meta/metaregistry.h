#ifndef QELOQUENT_METAREGISTRY_H
#define QELOQUENT_METAREGISTRY_H

#include <QEloquent/global.h>

#include <QHash>
#include <QReadWriteLock>

class QMetaObject;

namespace QEloquent {

class MetaNamespace;
class MetaObject;

class QELOQUENT_EXPORT MetaRegistry
{
public:
    static bool hasMetaSchema(QByteArrayView namespaceName);
    static const MetaNamespace *metaSchema(QByteArrayView namespaceName);
    static const MetaNamespace *metaSchema(const QMetaObject*qtMetaObject);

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

    static const MetaNamespace *registerMetaSchema(MetaNamespace *metaSchema);
    static const MetaObject *registerMetaObject(MetaObject *metaObject);

    static QHash<QByteArray, Pointer<MetaNamespace>> s_metaSchemas;
    static QHash<QByteArray, Pointer<MetaObject>> s_metaObjects;
    static QReadWriteLock s_lock;

    friend class MetaNamespace;
    friend class MetaObject;
    friend void registerNamespace(const QMetaObject *);
};

} // namespace QEloquent

#endif // QELOQUENT_METAREGISTRY_H
