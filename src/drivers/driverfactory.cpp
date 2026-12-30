#include "driverfactory.h"
#include "driver.h"

#include "impl/sqlitedriver_p.h"
//#include "impl/mysqldriver_p.h"
//#include "impl/postgresdriver_p.h"

namespace QEloquent {

struct DriverInfo {
    QStringList qtTypes;
    Driver *(*create)() = nullptr;
    bool operator==(const DriverInfo &) const = default;
};

QStringList DriverFactory::availableDrivers()
{
    const QStringList availableQtDrivers = QSqlDatabase::drivers();
    QStringList types;
    QMutexLocker locker(&s_mutex);

    for (const DriverInfo &info : std::as_const(s_driverInfos)) {
        if (info.qtTypes.isEmpty()) {
            types.append(s_driverInfos.key(info));
            continue;
        }

        for (const QString &qtDriver : info.qtTypes) {
            if (availableQtDrivers.contains(qtDriver)) {
                types.append(s_driverInfos.key(info));
                break;
            }
        }
    }

    return types;
}

Driver *DriverFactory::create(const QString &type)
{
    if (type.isEmpty())
        return nullptr;

    QMutexLocker locker(&s_mutex);

    if (s_driverInfos.contains(type))
        return s_driverInfos.value(type).create();

    auto it = std::find_if(s_driverInfos.begin(), s_driverInfos.end(), [&type](const DriverInfo &info) {
        QString qtDriver = (type.startsWith('Q') ? type : 'Q' + type).toUpper();
        if (info.qtTypes.contains(qtDriver))
            return true;
        return false;
    });

    if (it == s_driverInfos.end())
        return new QtDriver({.type = type});

    return it->create();
}

void DriverFactory::registerDriver(const QString &type, Driver *(*create)())
{
    if (type.isEmpty() || create == nullptr)
        return;

    DriverInfo info = { .create = create };
    s_mutex.lock();
    s_driverInfos.insert(type, info);
    s_mutex.unlock();
}

template<typename D> requires(std::is_base_of<Driver, D>::value)
QPair<QString, DriverInfo> MakeDriverInfo()
{
    DriverInfo info = {
        .qtTypes = D::qtDrivers,
        .create = []() -> Driver * { return new D(); },
    };

    return { D::driverType, info };
}

QHash<QString, DriverInfo> DriverFactory::s_driverInfos = {
    MakeDriverInfo<SQLiteDriver>(),
    //MakeDriverInfo<MySQLDriver>(),
    //MakeDriverInfo<PostgresDriver>(),
};

QMutex DriverFactory::s_mutex{};

} // namespace QEloquent
