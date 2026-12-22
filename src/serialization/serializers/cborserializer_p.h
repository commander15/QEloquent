#ifndef QELOQUENT_CBORSERIALIZER_P_H
#define QELOQUENT_CBORSERIALIZER_P_H

#include <QEloquent/serialization.h>
#include <QEloquent/datamap.h>

#include <QCborMap>
#include <QCborArray>

namespace QEloquent::Private {

class CborSerializer
{
public:
    static QCborMap serializeMap(const DataMap &map) {
        return QCborMap::fromVariantMap(map.toVariantMap());
    }

    static QCborArray serializeMaps(const QList<DataMap> &maps) {
        QCborArray array;
        for (const DataMap &map : maps)
            array.append(QCborMap::fromVariantMap(map.toVariantMap()));
        return array;
    }

    static DataMap deserializeMap(const QCborMap &map) {
        return DataMap::fromVariantMap(map.toVariantMap());
    }

    static QList<DataMap> deserializeMaps(const QCborArray &array) {
        QList<DataMap> maps;
        std::transform(array.begin(), array.end(), std::back_inserter(maps), [](const QCborValue &value) {
            return DataMap::fromVariantMap(value.toMap().toVariantMap());
        });
        return maps;
    }
};

} // namespace QEloquent

#endif // QELOQUENT_CBORSERIALIZER_P_H
