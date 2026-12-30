#include "connection.h"
#include "connection_p.h"

#include <QEloquent/error.h>
#include <QEloquent/driver.h>
#include <QEloquent/driverfactory.h>
#include <QEloquent/statement.h>

#include <QDateTime>
#include <QTimeZone>
#include <QElapsedTimer>
#include <QUrl>

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>

namespace QEloquent {

class ConnectionData : public QSharedData
{
public:
    ~ConnectionData() { if (driver != nullptr) delete driver; }

    QString connectionName;
    Driver *driver = nullptr;

    QDateTime lastNow;
    QElapsedTimer nowTimer;
};

/*!
 * @class QEloquent::Connection
 * @brief Manages database connections and transactions.
 *
 * Connection is a thin wrapper around QSqlDatabase that provides easy management
 * of multiple named connections and support for default connections.
 */

/*!
 * @brief Constructs a null connection.
 */
Connection::Connection()
    : data{new ConnectionData()}
{
    data->driver = new DummyDriver();
}

/*!
 * @brief Copy constructor.
 */
Connection::Connection(const Connection &rhs)
    : data{rhs.data}
{}

/*!
 * @brief Move constructor.
 */
Connection::Connection(Connection &&rhs)
    : data{std::move(rhs.data)}
{}

Connection::Connection(ConnectionData *data)
    : data(data)
{}

/*!
 * @brief Copy assignment operator.
 */
Connection &Connection::operator=(const Connection &rhs)
{
    if (this != &rhs)
        data = rhs.data;
    return *this;
}

/*!
 * @brief Move assignment operator.
 */
Connection &Connection::operator=(Connection &&rhs)
{
    if (this != &rhs)
        data = std::move(rhs.data);
    return *this;
}

/*!
 * @brief Destructor.
 */
Connection::~Connection() = default;

/*!
 * @brief Returns the name of the connection.
 */
QString Connection::connectionName() const
{
    return data->connectionName;
}

QString Connection::databaseName() const
{
    return data->driver->getOption(Driver::Option::Database).toString();
}

void Connection::setDatabaseName(const QString &name)
{
    data->driver->setOption(Driver::Option::Database, name);
}

QString Connection::hostName() const
{
    return data->driver->getOption(Driver::Option::Host).toString();
}

void Connection::setHostName(const QString &name)
{
    data->driver->setOption(Driver::Option::Host, name);
}

int Connection::port() const
{
    return data->driver->getOption(Driver::Option::Port).toInt();
}

void Connection::setPort(int port)
{
    data->driver->setOption(Driver::Option::Port, port);
}

/*!
 * @brief Returns true if the connection is currently open.
 */
bool Connection::isOpen() const
{
    return data->driver->isOpen();
}

/*!
 * @brief Opens the connection using pre-configured parameters.
 */
bool Connection::open()
{
    return data->driver->open();
}

/*!
 * @brief Opens the connection with specific credentials.
 */
bool Connection::open(const QString &user, const QString &password)
{
    data->driver->setOption(Driver::Option::User, user);
    data->driver->setOption(Driver::Option::Password, password);
    return data->driver->open();
}

/*!
 * @brief Closes the connection.
 */
void Connection::close()
{
    data->driver->close();
}

/*!
 * @brief Begins a SQL transaction.
 */
bool Connection::beginTransaction()
{
    return data->driver->beginTransaction();
}

/*!
 * @brief Commits the current SQL transaction.
 */
bool Connection::commitTransaction()
{
    return data->driver->commitTransaction();
}

/*!
 * @brief Rolls back the current SQL transaction.
 */
bool Connection::rollbackTransaction()
{
    return data->driver->rollbackTransaction();
}

/*!
 * \brief Get current timestamp from the database.
 * \param precision The required time precision level.
 * \return Current time or error
 */
Result<QDateTime, Error> Connection::now(TimePrecision precision) const
{
    // Determine refresh interval
    qint64 intervalMs;
    switch (precision) {
    case TimePrecision::HighPrecision:       intervalMs = 30000LL;    break;  // 30 seconds
    case TimePrecision::RealTimePrecision:   intervalMs = 10000LL;    break;  // 10 seconds
    case TimePrecision::LowPrecision:        intervalMs = 21600000LL; break;  // 6 hours
    case TimePrecision::DefaultPrecision:
    default:                                 intervalMs = 3600000LL;  break;  // 1 hour
    }

    // Cache hit: return adjusted cached time
    if (data->lastNow.isValid() &&
        data->nowTimer.isValid() &&
        data->nowTimer.elapsed() < intervalMs)
    {
        return data->lastNow.addMSecs(data->nowTimer.elapsed());
    }

    // Cache miss or stale: refresh from DB
    auto result = data->driver->now();

    if (!result)
        return failWith(result.error());

    if (!result->isValid()) {
        return failWith(Error(Error::DatabaseError, "Invalid timestamp from DB"));
    }

    // Update cache
    data->lastNow = *result;
    if (data->nowTimer.isValid())
        data->nowTimer.restart();
    else
        data->nowTimer.start();

    return *result;
}

QStringList Connection::tables() const
{
    return data->driver->tables();
}

QSqlRecord Connection::record(const QString &tableName) const
{
    return data->driver->record(tableName);
}

/*!
 * @brief Executes a raw SQL query on this connection.
 */
Result<QSqlQuery, Error> Connection::exec(const QString &query, bool cache) const
{
    Statement s(query);
    return exec(s, cache);
}

/*!
 * @brief Executes an SQL statement query on this connection.
 */
Result<QSqlQuery, Error> Connection::exec(const Statement &statement, bool cache) const
{
    QSqlQuery q = data->driver->newQuery();
    q.setForwardOnly(!cache);

    const QVariantList bindings = statement.fullBinding();
    if (bindings.isEmpty()) {
        if (q.exec(statement.fullQuery(" ")))
            return q;
        else
            return failWith(Error::fromSqlQuery(q));
    }

    if (!q.prepare(statement.fullQuery()))
        return failWith(Error::fromSqlQuery(q));

    for (int i(0); i < bindings.size(); ++i)
        q.bindValue(i, bindings.at(i));

    if (!q.exec())
        return failWith(Error::fromSqlQuery(q));

    return q;
}

/*!
 * @brief Returns the last error encountered by this connection.
 */
Error Connection::lastError() const
{
    return Error::fromSqlError(data->driver->lastError());
}

Grammar *Connection::grammar() const
{
    return data->driver->grammar();
}

Driver *Connection::driver() const
{
    return data->driver;
}

/*!
 * @brief Returns true if this is a valid, initialized connection.
 */
bool Connection::isValid() const
{
    return data->driver->isValid();
}

bool Connection::hasConnection(const QString &name)
{
    QReadLocker locker(&s_lock);
    return s_connections.contains(name);
}

/*!
 * @brief Retrieves an existing connection by name.
 */
Connection Connection::connection(const QString &name)
{
    QReadLocker locker(&s_lock);
    if (s_connections.contains(name))
        return s_connections.value(name);
    else
        return Connection();
}

/*!
 * @brief Adds a new connection using a URL.
 */
Connection Connection::addConnection(const QUrl &url, const QString &name)
{
    const QString driverType = url.scheme().toLower();

    // Creating driver instance
    Driver *driver = DriverFactory::create(driverType);
    if (driver == nullptr)
        return Connection();

    // Configuring driver
    driver->init(name);
    driver->setOption(Driver::Option::Url, url);

    // Returning the connection
    return addConnection(driver, name);
}

Connection Connection::addConnection(const QString &type, const QString &name)
{
    // Creating driver instance
    Driver *driver = DriverFactory::create(type);
    if (driver == nullptr)
        return Connection();

    // Configuring driver
    driver->init(name);

    // Returning the connection
    return addConnection(driver, name);
}

Connection Connection::addConnection(Driver *driver, const QString &name)
{
    if (driver == nullptr)
        return Connection();

    ConnectionData *data = new ConnectionData();
    data->connectionName = name;
    data->driver = driver;

    Connection con(data);

    QWriteLocker locker(&s_lock);
    s_connections.insert(name, con);

    return con;
}

/*!
 * @brief Removes a connection by name.
 */
void Connection::removeConnection(const QString &name)
{
    QWriteLocker locker(&s_lock);
    if (!s_connections.contains(name)) {
        return;
    }

    // Taking the connection
    const Connection con = s_connections.take(name);
    locker.unlock();

    // Warn if another instance exists
    if (con.data->ref > 1) {
        qWarning().noquote() << "Removing connection" << name
                             << "which seems to be used somewhere";
    }
}

QString Connection::defaultConnectionName()
{
    QReadLocker locker(&s_lock);
    return s_defaultConnection;
}

/*!
 * @brief Returns the default connection instance.
 */
Connection Connection::defaultConnection()
{
    QReadLocker locker(&s_lock);
    if (s_defaultConnection.isEmpty())
        return Connection();
    else
        return s_connections.value(s_defaultConnection);
}

/*!
 * @brief Sets the default connection.
 */
void Connection::setDefault(const Connection &connection)
{
    QWriteLocker locker(&s_lock);
    s_defaultConnection = connection.connectionName();
}

QString Connection::s_defaultConnection = QStringLiteral("qeloquent_default_connection");
QMap<QString, Connection> Connection::s_connections;
QReadWriteLock Connection::s_lock;

} // namespace QEloquent
