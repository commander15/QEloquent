#include "serialization_test.h"

class SimpleCRUDTest : public Serialization {};

TEST_F(SimpleCRUDTest, RetrieveValidInstanceForExistingRecord) {
    // Migration and seeding
    migrateAndSeed();

    // Retrieve apple
    auto result = SimpleProduct::find(1);
    ASSERT_TRUE(result) << (result ? "" : result.error().text());

    // Check it
    const SimpleProduct product = result.value();
    auto checkResult = isReallyAnApple(product);
    ASSERT_TRUE(checkResult) << (checkResult ? "" : checkResult.error());
}

TEST_F(SimpleCRUDTest, RetrieveValidInstancesForExistingRecords) {
    // Migration and seeding
    migrateAndSeed();

    // Retrieve apple, banana and milk
    auto result = SimpleProduct::all();
    ASSERT_TRUE(result) << (result ? "" : result.error().text());
    ASSERT_EQ(result->count(), 3);

    // Cheking results
    Result<bool, QString> checkResult;

    const SimpleProduct apple = result->at(0);
    checkResult = isReallyAnApple(apple);
    ASSERT_TRUE(checkResult) << (checkResult ? "" : checkResult.error());

    const SimpleProduct banana = result->at(1);
    checkResult = isReallyABanana(banana);
    ASSERT_TRUE(checkResult) << (checkResult ? "" : checkResult.error());

    const SimpleProduct milk = result->at(2);
    checkResult = isReallyMilk(milk);
    ASSERT_TRUE(checkResult) << (checkResult ? "" : checkResult.error());
}

TEST_F(SimpleCRUDTest, StoreValidInstanceToDB) {
    // Migration
    migrateAndSeed();

    // Saving
    SimpleProduct kivo;
    kivo.name = "Kivo";
    kivo.description = "Milky way";
    kivo.price = 2.5;
    kivo.barcode = "45648486454";
    kivo.setProperty("categoryId", 2); // Milky
    ASSERT_TRUE(kivo.save()) << kivo.lastError().text();
    ASSERT_EQ(kivo.id, 4) << "Kivo got id " + QString::number(kivo.id);

    // Checking
    auto result = connection.exec("SELECT * FROM Products WHERE id = 4");
    ASSERT_TRUE(result) << (result ? "" : result.error().text());
    ASSERT_TRUE(result->next()) << "Kivo record not found";

    // Clone for comparison
    SimpleProduct clone;
    clone.fill(result->record());

    // Comparing
    auto comparison = isReally(clone, kivo);
    ASSERT_TRUE(comparison) << (comparison ? "" : comparison.error());
}

TEST_F(SimpleCRUDTest, UpdateValidInstanceOnDB) {
    // Migration
    migrateAndSeed();

    auto findResult = SimpleProduct::find(1);
    ASSERT_TRUE(findResult) << (findResult ? "" : findResult.error().text());

    SimpleProduct apple = findResult.value();
    apple.name = "Bio Apple"; // Changing name

    // Saving changes
    ASSERT_TRUE(apple.save()) << apple.lastError().text();

    // Checking
    auto result = connection.exec("SELECT name FROM Products WHERE id = 1");
    ASSERT_TRUE(result) << (result ? "" : result.error().text());
    ASSERT_TRUE(result->next()) << "Bio Apple not found";
    ASSERT_EQ(result->value(0).toString(), "Bio Apple");
}

TEST_F(SimpleCRUDTest, DeleteValidInstanceOnDB) {
    // Migration
    migrateAndSeed();

    auto findResult = SimpleProduct::find(1);
    ASSERT_TRUE(findResult) << (findResult ? "" : findResult.error().text());

    SimpleProduct apple = findResult.value();
    ASSERT_TRUE(apple.deleteData()) << (findResult ? "" : findResult.error().text());

    // Checking
    auto result = connection.exec("SELECT id FROM Products WHERE id = 1");
    ASSERT_TRUE(result) << (result ? "" : result.error().text());
    ASSERT_FALSE(result->next()) << "Bio Apple still there found";
}

TEST_F(SimpleCRUDTest, DeleteValidInstancesOnDB) {
    // Migration
    migrateAndSeed();

    // Fruits
    auto removeResult = SimpleProduct::where("category_id", 1).deleteData();
    ASSERT_TRUE(removeResult) << (removeResult ? "" : removeResult.error().text());
    ASSERT_EQ(removeResult.value(), 2); // 2 records deleted

    // Checking
    auto result = connection.exec("SELECT COUNT(id) FROM Products WHERE category_id = 1");
    ASSERT_TRUE(result) << (result ? "" : result.error().text());
    ASSERT_TRUE(result->next());
    ASSERT_EQ(result->value(0).toInt(), 0); // No records remain
}
