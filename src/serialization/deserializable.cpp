#include "deserializable.h"
#include "serializers/jsonserializer_p.h"
#include "serializers/cborserializer_p.h"
#include "serializers/yamlserializer_p.h"
#include "serializers/csvserializer_p.h"

#include <QEloquent/datamap.h>

#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSqlRecord>

namespace QEloquent {

/*!
 * \class Deserializable
 * \brief Interface for objects that can be populated from various data sources.
 *
 * The Deserializable interface provides a unified way to deserialize data into an object
 * from multiple formats, including key-value maps, JSON, SQL records, and raw serialized data.
 *
 * Implementations typically override the protected \c deserialize() method to handle
 * the actual population logic, while the public \c fill() overloads provide convenient
 * entry points for different input types.
 *
 * \note This interface is designed to be used with models or other data objects that
 *       need to be hydrated from external sources (database queries, API responses,
 *       serialized data, etc.).
 *
 * \sa Serializable for the opposite direction (serialization).
 */

/*!
 * \brief Fills the deserializable object from a single data map.
 *
 * Deserializes the provided key-value pairs into the object's properties/fields.
 * This is a convenience overload that wraps the map in a single-item list.
 *
 * \param values A map of property/field names to values.
 */
void Deserializable::fill(const DataMap &values)
{
    deserialize({ values }, false);
}

/*!
 * \brief Fills the deserializable object from a list of data maps.
 *
 * Deserializes multiple rows/maps into the object or a collection it manages.
 * Typically used for batch loading or filling from query results.
 *
 * \param data List of data maps (each map represents one row/object).
 */
void Deserializable::fill(const QList<DataMap> &data)
{
    deserialize(data, false);
}

/**
 * @brief Populates the object from a QVariantMap.
 *
 * Converts the Qt map into a DataMap and delegates to fill(const DataMap &).
 *
 * @note QVariantMap keys are sorted lexicographically, so the insertion order
 *       seen by DataMap reflects sorted key order rather than the original
 *       input order.
 * @param map Source key-value mapping used to hydrate fields.
 */
void Deserializable::fill(const QVariantMap &map)
{
    fill(DataMap::fromVariantMap(map));
}

/**
 * @brief Populates the object from a QVariantHash.
 *
 * Converts the Qt hash into a DataMap and delegates to fill(const DataMap &).
 *
 * @note QVariantHash iteration order is non-deterministic and bucket-dependent,
 *       so any downstream logic relying on DataMap field ordering should not
 *       assume a fixed sequence when using this overload.
 * @param hash Source key-value mapping used to hydrate fields.
 */
void Deserializable::fill(const QVariantHash &hash)
{
    fill(DataMap::fromVariantHash(hash));
}

/*!
 * \brief Fills the deserializable object from a JSON object.
 *
 * Converts the JSON object to a DataMap and deserializes it.
 * Treats the object as a single row/instance.
 *
 * \param object A QJsonObject containing property/field names and values.
 */
void Deserializable::fill(const QJsonObject &object)
{
    DataMap map = Private::JsonSerializer::deserializeMap(object);
    deserialize({ map }, false);
}

/*!
 * \brief Fills the deserializable object from a JSON array.
 *
 * Converts each JSON object in the array to a DataMap and deserializes them.
 * Suitable for filling from JSON arrays representing multiple rows/instances.
 *
 * \param array A QJsonArray of objects.
 */
void Deserializable::fill(const QJsonArray &array)
{
    QList<DataMap> maps = Private::JsonSerializer::deserializeMaps(array);
    deserialize(maps, false);
}

/*!
 * \brief Fills the deserializable object from a JSON value (object or array).
 *
 * Automatically detects whether the value is a JSON object or array
 * and delegates to the appropriate overload.
 *
 * \param value A QJsonValue containing either an object or array.
 */
void Deserializable::fill(const QJsonValue &value)
{
    if (value.isObject())
        fill(value.toObject());
    else
        fill(value.toArray());
}

/*!
 * \brief Fills the deserializable object from a CBOR map.
 *
 * Converts the CBOR map to a DataMap and deserializes it.
 * Treats the map as a single row/instance.
 *
 * \param map A QCborMap containing property/field names and values.
 */
void Deserializable::fill(const QCborMap &map)
{
    DataMap map2 = Private::CborSerializer::deserializeMap(map);
    deserialize({ map2 }, false);
}

/*!
 * \brief Fills the deserializable object from a CBOR array.
 *
 * Converts each CBOR map in the array to a DataMap and deserializes them.
 * Suitable for filling from CBOR arrays representing multiple rows/instances.
 *
 * \param array A QCborArray of objects.
 */
void Deserializable::fill(const QCborArray &array)
{
    QList<DataMap> maps = Private::CborSerializer::deserializeMaps(array);
    deserialize(maps, false);
}

/*!
 * \brief Fills the deserializable object from a CBOR value (map or array).
 *
 * Automatically detects whether the value is a CBOR map or array
 * and delegates to the appropriate overload.
 *
 * \param value A QCborValue containing either a map or array.
 */
void Deserializable::fill(const QCborValue &value)
{
    if (value.isMap())
        fill(value.toMap());
    else if (value.isArray())
        fill(value.toArray());
}

/*!
 * \brief Fills the deserializable object from a single SQL record.
 *
 * Converts the QSqlRecord to a DataMap and deserializes it.
 * Convenience overload for loading a single database row.
 *
 * \param record A QSqlRecord containing column names and values.
 */
void Deserializable::fill(const QSqlRecord &record)
{
    fill(QList<QSqlRecord>() << record);
}

/*!
 * \brief Fills the deserializable object from a list of SQL records.
 *
 * Converts each QSqlRecord to a DataMap and deserializes them.
 * Commonly used for batch-loading query results.
 *
 * \param records List of QSqlRecord objects (each representing one row).
 */
void Deserializable::fill(const QList<QSqlRecord> &records)
{
    if (records.isEmpty())
        return;

    QList<DataMap> maps;
    for (const QSqlRecord &record : records) {
        DataMap map;
        for (int i = 0; i < record.count(); ++i)
            map.insert(record.fieldName(i), record.isNull(i) ? QVariant() : record.value(i));
        maps.append(map);
    }
    deserialize(maps, true);
}

/*!
 * \brief Fills the deserializable object from raw serialized data.
 *
 * Deserializes the data according to the specified type and format,
 * then populates the object's properties/fields.
 *
 * \param data Raw byte array containing serialized content.
 * \param type The data format/type (Json, Cbor or Csv).
 * \param format Optional format settings (e.g. CSV delimiter, header).
 */
void Deserializable::fill(const QByteArray &data, DataType type, SerializationFormat format)
{
    switch (type) {
    case Json:
        fillJson(data);
        break;
    case Cbor:
        fillCbor(data);
        break;
    case Csv:
        fillCsv(data, format);
        break;
    }
}

/*!
 * \fn Deserializable::deserialize
 * \brief Fill maps into this object.
 * \param maps The maps to be filled.
 * \param all Must fill all or only allowed, this depends on the super class.
 * \note all = false for Model means 'only fill fillable properties/fields'
 */

void Deserializable::fillJson(const QByteArray &data)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError) {
        // ...
        return;
    }

    if (doc.isObject())
        fill(doc.object());
    else if (doc.isArray())
        fill(doc.array());
}

