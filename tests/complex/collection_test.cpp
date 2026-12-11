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