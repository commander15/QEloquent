#include <qeltest/test.h>

#include <QEloquent/query.h>
#include <QEloquent/queryview.h>
#include <QEloquent/grammar.h>
#include <QEloquent/statement.h>
#include <QEloquent/datamap.h>

using QEloquent::Query;
using QEloquent::Grammar;
using QEloquent::Statement;
using QEloquent::Clause;
using QEloquent::DataMap;

class GrammarTest : public Test {};

TEST_F(GrammarTest, selectStatementOutputIsValid)
{
    Query q;
    q.select({"id", "barcode", "name"}).table("Products");
    q.join("Categories", "Categories.id", "=", "Products.category_id");
    q.where("name", "LIKE", "A%");
    q.andWhere([](Query &q) {
         q.where("barcode", "LIKE", "01%").orWhere("id", ">", 10);
     }).orWhereNot([](Query &q) {
        q.whereNull("description");
    });
    q.orderBy("created_at", Qt::AscendingOrder).orderBy("updated_at", Qt::DescendingOrder).having("quantity", ">", 50);
    q.limit(10).offset(14);

    Grammar *grammar = connection.grammar();
    ASSERT_NE(grammar, nullptr);

    Statement statement = grammar->selectStatement(q, true);
    ASSERT_EQ(statement.query(), "SELECT \"id\", \"barcode\", \"name\" FROM \"Products\"");
    ASSERT_TRUE(statement.bindings().isEmpty());

    const QList<Clause> clauses = statement.clauses();
    QVariantList bindings;
    ASSERT_EQ(clauses.size(), 6);

    const Clause &join = clauses.at(0);
    ASSERT_EQ(join.name(), "INNER JOIN");
    ASSERT_EQ(join.expression(), "\"Categories\" ON \"Categories\".\"id\" = \"Products\".\"category_id\"");
    bindings = join.bindings();
    ASSERT_EQ(bindings.size(), 0);

    const Clause &where = clauses.at(1);
    ASSERT_EQ(where.name(), "WHERE");
    ASSERT_EQ(where.expression(), "\"name\" LIKE ? AND (\"barcode\" LIKE ? OR \"id\" > ?) OR NOT (\"description\" IS NULL)");
    bindings = where.bindings();
    ASSERT_EQ(bindings.size(), 3);
    ASSERT_EQ(bindings[0], "A%");
    ASSERT_EQ(bindings[1], "01%");
    ASSERT_EQ(bindings[2], 10);

    const Clause &orderBy = clauses.at(2);
    ASSERT_EQ(orderBy.name(), "ORDER BY");
    ASSERT_EQ(orderBy.expression(), "\"created_at\" ASC, \"updated_at\" DESC");
    bindings = orderBy.bindings();
    ASSERT_EQ(bindings.size(), 0);

    const Clause &having = clauses.at(3);
    ASSERT_EQ(having.name(), "HAVING");
    ASSERT_EQ(having.expression(), "\"quantity\" > ?");
    bindings = having.bindings();
    ASSERT_EQ(bindings.size(), 1);
    ASSERT_EQ(bindings[0], 50);

    const Clause &limit = clauses.at(4);
    ASSERT_EQ(limit.name(), "LIMIT");
    ASSERT_EQ(limit.expression(), "10");
    bindings = limit.bindings();
    ASSERT_EQ(bindings.size(), 0);

    const Clause &offset = clauses.at(5);
    ASSERT_EQ(offset.name(), "OFFSET");
    ASSERT_EQ(offset.expression(), "14");
    bindings = offset.bindings();
    ASSERT_EQ(bindings.size(), 0);

    ASSERT_EQ(
        statement.fullQuery(),
        "SELECT \"id\", \"barcode\", \"name\" FROM \"Products\" "
        "INNER JOIN \"Categories\" ON \"Categories\".\"id\" = \"Products\".\"category_id\" "
        "WHERE \"name\" LIKE ? AND (\"barcode\" LIKE ? OR \"id\" > ?) OR NOT (\"description\" IS NULL) "
        "ORDER BY \"created_at\" ASC, \"updated_at\" DESC "
        "HAVING \"quantity\" > ? "
        "LIMIT 10 "
        "OFFSET 14"
        );
    bindings = statement.fullBinding();
    ASSERT_EQ(bindings.size(), 4);
    ASSERT_EQ(bindings.size(), 4);
    ASSERT_EQ(bindings[0], "A%");
    ASSERT_EQ(bindings[1], "01%");
    ASSERT_EQ(bindings[2], 10);
    ASSERT_EQ(bindings[3], 50);
}

