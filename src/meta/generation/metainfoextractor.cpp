#include "metainfoextractor_p.h"
#include "metaobjectgeneration_p.h"
#include "../metanamespace.h"

#include <QEloquent/private/debug_p.h>

#include <QMetaObject>
#include <QMetaClassInfo>

#define moWarning() qCWarning(qeloquentMetaObject)

namespace QEloquent {

bool MetaInfoExtractor::has(const QAnyStringView &name) const
{
    const RawInfoList result = getRaw(name) + getRaw(name, { META_OPERATOR_INCLUSIVE });
    return !result.isEmpty();
}

QString MetaInfoExtractor::get(const QAnyStringView &name, const QString &defaultValue) const
{
    const RawInfoList raw = getRaw(name);
    const QStringList result = (raw.isEmpty() ? QStringList() : raw.first().second);
    return (result.isEmpty() ? defaultValue : result.first());
}

QStringList MetaInfoExtractor::getList(const QAnyStringView &name, const QString &defaultValue) const
{
    QStringList def = defaultValue.split(',', Qt::SkipEmptyParts);
    for (QString &item : def)
        item = item.trimmed();
    return getList(name, def);
}

QStringList MetaInfoExtractor::getList(const QAnyStringView &name, const QStringList &defaultValue) const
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

MetaInfoExtractor::RawInfoList MetaInfoExtractor::getRaw(QAnyStringView name, const QStringList suffixes, int depth) const
{
    RawInfoList result;

    auto getNames = [&name](const QString &suffix) {
        QStringList names;

        const QStringList topNames = name.toString().split(",", Qt::SkipEmptyParts);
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

void MetaInfoExtractor::cacheInfos(const QMetaObject *qtMetaObject)
{
    m_infoCache.clear();

    const auto validate = [this](const QUtf8StringView &entry) {
        for (const MetaInfoValidator &validator : m_validators)
            if (validator.validate(entry))
                return true;
        return false;
    };

    const QAnyStringView className(qtMetaObject->className());
    const QList<const QMetaObject *> metaObjects = getMetaObjects(qtMetaObject, true);

    for (const QMetaObject *metaObject : metaObjects) {
        for (int i(0); i < metaObject->classInfoCount(); ++i) {
            const QMetaClassInfo rawInfo = metaObject->classInfo(i);
            std::string_view name(rawInfo.name());

            if (!name.starts_with("orm:"))
                continue;

            name.remove_prefix(4); // O(1) pointer +4, length -4
            QUtf8StringView utf8Name(name); // Zero-copy conversion to QUtf8StringView

            if (!validate(utf8Name)) {
                moWarning() << QStringLiteral("unknown meta entry 'orm:%1' detected on %2").arg(utf8Name, className);
                continue;
            }

            const QString value = QString::fromUtf8(rawInfo.value());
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

QList<const QMetaObject *> MetaInfoExtractor::getMetaObjects(const QMetaObject *qtMetaObject, bool fromBaseToChild)
{
    if (qtMetaObject == nullptr)
        return {};

    if (isNamespaceMetaObject(qtMetaObject))
        return collectNamespaceChain(qtMetaObject, fromBaseToChild);

    QList<const QMetaObject *> chain;
    const QMetaObject *current = qtMetaObject;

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

bool MetaInfoExtractor::isNamespaceMetaObject(const QMetaObject *meta)
{
    if (meta == nullptr)
        return false;

    // If your MetaRegistry / MetaNamespace tracks registered Q_NAMESPACE meta-objects,
    // check pointer equality or name lookup there first.
    if (const auto *ns = MetaNamespace::fromName(meta->className()))
        return ns->qtMetaObject() == meta;

    return false;
}

QList<const QMetaObject *> MetaInfoExtractor::collectNamespaceChain(const QMetaObject *qtMetaObject, bool fromBaseToChild)
{
    QList<const QMetaObject *> chain;
    const QByteArray fullName(qtMetaObject->className());

    // Build prefix candidates from outermost to innermost:
    // e.g. "QEloquent", "Store", "Store::Catalog"
    QList<QByteArray> prefixes;
    int pos = 0;
    while (pos < fullName.size()) {
        const int sep = fullName.indexOf("::", pos);
        if (sep < 0) {
            prefixes.append(fullName);
            break;
        }
        prefixes.append(fullName.left(sep));
        pos = sep + 2;
    }

    // Ensure the target namespace itself is included if not already matched.
    if (prefixes.isEmpty() || prefixes.last() != fullName)
        prefixes.append(fullName);

    for (const QByteArray &prefix : std::as_const(prefixes)) {
        const auto *ns = QEloquent::MetaNamespace::fromName(prefix);
        if (ns == nullptr || ns->qtMetaObject() == nullptr)
            continue;

        const QMetaObject *nsMeta = ns->qtMetaObject();
        if (chain.contains(nsMeta))
            continue;

        if (fromBaseToChild) {
            chain.append(nsMeta);   // root/outer -> leaf/inner
        } else {
            chain.prepend(nsMeta);  // leaf/inner -> root/outer
        }
    }

    // Fallback if nothing was registered under prefixes.
    if (chain.isEmpty())
        chain.append(qtMetaObject);

    return chain;
}

} // namespace QEloquent
