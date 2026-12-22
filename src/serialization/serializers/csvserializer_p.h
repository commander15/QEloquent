#ifndef QELOQUENT_CSVSERIALIZER_P_H
#define QELOQUENT_CSVSERIALIZER_P_H

#include <QEloquent/serialization.h>
#include <QEloquent/datamap.h>

namespace QEloquent::Private {

class CsvSerializer
{
public:
    static QByteArray serializeMaps(const QList<DataMap> &maps, bool isList, SerializationFormat format) {
        if (maps.isEmpty()) return QByteArray();

        const QStringList keys = maps.first().keys();
        QByteArrayList data;
        const QByteArray separator(";");

        // Header added for pretty format
        if (format == SerializationFormat::Pretty) {
            QByteArrayList line;
            std::transform(keys.begin(), keys.end(), std::back_inserter(line), [](const QString &key) {
                return key.toUtf8();
            });

            data.append(line.join(separator));
        }

        // Data
        for (const DataMap &map : maps) {
            QByteArrayList line;
            for (const QString &key : keys)
                line.append(map.value(key).toByteArray());
            data.append(line.join(separator));
        }

        return data.join('\n');
    }

    static QList<DataMap> deserializeMaps(const QByteArray &data, SerializationFormat format, char separator = ';') {
        QStringList headers;
        const int startLine = (format == SerializationFormat::Compact ? 0 : 1);
        const QByteArrayList lines = data.trimmed().split('\n');
        if (lines.empty()) return {};

        if (startLine == 1) {
            // We consider line 0 as header
            const QByteArrayList line = lines.first().split(separator);
            std::transform(line.begin(), line.end(), std::back_inserter(headers), [](const QByteArray &item) {
                return QString::fromUtf8(item.trimmed());
            });
        }

        auto extractLine = [&lines, &separator, &headers](int index) -> DataMap {
            const QByteArray &raw = lines.at(index);
            const QByteArrayList line = raw.split(separator);

            DataMap map;
            for (int i(0); i < line.size(); ++i) {
                if (i < headers.size())
                    map.insert(headers.at(i), line.at(i));
                else
                    headers.append("Column " + QString::number(i + 1));
            }
            return map;
        };

        QList<DataMap> maps;
        for (int i(startLine); i < lines.size(); ++i)
            maps.append(extractLine(i));
        return maps;
    }
};

}

#endif // QELOQUENT_CSVSERIALIZER_P_H
