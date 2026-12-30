#include "driver.h"
#include "driver_p.h"

#include <QEloquent/private/grammar_p.h>

#include <QSqlQuery>
#include <QSqlIndex>
#include <QSqlRecord>
#include <QSqlError>

#include <QDateTime>
#include <QUrl>
#include <QUrlQuery>

namespace QEloquent {

QtDriver::QtDriver(const DriverContainer &driver)
{
    if (driver.instance != nullptr)
        db = QtDatabase(driver.instance);
    else if (!driver.type.isEmpty())
        db = QtDatabase(driver.type);
}

QtDriver::~QtDriver()
{
    if (db.isOpen())
        db.close();
}

void QtDriver::init(const QString &connectionName)
{
    m_grammar.reset(makeGrammar(db.driver()));
}

QVariant QtDriver::getOption(Option option) const
{
    switch (option) {
    case Driver::Option::Database:
        return db.databaseName();

    case Driver::Option::User:
        return db.userName();

    case Driver::Option::Password:
        return db.password();

    case Driver::Option::Host:
        return db.hostName();

    case Driver::Option::Port:
        return db.port();

    case Driver::Option::Url:
        return QUrl();

    case Driver::Option::ConnectionOptions:
        return db.connectOptions();

    case Driver::Option::NumericalPrecision:
        return static_cast<int>(db.numericalPrecisionPolicy());
    }

    return QVariant();
}

bool QtDriver::setOption(Option option, const QVariant &val)
{
    switch (option) {
    case Driver::Option::Database:
        db.setDatabaseName(val.toString());
        break;

    case Driver::Option::User:
        db.setUserName(val.toString());
        break;

    case Driver::Option::Password:
        db.setPassword(val.toString());
        break;

    case Driver::Option::Host:
        db.setHostName(val.toString());
        break;

    case Driver::Option::Port:
        db.setPort(val.toInt());
        break;

    case Driver::Option::Url:
        return setupDatabaseFromUrl(db, val.toUrl());

    case Driver::Option::ConnectionOptions:
        db.setConnectOptions(val.toString());
        break;

    case Driver::Option::NumericalPrecision:
        db.setNumericalPrecisionPolicy(static_cast<QSql::NumericalPrecisionPolicy>(val.toInt()));
        break;
    }

    return true;
}

bool QtDriver::isOpen() const
{
    return db.isOpen();
}

bool QtDriver::open()
{
    return db.open();
}

void QtDriver::close()
{
    db.close();
}

bool QtDriver::beginTransaction()
{
    return db.transaction();
}

bool QtDriver::commitTransaction()
{
    return db.commit();
}

bool QtDriver::rollbackTransaction()
{
    return db.rollback();
}

QSqlQuery QtDriver::newQuery() const
{
    return QSqlQuery(db);
}

QStringList QtDriver::tables(TableTypes types) const
{
    if (types == AllTables)
        return db.tables(QSql::AllTables);

    QStringList tables;

    auto append = [&tables, &types, this](TableType type, QSql::TableType qtType) {
        if (!types.testFlag(type))
            return;

        QStringList tbls = db.tables(qtType);
        tables.append(tbls);
    };

    append(Tables, QSql::Tables);
    append(Views, QSql::Views);
    append(SystemTables, QSql::SystemTables);

    return tables;
}

QSqlIndex QtDriver::index(const QString &table, IndexType type) const
{
    switch (type) {
    case Driver::PrimaryIndex:
        return db.primaryIndex(table);
    }

    return QSqlIndex();
}

QSqlRecord QtDriver::record(const QString &table) const
{
    return db.record(table);
}

QSqlError QtDriver::lastError() const
{
    return db.lastError();
}

Result<QDateTime, Error> QtDriver::now() const
{
    QSqlQuery q(db);

    if (!q.exec("SELECT CURRENT_TIMESTAMP") || !q.next())
        return failWith(Error::fromSqlQuery(q));

    return q.value(0).toDateTime();
}

bool QtDriver::isValid() const
{
    return db.isValid();
}

bool QtDriver::setupDatabaseFromUrl(QSqlDatabase &db, const QUrl &url)
{
    if (url.isEmpty())
        return false;

    QString dbName = url.path();
    if (!dbName.isEmpty()) {
        dbName.removeFirst();
        dbName.replace("/", ".");
        db.setDatabaseName(dbName);
    }

    if (!url.userName().isEmpty())
        db.setUserName(url.userName());

    if (!url.password().isEmpty())
        db.setPassword(url.password());

    if (!url.host().isEmpty())
        db.setHostName(url.host());

    if (url.port() > 0)
        db.setPort(url.port());

    if (url.hasQuery()) {
        const QUrlQuery query(url.query());
        // Add connection options (if any)
        if (query.hasQueryItem("options"))
            db.setConnectOptions(query.queryItemValue("options"));

        // Add numerical preceision (if defined)
        if (query.hasQueryItem("numerical_precision")) {
            const QString precesion = query.queryItemValue("numerical_precision");
            if (precesion == "high")
                db.setNumericalPrecisionPolicy(QSql::HighPrecision);
            else if (precesion == "low")
                db.setNumericalPrecisionPolicy(QSql::LowPrecisionDouble);
        }
    }

    return true;
}

Grammar *QtDriver::makeGrammar(QSqlDriver *driver) const
{
    return new QtGrammar(driver);
}

} // namespace QEloquent
