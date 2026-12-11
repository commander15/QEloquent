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

#define TEST_STR(str)       ::Test::convertString(str)
#define TEST_STR_LIST(list) ::Test::convertStringList(list)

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
