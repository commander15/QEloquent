#include "namespace_test.h"

#include <QEloquent/metanamespace.h>

void checkMetaNamespace(
    const QEloquent::MetaNamespace *ns,
    const char *expectedName,
    const char *expectedSchema,
    const char *expectedPrefix)
{
    ASSERT_NE(ns, nullptr);
    ASSERT_TRUE(ns->isValid());
    ASSERT_EQ(ns->namespaceName(), expectedName);
    ASSERT_EQ(ns->schemaName(), expectedSchema);
    ASSERT_EQ(ns->tablePrefix(), expectedPrefix);
}

TEST_F(NamespaceTest, metaNamespaceRetrievalSucceed)
{
    using namespace QEloquent;
    const MetaNamespace *ns = MetaNamespace::fromName("Store");
    checkMetaNamespace(ns, "Store", "store", "tbl_");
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
    checkMetaNamespace(ns, "Store", "store", "tbl_");
}

TEST_F(NamespaceTest, nestedNamespaceResolvesAncestorSchema)
{
    using namespace QEloquent;
    const MetaObject *mo = MetaObject::from<Store::Catalog::Item>();
    ASSERT_NE(mo, nullptr);
    const MetaNamespace *ns = mo->schema();
    checkMetaNamespace(ns, "Store::Catalog", "store.catalog", "tbl_cat_");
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

TEST_F(NamespaceTest, modelWithMultipleNamespacesHasThemAll)
{
    using namespace QEloquent;
    const MetaObject *mo = MetaObject::from<Store::Catalog::Confidential::SecurityCode>();
    ASSERT_NE(mo, nullptr);

    const MetaNamespace *ns = mo->schema();
    ASSERT_NE(ns, nullptr);
    ASSERT_EQ(ns->namespaceName(), "Store::Catalog::Confidential");
    ASSERT_EQ(ns->schemaName(), "store.catalog.top_secret");
    ASSERT_EQ(ns->tablePrefix(), "tbl_cat_secrets_");
    ASSERT_EQ(mo->tableName(), "security_codes");
    ASSERT_EQ(mo->fullTableName(), "store.catalog.top_secret.tbl_cat_secrets_security_codes");
}