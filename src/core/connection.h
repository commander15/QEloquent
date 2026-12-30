#ifndef QELOQUENT_CONNECTION_H
#define QELOQUENT_CONNECTION_H

#include <QEloquent/global.h>
#include <QEloquent/result.h>

#include <QSharedDataPointer>
#include <QReadWriteLock>

class QDateTime;
class QSqlQuery;
class QSqlRecord;
class QUrl;

namespace QEloquent {

class Statement;
class Error;
class Grammar;
class Driver;

class ConnectionData;
class QELOQUENT_EXPORT Connection
{
public:
    enum TimePrecision {
        DefaultPrecision,
        HighPrecision,
        RealTimePrecision,
        LowPrecision
    };

    Connection();
    Connection(const Connection &);
    Connection(Connection &&);
    Connection &operator=(const Connection &);
    Connection &operator=(Connection &&);
    ~Connection();

    QString connectionName() const;

    QString databaseName() const;
    void setDatabaseName(const QString &name);

    QString hostName() const;
    void setHostName(const QString &name);

    int port() const;
    void setPort(int port);

    bool isOpen() const;
    bool open();
    bool open(const QString &user, const QString &password);
    void close();

    bool beginTransaction();
    bool commitTransaction();
    bool rollbackTransaction();

    Result<QDateTime, Error> now(TimePrecision precision = TimePrecision::DefaultPrecision) const;
    Result<QSqlQuery, Error> exec(const QString &statement, bool cache = false) const;
    Result<QSqlQuery, Error> exec(const Statement &statement, bool cache = false) const;

    QStringList tables() const;
    QSqlRecord record(const QString &tableName) const;
    Error lastError() const;

    Grammar *grammar() const;
    Driver *driver() const;

    bool isValid() const;

    static bool hasConnection(const QString &name = s_defaultConnection);
    static Connection connection(const QString &name = s_defaultConnection);
    static Connection addConnection(const QUrl &url, const QString &name = s_defaultConnection);
    static Connection addConnection(const QString &type, const QString &name = s_defaultConnection);
    static Connection addConnection(Driver *driver, const QString &name = s_defaultConnection);
    static void removeConnection(const QString &name);

    static QString defaultConnectionName();
    static Connection defaultConnection();
    static void setDefault(const Connection &connection);

private:
    Connection(ConnectionData *data);

    QExplicitlySharedDataPointer<ConnectionData> data;

    static QString s_defaultConnection;
    static QMap<QString, Connection> s_connections;
    static QReadWriteLock s_lock;
};

} // namespace QEloquent

#endif // QELOQUENT_CONNECTION_H
