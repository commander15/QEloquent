#ifndef TEST_PRINT_H
#define TEST_PRINT_H

#include <QEloquent/result.h>
#include <QEloquent/statement.h>

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QString>
#include <QTime>
#include <QTimeZone>
#include <QVariant>

#include <ostream>

namespace test_detail {

template<typename T>
inline void streamToOstream(const T &v, std::ostream *os)
{
    QByteArray ba;
    {
        QDebug d(&ba);
        d.noquote().nospace() << v;
    }
    *os << ba.toStdString();
}

} // namespace test_detail

#define QEL_DEFINE_GTEST_PRINTER(Type)                                         \
inline void PrintTo(const Type &v, std::ostream *os)                       \
{                                                                          \
        ::test_detail::streamToOstream(v, os);                                 \
}                                                                          \
    inline std::ostream &operator<<(std::ostream &os, const Type &v)           \
{                                                                          \
        ::test_detail::streamToOstream(v, &os);                                \
        return os;                                                             \
}

QEL_DEFINE_GTEST_PRINTER(QByteArray)
QEL_DEFINE_GTEST_PRINTER(QString)
QEL_DEFINE_GTEST_PRINTER(QDate)
QEL_DEFINE_GTEST_PRINTER(QTime)
QEL_DEFINE_GTEST_PRINTER(QDateTime)
QEL_DEFINE_GTEST_PRINTER(QTimeZone)
QEL_DEFINE_GTEST_PRINTER(QVariant)

namespace QEloquent {

inline void PrintTo(const Statement &v, std::ostream *os)
{ ::test_detail::streamToOstream(v.fullQuery(), os); }

inline std::ostream &operator<<(std::ostream &os, const Statement &v)
{ ::test_detail::streamToOstream(v.fullQuery(), &os); return os; }

} // namespace QEloquent

#endif // TEST_PRINT_H