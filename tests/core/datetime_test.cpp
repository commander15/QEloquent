#include <qeltest/test.h>
#include <qeltest/simple/models.h>

#include <QDateTime>
#include <QTimeZone>

class DateTimeTest : public Test {};

TEST_F(DateTimeTest, parsingStringWithNoTzDataSucceed)
{
    const QEloquent::MetaObject *metaObject = QEloquent::MetaObject::from<SimpleProduct>();
    const QEloquent::MetaProperty prop = metaObject->property("createdAt");
    ASSERT_TRUE(prop.isValid());

    const QStringList strings = {
        // ISO-like timestamps
        "2026-12-11 14:12:38",
        "2026-12-11T14:12:38",
        "2026-12-11T14:12:38Z",

        // Fractional seconds (milliseconds & microseconds)
        "2026-12-11T14:12:38.500Z",
        "2026-12-11 14:12:38.123456",
        "2026-12-11T14:12:38.123+00:00",

        // Human-readable formats
        "2026/12/11 14:12:38",
    };

    for (const QString &str : strings) {
        const QVariant val = prop.fixValue(QVariant(str));

        QDateTime dt = val.toDateTime();
        ASSERT_TRUE(dt.isValid()) << "Occured when processing '" << TEST_STR(str) << "'";

        QDate date = dt.date();
        ASSERT_TRUE(date.isValid()) << "Occured when processing '" << TEST_STR(str) << "'";
        ASSERT_EQ(date.day(), 11) << "Occured when processing '" << TEST_STR(str) << "'";
        ASSERT_EQ(date.month(), 12) << "Occured when processing '" << TEST_STR(str) << "'";
        ASSERT_EQ(date.year(), 2026) << "Occured when processing '" << TEST_STR(str) << "'";

        QTime time = dt.time();
        ASSERT_TRUE(time.isValid()) << "Occured when processing '" << TEST_STR(str) << "'";
        ASSERT_EQ(time.hour(), 14) << "Occured when processing '" << TEST_STR(str) << "'";
        ASSERT_EQ(time.minute(), 12) << "Occured when processing '" << TEST_STR(str) << "'";
        ASSERT_EQ(time.second(), 38) << "Occured when processing '" << TEST_STR(str) << "'";

        QTimeZone zone = dt.timeZone();
        ASSERT_TRUE(zone.isValid()) << "Occured when processing '" << TEST_STR(str) << "'";
        ASSERT_EQ(TEST_STR(zone.id()), TEST_STR(QTimeZone::utc().id())) << "Occured when processing '" << TEST_STR(str) << "'";
    }
}