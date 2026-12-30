#include <qeltest/test.h>

#include <QEloquent/query.h>
#include <QEloquent/queryview.h>
#include <QEloquent/querygenerator.h>
#include <QEloquent/datamap.h>
#include <QEloquent/statement.h>

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
#   include <QEloquent/tableblueprint.h>
using QEloquent::TableBlueprint;
#endif

using Generator = QEloquent::QueryGenerator;
using QEloquent::DataMap;
using QEloquent::Query;
using QEloquent::Statement;

class QueryGeneratorTest : public Test {};

TEST_F(QueryGeneratorTest, ValidQueryProducesValidSelectStatement) {
    Query query;
    query.table("Products");

    const Statement statement1 = Generator::selectStatement(query);
    ASSERT_EQ(statement1, "SELECT * FROM \"Products\"");

    query.selectRaw("SUM(count)");
    const Statement statement2 = Generator::selectStatement(query);
    ASSERT_EQ(statement2, "SELECT SUM(count) FROM \"Products\"");

    query.select(QStringList() << "id" << "name");
    const Statement statement3 = Generator::selectStatement(query);
    ASSERT_EQ(statement3, "SELECT \"id\", \"name\" FROM \"Products\"");

    const QList<QPair<QString, QString>> aliasedItems = { { "id", "productId" }, { "SUM(category_id)", "in_category"} };
    query.select(aliasedItems);
    const Statement statement4 = Generator::selectStatement(query);
    ASSERT_EQ(statement4, "SELECT \"id\" AS \"productId\", \"SUM(category_id)\" AS \"in_category\" FROM \"Products\"");

    query.select(QStringList()).where("name", "LIKE", "A%").orWhere("description", "LIKE", "T%");
    const Statement statement5 = Generator::selectStatement(query);
    ASSERT_EQ(statement5, "SELECT * FROM \"Products\" WHERE \"name\" LIKE 'A%' OR \"description\" LIKE 'T%'");

    query.select(QStringList()).where([](Query &q) {
        q.where("good", QVariant()).orWhere("bad", "<>", QVariant());
    });
    const Statement statement6 = Generator::selectStatement(query);
    ASSERT_EQ(statement6, "SELECT * FROM \"Products\" WHERE \"name\" LIKE 'A%' OR \"description\" LIKE 'T%' AND (\"good\" IS NULL OR \"bad\" IS NOT NULL)");
}

TEST_F(QueryGeneratorTest, ValidQueryAndDataProducesValidInsertStatement) {
    DataMap data = {
        { "name", "Apple" },
    };

    Query query;
    query.table("Products");

    const Statement statement1 = Generator::insertStatement(data, query);
    ASSERT_EQ(statement1, "INSERT INTO \"Products\" (\"name\") VALUES ('Apple')");

    data.insert("description", "Red fruit");
    data.insert("price", 1.5);
    const Statement statement2 = Generator::insertStatement(data, query);
    ASSERT_EQ(statement2, "INSERT INTO \"Products\" (\"name\", \"description\", \"price\") VALUES ('Apple', 'Red fruit', 1.5)");
}

TEST_F(QueryGeneratorTest, ValidQueryAndDataProducesValidUpdateStatement) {
    DataMap data = {
        { "name", "Apple" },
    };

    Query query;
    query.where("id", 1);
    query.table("Products");

    const Statement statement1 = Generator::updateStatement(data, query);
    ASSERT_EQ(statement1, "UPDATE \"Products\" SET \"name\" = 'Apple' WHERE \"id\" = 1");

    data.insert("description", "Red fruit");
    data.insert("price", 1.5);
    const Statement statement2 = Generator::updateStatement(data, query);
    ASSERT_EQ(statement2, "UPDATE \"Products\" SET \"name\" = 'Apple', \"description\" = 'Red fruit', \"price\" = 1.5 WHERE \"id\" = 1");
}

TEST_F(QueryGeneratorTest, ValidQueryProducesValidDeleteStatement) {
    Query query;
    query.table("Products");

    const Statement statement1 = Generator::deleteStatement(query);
    ASSERT_EQ(statement1, "DELETE FROM \"Products\"");

    query.where("id", 1);
    const Statement statement2 = Generator::deleteStatement(query);
    ASSERT_EQ(statement2, "DELETE FROM \"Products\" WHERE \"id\" = 1");
}

#ifdef QELOQUENT_MIGRATIONS_SUPPORT

TEST_F(QueryGeneratorTest, ValidBlueprintProducesValidStatement) {
    TableBlueprint table = TableBlueprint::create("tests", true, connection.connectionName());
    table.id();
    table.string("name", 30);
    table.doubleNumber("height").min(0.0).max(3.0);
    table.character("sex", 1).in({ "M", "F" });


    const QStringList expected = {
        R"(CREATE TABLE "tests" ()",
        R"("id" INTEGER PRIMARY KEY AUTOINCREMENT, )",
        R"("name" TEXT NOT NULL, )",
        R"("height" REAL NOT NULL, )",
        R"("sex" TEXT NOT NULL, )",
        R"(CONSTRAINT ck_tests_height CHECK("height" >= 0 AND "height" <= 3), )",
        R"(CONSTRAINT ck_tests_sex CHECK("sex" IN ('M', 'F')))"
        R"())"
    };

    const QList<Statement> statements = Generator::createTableStatements(table, connection);
    ASSERT_EQ(statements.count(), 1);
    ASSERT_EQ(statements.first(), expected.join(QString()));
}

#endif
