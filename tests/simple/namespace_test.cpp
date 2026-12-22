#include <qeltest/test.h>

#include <QEloquent/namespace.h>
#include <QEloquent/model.h>
#include <QEloquent/metanamespace.h>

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
QELOQUENT_NAMESPACE(Catalog)

class Item : public QEloquent::SmartModel
{
    Q_GADGET
    QELOQUENT_MODEL(Item)
};

} // namespace Catalog

} // namespace Store

namespace Unregistered {

class OrphanModel : public QEloquent::SmartModel
{
    Q_GADGET
    QELOQUENT_MODEL(OrphanModel)
};

} // namespace Unregistered

void checkMetaNamespace(
    const QEloquent::MetaNamespace *ns,
    const char *expectedName = "Store",
    const char *expectedSchema = "store",
    const char *expectedPrefix = "tbl_")
{
    ASSERT_NE(ns, nullptr);
    ASSERT_TRUE(ns->isValid());
    ASSERT_EQ(TEST_STR(ns->namespaceName()), expectedName);
    ASSERT_EQ(TEST_STR(ns->schemaName()), expectedSchema);
    ASSERT_EQ(TEST_STR(ns->tablePrefix()), expectedPrefix);
}

#include "namespace_test.moc"

TEST_F(NamespaceTest, metaNamespaceRetrievalSucceed)
{
    using namespace QEloquent;
    const MetaNamespace *ns = MetaNamespace::fromName("Store");
    checkMetaNamespace(ns, "Store");
}

TEST_F(NamespaceTest, metaNamespaceMissingReturnsNullptr)
{
    using namespace QEloquent;
    const MetaNamespace *ns = MetaNamespace::fromName("NonExistent");
    ASSERT_EQ(ns, nullptr);
}

TEST_F(NamespaceTest, metaNamespaceLinkWellToModel)
{
    using namespace QEloquent;
    const MetaObject *mo = MetaObject::from<Store::Product>();
    ASSERT_NE(mo, nullptr);
    const MetaNamespace *ns = mo->schema();
    checkMetaNamespace(ns, "Store");
}

TEST_F(NamespaceTest, nestedNamespaceResolvesAncestorSchema)
{
    using namespace QEloquent;
    const MetaObject *mo = MetaObject::from<Store::Catalog::Item>();
    ASSERT_NE(mo, nullptr);
    const MetaNamespace *ns = mo->schema();
    checkMetaNamespace(ns, "Store::Catalog");
}

TEST_F(NamespaceTest, modelWithoutNamespaceHasTheQEloquentSchema)
{
    using namespace QEloquent;
    const MetaObject *mo = MetaObject::from<Unregistered::OrphanModel>();
    ASSERT_NE(mo, nullptr);

    const MetaNamespace *ns = mo->schema();
    ASSERT_NE(ns, nullptr);
    ASSERT_EQ(ns->namespaceName(), "QEloquent");
}