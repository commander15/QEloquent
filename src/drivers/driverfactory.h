#ifndef QELOQUENT_DRIVERFACTORY_H
#define QELOQUENT_DRIVERFACTORY_H

#include <QEloquent/global.h>

#include <QHash>
#include <QMutex>

namespace QEloquent {

class Driver;

class QELOQUENT_EXPORT DriverFactory
{
public:
    static QStringList availableDrivers();
    static Driver *create(const QString &type);

    static void registerDriver(const QString &type, Driver *(*create)());

private:
    static QHash<QString, struct DriverInfo> s_driverInfos;
    static QMutex s_mutex;
};

} // namespace QEloquent

#endif // QELOQUENT_DRIVERFACTORY_H
