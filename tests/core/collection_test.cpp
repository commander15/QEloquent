#include "collection_test.h"

#include <qeltest/test.h>
#include <QEloquent/collection.h>

class CollectionTest : public Test {};

using namespace CollectionTestUtils;

// --- QList Behavior & Construction / Copy / Move ---

TEST_F(CollectionTest, DefaultConstructionIsEmptyAndListSerializable)
{
    QEloquent::Collection<Tag> emptyTags;

    EXPECT_TRUE(emptyTags.isEmpty());
    EXPECT_EQ(emptyTags.size(), 0);
    EXPECT_TRUE(emptyTags.isListSerializable());
}

TEST_F(CollectionTest, QListOperationsWorkEndToEnd)
{
    QEloquent::Collection<Tag> tags;
    Tag t1(QStringLiteral("new"), QStringLiteral("New Arrival"));
    Tag t2(QStringLiteral("sale"), QStringLiteral("On Sale"));
    Tag t3(QStringLiteral("featured"), QStringLiteral("Featured"));

    tags.append(t1);
    tags.push_back(t2);
    tags << t3;

    EXPECT_EQ(tags.size(), 3);
    EXPECT_EQ(tags.first(), t1);
    EXPECT_EQ(tags.last(), t3);
    EXPECT_EQ(tags.at(1), t2);
    EXPECT_TRUE(tags.contains(t2));

    tags.removeAt(1);
    EXPECT_EQ(tags.size(), 2);
    EXPECT_EQ(tags.at(1), t3);

    tags.clear();
    EXPECT_TRUE(tags.isEmpty());
}

TEST_F(CollectionTest, CopyMoveAndAssignmentPreserveElementsAndFlag)
{
    QEloquent::Collection<Tag> source;
    source.append(Tag(QStringLiteral("alpha"), QStringLiteral("Alpha")));
    source.append(Tag(QStringLiteral("beta"), QStringLiteral("Beta")));

    QEloquent::Collection<Tag> copied(source);
    EXPECT_EQ(copied.size(), 2);
    EXPECT_EQ(copied[0].slug(), QStringLiteral("alpha"));
    EXPECT_EQ(copied.isListSerializable(), source.isListSerializable());

    copied.removeLast();
    EXPECT_EQ(copied.size(), 1);
    EXPECT_EQ(source.size(), 2);

    QEloquent::Collection<Tag> moved(std::move(copied));
    EXPECT_EQ(moved.size(), 1);
    EXPECT_EQ(moved[0].slug(), QStringLiteral("alpha"));

    QEloquent::Collection<Tag> assigned;
    assigned = source;
    EXPECT_EQ(assigned.size(), 2);

    QList<Tag> rawList{Tag(QStringLiteral("gamma"), QStringLiteral("Gamma"))};
    assigned = rawList;
    ASSERT_EQ(assigned.size(), 1);
    EXPECT_EQ(assigned[0].slug(), QStringLiteral("gamma"));
}

// --- collect() & fromList() ---

TEST_F(CollectionTest, CollectSingleObjectSetsListSerializableFalse)
{
    AuditEntry entry(QStringLiteral("login"), 200);
    auto col = QEloquent::Collection<AuditEntry>::collect(entry);

    ASSERT_EQ(col.size(), 1);
    EXPECT_EQ(col.first(), entry);
    EXPECT_FALSE(col.isListSerializable());
}

TEST_F(CollectionTest, CollectListAndArrayFlagBehaviors)
{
    QList<AuditEntry> entries{
        AuditEntry(QStringLiteral("create"), 201),
        AuditEntry(QStringLiteral("delete"), 204)
    };

    auto defaultCol = QEloquent::Collection<AuditEntry>::collect(entries);
    EXPECT_EQ(defaultCol.size(), 2);
    EXPECT_TRUE(defaultCol.isListSerializable());

    auto nonArrayCol = QEloquent::Collection<AuditEntry>::collect(entries, false);
    EXPECT_EQ(nonArrayCol.size(), 2);
    EXPECT_FALSE(nonArrayCol.isListSerializable());

    auto fromListCol = QEloquent::Collection<AuditEntry>::fromList(entries);
    EXPECT_EQ(fromListCol.size(), 2);
    EXPECT_TRUE(fromListCol.isListSerializable());
}

