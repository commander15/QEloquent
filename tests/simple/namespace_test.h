#ifndef NAMESPACE_TEST_H
#define NAMESPACE_TEST_H

#include <qeltest/test.h>

#include <QEloquent/namespace.h>
#include <QEloquent/model.h>

class NamespaceTest : public Test {};

namespace Store {

Q_NAMESPACE
Q_CLASSINFO("orm:schema", "store")
Q_CLASSINFO("orm:tablePrefix", "tbl_")
QELOQUENT_NAMESPACE(Store)

class Product : public QEloquent::SmartModel
{
    Q_GADGET
    QELOQUENT_MODEL(Product)
};

namespace Catalog {

Q_NAMESPACE
Q_CLASSINFO("orm:schema", "catalog")
Q_CLASSINFO("orm:tablePrefix", "cat_")
QELOQUENT_NAMESPACE(Catalog)

class Item : public QEloquent::SmartModel
{
    Q_GADGET
    QELOQUENT_MODEL(Item)
};

namespace Confidential {

Q_NAMESPACE
Q_CLASSINFO("orm:schema", "top_secret")
Q_CLASSINFO("orm:tablePrefix", "secrets_")
QELOQUENT_NAMESPACE(Confidential)

class SecurityCode : public QEloquent::SmartModel
{
    Q_GADGET

    QELOQUENT_MODEL(SecurityCode)
};

} // namespace Confidential

} // namespace Catalog

} // namespace Store
namespace Unregistered {

class OrphanModel : public QEloquent::SmartModel
{
    Q_GADGET
    QELOQUENT_MODEL(OrphanModel)
};

} // namespace Unregistered

#endif // NAMESPACE_TEST_H
