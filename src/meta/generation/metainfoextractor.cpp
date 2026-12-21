#include "metainfoextractor_p.h"
#include "metaobjectgeneration_p.h"

#include <QEloquent/private/debug_p.h>

#include <QMetaObject>
#include <QMetaClassInfo>

#define moWarning() qCWarning(qeloquentMetaObject)

bool MetaInfoExtractor::has(const QString &name) const
{
    const RawInfoList result = getRaw(name) + getRaw(name, { META_OPERATOR_INCLUSIVE });
    return !result.isEmpty();
}

QString MetaInfoExtractor::get(const QString &name, const QString &defaultValue) const
{
    const RawInfoList raw = getRaw(name);
    const QStringList result = (raw.isEmpty() ? QStringList() : raw.first().second);
    return (result.isEmpty() ? defaultValue : result.first());
}

QStringList MetaInfoExtractor::getList(const QString &name, const QString &defaultValue) const
{
    QStringList def = defaultValue.split(',', Qt::SkipEmptyParts);
    for (QString &item : def)
        item = item.trimmed();
    return getList(name, def);
}

QStringList MetaInfoExtractor::getList(const QString &name, const QStringList &defaultValue) const
{
    auto parse = [](const QString &input) {
        QStringList output = input.split(',', Qt::SkipEmptyParts);
        for (QString &o : output)
            o = o.trimmed();
        return output;
    };

    QStringList result;

    RawInfoList raw = getRaw(name, QStringList() << META_OPERATOR_INCLUSIVE << META_OPERATOR_EXCLUSIVE);

    if (!defaultValue.isEmpty()) {
        auto it = std::find_if(raw.begin(), raw.end(), [](const RawInfo &info) {
            return info.first.isEmpty();
        });

        if (it == raw.end())
            raw.prepend({"", defaultValue});
        else if (it->second.isEmpty())
            it->second = defaultValue;
    }

    for (const RawInfo &info : std::as_const(raw)) {
        if (info.first.isEmpty() || info.first == META_OPERATOR_INCLUSIVE) {
            for (const QString &item : info.second) {
                for (const QString &token : parse(item)) {
                    if (!result.contains(token))
                        result.append(token);
                }
            }
        } else if (info.first == META_OPERATOR_EXCLUSIVE) {
            for (const QString &item : info.second) {
                for (const QString &token : parse(item)) {
                    result.removeAll(token);
                }
            }
        }
    }

    return result;
}

MetaInfoExtractor::RawInfoList MetaInfoExtractor::getRaw(const QString &name, const QStringList suffixes, int depth) const
{
    RawInfoList result;

    auto getNames = [&name](const QString &suffix) {
        QStringList names;

        const QStringList topNames = name.split(",", Qt::SkipEmptyParts);
        for (const QString &topName : topNames) {
            const QByteArray baseName = (topName.trimmed() + suffix).toLatin1();
            names << baseName;
        }

        return names;
    };

    static const QStringList defaultSuffix = { "" };
    for (const QString &suffix : defaultSuffix + suffixes) {
        const QStringList names = getNames(suffix);
        QStringList values;

        for (const QString &name : std::as_const(names)) {
            if (!m_infoCache.contains(name))
                continue;

            const QString value = m_infoCache.value(name);
            if (!value.isEmpty())
                values.append(value);
        }

        if (!values.isEmpty())
            result.append({suffix, values});
    }

    return result;
}

void MetaInfoExtractor::cacheInfos(const QMetaObject &qtMetaObject)
{
    m_infoCache.clear();

    // RAW = string/regex
    // Singleton {} = list like
    // Pair {} = name + string/regex
    static const QList<MetaInfoValidator> validators = {
        META_TABLE,
        META_PRIMARY,
        META_LABEL,
        META_FOREIGN,
        META_CREATED_AT,
        META_UPDATED_AT,
        META_DELETED_AT,
        { META_DYNAMIC },
        { META_COMPUTED },
        { META_FILLABLE },
        { META_HIDDEN },
        { META_MAPPED },
        { META_GENERATED },
        { META_WITH },
        { META_PROPERTY_FIELD, "^(.+)Field$" },
        { META_PROPERTY_TIMEZONE, "^(.+)TimeZone$" },
        META_NAMING,
        META_CONNECTION
    };

    static const auto validate = [](const QString &entry) {
        for (const MetaInfoValidator &validator : validators)
            if (validator.validate(entry))
                return true;
        return false;
    };

    const QString className(qtMetaObject.className());
    const QList<const QMetaObject *> metaObjects = getMetaObjects(qtMetaObject, true);

    for (const QMetaObject *metaObject : metaObjects) {
        for (int i(0); i < metaObject->classInfoCount(); ++i) {
            const QMetaClassInfo rawInfo = metaObject->classInfo(i);

            QString name(rawInfo.name());
            if (!name.startsWith("orm:"))
                continue;

            name.slice(4);
            if (!validate(name)) {
                moWarning() << QStringLiteral("unknown meta entry 'orm:%1' detected on %2")
                                    .arg(name, className);
                continue;
            }

            const QString value(rawInfo.value());
            if (value.isEmpty()) {
                moWarning() << QStringLiteral("empty meta entry 'orm:%1' detected on %2, default behaviour set")
                                   .arg(name, className);
                continue;
            }

            if (!m_infoCache.contains(name, value))
                m_infoCache.insert(name, value);
        }
    }
}

QList<const QMetaObject *> MetaInfoExtractor::getMetaObjects(const QMetaObject &qtMetaObject, bool fromBaseToChild)
{
    QList<const QMetaObject *> chain;
    const QMetaObject *current = &qtMetaObject;

    while (current != nullptr) {
        if (fromBaseToChild) {
            chain.prepend(current);
        } else {
            chain.append(current);
        }
        current = current->superClass();
    }

    return chain;
}
