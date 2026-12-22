#include "driver.h"
#include "driver_p.h"
#include "driverfactory.h"

#include <QSqlIndex>
#include <QSqlField>

namespace QEloquent {

Driver::Driver(QSqlDriver *qtDriver, QObject *parent)
    : QSqlDriver(parent)
    , d_ptr(new DriverPrivate(qtDriver))
{}

Driver::~Driver() = default;

QString Driver::fixedIdentifier(const QString &identifier, IdentifierType type) const
{
    if (!identifier.contains('.'))
        return identifier;

    QStringList fixed = identifier.split('.');
    fixIdentifier(fixed, type);
    return fixed.join('.');
}

void Driver::fixIdentifier(QStringList &identifier, IdentifierType type) const
{
    switch (type) {
    case QSqlDriver::FieldName:
    case QSqlDriver::TableName:
        if (identifier.size() > 2)
            identifier.remove(0, identifier.size() - 2);
        break;
    }
}

QString Driver::formatValue(const QVariant &value) const
{
    QSqlField field(QString(), value.metaType());
    field.setValue(value);
    return d_ptr->sql->formatValue(field, false);
}

bool Driver::isOpen() const
{
    return QSqlDriver::isOpen();
}

bool Driver::beginTransaction()
{
    return d_ptr->sql->beginTransaction();
}

bool Driver::commitTransaction()
{
    return d_ptr->sql->commitTransaction();
}

bool Driver::rollbackTransaction()
{
    return d_ptr->sql->rollbackTransaction();
}

QStringList Driver::tables(QSql::TableType tableType) const
{
    return d_ptr->sql->tables(tableType);
}

QSqlIndex Driver::primaryIndex(const QString &tableName) const
{
    return d_ptr->sql->primaryIndex(tableName);
}

QSqlRecord Driver::record(const QString &table) const
{
    return d_ptr->sql->record(table);
}

QString Driver::formatValue(const QSqlField &field, bool trimStrings) const
{
    return d_ptr->sql->formatValue(field, trimStrings);
}

QString Driver::escapeIdentifier(const QString &identifier, IdentifierType type) const
{
    if (!identifier.contains(QLatin1Char('.')))
        return d_ptr->sql->escapeIdentifier(identifier, type);

    QStringList parts = identifier.split('.');
    fixIdentifier(parts, type);

    for (qsizetype i = 0; i < parts.size(); ++i) {
        const IdentifierType partType =
            (type == FieldName)
                ? ((i == parts.size() - 1) ? FieldName : TableName)
                : type;
        parts[i] = d_ptr->sql->escapeIdentifier(parts[i], partType);
    }

    return parts.join(QLatin1Char('.'));
}

QString Driver::sqlStatement(StatementType type, const QString &tableName, const QSqlRecord &rec, bool preparedStatement) const
{
    return d_ptr->sql->sqlStatement(type, fixedIdentifier(tableName, TableName), rec, preparedStatement);
}

QVariant Driver::handle() const
{
    return d_ptr->sql->handle();
}

bool Driver::hasFeature(DriverFeature f) const
{
    return d_ptr->sql->hasFeature(f);
}

void Driver::close()
{
    d_ptr->sql->close();
}

QSqlResult *Driver::createResult() const
{
    return d_ptr->sql->createResult();
}

bool Driver::open(const QString &db, const QString &user, const QString &password, const QString &host, int port, const QString &connOpts)
{
    return d_ptr->sql->open(db, user, password, host, port, connOpts);
}

bool Driver::subscribeToNotification(const QString &name)
{
    return d_ptr->sql->subscribeToNotification(name);
}

bool Driver::unsubscribeFromNotification(const QString &name)
{
    return d_ptr->sql->unsubscribeFromNotification(name);
}

QStringList Driver::subscribedToNotifications() const
{
    return d_ptr->sql->subscribedToNotifications();
}

bool Driver::isIdentifierEscaped(const QString &identifier, IdentifierType type) const
{
    return d_ptr->sql->isIdentifierEscaped(identifier, type);
}

QString Driver::stripDelimiters(const QString &identifier, IdentifierType type) const
{
    return d_ptr->sql->stripDelimiters(identifier, type);
}

int Driver::maximumIdentifierLength(IdentifierType type) const
{
    return d_ptr->sql->maximumIdentifierLength(type);
}

bool Driver::cancelQuery()
{
    return d_ptr->sql->cancelQuery();
}

void Driver::setOpen(bool o)
{
    QSqlDriver::setOpen(o);
}

void Driver::setOpenError(bool e)
{
    QSqlDriver::setOpenError(e);
}

void Driver::setLastError(const QSqlError &e)
{
    QSqlDriver::setLastError(e);
}

} // namespace QEloquent
