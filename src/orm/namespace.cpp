#include "namespace.h"

#include <QEloquent/metanamespace.h>

namespace QEloquent {

void registerNamespace(const QMetaObject *qtMetaObject)
{
    if (qtMetaObject == nullptr) return;
    auto ns = MetaNamespace::fromQtMetaObject(qtMetaObject);
    Q_UNUSED(ns)
}

} // namespace QEloquent