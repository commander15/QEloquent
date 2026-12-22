#ifndef QELOQUENT_DRIVER_H
#define QELOQUENT_DRIVER_H

#include <QEloquent/global.h>

#include <QSqlDriver>
#include <QScopedPointer>

namespace QEloquent {

class DriverPrivate;
class QELOQUENT_EXPORT Driver : public QSqlDriver
{
public:
    Driver(QSqlDriver *qtDriver, QObject *parent = nullptr);
    virtual ~Driver();

    virtual QString currentTimestamp() const
    { return QStringLiteral("CURRENT_TIMESTAMP"); }

    QString fixedIdentifier(const QString &identifier, IdentifierType type) const;
    virtual void fixIdentifier(QStringList &identifier, IdentifierType type) const;

    QString formatValue(const QVariant &value) const;

#ifdef QELOQUENT_MIGRATIONS_SUPPORT
    virtual class SchemaGrammar *schemaGrammar() const = 0;
#endif

    // QSqlDriver interface
    bool isOpen() const override final;
    bool beginTransaction() override final;
    bool commitTransaction() override final;
    bool rollbackTransaction() override final;
    QStringList tables(QSql::TableType tableType) const override final;
    QSqlIndex primaryIndex(const QString &tableName) const override final;
    QSqlRecord record(const QString &table) const override final;
    QString formatValue(const QSqlField &field, bool trimStrings) const override final;
    QString escapeIdentifier(const QString &identifier, IdentifierType type) const override final;
    QString sqlStatement(StatementType type, const QString &tableName, const QSqlRecord &rec, bool preparedStatement) const override final;
    QVariant handle() const override final;
    bool hasFeature(DriverFeature f) const override final;
    void close() override final;
    QSqlResult *createResult() const override final;
    bool open(const QString &db, const QString &user, const QString &password, const QString &host, int port, const QString &connOpts) override final;
    bool subscribeToNotification(const QString &name) override final;
    bool unsubscribeFromNotification(const QString &name) override final;
    QStringList subscribedToNotifications() const override final;
    bool isIdentifierEscaped(const QString &identifier, IdentifierType type) const override final;
    QString stripDelimiters(const QString &identifier, IdentifierType type) const override final;
    int maximumIdentifierLength(IdentifierType type) const override final;

public slots:
    // QSqlDriver interface
    bool cancelQuery() override;

protected:
    // QSqlDriver interface
    void setOpen(bool o) override;
    void setOpenError(bool e) override;
    void setLastError(const QSqlError &e) override;

    QScopedPointer<DriverPrivate> d_ptr;
};

} // namespace QEloquent

#endif // QELOQUENT_DRIVER_H
