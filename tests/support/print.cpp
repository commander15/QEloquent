#include "print.h"

#include <QEloquent/error.h>

#include <QDateTime>
#include <QTimeZone>
#include <QUrl>
#include <QUuid>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

std::ostream &operator<<(std::ostream &os, const QDate &d)
{
    return os << d.toString("yyyy-MM-dd").toStdString();
}

std::ostream &operator<<(std::ostream &os, const QTime &t)
{
    return os << t.toString("hh:mm:ss").toStdString();
}

std::ostream &operator<<(std::ostream &os, const QDateTime &dt)
{
    return os << dt.toString("yyyy-MM-dd hh:mm:ss").toStdString();
}

std::ostream &operator<<(std::ostream &os, const QTimeZone &tz)
{
    return os << tz.id().toStdString();
}

std::ostream &operator<<(std::ostream &os, const QByteArray &ba)
{
    return os << '"' << ba.toStdString() << '"';
}

std::ostream &operator<<(std::ostream &os, const QString &str)
{
    return os << '"' << str.toStdString() << '"';
}

std::ostream &operator<<(std::ostream &os, const QVariant &var)
{
    if (!os)
        return os;

    if (!var.isValid()) {
        os << "QVariant(Invalid)";
        return os;
    }

    if (var.isNull()) {
        os << "QVariant(Null:" << var.typeName() << ")";
        return os;
    }

    switch (var.typeId()) {
    case QMetaType::Bool:
        os << (var.toBool() ? "true" : "false");
        return os;
    case QMetaType::Int:
        os << var.toInt();
        return os;
    case QMetaType::UInt:
        os << var.toUInt();
        return os;
    case QMetaType::LongLong:
        os << var.toLongLong();
        return os;
    case QMetaType::ULongLong:
        os << var.toULongLong();
        return os;
    case QMetaType::Double:
        os << var.toDouble();
        return os;
    case QMetaType::Float:
        os << var.toFloat();
        return os;
    case QMetaType::QString:
        os << '"' << var.toString();
        return os;
    case QMetaType::QByteArray:
        os << var.toByteArray();
        return os;
    case QMetaType::QDate:
        os << var.toDate();
        return os;
    case QMetaType::QTime:
        os << var.toTime();
        return os;
    case QMetaType::QDateTime:
        os << var.toDateTime();
        return os;
    case QMetaType::QUrl:
        os << var.toUrl().toString();
        return os;
    case QMetaType::QUuid:
        os << var.toUuid().toString(QUuid::WithoutBraces).toUtf8().constData();
        return os;
    case QMetaType::QStringList: {
        const QStringList list = var.toStringList();
        os << list;
        return os;
    }
    case QMetaType::QVariantList: {
        const QVariantList list = var.toList();
        os << list;
        return os;
    }
    case QMetaType::QVariantMap: {
        const QVariantMap map = var.toMap();
        os << '{';
        bool first = true;
        for (auto it = map.cbegin(); it != map.cend(); ++it) {
            if (!first)
                os << ", ";
            first = false;
            os << '"' << it.key().toUtf8().constData() << "\": ";
            os << it.value();
        }
        os << '}';
        return os;
    }
    case QMetaType::QJsonObject:
        os << QJsonDocument(var.toJsonObject()).toJson(QJsonDocument::Compact).constData();
        return os;
    case QMetaType::QJsonArray:
        os << QJsonDocument(var.toJsonArray()).toJson(QJsonDocument::Compact).constData();
        return os;
    default:
        break;
    }

    // Fallback for enums, custom metatypes, or types convertible to QString
    if (var.canConvert<QString>()) {
        const QString str = var.toString();
        if (!str.isEmpty()) {
            os << var.typeName() << '(' << str.toUtf8().constData() << ')';
            return os;
        }
    }

    return os << "QVariant(" << var.typeName() << ')';
}

std::ostream &operator<<(std::ostream &os, const QMetaType &mt)
{
    return os << '<' << std::string_view(mt.name()) << '>';
}

std::ostream &operator<<(std::ostream &os, const QEloquent::Error &error)
{
    return os << '"' << error.message().toStdString() << '"';
}
