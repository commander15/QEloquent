#include <qeltest/test.h>

#include "common/models.h"

#include <QEloquent/collection.h>

class CollectionTest : public Test {};

using QEloquent::Collection;

TEST_F(CollectionTest, basicTest)
{
    Collection<SmartProduct> collection;

    {
        SmartProduct p;
        p.setId(1);
        collection.append(p);
    }

    SmartProduct p = collection.first();
    ASSERT_EQ(p.property("id").toInt(), 1);
}

TEST_F(CollectionTest, findFunctionTest)
{
    migrateAndSeed();
    using QEloquent::Collection;

    QEloquent::QueryBuilder<SmartProduct> q;

    Collection<SmartProduct> collection = q.get().value_or(Collection<SmartProduct>());
    ASSERT_GE(collection.size(), 1);

    SmartProduct product = collection.find(1);

    bool ok = product.exists();
    ASSERT_TRUE(ok);
}