#include "sqlitedriver_p.h"

#include <QSqlQuery>
#include <QDateTime>
#include <QTimeZone>

namespace QEloquent {

QEloquent::Result<QDateTime, Error> SQLiteDriver::now() const
{
    QSqlQuery q = newQuery();
    if (!q.exec(QStringLiteral("SELECT CURRENT_TIMESTAMP")) || !q.next())
        return failWith(Error::fromSqlQuery(q));

    const QString str = q.value(0).toString().trimmed();
    QDateTime dt = QDateTime::fromString(str, Qt::ISODate);

    if (!dt.isValid()) {
        // Fallback if a custom pragma/driver formats with fractional seconds or 'T'
        dt = QDateTime::fromString(str, QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    }

    if (!dt.isValid()) {
        return failWith(Error{Error::UnknownError, QStringLiteral("Invalid CURRENT_TIMESTAMP: %1").arg(str)});
    }

    return QDateTime(dt.date(), dt.time(), QTimeZone::utc());
}

SQLiteGrammar::SQLiteGrammar(const QSqlDriver *driver)
    : QtGrammar(driver)
{}

bool SQLiteGrammar::hasFeature(GrammarFeature feature) const {
    switch (feature) {
    case Grammar::NumberSignSupport:
        return false;

    case Grammar::FullAlterColumnDefinitionSupport:
        return false;
    }

    return false;
}

#ifdef QELOQUENT_MIGRATIONS_SUPPORT

QPair<Grammar::ColumnType, Grammar::NumberSign> SQLiteGrammar::primaryKeyType() const
{
    return { ColumnData::Integer, ColumnData::Signed };
}

QString SQLiteGrammar::autoIncrementKeyword() const {
    return QStringLiteral("AUTOINCREMENT");
}

QString SQLiteGrammar::columnType(ColumnType type, int, int) const {
    switch (type) {
    case ColumnType::Boolean:
    case ColumnType::Integer:
    case ColumnType::BigInteger:
    case ColumnType::SmallInteger:
    case ColumnType::TinyInteger:
        return QStringLiteral("INTEGER");

    case ColumnType::Double:
    case ColumnType::Float:
        return QStringLiteral("REAL");

    case ColumnType::Decimal:
        return QStringLiteral("NUMERIC");

    case ColumnType::Char:
    case ColumnType::String:
    case ColumnType::Text:
    case ColumnType::MediumText:
    case ColumnType::LongText:
    case ColumnType::Date:
    case ColumnType::Time:
    case ColumnType::DateTime:
    case ColumnType::Timestamp:
    case ColumnType::Json:
        return QStringLiteral("TEXT");

    case ColumnType::Binary:
        return QStringLiteral("BLOB");

    case ColumnType::Raw:
        return QString();
    }

    return QString();
}

ColumnData::Constraints SQLiteGrammar::inlineConstraints() const
{
    return  Grammar::inlineConstraints() | ColumnData::PrimaryKey;
}

ColumnData::Constraints SQLiteGrammar::namedConstraints() const
{
    return Grammar::namedConstraints() ^ ColumnData::PrimaryKey;
}

#endif

} // namespace QEloquent
