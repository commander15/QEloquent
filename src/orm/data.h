#ifndef QELOQUENT_DATATYPE_H
#define QELOQUENT_DATATYPE_H

#include <QEloquent/global.h>

#include <QObject>
#include <QVariant>
#include <QDateTime>

#define QELOQUENT_DATA \
public: \
    using Data::Data; \
    using Data::operator=; \
    using Data::operator<=>;

namespace QEloquent {

class MetaObject;

class QELOQUENT_EXPORT DataContext {
public:
    QString connectionName;
};

class QELOQUENT_EXPORT AbstractData
{
    Q_GADGET
    Q_PROPERTY(QVariant value READ value WRITE setValue RESET clear FINAL)
    Q_PROPERTY(bool dirty READ isDirty FINAL)
    Q_PROPERTY(bool null READ isNull FINAL)

public:
    virtual ~AbstractData() = default;

    virtual QVariant value() const = 0;
    virtual bool setValue(const QVariant &value) = 0;
    virtual void clear();

    bool generate(const DataContext &context);
    virtual QVariant generateValue(const DataContext &context) const;

    virtual bool isDirty() const;
    virtual void setDirty(bool dirty = true);

    virtual bool isNull() const;

    virtual QMetaType metaType() const = 0;

    QVariant cloneInVariant() const;
    virtual AbstractData *clone() const = 0;

    void dump(const QString &label, QDebug d) const;

    template<typename T>
    T get() const { return value().value<T>(); }

    template<typename T>
    const T &to() const { return static_cast<const T &>(*this); }

    template<typename T>
    T &to() { return static_cast<T &>(*this); }

    static bool inside(const QVariant &var);
    static const AbstractData *fromVariant(const QVariant &var);
    static AbstractData *fromVariant(QVariant &var);
};

template<typename T>
class Data : public AbstractData
{
public:
    Data() : data(new Internal()) {}
    Data(const T &val) : data(new Internal()) { data->value = val; }
    Data(const Data &other) = default;
    Data(Data &&other) noexcept = default;

    Data& operator=(const Data &other) = default;
    Data& operator=(Data &&other) noexcept = default;
    Data& operator=(const T &val) { setValue(val); return *this; }

    using OrderingType = std::strong_ordering;

    OrderingType operator<=>(const Data &other) const {
        if (this->data->null != other.data->null) {
            return this->data->null ? OrderingType::less : OrderingType::greater;
        }
        if (this->data->null) {
            return OrderingType::equivalent;
        }

        if (this->data->value < other.data->value) {
            return OrderingType::less;
        }
        if (other.data->value < this->data->value) {
            return OrderingType::greater;
        }

        if (this->data->dirty != other.data->dirty) {
            return this->data->dirty ? OrderingType::greater : OrderingType::less;
        }

        return OrderingType::equivalent;
    }

    template<typename U>
        requires (!std::derived_from<std::remove_cvref_t<U>, AbstractData> &&
                 std::convertible_to<U, T>)
    OrderingType operator<=>(const U &val) const {
        if (this->data->null) {
            return OrderingType::less;
        }

        const T converted(val);
        if (this->data->value < converted) {
            return OrderingType::less;
        }
        if (converted < this->data->value) {
            return OrderingType::greater;
        }
        return OrderingType::equivalent;
    }

    QVariant value() const override
    { return (data->null ? QVariant() : QVariant::fromValue<T>(data->value)); }

    bool setValue(const QVariant &val) override {
        if (val.isNull()) {
            clear();
            return true;
        }

        if (!val.canConvert<T>()) {
            clear();
            return false;
        }

        data->dirty = (data->value != val.value<T>());
        data->value = val.value<T>();
        data->null = false;
        return true;
    }

    void clear() override {
        data->dirty = (data->value != T());
        data->value = T();
        data->null = true;
    }

    bool isDirty() const override { return data->dirty; }
    void setDirty(bool dirty = true) override { data->dirty = dirty; }

    bool isNull() const override { return data->null; }

    QMetaType metaType() const override { return QMetaType::fromType<T>(); }

    Data *clone() const override { return new Data(*this); }

    const T &get() const { return data->value; }
    T &get() { return data->value; }
    void set(const T &val) { data->value = val; }
    void reset() { clear(); }

    // Dereference and conversion operators
    const T& operator*() const { return data->value; }
    const T* operator->() const { return &data->value; }

    operator const T &() const { return data->value; }
    operator T &() { return data->value; }

protected:
    class Internal : public QSharedData
    {
    public:
        T value = T();
        bool dirty = false;
        bool null = true;
    };

    QSharedDataPointer<Internal> data;
};

class QELOQUENT_EXPORT Uuid : public Data<QString>
{
    QELOQUENT_DATA

public:
    bool setValue(const QVariant &value) override;
    QVariant generateValue(const DataContext &) const override;

    Uuid *clone() const override { return new Uuid(*this); }

    static QString generateUuid(int version = 7);
};

class QELOQUENT_EXPORT Timestamp : public Data<QDateTime>
{
    QELOQUENT_DATA

public:
    QVariant generateValue(const DataContext &context) const override;
    Timestamp *clone() const override { return new Timestamp(*this); }
};

} // namespace QEloquent

template<typename T>
inline bool operator==(const QEloquent::Data<T> &lhs, const QEloquent::Data<T> &rhs)
{ return (lhs <=> rhs) == QEloquent::Data<T>::OrderingType::equivalent; }

template<typename T>
inline bool operator==(const QEloquent::Data<T> &data, const std::type_identity<T> &val)
{ return (data <=> val) == QEloquent::Data<T>::OrderingType::equivalent; }

template<typename T>
inline bool operator==(const std::type_identity<T> &val, const QEloquent::Data<T> &data)
{ return (data <=> val) == QEloquent::Data<T>::OrderingType::equivalent; }

inline QDebug operator<<(QDebug d, const QEloquent::AbstractData &o)
{ o.dump("QEloquent::AbstractData", d); return d; }

template<typename T>
inline QDebug operator<<(QDebug d, const QEloquent::Data<T> &o)
{ o.dump("QEloquent::Data", d); return d; }

#endif // QELOQUENT_DATATYPE_H
