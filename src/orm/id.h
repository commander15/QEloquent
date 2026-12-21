#ifndef QELOQUENT_ID_H
#define QELOQUENT_ID_H

#include <QEloquent/global.h>
#include <QEloquent/data.h>

#include <QObject>
#include <QUuid>
#include <QVariant>

namespace QEloquent {

class QELOQUENT_EXPORT ID : public AbstractData
{
public:
    enum IDType {
        IntegerID,
        StringID,
        UuidID
    };

    ID();
    ID(qint64 value);
    ID(const QString &value);
    ID(const QUuid &uuid);
    ID(const QVariant &value, IDType type);
    ID(const ID &other);

    ID &operator=(const ID &other);
    ID &operator=(ID &&other);
    ID &operator=(qint64 v) { setValue(v); return *this; }
    ID &operator=(const QString &v) { setValue(v); return *this; }
    ID &operator=(const QUuid &v) { setValue(v); return *this; }

    std::strong_ordering operator<=>(const ID &other) const;

    bool isInteger() const;
    qint64 integer() const;

    bool isString() const;
    QString string() const;

    bool isUuid() const;
    QUuid uuid() const;

    QVariant value() const override;
    bool setValue(qint64 id);
    bool setValue(const QString &id);
    bool setValue(const QUuid &id);
    bool setValue(const QVariant &id) override;
    void clear() override;

    QVariant generateValue(const MetaProperty &property) const override;

    bool isDirty() const override;
    void setDirty(bool dirty = true) override;

    bool isNull() const override;

    IDType idType() const;
    QMetaType metaType() const override;

    ID *clone() const override { return new ID(*this); }

    void swap(ID &other);

    operator qint64() const { return integer(); }
    operator QString() const { return string(); }
    operator QUuid() const { return uuid(); }

    static ID make(qint64 id) { return ID(id, IntegerID); }
    static ID make(const QString &id) { return make(id, !QUuid::fromString(id).isNull()); }
    static ID make(const QString &id, bool uuid) { return ID(id, (uuid ? UuidID : StringID)); }

private:
    QVariant m_value;
    IDType m_type;
    bool m_dirty;
};

} // namespace QEloquent

inline bool operator==(qint64 n, const QEloquent::ID &o)
{ return (o.isInteger() ? n == o.integer() : false); }

inline bool operator==(const QEloquent::ID &o, qint64 n)
{ return (o.isInteger() ? n == o.integer() : false); }

inline bool operator==(const QString &str, const QEloquent::ID &o)
{ return (o.isString() ? str == o.string() : false); }

inline bool operator==(const QEloquent::ID &o, const QString &str)
{ return (o.isString() ? str == o.string() : false); }

inline bool operator==(const QUuid &uuid, const QEloquent::ID &o)
{ return (o.isUuid() ? uuid == o.uuid() : false); }

inline bool operator==(const QEloquent::ID &o, const QUuid &uuid)
{ return (o.isUuid() ? uuid == o.uuid() : false); }

inline QDebug operator<<(QDebug d, const QEloquent::ID &o)
{ o.dump("QEloquent::ID", d); return d; }

#endif // QELOQUENT_ID_H