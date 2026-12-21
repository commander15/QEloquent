#include <qeltest/test.h>

#include <QEloquent/connection.h>

#include <QDateTime>
#include <QTimeZone>

using QEloquent::Connection;

class ConnectionTest : public Test {};

TEST_F(ConnectionTest, nowReturnTimeInUtc)
{
    auto dbmsTime = connection.now();
    ASSERT_TRUE(dbmsTime) << (dbmsTime ? "" : TEST_STR(dbmsTime.error().message()));
    ASSERT_EQ(TEST_STR(dbmsTime->timeZone().id()), TEST_STR(QTimeZone::utc().id())) << "DBMS returned time in non UTC format";

    const QDateTime systemTime = QDateTime::currentDateTimeUtc();
    TEST_CMP_DATETIMES(dbmsTime.value(), systemTime, 1000);
}