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
    template <typename Predicate> const MetaNamespace *metaSchema(Predicate &&pred);


    template<typename T> static const MetaNamespace *metaSchema()
        requires requires { { T::staticMetaObject } -> std::convertible_to<const QMetaObject&>; }
    { return metaSchema(&T::staticMetaObject); }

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

template<typename Predicate>
inline const MetaNamespace *MetaRegistry::metaSchema(Predicate &&pred)
{
    QReadLocker locker(&s_lock);
    const auto it = std::find_if(s_metaSchemas.cbegin(), s_metaSchemas.cend(),
                                 [&pred](const Pointer<MetaNamespace> &ptr) {
                                     return std::invoke(pred, ptr.get());
                                 });
    return (it != s_metaSchemas.cend()) ? it->get() : nullptr;
}

template<typename Predicate>
inline const MetaObject *MetaRegistry::metaObject(Predicate &&pred)
{
    QReadLocker locker(&s_lock);
    const auto it = std::find_if(s_metaObjects.cbegin(), s_metaObjects.cend(),
                                 [&pred](const Pointer<MetaObject> &ptr) {
                                     return std::invoke(pred, ptr.get());
                                 });
    return (it != s_metaObjects.cend()) ? it->get() : nullptr;
}

} // namespace QEloquent

#endif // QELOQUENT_METAREGISTRY_H
