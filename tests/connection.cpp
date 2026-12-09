#include <core/mytest.h>

#include <QEloquent/connection.h>

#include <QDateTime>
#include <QTimeZone>

using QEloquent::Connection;

class ConnectionTest : public MyTest
{
protected:
    Connection connection;

    void SetUp() override {
        MyTest::SetUp();
        connection = Connection::defaultConnection();
    }
};

TEST_F(ConnectionTest, nowReturnTimeInUtc)
{
    auto dbmsTime = connection.now();
    ASSERT_TRUE(dbmsTime) << (dbmsTime ? "" : TEST_STR(dbmsTime.error().message()));
    ASSERT_EQ(dbmsTime->timeZone(), QTimeZone::utc()) << "DBMS returned time in non UTC format";

    const QDateTime systemTime = QDateTime::currentDateTimeUtc();

    ASSERT_EQ(dbmsTime->date(), systemTime.date());
    ASSERT_EQ(dbmsTime->time().hour(), systemTime.time().hour());
    ASSERT_EQ(dbmsTime->time().minute(), systemTime.time().minute());
    ASSERT_NEAR(dbmsTime->time().second(), systemTime.time().second(), 10);
}