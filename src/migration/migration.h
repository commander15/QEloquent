#ifndef QELOQUENT_MIGRATION_H
#define QELOQUENT_MIGRATION_H

#include <QEloquent/global.h>
#include <QEloquent/schema.h>
#include <QEloquent/result.h>

#include <QString>
#include <QDateTime>

namespace QEloquent {

class QELOQUENT_EXPORT Migration
{
public:
    typedef std::function<void()> Callback;

    virtual ~Migration();

    int id() const;
    virtual QString name() const = 0;
    QDateTime executedAt() const;
    bool isExecuted() const;

    virtual void up() = 0;
    virtual void down() = 0;

    virtual QString connectionName() const;
    Connection connection() const;

    static Migration *create(const QString &name, const Callback &up, const Callback &down);
    static Migration *create(const QString &name, const Callback &up, const Callback &down,  const QString &connectionName);

    static Migration *createTable(const QString &tableName, const Schema::BlueprintCallback &callback);
    static Migration *createTable(const QString &tableName, const Schema::BlueprintCallback &callback, const QString &connectionName);

    static Migration *fromScriptFilePattern(const QString &name, const QString &filePrefix);
    static Migration *fromScriptFilePattern(const QString &name, const QString &filePrefix, const QString &connectionName);

    static Migration *fromScriptFiles(const QString &name, const QString &upFileName, const QString &downFileName);
    static Migration *fromScriptFiles(const QString &name, const QString &upFileName, const QString &downFileName, const QString &connectionName);

    static Migration *fromScriptContents(const QString &name, const QByteArray &upScript, const QByteArray &downScript);
    static Migration *fromScriptContents(const QString &name, const QByteArray &upScript, const QByteArray &downScript, const QString &connectionName);

    static void enableAutoRegistration();
    static void disableAutoRegistration();

private:
    int m_id = 0;
    QDateTime m_executedAt;

    void fill(int id, const QDateTime &execTime);
    void markAsExecuted(const QDateTime &execTime);
    void markAsUnexecuted();

    static bool s_autoRegistrationOn;

    friend class Migrator;
};

} // namespace QEloquent

#endif // QELOQUENT_MIGRATION_H
