#include "dictionary.h"

#include <QString>
#include <QHash>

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
    if (word.isEmpty())
        return word;

    const QString lower = word.toLower();
    if (isUncountable(lower))
        return word;

    const auto &irregulars = irregularToSingular();
    if (const auto it = irregulars.constFind(lower); it != irregulars.constEnd())
        return applyCase(word, it.value());

    if (lower.size() > 3 && lower.endsWith(QLatin1String("ies"))) {
        const QChar before = lower.at(lower.size() - 4);
        if (!isVowel(before))
            return applyCase(word, lower.left(lower.size() - 3) + QLatin1Char('y'));
    }

    if (lower.size() > 4 && (lower.endsWith(QLatin1String("sses"))
                             || lower.endsWith(QLatin1String("xes"))
                             || lower.endsWith(QLatin1String("zes"))
                             || lower.endsWith(QLatin1String("ches"))
                             || lower.endsWith(QLatin1String("shes")))) {
        return applyCase(word, lower.left(lower.size() - 2));
    }

    if (lower.size() > 1 && lower.endsWith(QLatin1Char('s')) && !lower.endsWith(QLatin1String("ss")))
        return applyCase(word, lower.left(lower.size() - 1));

    return word;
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
    if (word.isEmpty())
        return word;

    const QString lower = word.toLower();
    if (isUncountable(lower))
        return word;

    const auto &irregulars = irregularToPlural();
    if (const auto it = irregulars.constFind(lower); it != irregulars.constEnd())
        return applyCase(word, it.value());

    if (lower.size() > 1 && lower.endsWith(QLatin1Char('y'))) {
        const QChar before = lower.at(lower.size() - 2);
        if (!isVowel(before))
            return applyCase(word, lower.left(lower.size() - 1) + QLatin1String("ies"));

        return applyCase(word, lower + QLatin1Char('s'));
    }

    if (lower.endsWith(QLatin1Char('s'))
        || lower.endsWith(QLatin1Char('x'))
        || lower.endsWith(QLatin1Char('z'))
        || lower.endsWith(QLatin1String("ch"))
        || lower.endsWith(QLatin1String("sh"))) {
        return applyCase(word, lower + QLatin1String("es"));
    }

    return applyCase(word, lower + QLatin1Char('s'));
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

/*!
    Returns a static lookup table mapping common singular nouns to their
    irregular plural forms.
*/
const QHash<QString, QString> &Dictionary::irregularToSingular()
{
    static const QHash<QString, QString> map = {
        {QStringLiteral("people"), QStringLiteral("person")},
        {QStringLiteral("children"), QStringLiteral("child")},
        {QStringLiteral("men"), QStringLiteral("man")},
        {QStringLiteral("women"), QStringLiteral("woman")},
        {QStringLiteral("teeth"), QStringLiteral("tooth")},
        {QStringLiteral("feet"), QStringLiteral("foot")},
        {QStringLiteral("geese"), QStringLiteral("goose")},
        {QStringLiteral("mice"), QStringLiteral("mouse")},
        {QStringLiteral("data"), QStringLiteral("datum")},
        {QStringLiteral("media"), QStringLiteral("medium")},
        {QStringLiteral("indices"), QStringLiteral("index")}
    };
    return map;
}

/*!
    Returns a static lookup table mapping common irregular plural nouns back
    to their singular forms.
*/
const QHash<QString, QString> &Dictionary::irregularToPlural()
{
    static const QHash<QString, QString> map = {
        {QStringLiteral("person"), QStringLiteral("people")},
        {QStringLiteral("child"), QStringLiteral("children")},
        {QStringLiteral("man"), QStringLiteral("men")},
        {QStringLiteral("woman"), QStringLiteral("women")},
        {QStringLiteral("tooth"), QStringLiteral("teeth")},
        {QStringLiteral("foot"), QStringLiteral("feet")},
        {QStringLiteral("goose"), QStringLiteral("geese")},
        {QStringLiteral("mouse"), QStringLiteral("mice")},
        {QStringLiteral("datum"), QStringLiteral("data")},
        {QStringLiteral("medium"), QStringLiteral("media")},
        {QStringLiteral("index"), QStringLiteral("indices")}
    };
    return map;
}

/*!
    Returns \c true if @p lower (already lowercased) matches a known
    uncountable or invariant noun that does not change form between singular
    and plural.
*/
bool Dictionary::isUncountable(const QString &lower)
{
    static const QStringList uncountables = {
        QStringLiteral("equipment"),
        QStringLiteral("information"),
        QStringLiteral("rice"),
        QStringLiteral("money"),
        QStringLiteral("species"),
        QStringLiteral("series"),
        QStringLiteral("fish"),
        QStringLiteral("sheep"),
        QStringLiteral("deer"),
        QStringLiteral("staff")
    };
    return uncountables.contains(lower);
}

/*!
    Copies leading uppercase casing from @p source onto the first character of
    @p result when both strings are non-empty.
*/
QString Dictionary::applyCase(const QString &source, const QString &result)
{
    if (source.isEmpty() || result.isEmpty())
        return result;

    if (source.front().isUpper()) {
        QString out = result;
        out[0] = out.front().toUpper();
        return out;
    }

    return result;
}

} // namespace QEloquent
