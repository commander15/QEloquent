#ifndef QELOQUENT_NAMESPACE_H
#define QELOQUENT_NAMESPACE_H

#include <QEloquent/global.h>

#include <QObject>

#define QELOQUENT_NAMESPACE(Ns) \
namespace { \
    struct Ns##Registrator { \
        Ns##Registrator() { \
            QEloquent::registerNamespace(&Ns::staticMetaObject); \
        } \
    }; \
    inline const Ns##Registrator Ns##RegistratorInstance{}; \
}

namespace QEloquent {
QELOQUENT_EXPORT void registerNamespace(const QMetaObject *qtMetaObject);
} // namespace QEloquent

namespace QEloquent {
Q_NAMESPACE_EXPORT(QELOQUENT_EXPORT)
Q_CLASSINFO("orm:naming", "Laravel")

QELOQUENT_NAMESPACE(QEloquent)
} // namespace QEloquent

#endif // QELOQUENT_NAMESPACE_H