// --- Model Queries, Lookup, Filtering, Reload & Relations ---

TEST_F(CollectionTest, FindOnlyAndExceptWithSeededProducts)
{
    migrateAndSeed();

    QEloquent::Collection<Product> allProducts = Product::all();
    ASSERT_GT(allProducts.size(), 0);

    const QVariant firstPk = allProducts.first().primary();
    Product found = allProducts.find(firstPk);
    EXPECT_EQ(found.primary(), firstPk);

    Product missing = allProducts.find(QVariant(-999999));
    EXPECT_EQ(missing.id, 0);

    QVariantList selectedKeys{firstPk};
    auto onlyOne = allProducts.only(selectedKeys);
    EXPECT_EQ(onlyOne.size(), 1);
    EXPECT_EQ(onlyOne.first().primary(), firstPk);

    auto withoutOne = allProducts.except(selectedKeys);
    EXPECT_EQ(withoutOne.size(), allProducts.size() - 1);
}

TEST_F(CollectionTest, FreshAndLoadOnCategoriesAndStocks)
{
    migrateAndSeed();

    QEloquent::Collection<Category> categories = Category::all();
    ASSERT_GT(categories.size(), 0);

    QStringList categoryRelations{QStringLiteral("products")};
    auto refreshedCategories = categories.fresh(categoryRelations);
    EXPECT_EQ(refreshedCategories.size(), categories.size());

    categories.load(categoryRelations);
    EXPECT_EQ(categories.size(), refreshedCategories.size());

    QEloquent::Collection<Stock> stocks = Stock::all();
    ASSERT_GT(stocks.size(), 0);

    QStringList stockRelations{QStringLiteral("product")};
    stocks.load(stockRelations);
    EXPECT_GT(stocks.size(), 0);
}

TEST_F(CollectionTest, MigrateOnlyAllowsEmptyCollectionOperations)
{
    migrate();

    QEloquent::Collection<Product> emptyProducts;
    EXPECT_TRUE(emptyProducts.isEmpty());
    EXPECT_EQ(emptyProducts.find(QVariant(1)).id, 0);
}

// --- Serialization ---

TEST_F(CollectionTest, SerializeStandaloneSerializableAndModels)
{
    QEloquent::Collection<AuditEntry> audits;
    audits.append(AuditEntry(QStringLiteral("sync"), 200));

    QList<QEloquent::DataMap> auditMaps = audits.serialize(true);
    ASSERT_EQ(auditMaps.size(), 1);
    EXPECT_EQ(auditMaps[0].value(QStringLiteral("action")).toString(), QStringLiteral("sync"));
    EXPECT_EQ(auditMaps[0].value(QStringLiteral("code")).toInt(), 200);

    migrateAndSeed();
    QEloquent::Collection<Category> categories = Category::all();
    QList<QEloquent::DataMap> catMaps = categories.serialize(false);
    EXPECT_EQ(catMaps.size(), categories.size());
}

TEST_F(CollectionTest, SerializationContextAndStringHelpers)
{
    QEloquent::Collection<Tag> tags;
    EXPECT_FALSE(tags.serializationContext().isEmpty());
    EXPECT_EQ(TEST_STR(tags.serializationContext()),
              TEST_STR(tags.serializationContext().toStdString().c_str()));

    QStringList sampleList{QStringLiteral("one"), QStringLiteral("two")};
    auto converted = TEST_STR_LIST(sampleList);
    EXPECT_EQ(converted.size(), 2u);
}
