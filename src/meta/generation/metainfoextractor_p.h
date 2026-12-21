#ifndef METAINFOEXTRACTOR_P_H
#define METAINFOEXTRACTOR_P_H

#include <QMetaObject>
#include <QStringList>
#include <QMultiMap>
#include <QRegularExpression>

namespace QEloquent {

class MetaInfoExtractor
{
public:
    using RawInfo = QPair<QString, QStringList>;
    using RawInfoList = QList<RawInfo>;

    MetaInfoExtractor(const QList<struct MetaInfoValidator> &validators) : m_validators(validators) {}

    bool has(const QAnyStringView &name) const;
    QString get(const QAnyStringView &name, const QString &defaultValue = QString()) const;
    QStringList getList(const QAnyStringView &name, const QString &defaultValue) const;
    QStringList getList(const QAnyStringView &name, const QStringList &defaultValue = QStringList()) const;
    RawInfoList getRaw(QAnyStringView name, const QStringList suffixes = QStringList(), int depth = 100) const;

    void cacheInfos(const QMetaObject *qtMetaObject);

    static QList<const QMetaObject *> getMetaObjects(const QMetaObject *qtMetaObject, bool fromBaseToChild);
    static bool isNamespaceMetaObject(const QMetaObject *meta);
    static QList<const QMetaObject *> collectNamespaceChain(const QMetaObject *qtMetaObject, bool fromBaseToChild);

private:
    // RAW = string/regex
    // Singleton {} = list like
    // Pair {} = name + string/regex
    const QList<struct MetaInfoValidator> m_validators;

    QMultiMap<QAnyStringView, QString> m_infoCache;
};

struct MetaInfoValidator {
    MetaInfoValidator(const char *str)
        : MetaInfoValidator(QString(str))
    {}

    MetaInfoValidator(const std::initializer_list<const char *> &list)
        : isRegExpr(false)
    {
        int size = list.size();
        if (size < 1) return;
        auto it = list.begin();

        // Singleton
        if (size == 1) {
            const QStringList baseNames = names(QString(*it));
            for (const QString &base : baseNames) {
                texts.append(base);
                texts.append(base + '+');
                texts.append(base + '-');
            }
            return;
        }

        // Pair
        if (size == 2) {
            ++it;
            const QString t(*it);
            if (isRegEx(t)) {
                expr = QRegularExpression(t);
                isRegExpr = true;
            } else {
                texts.append(names(t));
            }
            return;
        }
    }

    bool validate(const QUtf8StringView &entry) const
    {
        if (isRegExpr)
            return expr.matchView(entry.toString()).hasMatch();
        return texts.contains(entry);
    }

    static bool isRegEx(const QString &str)
    { return str.startsWith('^') && str.endsWith('$'); }

    static QStringList names(const QString &entry) {
        QStringList ns = entry.split(',', Qt::SkipEmptyParts);
        for (QString &n : ns)
            n = n.trimmed();
        return ns;
    }

    QStringList texts;
    QRegularExpression expr;
    bool isRegExpr;

private:
    MetaInfoValidator(const QString &str)
        : texts(isRegEx(str) ? QStringList() : names(str))
        , expr(isRegEx(str) ? QRegularExpression(str) : QRegularExpression())
        , isRegExpr(isRegEx(str))
    {}
};

} // namespace QEloquent

#endif // METAINFOEXTRACTOR_P_H
