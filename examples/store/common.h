#ifndef COMMON_H
#define COMMON_H

#include <QEloquent/result.h>

void debug();

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
QEloquent::Result<int> migrate();
void rollbackMigrations();
#else

#include <QEloquent/querygenerator.h>
#include <QEloquent/statement.h>
#include <QEloquent/queryrunner.h>

#include <QSqlQuery>

inline QEloquent::Result<int> migrate()
{
    QString file = QStringLiteral(TEST_DATA_DIR) + "/store/structure.sql";
    auto statements = QEloquent::QueryGenerator::statementsFromScriptFile(file);
    for (const auto &s : std::as_const(statements)) {
        auto res = QEloquent::QueryRunner::exec(s);
        if (!res) return QEloquent::failWith(res.error());
    }
    return statements.size();
}

inline void rollbackMigrations()
{
    //
}

#endif

#ifdef QELOQUENT_SEEDING_SUPPORT
QEloquent::Result<int> seed();
#else

#include <QEloquent/querygenerator.h>
#include <QEloquent/statement.h>
#include <QEloquent/queryrunner.h>

#include <QSqlQuery>

inline QEloquent::Result<int> seed()
{
    QString file = QStringLiteral(TEST_DATA_DIR) + "/store/content.sql";
    auto statements = QEloquent::QueryGenerator::statementsFromScriptFile(file);
    for (const auto &s : std::as_const(statements)) {
        auto res = QEloquent::QueryRunner::exec(s);
        if (!res) return QEloquent::failWith(res.error());
    }
    return statements.size();
}

#endif

#endif // COMMON_H
