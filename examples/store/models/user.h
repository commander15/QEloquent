#ifndef STORE_USER_H
#define STORE_USER_H

#include <QEloquent/model.h>

namespace Store {

class UserRole : public QEloquent::SmartModel
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)

    QELOQUENT_MODEL(UserRole)

public:
    int id = 0;
    QString name;
};

class User : public QEloquent::SmartModel
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString email MEMBER email)
    Q_PROPERTY(QString password MEMBER password)
    Q_PROPERTY(int roleId MEMBER roleId)

    Q_CLASSINFO("orm:hidden", "password")

    QELOQUENT_MODEL(User)

public:
    int id = 0;
    QString name;
    QString email;
    QString password;
    int roleId = 0;

    Q_INVOKABLE QEloquent::Relation<UserRole> role() const;
};

} // namespace Store

#endif // STORE_USER_H