void Deserializable::fillCbor(const QByteArray &data)
{
    QCborParserError error;
    QCborValue val = QCborValue::fromCbor(data, &error);

    if (error.error != QCborError::NoError) {
        // ...
        return;
    }

    if (val.isMap())
        fill(val.toMap());
    else if (val.isArray())
        fill(val.toArray());
}

void Deserializable::fillYaml(const QByteArray &data)
{
    QList<DataMap> maps = Private::YamlSerializer::deserializeMaps(data);
    deserialize(maps, false);
}

void Deserializable::fillCsv(const QByteArray &data, SerializationFormat format, char separator)
{
    QList<DataMap> maps = Private::CsvSerializer::deserializeMaps(data, format, separator);
    deserialize(maps, false);
}

} // namespace QEloquent

/*!
 * \brief Stream extraction operator for deserializing into a Deserializable object.
 *
 * Reads a serialized QList<DataMap> from the QDataStream and uses it to populate
 * the target Deserializable object via its \c deserialize() method.
 *
 * The \c fromDatabase parameter is set to \c true, indicating that the data
 * originates from a database source (which may influence timestamp handling,
 * default values, or other database-specific behavior in the implementation).
 *
 * Typical usage:
 * \code
 * QDataStream stream(&byteArray, QIODevice::ReadOnly);
 * MyDeserializableObject obj;
 * stream >> obj;
 * \endcode
 *
 * \param in The input QDataStream containing serialized DataMap list.
 * \param deserializable The object to deserialize into.
 * \return Reference to \a in (enables chaining, e.g. stream >> obj1 >> obj2).
 *
 * \note
 * - The stream must be in a readable state before calling this operator.
 * - If the stream status becomes non-Ok (e.g. ReadPastEnd), the deserialization
 *   will be partial and the object's state may be inconsistent.
 * - Implementations of \c deserialize() should be idempotent and safe for partial data.
 *
 * \sa operator<<(QDataStream&, const Deserializable&) for serialization.
 */
QDataStream &operator>>(QDataStream &in, QEloquent::Deserializable &deserializable)
{
    QList<QEloquent::DataMap> maps;
    in >> maps;
    deserializable.deserialize(maps, true);
    return in;
}
