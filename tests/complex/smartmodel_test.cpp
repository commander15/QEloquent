#include <qeltest/test.h>

#include "common/models.h"

#include <QEloquent/metaobject.h>

class SmartModelTest : public Test {};

TEST_F(SmartModelTest, metaTest)
{
    using QEloquent::MetaObject;
    using Attr = QEloquent::MetaProperty::PropertyAttributeFlag;
    const MetaObject meta = MetaObject::from<QEloquent::SmartModel>();

    ASSERT_TRUE(meta.isValid());
    ASSERT_FALSE(meta.deletionTimestamp().hasAttribute(Attr::DatabaseField));
}

TEST_F(SmartModelTest, getTest)
{
    // Migration and seeding
    migrateAndSeed();

    int productId = 1;
    QString productName = "Apple";
    QString productDescription = "Fresh red apple";
    double productPrice = 0.5;
    QString productBarcode = "1234567890123";
    int categoryId = 1;

    auto p = SmartProduct::find(productId);
    ASSERT_TRUE(p) << TEST_STR(p ? "" : p.error().message());

    QEloquent::ID id = p->id();
    ASSERT_EQ(id.idType(), QEloquent::ID::IntegerID);
    ASSERT_EQ(id.integer(), productId);
    ASSERT_EQ(p->id<int>(), productId);
    ASSERT_EQ(p->id<qint64>(), productId);

    QEloquent::Data<QString> name = p->name;
    ASSERT_FALSE(name.isNull());
    ASSERT_EQ(TEST_STR(name.get()), productName);
    ASSERT_EQ(TEST_STR(name), productName);
    ASSERT_EQ(TEST_STR(p->name), productName);

    ASSERT_EQ(TEST_STR(p->description), productDescription);
    ASSERT_EQ(p->price, productPrice);
    ASSERT_EQ(TEST_STR(p->barcode), productBarcode);
    ASSERT_EQ(p->property("categoryId").toInt(), categoryId);

    ASSERT_TRUE(p->createdAt()->isValid());
    ASSERT_EQ(p->createdAt()->date(), QDate::currentDate());

    ASSERT_FALSE(p->updatedAt()->isValid()) << TEST_STR(p->updatedAt()->toString());
}

TEST_F(SmartModelTest, uuidGenerationSucceed)
{
    SmartTestModel test;
    ASSERT_EQ(test.id().idType(), QEloquent::ID::UuidID);
    ASSERT_EQ("", TEST_STR(test.id<QString>()));
    ASSERT_TRUE(test.id().uuid().isNull());

    ASSERT_FALSE(test.save());

    QEloquent::ID id = test.id();
    QUuid uuid = id.uuid();
    ASSERT_FALSE(uuid.isNull()) << "UUID not generated";

    QEloquent::Timestamp t;

    t = test.createdAt();
    ASSERT_TRUE(t->isValid());

    t = test.updatedAt();
    ASSERT_FALSE(t->isValid());

    t = test.testedAt;
    ASSERT_TRUE(t->isValid());
}

TEST_F(SmartModelTest, collectionTest)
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