#ifndef TEST_H
#define TEST_H

#include <gtest/gtest.h>

#include <list>
#include <string>

#include <QEloquent/result.h>
#include <QEloquent/error.h>
#include <QEloquent/connection.h>

#include <QSqlError>
#include <QStringList>
#include <QMap>
#include <QDateTime>
#include <QTimeZone>

#define TEST_STR(str)       ::Test::convertString(str)
#define TEST_STR_LIST(list) ::Test::convertStringList(list)

#define TEST_CMP_DATETIMES(D1, D2, T) \
{ \
    const QDateTime d1 = ::Test::value<QDateTime>(D1); \
    const QDateTime d2 = ::Test::value<QDateTime>(D2); \
    ASSERT_EQ(d1.date().day(), d2.date().day()); \
    ASSERT_EQ(d1.date().month(), d2.date().month()); \
    ASSERT_EQ(d1.date().year(), d2.date().year()); \
    ASSERT_EQ(d1.time().hour(), d2.time().hour()); \
    ASSERT_EQ(d1.time().minute(), d2.time().minute()); \
    ASSERT_NEAR(d1.time().second(), d2.time().second(), T / 1000); \
    ASSERT_NEAR(d1.time().msec(), d2.time().msec(), T); \
}

#define TEST_CMP_DATES(D1, D2) \
    ASSERT_EQ((D1).day(), (D2).day()); \
    ASSERT_EQ((D1).month(), (D2).month()); \
    ASSERT_EQ((D1).year(), (D2).year());

#define TEST_CMP_TIMES(T1, T2, T) \
    ASSERT_EQ((T1).hour(), (T2).hour()); \
    ASSERT_EQ((T1).minute(), (T2).minute()); \
    ASSERT_NEAR((T1).second(), (T2).second(), T / 1000); \
    ASSERT_NEAR((T1).msec(), (T2).msec(), T);

class QDate;
class QTime;

class Test : public testing::Test
{
public:
    static QString testDataFile(const QString &fileName);
    static QByteArray readFile(const QString &fileName);
    static QByteArray cacheFile(const QString &fileName);
    static bool writeFile(const QString &fileName, const QByteArray &data);

    static std::string convertString(const char *str);
    static std::string convertString(const QByteArray &str);
    static std::string convertString(const QString &str);
    static std::list<std::string> convertStringList(const QStringList &list);

    template<typename T>
    T value(const T &v) { return v; }

protected:
    void SetUp() override;
    void TearDown() override;

    void migrate() { runSqlScript(testDataFile("store/structure.sql")); }
    void seed() { runSqlScript(testDataFile("store/content.sql")); }
    void migrateAndSeed() { migrate(); seed(); }
    void runSqlScript(const QString &sqlFileName);

    QEloquent::Connection connection;

private:
    static QMap<QString, QByteArray> s_fileCache;
};

#endif // TEST_H
