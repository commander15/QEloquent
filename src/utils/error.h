#ifndef QELOQUENT_ERROR_H
#define QELOQUENT_ERROR_H

#include <QEloquent/global.h>

#include <QSharedDataPointer>
#include <QSqlError>

class QSqlQuery;
class QSqlError;

namespace QEloquent {

class ErrorData;
class QELOQUENT_EXPORT Error
{
public:
    enum ErrorType {
        NoError,
        UnknownError,
        NotFoundError,
        DatabaseError
    };

    Error();
    Error(ErrorType error, const QString &text = QString(), const QSqlError &sqlError = QSqlError());
    Error(const Error &);
    Error(Error &&);
    Error &operator=(const Error &);
    Error &operator=(Error &&);
    ~Error();

    QString message() const;
    QString text() const;
    QSqlError sqlError() const;
    ErrorType type() const;

    bool isValid() const;

    static Error fromSqlQuery(const QSqlQuery &query);
    static Error fromSqlError(const QSqlError &error);
    static Error fromSqlError(const QString &info, const QSqlError &error);

private:
    Error(ErrorData *data);

    QSharedDataPointer<ErrorData> data;
};

} // namespace QEloquent

#ifndef QT_NO_DEBUG_STREAM
QELOQUENT_EXPORT QDebug operator<<(QDebug, const QEloquent::Error &error);
#endif

#endif // QELOQUENT_ERROR_H
