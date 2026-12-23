#ifndef TEST_PRINT_H
#define TEST_PRINT_H

#include <QEloquent/result.h>

#include <ostream>

#include <QList>

#define PRINT_TO(Type) \
inline void PrintTo(const Type &v, std::ostream *os) \
{ *os << v; }

class QDate;
class QTime;
class QDateTime;
class QTimeZone;
class QString;
class QByteArray;
class QVariant;

std::ostream &operator<<(std::ostream &os, const QDate &d);
std::ostream &operator<<(std::ostream &os, const QTime &t);
std::ostream &operator<<(std::ostream &os, const QDateTime &dt);
std::ostream &operator<<(std::ostream &os, const QTimeZone &tz);
std::ostream &operator<<(std::ostream &os, const QByteArray &ba);
std::ostream &operator<<(std::ostream &os, const QString &str);
std::ostream &operator<<(std::ostream &os, const QVariant &var);

std::ostream &operator<<(std::ostream &os, const QMetaType &mt);

std::ostream &operator<<(std::ostream &os, const QEloquent::Error &error);

template<typename T>
inline std::ostream &operator<<(std::ostream &os, const QList<T> &lst)
{
    os << "{ ";
    for (int i(0); i < lst.size(); ++i) {
        os << lst.at(i);
        if (i != lst.size() - 1)
            os << ", ";
    }
    return os << " }";
}

template<typename T, typename E>
inline std::ostream &operator<<(std::ostream &os, const QEloquent::Result<T, E> &res)
{
    if (res.isOk())
        return os << res.value();
    else
        return os << res.error();
}

PRINT_TO(QByteArray)
PRINT_TO(QString)

#endif // TEST_PRINT_H
