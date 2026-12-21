#ifndef QELOQUENT_DICTIONARY_H
#define QELOQUENT_DICTIONARY_H

#include <QEloquent/global.h>

#include <QSharedData>

class QChar;

namespace QEloquent {

class DictionaryData;

class QELOQUENT_EXPORT Dictionary
{
public:
    static QString singular(const QString &word);
    static QString plural(const QString &word);
    static bool isVowel(const QChar &ch);

private:
    struct WordSpan {
        qsizetype start;
        qsizetype length;
    };

    static QString inflectTail(const QString &word, bool toPlural);
    static QList<WordSpan> splitIdentifierSpans(const QString &text);
    static QString applySegmentCase(const QString &sourceSegment, const QString &transformedLower);

    static QExplicitlySharedDataPointer<DictionaryData> data;
};

} // namespace QEloquent

#endif // QELOQUENT_DICTIONARY_H
