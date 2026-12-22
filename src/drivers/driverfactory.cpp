#include "driverfactory.h"
#include "driver.h"
#include "driver_p.h"

#include "impl/sqlitedriver_p.h"
#include "impl/mysqldriver_p.h"
#include "impl/postgresdriver_p.h"

#include <QSqlDatabase>

namespace QEloquent {

struct DriverInfo {
    QString type;
    QStringList qtTypes;
    Driver *(*create)(QSqlDriver *) = nullptr;
};

QStringList DriverFactory::availableDrivers()
{
    const QStringList availableQtDrivers = QSqlDatabase::drivers();

    QMutexLocker locker(&s_mutex);

    QStringList types;
    for (const DriverInfo &info : std::as_const(s_driverInfos)) {
        for (const QString &qtDriver : info.qtTypes) {
            if (availableQtDrivers.contains(qtDriver)) {
                types.append(info.type);
                break;
            }
        }
    }
    return types;
}

Driver *DriverFactory::create(const QSqlDatabase &db)
{
    return create(db.driverName(), db.driver());
}

Driver *DriverFactory::create(const QString &type, QSqlDriver *driver)
{
    if (driver == nullptr)
        return nullptr;

    if (type.isEmpty())
        return new DefaultDriver(driver);

    QMutexLocker locker(&s_mutex);

    auto it = std::find_if(s_driverInfos.begin(), s_driverInfos.end(), [&type](const DriverInfo &info) {
        if (info.type == type.toLower())
            return true;

        QString qtDriver = (type.startsWith('Q') ? type : 'Q' + type).toUpper();
        if (info.qtTypes.contains(qtDriver))
            return true;

        return false;
    });

    if (it == s_driverInfos.end())
        return new DefaultDriver(driver);

    Driver *d = it->create(driver);
    if (d == nullptr)
        return new DefaultDriver(driver);

    return d;
}

template<typename D> requires(std::is_base_of<Driver, D>::value)
DriverInfo MakeDriverInfo()
{
    DriverInfo info = {
        .type = D::driverType,
        .qtTypes = D::qtDrivers,
        .create = [](QSqlDriver *drv) -> Driver * { return new D(drv); },
    };

    return info;
}

QList<DriverInfo> DriverFactory::s_driverInfos = {
    MakeDriverInfo<SQLiteDriver>(),
    MakeDriverInfo<MySQLDriver>(),
    MakeDriverInfo<PostgresDriver>(),
};

QMutex DriverFactory::s_mutex{};

} // namespace QEloquent