TEST_F(GrammarTest, insertStatementOutputIsValid)
{
    DataMap map = {
        {"barcode", "019999999999"},
        {"name", "Widget"},
        {"description", QVariant()},
        {"quantity", 25}
    };

    Query q;
    q.table("Products");

    Grammar *grammar = connection.grammar();
    ASSERT_NE(grammar, nullptr);

    Statement statement = grammar->insertStatement(map, q, true);
    ASSERT_EQ(
        statement.query(),
        "INSERT INTO \"Products\" (\"barcode\", \"name\", \"description\", \"quantity\") VALUES (?, ?, ?, ?)"
        );
    ASSERT_TRUE(statement.clauses().isEmpty());

    const QVariantList bindings = statement.bindings();
    ASSERT_EQ(bindings.size(), 4);
    ASSERT_EQ(bindings[0], "019999999999");
    ASSERT_EQ(bindings[1], "Widget");
    ASSERT_TRUE(bindings[2].isNull());
    ASSERT_EQ(bindings[3], 25);

    ASSERT_EQ(
        statement.fullQuery(),
        "INSERT INTO \"Products\" (\"barcode\", \"name\", \"description\", \"quantity\") VALUES (?, ?, ?, ?)"
        );
    ASSERT_EQ(statement.fullBinding(), bindings);
}

TEST_F(GrammarTest, updateStatementOutputIsValid)
{
    DataMap map = {
        {"barcode", "019999999999"},
        {"name", "Updated Widget"},
        {"description", QVariant()},
        {"quantity", 40}
    };

    Query q;
    q.table("Products").where("id", "=", 7).whereNotNull("barcode");

    Grammar *grammar = connection.grammar();
    ASSERT_NE(grammar, nullptr);

    Statement statement = grammar->updateStatement(map, q, true);
    ASSERT_EQ(
        statement.query(),
        "UPDATE \"Products\" SET \"barcode\" = ?, \"name\" = ?, \"description\" = ?, \"quantity\" = ?"
        );

    const QVariantList setBindings = statement.bindings();
    ASSERT_EQ(setBindings.size(), 4);
    ASSERT_EQ(setBindings[0], "019999999999");
    ASSERT_EQ(setBindings[1], "Updated Widget");
    ASSERT_TRUE(setBindings[2].isNull());
    ASSERT_EQ(setBindings[3], 40);

    const QList<Clause> clauses = statement.clauses();
    ASSERT_EQ(clauses.size(), 1);

    const Clause &where = clauses.at(0);
    ASSERT_EQ(where.name(), "WHERE");
    ASSERT_EQ(where.expression(), "\"id\" = ? AND \"barcode\" IS NOT NULL");
    ASSERT_EQ(where.bindings().size(), 1);
    ASSERT_EQ(where.bindings()[0], 7);

    ASSERT_EQ(
        statement.fullQuery(),
        "UPDATE \"Products\" SET \"barcode\" = ?, \"name\" = ?, \"description\" = ?, \"quantity\" = ? "
        "WHERE \"id\" = ? AND \"barcode\" IS NOT NULL"
        );

    const QVariantList fullBindings = statement.fullBinding();
    ASSERT_EQ(fullBindings.size(), 5);
    ASSERT_EQ(fullBindings[0], "019999999999");
    ASSERT_EQ(fullBindings[1], "Updated Widget");
    ASSERT_TRUE(fullBindings[2].isNull());
    ASSERT_EQ(fullBindings[3], 40);
    ASSERT_EQ(fullBindings[4], 7);
}

TEST_F(GrammarTest, deleteStatementOutputIsValid)
{
    Query q;
    q.table("Products").where("id", "=", 7).whereNull("deleted_at");

    Grammar *grammar = connection.grammar();
    ASSERT_NE(grammar, nullptr);

    Statement statement = grammar->deleteStatement(q, true);
    ASSERT_EQ(statement.query(), "DELETE FROM \"Products\"");
    ASSERT_TRUE(statement.bindings().isEmpty());

    const QList<Clause> clauses = statement.clauses();
    ASSERT_EQ(clauses.size(), 1);

    const Clause &where = clauses.at(0);
    ASSERT_EQ(where.name(), "WHERE");
    ASSERT_EQ(where.expression(), "\"id\" = ? AND \"deleted_at\" IS NULL");
    ASSERT_EQ(where.bindings().size(), 1);
    ASSERT_EQ(where.bindings()[0], 7);

    ASSERT_EQ(
        statement.fullQuery(),
        "DELETE FROM \"Products\" WHERE \"id\" = ? AND \"deleted_at\" IS NULL"
        );

    const QVariantList fullBindings = statement.fullBinding();
    ASSERT_EQ(fullBindings.size(), 1);
    ASSERT_EQ(fullBindings[0], 7);
}