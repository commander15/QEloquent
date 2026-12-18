#ifndef METADATA_TEST_H
#define METADATA_TEST_H

#include <QEloquent/model.h>

namespace MetaObjectTestModels {

// ============================================================================
// 1. Invalid MetaObject Fixtures (isolated failure modes)
// ============================================================================

// Missing Q_GADGET: Qt cannot expose Q_PROPERTY metadata via staticMetaObject.
class NoGadgetModel : public QEloquent::Model
{
};

// Has Q_GADGET, but zero Q_PROPERTY declarations (no fields / no primary key).
class EmptyModel : public QEloquent::Model
{
    Q_GADGET
};

// Has properties, but no `id` / primary key property.
// AMBIGUOUS: If QEloquent supports a custom primary-key attribute/macro or
// implicit rowid fallback, this case might actually be valid instead of invalid.
class NoIdModel : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(QString name MEMBER name)

    //QELOQUENT_MODEL(NoIdModel)

public:
    //NoIdModel() : QEloquent::Model(this) {}
    QString name;

    static const QEloquent::MetaObject meta() {
        return QEloquent::MetaObject::fromQtMetaObject(NoIdModel::staticMetaObject);
    }
};

// Conflicting/unsupported property type (e.g., raw pointer or unregistered type).
// AMBIGUOUS: Depending on whether MetaObject rejects non-column types upfront
// or ignores them during mapping, this may fail validation or just omit `rawPtr`.
class UnsupportedPropertyModel : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(UnsupportedPropertyModel)
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(void *rawPtr MEMBER rawPtr)
public:
    int id = 0;
    void *rawPtr = nullptr;
};

// ============================================================================
// 2. Default-Inferred MetaObject Fixtures (table, PK, FK, field names)
// ============================================================================

// Minimal valid model: expects pluralized/snake_case table guess (e.g., `users`),
// `id` as primary key, and `email` / `active` mapped to matching field names.
class User : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(User)
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString email MEMBER email)
    Q_PROPERTY(bool active MEMBER active)
public:
    int id = 0;
    QString email;
    bool active = true;
};

// CamelCase property names: tests snake_case field-name inference
// (e.g., `firstName` -> `first_name`, `createdAt` -> `created_at`).
// AMBIGUOUS: Exact casing rules (acronyms like `userID` vs `user_id`) depend on
// your naming-convention helper.
class Profile : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(Profile)
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString firstName MEMBER firstName)
    Q_PROPERTY(QDateTime createdAt MEMBER createdAt)
public:
    int id = 0;
    QString firstName;
    QDateTime createdAt;
};

// Foreign-key naming inference: `userId` / `authorId` should infer FK column
// (typically `user_id` / `author_id`) and relation linkage if MetaObject resolves FKs.
// AMBIGUOUS: Whether FK inference happens in MetaObject alone or only when
// relation metadata/macros are present.
class Post : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(Post)
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(int userId MEMBER userId)
    Q_PROPERTY(QString title MEMBER title)
public:
    int id = 0;
    int userId = 0;
    QString title;
};

// ============================================================================
// 3. Partially Overridden MetaObject Fixtures (table, PK, map, fillable, ...)
// ============================================================================

// Table-name override only: keeps default `id` PK and inferred field names.
class LegacyAccount : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(LegacyAccount)
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString displayName MEMBER displayName)
public:
    int id = 0;
    QString displayName;

    // AMBIGUOUS: Replace with your actual static/virtual override hook if
    // QEloquent uses a macro or trait instead of a member function.
    static QString tableName() { return QStringLiteral("tbl_accounts_v1"); }
};

// Primary-key override only: tests non-`id` PK detection while keeping
// inferred table name and remaining property mappings.
class Country : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(Country)
    Q_PROPERTY(QString isoCode MEMBER isoCode)
    Q_PROPERTY(QString name MEMBER name)
public:
    QString isoCode;
    QString name;

    // AMBIGUOUS: Confirm whether PK override is declared via macro, meta-method,
    // or MetaObject builder configuration.
    static QString primaryKey() { return QStringLiteral("iso_code"); }
};

// Property-to-column map override: tests explicit column aliases alongside
// default table/PK inference.
class InvoiceLine : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(InvoiceLine)
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(double unitPrice MEMBER unitPrice)
    Q_PROPERTY(int qty MEMBER qty)
public:
    int id = 0;
    double unitPrice = 0.0;
    int qty = 0;

    // AMBIGUOUS: Keyed by C++ property name or SQL column name depending on
    // MetaObject's map contract.
    static QVariantMap fieldMap()
    {
        return {
            {QStringLiteral("unitPrice"), QStringLiteral("unit_price_cents")},
            {QStringLiteral("qty"), QStringLiteral("quantity")}
        };
    }
};

// Fillable / guarded subset override: tests mass-assignment allowlists while
// keeping `id` out of fillable fields.
class Article : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(Article)
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString body MEMBER body)
    Q_PROPERTY(bool published MEMBER published)
public:
    int id = 0;
    QString title;
    QString body;
    bool published = false;

    // AMBIGUOUS: If QEloquent uses guarded instead of fillable (or a macro),
    // adapt this hook to match your API.
    static QStringList fillable()
    {
        return {QStringLiteral("title"), QStringLiteral("body")};
    }
};

// Combined partial override (custom table + custom map + fillable):
// isolates interaction between overrides without touching every hook.
class AuditEntry : public QEloquent::Model
{
    Q_GADGET
    QELOQUENT_MODEL(AuditEntry)
    Q_PROPERTY(qint64 uuid MEMBER uuid)
    Q_PROPERTY(QString actorName MEMBER actorName)
    Q_PROPERTY(QString payloadJson MEMBER payloadJson)
public:
    qint64 uuid = 0;
    QString actorName;
    QString payloadJson;

    static QString tableName() { return QStringLiteral("audit_log"); }
    static QString primaryKey() { return QStringLiteral("uuid"); }
    static QStringList fillable() { return {QStringLiteral("actorName"), QStringLiteral("payloadJson")}; }
};

} // namespace MetaObjectTestModels

#endif // METADATA_TEST_H
