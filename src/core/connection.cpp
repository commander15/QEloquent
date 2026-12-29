#include "connection.h"

#include <QEloquent/error.h>
#include <QEloquent/driver.h>
#include <QEloquent/driverfactory.h>
#include <QEloquent/statement.h>

#include <QDateTime>
#include <QTimeZone>
#include <QElapsedTimer>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QUrl>
#include <QUrlQuery>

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
{}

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
    QSqlQuery q = data->driver->newQuery();
    q.setForwardOnly(!cache);
    if (q.exec(query))
        return q;
    else
        return failWith(Error::fromSqlQuery(q));
}

/*!
 * @brief Executes an SQL statement query on this connection.
 */
Result<QSqlQuery, Error> Connection::exec(const Statement &statement, bool cache) const
{
    QSqlQuery q = data->driver->newQuery();
    q.setForwardOnly(!cache);

    if (statement.fullBinding().isEmpty()) {
        if (q.exec(statement.fullQuery()))
            return q;
        else
            return failWith(Error::fromSqlQuery(q));
    }

    if (!q.prepare(statement.fullQuery()))
        return failWith(Error::fromSqlQuery(q));

    for (int i(0); i < statement.fullBinding().size(); ++i)
        q.bindValue(i, statement.fullBinding().at(i));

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

/*!
 * @brief Retrieves an existing connection by name.
 */
Connection Connection::connection(const QString &name)
{
    if (s_connections.contains(name))
        return s_connections.value(name);
    else
        return Connection();
}

Connection Connection::addConnection(const QString &name, const QString &type)
{
    return addConnection(name, type, QString(), QString(), QString(), QString(), -1);
}

/*!
 * @brief Adds a new connection using a URL.
 */
Connection Connection::addConnection(const QString &name, const QUrl &url)
{
    const QString driverType = url.scheme().toLower();
    Driver *driver = DriverFactory::create(driverType);
    if (driver == nullptr)
        return Connection();

    const QUrlQuery query(url.query());

    // When using SQLite in memory db, the '/' on path is not needed (Linux only)
    // Also, for the others, it's even unwanted (since not file path based)
    if (driverType == "sqlite") {
        QString dbName;
        const bool inMemory = (query.queryItemValue("memory").toLower() == "true");
        const QString host = url.host();
        const QString path = url.path();

        if (inMemory) {
            // sqllite://...?memory=true
            dbName = ":memory:";
        } else if (!host.isEmpty()) {
            // sqlite://file.db
            dbName = host;
        } else if (!path.isEmpty()) {
            // sqlite:///path/to/file.db
            dbName = path.mid(1);
            dbName.replace("/", ".");
        } else {
            // sqlite://
            dbName = ":memory:";
        }

        driver->setOption(Driver::Option::Database, dbName);
        return addConnection(name, driver);
    }

    QString dbName = url.path();
    if (!dbName.isEmpty()) {
        dbName.removeFirst();
        dbName.replace("/", ".");
        driver->setOption(Driver::Option::Database, dbName);
    }

    if (!url.userName().isEmpty())
        driver->setOption(Driver::Option::User, url.userName());

    if (!url.password().isEmpty())
        driver->setOption(Driver::Option::Password, url.password());

    if (!url.host().isEmpty())
        driver->setOption(Driver::Option::Host, url.host());

    if (url.port() > 0)
        driver->setOption(Driver::Option::Port, url.port());

    if (!query.isEmpty()) {
        // Add connection options (if any)
        if (query.hasQueryItem("options"))
            driver->setOption(Driver::Option::ConnectionOptions, query.queryItemValue("options"));

        // Add numerical preceision (if defined)
        if (query.hasQueryItem("numerical_precision")) {
            const QString precesion = query.queryItemValue("numerical_precision");
            if (precesion == "high")
                driver->setOption(Driver::Option::NumericalPrecision, QSql::HighPrecision);
            else if (precesion == "low")
                driver->setOption(Driver::Option::NumericalPrecision, QSql::LowPrecisionDouble);
        }
    }

    // Returning the connection
    return addConnection(name, driver);
}

/*!
 * @brief Adds a new connection with basic parameters.
 */
Connection Connection::addConnection(const QString &name, const QString &type, const QString &dbName)
{
    return addConnection(name, type, dbName, QString(), QString(), QString(), -1);
}

Connection Connection::addConnection(const QString &name, const QString &type, const QString &dbName, const QString &hostName, int port)
{
    return addConnection(name, type, dbName, QString(), QString(), hostName, port);
}

/*!
 * @brief Adds a new connection with full credentials.
 */
Connection Connection::addConnection(const QString &name, const QString &type, const QString &dbName, const QString &userName, const QString &password, const QString &hostName, int port)
{
    Driver *driver = DriverFactory::create(type);
    if (!driver)
        return Connection();

    driver->setOption(Driver::Option::Database, dbName);

    if (!userName.isEmpty())
        driver->setOption(Driver::Option::User, userName);

    if (!password.isEmpty())
        driver->setOption(Driver::Option::Password, password);

    if (!hostName.isEmpty())
        driver->setOption(Driver::Option::Host, hostName);

    if (port > 0)
        driver->setOption(Driver::Option::Port, port);

    return addConnection(name, driver);
}

Connection Connection::addConnection(const QString &name, Driver *driver)
{
    if (driver == nullptr)
        return Connection();

    driver->init(name);

    ConnectionData *data = new ConnectionData();
    data->connectionName = name;
    data->driver = driver;

    Connection con(data);
    s_connections.insert(name, con);

    if (s_defaultConnection.isNull())
        s_defaultConnection = name;

    return con;
}

/*!
 * @brief Removes a connection by name.
 */
void Connection::removeConnection(const QString &name)
{
    if (!s_connections.contains(name)) {
        return;
    }

    const Connection con = s_connections.take(name);

    // Warn if another instance exists
    if (con.data->ref > 1) {
        qWarning().noquote() << "Removing connection" << name
                             << "which seems to be used somewhere";
    }

    if (s_defaultConnection == name)
        s_defaultConnection = QString();
}

QString Connection::defaultConnectionName()
{
    return s_defaultConnection;
}

/*!
 * @brief Returns the default connection instance.
 */
Connection Connection::defaultConnection()
{
    if (s_defaultConnection.isNull())
        return Connection();
    else
        return s_connections.value(s_defaultConnection);
}

/*!
 * @brief Sets the default connection.
 */
void Connection::setDefault(const Connection &connection)
{
    s_defaultConnection = connection.connectionName();
}

QString Connection::s_defaultConnection;
QMap<QString, Connection> Connection::s_connections;

} // namespace QEloquent
