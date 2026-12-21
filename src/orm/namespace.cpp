#include "namespace.h"

#include <QEloquent/metanamespace.h>

namespace QEloquent {

void registerNamespace(const QMetaObject *qtMetaObject)
{
    auto ns = MetaNamespace::fromQtMetaObject(qtMetaObject, true);
    Q_UNUSED(ns)
}

} // namespace QEloquent