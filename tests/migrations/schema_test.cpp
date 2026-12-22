#include <qeltest/test.h>

#include <QEloquent/schema.h>

#include <QVariant>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlRecord>
#include <QSqlField>

using Blueprint = QEloquent::TableBlueprint;

class SchemaTest : public Test {};

TEST_F(SchemaTest, SimpleTableCreationSucceed) {
    QEloquent::Schema::create("tests", [](Blueprint &table) {
        table.id();
        table.string("name", 30);
        table.string("first_name", 15).nullable();
        table.date("birth_date");
        table.string("email", 100).unique();
        table.doubleNumber("height").min(0.0).max(3.0);
        table.character("sex", 1).check("sex = 'M' OR sex = 'F'");
        table.boolean("completed").defaultValue(true);
        table.timestamps();
    });

    const QSqlRecord record = connection.database().record("tests");
    ASSERT_EQ(record.count(), 10) << "Incorrect field number";

    QSqlField field;

    field = record.field(0);
    ASSERT_EQ(field.name(), "id");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<int>().name());
    ASSERT_TRUE(field.isAutoValue());
    ASSERT_EQ(field.requiredStatus(), QSqlField::Optional);

    field = record.field(1);
    ASSERT_EQ(field.name(), "name");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<QString>().name());
    if (field.length() > 0) ASSERT_EQ(field.length(), 30);
    ASSERT_EQ(field.requiredStatus(), QSqlField::Required);

    field = record.field(2);
    ASSERT_EQ(field.name(), "first_name");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<QString>().name());
    if (field.length() > 0) ASSERT_EQ(field.length(), 15);
    ASSERT_EQ(field.requiredStatus(), QSqlField::Optional);

    field = record.field(3);
    ASSERT_EQ(field.name(), "birth_date");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<QString>().name());
    ASSERT_EQ(field.requiredStatus(), QSqlField::Required);

    field = record.field(4);
    ASSERT_EQ(field.name(), "email");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<QString>().name());
    if (field.length() > 0) ASSERT_EQ(field.length(), 100);
    ASSERT_EQ(field.requiredStatus(), QSqlField::Required);

    field = record.field(5);
    ASSERT_EQ(field.name(), "height");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<double>().name());
    ASSERT_EQ(field.requiredStatus(), QSqlField::Required);

    field = record.field(6);
    ASSERT_EQ(field.name(), "sex");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<QString>().name());
    if (field.length() > 0) ASSERT_EQ(field.length(), 1);
    ASSERT_EQ(field.requiredStatus(), QSqlField::Required);

    field = record.field(7);
    ASSERT_EQ(field.name(), "completed");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<int>().name());
    if (field.length() > 0) ASSERT_EQ(field.length(), 1);
    ASSERT_EQ(field.requiredStatus(), QSqlField::Required);

    field = record.field(8);
    ASSERT_EQ(field.name(), "created_at");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<QString>().name());
    ASSERT_EQ(field.requiredStatus(), QSqlField::Required);

    field = record.field(9);
    ASSERT_EQ(field.name(), "updated_at");
    ASSERT_EQ(field.metaType().name(), QMetaType::fromType<QString>().name());
    ASSERT_EQ(field.requiredStatus(), QSqlField::Optional);
}

TEST_F(SchemaTest, ExistingTableCreationFail) {
    migrate();

    try {
        QEloquent::Schema::create("Products", [](Blueprint &table) {
            table.id();
            table.string("name", 30);
            table.timestamps();
        });

        // Must not reach here
        ASSERT_TRUE(false);
    } catch (const QEloquent::SchemaException &e) {
        const QStringList expected = {
            R"(CREATE TABLE "Products" ()",
            R"("id" INTEGER PRIMARY KEY AUTOINCREMENT, )",
            R"("name" TEXT NOT NULL, )",
            R"("created_at" TEXT NOT NULL, )",
            R"("updated_at" TEXT)",
            R"())"
        };

        ASSERT_EQ(e.statement, expected.join(QString()));
        ASSERT_TRUE(e.error.isValid());
        ASSERT_EQ(e.error.type(), QSqlError::StatementError) << e.error.text();
        ASSERT_EQ(e.error.nativeErrorCode(), "1");
    }
}

TEST_F(SchemaTest, ExistingTableDropSucceed) {
    migrate();

    try {
        QEloquent::Schema::drop("Products");
    } catch (const QEloquent::SchemaException &e) {
        ASSERT_TRUE(false) << e.error.text();
    }
}

TEST_F(SchemaTest, UnexistingTableDropFail) {
    try {
        QEloquent::Schema::drop("Products");

        // Must not reach here
        ASSERT_TRUE(false);
    } catch (const QEloquent::SchemaException &e) {
        ASSERT_EQ(e.statement, R"(DROP TABLE "Products")");
        ASSERT_TRUE(e.error.isValid());
        ASSERT_EQ(e.error.type(), QSqlError::StatementError) << e.error.text();
        ASSERT_EQ(e.error.nativeErrorCode(), "1");
    }
}

TEST_F(SchemaTest, ExistingTableDropIfExistsSucceed) {
    migrate();

    try {
        QEloquent::Schema::dropIfExists("Products");
    } catch (const QEloquent::SchemaException &e) {
        ASSERT_TRUE(false) << e.error.text();
    }
}

TEST_F(SchemaTest, UnexistingTableDropIfExistsSucceed) {
    try {
        QEloquent::Schema::dropIfExists("Products");
    } catch (const QEloquent::SchemaException &e) {
        ASSERT_TRUE(false) << e.error.text();
    }

}
