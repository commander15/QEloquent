#include "data.h"

#include <QEloquent/metaobject.h>
#include <QEloquent/connection.h>

#include <QUuid>
#include <QTimeZone>

namespace QEloquent {

/**
 * @class QEloquent::AbstractData
 * @brief Base interface for type-erased, null-aware model field wrappers.
 *
 * @c AbstractData provides a uniform \c Q_GADGET and \c QVariant-compatible interface
 * over concrete model data wrappers (such as \c QEloquent::Data<T> and specialized
 * generated types). It allows the ORM metadata and persistence layer to inspect,
 * read, modify, clear, and generate field values without knowing the underlying C++
 * type at compile time.
 *
 * @sa QEloquent::Data, QEloquent::Model
 */

/**
 * @fn virtual QEloquent::AbstractData::~AbstractData() = default
 * @brief Virtual destructor.
 */

/**
 * @fn virtual QVariant QEloquent::AbstractData::value() const = 0
 * Returns the current field value wrapped in a @c QVariant.
 */

/**
 * @fn virtual bool QEloquent::AbstractData::setValue(const QVariant &value) = 0
 * Sets the field value from @p value.
 * @param value New value to assign to the field.
 * @return @c true if @p value was accepted and applied; @c false otherwise.
 */

/**
 * @fn virtual QMetaType QEloquent::AbstractData::metaType() const = 0
 * Returns the @c QMetaType describing the underlying value type.
 */

/**
 * @fn template<typename T> T QEloquent::AbstractData::get() const
 * @brief Extracts and converts the current value() to type @tparam T.
 * @return Converted value of type @tparam T.
 */

/**
 * @fn template<typename T> const T &QEloquent::AbstractData::to() const
 * @brief Downcasts this const instance to derived type @tparam T.
 * @return Const reference to @c *this as @tparam T.
 */

/**
 * @fn template<typename T> T &QEloquent::AbstractData::to()
 * @brief Downcasts this mutable instance to derived type @tparam T.
 * @return Mutable reference to @c *this as @tparam T.
 */

/**
 * Resets the field to its cleared/default state.
 */
void AbstractData::clear()
{
    setValue(QVariant());
}

/**
 * @brief Generates and applies a new value for this field using @p property.
 * @param property Context property to use during generation.
 * @return @c true if a value was generated and applied; @c false otherwise.
 */
bool AbstractData::generate(const MetaProperty &property)
{
    QVariant value = generateValue(property);
    return setValue(value);
}

/**
 * @brief Computes a candidate generated value for @p property without mutating state.
 * @param property Context property to use during generation.
 * @return Generated value wrapped in a @c QVariant, or an invalid @c QVariant if unsupported.
 */
QVariant AbstractData::generateValue(const MetaProperty &property) const
{
    Q_UNUSED(property)
    return QVariant();
}

/**
 * Returns @c true if the field has been modified since initialization or last sync.
 */
bool AbstractData::isDirty() const
{
    return true;
}

/**
 * Mark the data value as dirty
 */
void AbstractData::setDirty(bool dirty)
{
    Q_UNUSED(dirty)
}

/**
 * Returns @c true if the field currently represents SQL @c NULL.
 */
bool AbstractData::isNull() const
{
    return value().isNull();
}

QVariant AbstractData::cloneInVariant() const
{
    QScopedPointer<AbstractData> c(clone());
    return QVariant(metaType(), c.get());
}

void AbstractData::dump(const QString &label, QDebug d) const
{
    const char *typeName = metaType().name();
    d.noquote().nospace() << label << "("
                          << value().toString() << ", "
                          << (typeName ? typeName : "<unknown>")
                          << ")";
    d.resetFormat();
}

/**
 * @brief Checks whether @p var wraps an @c AbstractData value or compatible gadget.
 * @param var Variant to inspect.
 * @return @c true if @p var contains @c AbstractData metadata/storage; @c false otherwise.
 */
bool AbstractData::inside(const QVariant &var)
{
    if (!var.isValid())
        return false;

    const QMetaObject *meta = var.metaType().metaObject();

    if (meta == nullptr)
        return false;

    return meta->inherits(&AbstractData::staticMetaObject);
}

/**
 * @brief Retrieves a const pointer to the @c AbstractData stored inside @p var.
 * @param var Const variant holding the data object.
 * @return Pointer to @c AbstractData, or @c nullptr if unavailable.
 */
const AbstractData *AbstractData::fromVariant(const QVariant &var)
{
    if (!inside(var))
        return nullptr;

    return static_cast<const AbstractData *>(var.constData());
}

/**
 * @brief Retrieves a mutable pointer to the @c AbstractData stored inside @p var.
 * @param var Variant holding the data object.
 * @return Pointer to @c AbstractData, or @c nullptr if unavailable.
 */
AbstractData *AbstractData::fromVariant(QVariant &var)
{
    if (!inside(var))
        return nullptr;

    return static_cast<AbstractData *>(var.data());
}

/*!
    \class QEloquent::Data
    \brief Wraps model field values to provide explicit SQL NULL state and automatic value generation support.

    \c QEloquent::Data<T> (aliased in property declarations via \c QEloquent::DataType<T>)
    bridges Qt's Meta-Object property system with database column semantics where a field
    can be explicitly \c NULL, hold a concrete value of type \a T, or generate its value
    automatically prior to persistence.

    Unlike plain C++ types (where distinguishing an unset value from a valid zero or empty
    string requires heuristics), \c Data<T> tracks whether a value has been explicitly
    assigned. When left default-constructed, QEloquent treats the field as SQL \c NULL.

    \sa QEloquent::Model, QEloquent::Uuid, QEloquent::Timestamp
*/

/*!
    \fn template <typename T> QEloquent::Data<T>::Data()

    Constructs a null \c Data instance with isNull() set to \c true and
    isDirty() set to \c false.
*/

/*!
    \fn template <typename T> QEloquent::Data<T>::Data(const T &val)

    Constructs a \c Data instance initialized with \a val.
*/

/*!
    \fn template <typename T> QEloquent::Data<T>::Data(const Data &other)

    Constructs a shallow copy of \a other using implicit sharing (\c QSharedDataPointer).
*/

/*!
    \fn template <typename T> QEloquent::Data<T>::Data(Data &&other) noexcept

    Move-constructs a \c Data instance from \a other.
*/

/*!
    \fn template <typename T> Data<T> &QEloquent::Data<T>::operator=(const Data &other)

    Assigns \a other to this instance and returns a reference to this object.
*/

/*!
    \fn template <typename T> Data<T> &QEloquent::Data<T>::operator=(Data &&other) noexcept

    Move-assigns \a other to this instance and returns a reference to this object.
*/

/*!
    \fn template <typename T> Data<T> &QEloquent::Data<T>::operator=(const T &val)

    Assigns \a val via setValue(const QVariant &), marking the field as non-null
    and dirty, and returns a reference to this object.
*/

/*!
    \fn template <typename T> Data<T>::OrderingType QEloquent::Data<T>::operator<=>(const Data &other) const

    Three-way compares this instance against \a other.

    Null instances always sort before non-null instances. If both are non-null,
    the underlying values are compared first, falling back to isDirty() state
    if the values are equivalent.
*/

/*!
    \fn template <typename U> Data<T>::OrderingType QEloquent::Data<T>::operator<=>(const U &val) const

    Three-way compares this instance against a raw value \a val.
    Returns \c std::strong_ordering::less if this instance is null.
*/

/*!
    \fn template <typename T> const T &QEloquent::Data<T>::get() const

    Returns a const reference to the underlying value of type \a T.
*/

/*!
    \fn template <typename T> T &QEloquent::Data<T>::get()

    Returns a mutable reference to the underlying value of type \a T.
*/

/*!
    \fn template <typename T> void QEloquent::Data<T>::set(const T &val)

    Directly sets the underlying raw value to \a val without modifying isNull()
    or isDirty().
*/

/*!
    \fn template <typename T> void QEloquent::Data<T>::reset()

    Convenience alias for clear(). Resets the field to SQL \c NULL and marks
    it dirty.
*/

/*!
    \fn template <typename T> const T &QEloquent::Data<T>::operator*() const

    Dereferences and returns a const reference to the underlying value.
*/

/*!
    \fn template <typename T> const T *QEloquent::Data<T>::operator->() const

    Returns a const pointer to the underlying value for member access.
*/

/*!
    \fn template <typename T> QEloquent::Data<T>::operator const T &() const

    Implicitly converts this instance to a const reference to \a T.
*/

/*!
    \fn template <typename T> QEloquent::Data<T>::operator T &()

    Implicitly converts this instance to a mutable reference to \a T.
*/

/**
 * @class QEloquent::Uuid
 * @brief Specialized data wrapper representing UUID values with automatic UUID generation.
 *
 * @c QEloquent::Uuid extends @c Data<QString> (or your underlying UUID field storage)
 * to validate UUID strings on assignment and generate new identifiers—defaulting to
 * version 7 UUIDs—when marked for generation via @c orm:generated.
 *
 * @sa QEloquent::Data, QEloquent::AbstractData, QEloquent::Timestamp
 */

/*!
    Sets the UUID value from @p value.

    Parses @p value as a string into a @c QUuid. If the resulting UUID is null
    (invalid or empty), calls clear() and returns @c false; otherwise delegates
    to Data::setValue().
*/
bool Uuid::setValue(const QVariant &value)
{
    QUuid uuid = QUuid::fromString(value.toString());
    if (uuid.isNull()) {
        clear();
        return false;
    }

    return Data::setValue(value);
}

/*!
    Generates a new UUID string value (version 7 by default).
*/
QVariant Uuid::generateValue(const MetaProperty &) const
{
    return generateUuid(7);
}

/*!
    Generates a formatted UUID string for the given @p version.

    Supports UUID versions 3, 5, and 7, falling back to a random UUID
    (@c QUuid::createUuid()) for other values. Returned without surrounding
    braces.
*/
QString Uuid::generateUuid(int version)
{
    QUuid uuid;

    switch (version) {
    case 3:
        uuid = QUuid::createUuidV3(QUuid(), QByteArray());
        break;

    case 5:
        uuid = QUuid::createUuidV5(QUuid(), QByteArray());
        break;

    case 7:
        uuid = QUuid::createUuidV7();
        break;

    default:
        uuid = QUuid::createUuid();
        break;
    }

    return uuid.toString(QUuid::WithoutBraces);
}

/**
 * @class QEloquent::Timestamp
 * @brief Specialized data wrapper representing date/time timestamp values with connection-aware generation.
 *
 * @c QEloquent::Timestamp extends @c Data<QDateTime> (or your underlying timestamp field
 * storage) and resolves the current timestamp from the target @c QEloquent::Connection
 * when value generation is triggered.
 *
 * @sa QEloquent::Data, QEloquent::AbstractData, QEloquent::Uuid, QEloquent::Connection
 */

/*!
    Generates the current timestamp for database @p property.connectionName.

    Queries Connection::now() for @p property connection and converts the
    resolved @c QDateTime into a @c QVariant, returning an invalid @c QVariant
    if unavailable.
*/
QVariant Timestamp::generateValue(const MetaProperty &property) const
{
    Connection con = property.metaObject().connection();
    return con.now()
        .transform([&property](const QDateTime &t) {
            return QVariant(t.toTimeZone(property.timeZone()));
        })
        .valueOr(QVariant());
}

} // namespace QEloquent
