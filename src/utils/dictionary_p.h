#ifndef QELOQUENT_DICTIONARY_P_H
#define QELOQUENT_DICTIONARY_P_H

#include <QEloquent/global.h>
#include <QEloquent/private/debug_p.h>

#include <QSharedData>
#include <QHash>
#include <QString>
#include <QVector>
#include <QRegularExpression>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QFile>

namespace QEloquent {

struct RuleEntry {
    QRegularExpression pattern;
    QString replacement;
};

class DictionaryData : public QSharedData
{
public:
    QHash<QString, QString> irregularToPlural;
    QHash<QString, QString> irregularToSingular;

    QVector<QRegularExpression> uninflectedSingular;
    QVector<QRegularExpression> uninflectedPlural;

    QVector<RuleEntry> singularRules;
    QVector<RuleEntry> pluralRules;

    static DictionaryData *english()
    {
        _qeloquent_init_resources();
        return fromJsonFile(":/qeloquent/dictionary.en.json");
    }

    static DictionaryData *fromJsonFile(const QString &fileName)
    {
        DictionaryData *data = new DictionaryData();

        QFile file(fileName);
        if (!file.open(QIODevice::ReadOnly) || !file.isReadable()) {
            qelWarning() << "error while loading dictionary data, " << file.errorString();
            return data;
        }

        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        QJsonObject root = doc.object();

        data->irregularToPlural.clear();
        const QJsonObject irregularObj = root.value(QStringLiteral("irregular")).toObject();
        for (auto it = irregularObj.begin(); it != irregularObj.end(); ++it) {
            const QString sing = it.key().trimmed().toLower();
            const QString plur = it.value().toString().trimmed().toLower();
            if (sing.isEmpty() || plur.isEmpty())
                continue;

            data->irregularToPlural.insert(sing, plur);
            // Keep first/explicit reverse mapping unless already populated.
            if (!data->irregularToSingular.contains(plur))
                data->irregularToSingular.insert(plur, sing);
        }

        const QJsonObject uninflectedObj = root.value(QStringLiteral("uninflected")).toObject();
        data->uninflectedSingular = parseUninflected(uninflectedObj.value(QStringLiteral("singular")).toArray());
        data->uninflectedPlural = parseUninflected(uninflectedObj.value(QStringLiteral("plural")).toArray());

        data->singularRules = parseRules(root.value(QStringLiteral("singularRules")).toArray());
        data->pluralRules = parseRules(root.value(QStringLiteral("pluralRules")).toArray());

        return data;
    }

    static QRegularExpression compileAnchoredRegex(const QString &rawPattern, bool anchorWholeWord);

private:
    static QVector<QRegularExpression> parseUninflected(const QJsonArray &arr);
    static QVector<RuleEntry> parseRules(const QJsonArray &arr);
};

inline QRegularExpression DictionaryData::compileAnchoredRegex(const QString &rawPattern, bool anchorWholeWord)
{
    QString pattern = rawPattern;
    if (anchorWholeWord) {
        // Uninflected entries in Doctrine are word/suffix patterns rather than full expressions.
        if (!pattern.startsWith(QLatin1Char('^')))
            pattern.prepend(QLatin1String("^(?:"));
        else
            pattern.prepend(QLatin1String("(?:"));

        if (!pattern.endsWith(QLatin1Char('$')))
            pattern.append(QLatin1String(")$"));
        else
            pattern.append(QLatin1String(")"));
    }

    QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
    return re;
}

inline QVector<QRegularExpression> DictionaryData::parseUninflected(const QJsonArray &arr)
{
    QVector<QRegularExpression> out;
    out.reserve(arr.size());

    for (const QJsonValue &val : arr) {
        if (!val.isString())
            continue;

        const QString raw = val.toString();
        QRegularExpression re = compileAnchoredRegex(raw, true);
        if (!re.isValid()) {
            qCWarning(qeloquent) << "Invalid uninflected regex:" << raw << re.errorString();
            continue;
        }
        out.append(std::move(re));
    }
    return out;
}

inline QVector<RuleEntry> DictionaryData::parseRules(const QJsonArray &arr)
{
    QVector<RuleEntry> out;
    out.reserve(arr.size());

    for (const QJsonValue &val : arr) {
        if (!val.isObject())
            continue;

        const QJsonObject obj = val.toObject();
        const QString pat = obj.value(QStringLiteral("pattern")).toString();
        const QString rep = obj.value(QStringLiteral("replacement")).toString();
        if (pat.isEmpty())
            continue;

        QRegularExpression re(pat, QRegularExpression::CaseInsensitiveOption);
        if (!re.isValid()) {
            qCWarning(qeloquent) << "Invalid inflection rule regex:" << pat << re.errorString();
            continue;
        }
        out.append({std::move(re), rep});
    }
    return out;
}

}

#endif // QELOQUENT_DICTIONARY_P_H
