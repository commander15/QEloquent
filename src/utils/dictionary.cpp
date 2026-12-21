#include "dictionary.h"
#include "dictionary_p.h"

namespace QEloquent {

/*!
    \class Dictionary
    \brief Utility class for English singular/plural word transformations.

    Dictionary provides rule-based conversion between singular and plural forms
    of English nouns for QEloquent naming conventions (such as deriving
    table or relation names from model identifiers).

    It checks known uncountable and irregular noun mappings first, then
    applies consonant-y, sibilant, and suffix rules while preserving leading
    capitalization when present. It is not a full natural-language processor
    and may still miss specialized or domain-specific words.

    \note All methods are static and thread-safe.
*/

/*!
    Converts a plural English noun @p word to its singular form using
    irregular/uncountable lookups followed by suffix rules, preserving
    leading capitalization when present.

    \param word The word to convert to singular.
    \return The singularized form of @p word, or @p word unchanged if empty
    or already matching a non-plural rule.
*/
QString Dictionary::singular(const QString &word)
{
    return inflectTail(word, false);
}

/*!
    Converts a singular English noun @p word to its plural form using
    irregular/uncountable lookups followed by consonant-\c y, sibilant, and
    default suffix rules, preserving leading capitalization when present.

    \param word The word to convert to plural.
    \return The pluralized form of @p word, or @p word unchanged if empty.
*/
QString Dictionary::plural(const QString &word)
{
    return inflectTail(word, true);
}

/*!
    Returns \c true if @p ch is an ASCII vowel (\c a, \c e, \c i, \c o, \c u),
    case-insensitively.
*/
bool Dictionary::isVowel(const QChar &ch)
{
    switch (ch.toLower().unicode()) {
    case 'a':
    case 'e':
    case 'i':
    case 'o':
    case 'u':
        return true;
    default:
        return false;
    }
}

QString Dictionary::inflectTail(const QString &word, bool toPlural)
{
    if (word.isEmpty())
        return word;

    const QVector<WordSpan> spans = splitIdentifierSpans(word);
    if (spans.isEmpty())
        return word;

    const WordSpan last = spans.last();
    QString prefix = word.left(last.start);
    QString tail = word.mid(last.start, last.length);

    // Move trailing separators from prefix onto sep so snake_case / kebab-case
    // joins stay intact (e.g., "order_line_" + "items" -> "order_line_" + "item").
    QString sep;
    while (!prefix.isEmpty()
           && (prefix.back() == QLatin1Char('_') || prefix.back() == QLatin1Char('-'))) {
        sep.prepend(prefix.back());
        prefix.chop(1);
    }

    while (!tail.isEmpty()
           && (tail.front() == QLatin1Char('_') || tail.front() == QLatin1Char('-'))) {
        sep.append(tail.front());
        tail.remove(0, 1);
    }

    // Handle trailing separators like "items_" if ever passed.
    QString trailingSep;
    while (!tail.isEmpty()
           && (tail.back() == QLatin1Char('_') || tail.back() == QLatin1Char('-'))) {
        trailingSep.prepend(tail.back());
        tail.chop(1);
    }

    if (tail.isEmpty())
        return word;

    const auto dict = data.get();
    const QString lower = tail.toLower();

    // 1. Uninflected check on the final segment.
    const auto &uninflected = toPlural ? dict->uninflectedPlural : dict->uninflectedSingular;
    for (const QRegularExpression &re : uninflected) {
        if (re.match(lower).hasMatch())
            return word;
    }

    // 2. Irregular lookup.
    const auto &irregulars = toPlural ? dict->irregularToPlural : dict->irregularToSingular;
    if (const auto it = irregulars.constFind(lower); it != irregulars.constEnd())
        return prefix + sep + applySegmentCase(tail, it.value()) + trailingSep;

    // 3. Ordered regex rules.
    const auto &rules = toPlural ? dict->pluralRules : dict->singularRules;
    for (const RuleEntry &rule : rules) {
        const QRegularExpressionMatch match = rule.pattern.match(lower);
        if (!match.hasMatch())
            continue;

        QString replaced = lower;
        replaced.replace(rule.pattern, rule.replacement);
        replaced.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
        return prefix + sep + applySegmentCase(tail, replaced) + trailingSep;
    }

    return word;
}

QList<Dictionary::WordSpan> Dictionary::splitIdentifierSpans(const QString &text)
{
    QVector<WordSpan> spans;
    const qsizetype n = text.size();
    if (n == 0)
        return spans;

    qsizetype start = 0;
    for (qsizetype i = 1; i < n; ++i) {
        const QChar prev = text.at(i - 1);
        const QChar curr = text.at(i);

        const bool isSep = (curr == QLatin1Char('_') || curr == QLatin1Char('-'));
        const bool prevSep = (prev == QLatin1Char('_') || prev == QLatin1Char('-'));
        const bool camelBoundary = (prev.isLower() || prev.isDigit()) && curr.isUpper();
        const bool acronymBoundary = (i + 1 < n)
                                     && prev.isUpper()
                                     && curr.isUpper()
                                     && text.at(i + 1).isLower();

        if (prevSep) {
            if (i > start)
                spans.append({start, i - start});
            start = i;
        } else if (isSep) {
            if (i > start)
                spans.append({start, i - start});
            start = i;
        } else if (camelBoundary || acronymBoundary) {
            spans.append({start, i - start});
            start = i;
        }
    }

    if (start < n)
        spans.append({start, n - start});

    return spans;
}

QString Dictionary::applySegmentCase(const QString &sourceSegment, const QString &transformedLower)
{
    if (transformedLower.isEmpty())
        return transformedLower;

    if (sourceSegment.isEmpty())
        return transformedLower;

    // Preserve ALL-CAPS acronyms if the source segment was all uppercase (e.g., ID -> IDS / API -> APIS).
    bool allUpper = true;
    bool hasLetter = false;
    for (const QChar &ch : sourceSegment) {
        if (ch.isLetter()) {
            hasLetter = true;
            if (!ch.isUpper()) {
                allUpper = false;
                break;
            }
        }
    }
    if (hasLetter && allUpper)
        return transformedLower.toUpper();

    QString out = transformedLower;
    if (sourceSegment.front().isUpper()) {
        out[0] = out.front().toUpper();
    } else if (sourceSegment.front().isLower()) {
        out[0] = out.front().toLower();
    }
    return out;
}

QExplicitlySharedDataPointer<DictionaryData> Dictionary::data(DictionaryData::english());

} // namespace QEloquent
