#include <qeltest/test.h>

#include <QEloquent/datamap.h>
#include <QEloquent/query.h>
#include <QEloquent/queryable.h>
#include <QEloquent/querygenerator.h>
#include <QEloquent/queryview.h>
#include <QEloquent/statement.h>

#include <type_traits>

using Generator = QEloquent::QueryGenerator;
using QEloquent::DataMap;
using QEloquent::Query;
using QEloquent::QueryCallback;
using QEloquent::Queryable;
using QEloquent::QueryView;

namespace {

class Proxy final : public QEloquent::QueryProxy<Proxy>
{
public:
    using QEloquent::QueryProxy<Proxy>::QueryProxy;
};

} // namespace

class QueryProxyTest : public Test {};

TEST_F(QueryProxyTest, ProxySemanticsAndTraits) {
    static_assert(!std::is_copy_assignable_v<Proxy>);
    static_assert(!std::is_move_assignable_v<Proxy>);
    static_assert(std::is_copy_constructible_v<Proxy>);
    static_assert(std::is_move_constructible_v<Proxy>);

    Query q;
    q.table("Products");

    Proxy p1(q);
    Proxy p2(p1);
    Proxy p3(std::move(p2));

    p1.where("active", 1);
    p3.andWhere("stock", ">", 0);

    ASSERT_EQ(Generator::selectStatement(q),
              "SELECT * FROM \"Products\" WHERE \"active\" = 1 AND \"stock\" > 0");
    ASSERT_EQ(Generator::selectStatement(p1.query()),
              "SELECT * FROM \"Products\" WHERE \"active\" = 1 AND \"stock\" > 0");
}

TEST_F(QueryProxyTest, TableRawSqlAndJoins) {
    Query q;
    Proxy p(q);

    Proxy &chained = p.table("Orders")
                         .innerJoin("Users", "Orders.user_id", "=", "Users.id")
                         .leftJoin("Coupons", "Orders.coupon_id", "=", "Coupons.id")
                         .rightJoin("Regions", "Orders.region_id", "=", "Regions.id")
                         .join("Audit", "Orders.id", "=", "Audit.order_id", "FULL");

    ASSERT_EQ(&chained, &p);
    ASSERT_EQ(Generator::selectStatement(q),
              "SELECT * FROM \"Orders\" "
              "INNER JOIN \"Users\" ON \"Orders\".\"user_id\" = \"Users\".\"id\" "
              "LEFT JOIN \"Coupons\" ON \"Orders\".\"coupon_id\" = \"Coupons\".\"id\" "
              "RIGHT JOIN \"Regions\" ON \"Orders\".\"region_id\" = \"Regions\".\"id\" "
              "FULL JOIN \"Audit\" ON \"Orders\".\"id\" = \"Audit\".\"order_id\"");

    Query rawQ;
    Proxy rawP(rawQ);
    rawP.raw("SELECT 1");
    const QueryView rawView(rawQ);
    ASSERT_TRUE(rawView.hasRawSql());
    ASSERT_EQ(rawView.rawSql(), "SELECT 1");

    Query sqlQ;
    Proxy sqlP(sqlQ);
    sqlP.raw("SELECT 2");
    const QueryView sqlView(sqlQ);
    ASSERT_TRUE(sqlView.hasRawSql());
    ASSERT_EQ(sqlView.rawSql(), "SELECT 2");
}

TEST_F(QueryProxyTest, WhereOverloadsAndCombinators) {
    Query q;
    q.table("Products");
    Proxy p(q);

    p.where("status", "active")
        .where("price", ">=", 10)
        .whereColumn("cost", "price")
        .whereColumn("min_price", "<", "price")
        .whereLike("name", "%Pro%")
        .whereIn("category_id", QVariantList{ 1, 2, 3 })
        .whereBetween("rating", 3, 5)
        .whereRaw("\"deleted_at\" IS NULL");

    const QString sql = Generator::selectStatement(q).fullQuery();
    ASSERT_NE(sql.indexOf("\"status\" = 'active'"), -1);
    ASSERT_NE(sql.indexOf("\"price\" >= 10"), -1);
    ASSERT_NE(sql.indexOf("\"cost\" = \"price\""), -1);
    ASSERT_NE(sql.indexOf("\"min_price\" < \"price\""), -1);
    ASSERT_NE(sql.indexOf("\"name\" LIKE '%Pro%'"), -1);
    ASSERT_NE(sql.indexOf("\"category_id\" IN (1, 2, 3)"), -1);
    ASSERT_NE(sql.indexOf("\"rating\" BETWEEN 3 AND 5"), -1);
    ASSERT_NE(sql.indexOf("\"deleted_at\" IS NULL"), -1);

    Query mapQ;
    mapQ.table("Users");
    Proxy mapP(mapQ);
    DataMap emptyMap;
    mapP.where(emptyMap);
    ASSERT_EQ(Generator::selectStatement(mapQ).fullQuery(), "SELECT * FROM \"Users\"");

    DataMap filters = { { "role", "admin" }, { "active", 1 } };
    mapP.where(filters);
    ASSERT_EQ(Generator::selectStatement(mapQ).fullQuery(),
              "SELECT * FROM \"Users\" WHERE \"role\" = 'admin' AND \"active\" = 1");
}

