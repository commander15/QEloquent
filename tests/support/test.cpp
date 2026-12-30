#include "test.h"

#include <QEloquent/querygenerator.h>
#include <QEloquent/queryrunner.h>
#include <QEloquent/statement.h>

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QFile>
#include <QUrl>

using namespace QEloquent;

QString Test::testDataFile(const QString &fileName)
{
    return QStringLiteral(TEST_DATA_DIR) + '/' + fileName;
}

QByteArray Test::readFile(const QString &fileName)
{
    if (s_fileCache.contains(fileName))
        return s_fileCache.value(fileName);
    else
        return cacheFile(fileName);
}

QByteArray Test::cacheFile(const QString &fileName)
{
    QFile file(fileName);
    if (file.open(QIODevice::ReadOnly)) {
        const QByteArray buffer = file.readAll();
        s_fileCache.insert(fileName, buffer);
        return buffer;
    }

    return QByteArray();
}

bool Test::writeFile(const QString &fileName, const QByteArray &data)
{
    // We block writing on testdata
    if (fileName.startsWith(TEST_DATA_DIR))
        return false;

    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(data);
        file.flush();
        file.close();
        return true;
    } else {
        return false;
    }
}

std::string Test::convertString(const char *str)
{
    return std::string(str);
}

std::string Test::convertString(const QByteArray &str)
{
    return str.toStdString();
}

std::string Test::convertString(const QString &str)
{
    return str.toStdString();
}

std::list<std::string> Test::convertStringList(const QStringList &list)
{
    std::list<std::string> output;
    std::transform(list.begin(), list.end(), std::back_inserter(output), [](const QString &item) {
        return item.toStdString();
    });
    return output;
}

void Test::SetUp()
{
    QString dbName;
    if (strcmp(TEST_DB_NAME, ":memory:") == 0) {
        dbName = TEST_DB_NAME;
    } else {
        int index = rand();
        dbName = TEST_DB_NAME + QString::number(index);
    }

    connection = QEloquent::Connection::addConnection("sqlite");
    connection.setDatabaseName(dbName);
    ASSERT_TRUE(connection.open()) << "Can't open connection";
}

void Test::TearDown()
{
    connection = Connection();
    QEloquent::Connection::removeConnection("DB");

    if (strcmp(TEST_DB_NAME, ":memory:") != 0)
        QFile::remove(TEST_DB_NAME);
}

void Test::runSqlScript(const QString &sqlFileName)
{
    const QByteArray fileContent = readFile(sqlFileName);
    const QList<Statement> statements = QEloquent::QueryGenerator::statementsFromScriptContent(fileContent);

    for (const Statement &statement : statements) {
        auto result = QEloquent::QueryRunner::exec(statement, connection);
        ASSERT_TRUE(result.hasValue()) << (result.hasValue() ? "" : convertString(result.error().text()));
    }
}

QMap<QString, QByteArray> Test::s_fileCache;