#include "driver.h"

#include <QSqlQuery>
#include <QSqlIndex>
#include <QSqlRecord>
#include <QSqlError>
#include <QDateTime>

namespace QEloquent {

QVariant BasicDriver::getOption(Option option) const
{
    const QSqlDatabase db = database();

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

    case Driver::Option::ConnectionOptions:
        return db.connectOptions();

    case Driver::Option::NumericalPrecision:
        return db.numericalPrecisionPolicy();
    }

    return QVariant();
}

void BasicDriver::setOption(Option option, const QVariant &val)
{
    QSqlDatabase db = database();

    switch (option) {
    case Driver::Option::Database:
        db.setDatabaseName(val.toString());
        break;

    case Driver::Option::User:
    case Driver::Option::Password:
    case Driver::Option::Host:
    case Driver::Option::Port:
    case Driver::Option::ConnectionOptions:
    case Driver::Option::NumericalPrecision:
        break;
    }
}

bool BasicDriver::isOpen() const
{
    return database().isOpen();
}

bool BasicDriver::open()
{
    return database().open();
}

void BasicDriver::close()
{
    return database().close();
}

bool BasicDriver::beginTransaction()
{
    return database().transaction();
}

bool BasicDriver::commitTransaction()
{
    return database().commit();
}

bool BasicDriver::rollbackTransaction()
{
    return database().rollback();
}

QSqlQuery BasicDriver::newQuery() const
{
    return QSqlQuery(database());
}

QStringList BasicDriver::tables(TableTypes types) const
{
    QSqlDatabase db = database();

    if (types == AllTables)
        return db.tables(QSql::AllTables);

    QStringList tables;

    auto append = [&tables, &types, &db](TableType type, QSql::TableType qtType) {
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

QSqlIndex BasicDriver::index(const QString &table, IndexType type) const
{
    switch (type) {
    case Driver::PrimaryIndex:
        return database().primaryIndex(table);
    }

    return QSqlIndex();
}

QSqlRecord BasicDriver::record(const QString &table) const
{
    return database().record(table);
}

QSqlError BasicDriver::lastError() const
{
    return database().lastError();
}

Result<QDateTime, Error> BasicDriver::now() const
{
    QSqlQuery q = newQuery();

    if (!q.exec("SELECT CURRENT_TIMESTAMP") || !q.next())
        return failWith(Error::fromSqlQuery(q));

    return q.value(0).toDateTime();
}

bool BasicDriver::isValid() const
{
    return database().isValid();
}

} // namespace QEloquent
