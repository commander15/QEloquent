#ifndef QELOQUENT_DRIVER_H
#define QELOQUENT_DRIVER_H

#include <QEloquent/global.h>
#include <QEloquent/result.h>
#include <QEloquent/error.h>

class QDateTime;
class QSqlQuery;
class QSqlIndex;
class QSqlRecord;
class QSqlDatabase;

namespace QEloquent {

class Grammar;

class QELOQUENT_EXPORT Driver
{
public:
    enum class Option {
        Database,
        User,
        Password,
        Host,
        Port,
        Url,
        ConnectionOptions,
        NumericalPrecision
    };

    enum TableType {
        Tables = 0x1,
        Views = 0x2,
        SystemTables = 0x4,
        AllTables = Tables | Views | SystemTables
    };
    Q_DECLARE_FLAGS(TableTypes, TableType)

    enum IndexType {
        PrimaryIndex
    };

    virtual ~Driver() = default;

    virtual void init(const QString &connectionName) = 0;

    virtual QVariant getOption(Option option) const = 0;
    virtual bool setOption(Option option, const QVariant &val) = 0;

    virtual bool isOpen() const = 0;
    virtual bool open() = 0;
    virtual void close() = 0;

    virtual bool beginTransaction() = 0;
    virtual bool commitTransaction() = 0;
    virtual bool rollbackTransaction() = 0;

    virtual QSqlQuery newQuery() const = 0;
    virtual Result<QDateTime, Error> now() const = 0;

    virtual QStringList tables(TableTypes types = Tables) const = 0;
    virtual QSqlIndex index(const QString &table, IndexType type) const = 0;
    virtual QSqlRecord record(const QString &table) const = 0;

    virtual QSqlError lastError() const = 0;

    virtual Grammar *grammar() const = 0;

    virtual bool isValid() const = 0;
};

} // namespace QEloquent

Q_DECLARE_OPERATORS_FOR_FLAGS(QEloquent::Driver::TableTypes)

#endif // QELOQUENT_DRIVER_H
