#ifndef QELOQUENT_DICTIONARY_H
#define QELOQUENT_DICTIONARY_H

#include <QEloquent/global.h>

class QChar;

namespace QEloquent {

class QELOQUENT_EXPORT Dictionary
{
public:
    static QString singular(const QString &word);
    static QString plural(const QString &word);

    static bool isVowel(const QChar &ch);
    static const QHash<QString, QString> &irregularToSingular();
    static const QHash<QString, QString> &irregularToPlural();
    static bool isUncountable(const QString &lower);
    static QString applyCase(const QString &source, const QString &result);
};

} // namespace QEloquent

#endif // QELOQUENT_DICTIONARY_H
