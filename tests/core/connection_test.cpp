#include <qeltest/test.h>

#include <QEloquent/connection.h>
#include <QEloquent/statement.h>

#include <QDateTime>
#include <QTimeZone>
#include <QSqlQuery>
#include <QVariant>

using QEloquent::Connection;
using QEloquent::Statement;
using QEloquent::Clause;

class ConnectionTest : public Test {};

TEST_F(ConnectionTest, nowReturnTimeInUtc)
{
    auto dbmsTime = connection.now();
    ASSERT_TRUE(dbmsTime) << (dbmsTime ? "" : dbmsTime.error().message());
    ASSERT_EQ(dbmsTime->timeZone(), QTimeZone::utc()) << "DBMS returned time in non UTC format";

    const QDateTime systemTime = QDateTime::currentDateTimeUtc();
    TEST_CMP_DATETIMES(dbmsTime.value(), systemTime, 1000);
}

TEST_F(ConnectionTest, bindingTest)
{
    int id = 1;
    migrateAndSeed();

    Statement select("SELECT id, name FROM Products");

    Clause where("WHERE", "id = ?");
    where.bind(id);
    select.addClause(where);

    auto result = connection.exec(select);
    ASSERT_TRUE(result.isOk()) << result.error().message();
    ASSERT_EQ(result->executedQuery(), "SELECT id, name FROM Products WHERE id = ?");
    ASSERT_EQ(result->boundValue(0).toInt(), id);
    ASSERT_TRUE(result->next());
    ASSERT_EQ(result->value(0).toInt(), id);
    ASSERT_EQ(result->value(1).toString(), "Apple");
}