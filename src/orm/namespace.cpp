#include "namespace.h"

#include <QEloquent/metanamespace.h>

namespace QEloquent {

void registerNamespace(const QMetaObject *qtMetaObject)
{
    qDebug("QEloquent::registerNamespace(%s)", qtMetaObject->className());
    auto ns = MetaNamespace::fromQtMetaObject(qtMetaObject);
    Q_UNUSED(ns)
}

} // namespace QEloquent