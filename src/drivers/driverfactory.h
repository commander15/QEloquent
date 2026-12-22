#ifndef QELOQUENT_DRIVERFACTORY_H
#define QELOQUENT_DRIVERFACTORY_H

#include <QEloquent/global.h>

#include <QMutex>

class QSqlDatabase;
class QSqlDriver;

namespace QEloquent {

class Driver;

class QELOQUENT_EXPORT DriverFactory
{
public:
    static QStringList availableDrivers();

    static Driver *create(const QSqlDatabase &db);
    static Driver *create(const QString &type, QSqlDriver *driver);

private:
    static QList<struct DriverInfo> s_driverInfos;
    static QMutex s_mutex;
};

} // namespace QEloquent

#endif // QELOQUENT_DRIVERFACTORY_H