TEST_F(QueryProxyTest, WhereGroupsAnyAllNoneAndNot) {
    Query q;
    q.table("Users");
    Proxy p(q);

    p.where([](Query &sub) {
        sub.where("a", 1).orWhere("b", 2);
    });
    p.whereNot([](Query &sub) {
        sub.where("banned", 1);
    });
    p.whereAny({ "email", "username" }, "LIKE", "%@example.com");
    p.whereAll({ "verified", "active" }, "=", 1);
    p.whereNone({ "deleted", "archived" }, "=", 1);

    const QString sql = Generator::selectStatement(q).fullQuery();
    ASSERT_NE(sql.indexOf("(\"a\" = 1 OR \"b\" = 2)"), -1);
    ASSERT_NE(sql.indexOf("NOT (\"banned\" = 1)"), -1) << sql;
    ASSERT_NE(sql.indexOf("(\"email\" LIKE '%@example.com' OR \"username\" LIKE '%@example.com')"), -1);
    ASSERT_NE(sql.indexOf("(\"verified\" = 1 AND \"active\" = 1)"), -1);
    ASSERT_NE(sql.indexOf("NOT (\"deleted\" = 1 AND \"archived\" = 1)"), -1);
}

TEST_F(QueryProxyTest, AndWhereAndOrWhereMirrors) {
    Query q;
    q.table("Items");
    Proxy p(q);

    p.andWhere("x", 1)
        .andWhere("y", ">", 2)
        .andWhereColumn("a", "b")
        .andWhereColumn("c", "<>", "d")
        .andWhereLike("name", "A%")
        .andWhereIn("id", QVariantList{ 10, 20 })
        .andWhereBetween("n", 1, 9)
        .andWhereRaw("1 = 1")
        .orWhere("flag", 1)
        .orWhere("score", "!=", 0)
        .orWhereColumn("p", "q")
        .orWhereColumn("r", ">=", "s")
        .orWhereLike("tag", "vip%")
        .orWhereIn("tier", QVariantList{ "gold", "platinum" })
        .orWhereBetween("age", 18, 65)
        .orWhereRaw("2 = 2")
        .orWhereAny({ "k1", "k2" }, "=", "v")
        .orWhereAll({ "m1", "m2" }, "=", "v")
        .orWhereNone({ "n1", "n2" }, "=", "v")
        .orWhereNot([](Query &sub) { sub.where("blocked", 1); });

    const QString sql = Generator::selectStatement(q).fullQuery();
    ASSERT_NE(sql.indexOf("OR \"flag\" = 1"), -1);
    ASSERT_NE(sql.indexOf("OR \"tier\" IN ('gold', 'platinum')"), -1);
    ASSERT_NE(sql.indexOf("OR NOT (\"blocked\" = 1)"), -1);
}

TEST_F(QueryProxyTest, GroupByAndHavingVariants) {
    Query q;
    q.table("Orders");
    Proxy p(q);

    p.groupBy("user_id")
        .having("COUNT(*)", ">", 1)
        .havingColumn("SUM(total)", ">=", "AVG(total)")
        .havingRaw("MAX(total) > 50")
        .andHaving("MIN(total)", ">", 0)
        .andHavingColumn("SUM(paid)", "SUM(total)")
        .andHavingRaw("COUNT(id) < 1000")
        .orHaving("user_id", 42)
        .orHavingColumn("AVG(discount)", "<", "MAX(discount)")
        .orHavingRaw("SUM(refunds) = 0")
        .havingNot([](Query &sub) { sub.having("status", "fraud"); })
        .andHavingNot([](Query &sub) { sub.having("flagged", 1); })
        .orHavingNot([](Query &sub) { sub.having("chargeback", 1); });

    const QString sql = Generator::selectStatement(q).fullQuery();
    ASSERT_NE(sql.indexOf("GROUP BY \"user_id\""), -1);
    ASSERT_NE(sql.indexOf("HAVING "), -1);
    ASSERT_NE(sql.indexOf("OR "), -1);
    ASSERT_NE(sql.indexOf("NOT ("), -1);
}

TEST_F(QueryProxyTest, OrderingLimitOffsetWithTapAndWhen) {
    Query q;
    q.table("Posts");
    Proxy p(q);

    int tapped = 0;
    p.orderBy("id")
        .orderByAsc("title")
        .orderByDesc("published_at")
        .latest("created_at")
        .older("updated_at")
        .limit(25)
        .offset(50)
        .with("author")
        .with(QStringList{ "tags", "comments" })
        .tap([&tapped](Query &inner) {
            ++tapped;
            inner.limit(10);
        })
        .when(QString("published"), [](Proxy &builder, const QString &status) {
            builder.where("status", status);
        })
        .when(QString(), [](Proxy &builder, const QString &) {
            builder.where("should_not_appear", 1);
        });

    ASSERT_EQ(tapped, 1);
    ASSERT_EQ(QueryView(q).relations(), (QStringList{ "author", "tags", "comments" }));

    const QString sql = Generator::selectStatement(q).fullQuery();
    ASSERT_NE(sql.indexOf("LIMIT 10"), -1);
    ASSERT_NE(sql.indexOf("OFFSET 50"), -1);
    ASSERT_NE(sql.indexOf("\"status\" = 'published'"), -1);
    ASSERT_EQ(sql.indexOf("should_not_appear"), -1);
}