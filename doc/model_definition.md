# Model Definition {#model_definition}

In QEloquent, a **Model** is a C++ class or struct that maps to a database table. By using Qt's meta-object system, you can define your schema once and have it automatically reflected in the ORM.

## Basic Structure

To define a model in QEloquent, inherit from @ref QEloquent::Model and @ref QEloquent::ModelHelpers (the latter unlocks all the powerful static methods like *find()*, *all()*, *create()*, *etc*.).

QEloquent heavily leverages Qt's meta-object system, so most configuration is done via **Q_PROPERTY** and **Q_CLASSINFO**. This gives you a zero-config experience by default, while still offering full control when needed. 

```cpp
#include <QEloquent/model.h>

struct User : public QEloquent::Model, public QEloquent::ModelHelpers<User>
{
    Q_GADGET

    // Core fields — mapped directly to database columns
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString email MEMBER email)
    Q_PROPERTY(QString password MEMBER password)

    // Optional: Explicit table name.
    // By default, QEloquent derives the table name from the class name
    // using the configured naming convention (e.g., "User" -> "users").
    Q_CLASSINFO("orm:table", "users")

    // Optional: Naming convention.
    // "Laravel" (default): class name -> snake_case pluralized for tables,
    // property name -> snake_case for columns.
    // "OneOne": property name matches column name exactly,
    // table name is the pluralized class name.
    Q_CLASSINFO("orm:naming", "Laravel")

    // Optional: Hide properties from serialized output (e.g., JSON).
    // Properties not backed by Q_PROPERTY are treated as dynamic properties—
    // they remain accessible via property() and relation resolution even when hidden.
    Q_CLASSINFO("orm:hidden", "password, roleId")

    // Optional: Mass-assignable (fillable) properties.
    // By default, all writable Q_PROPERTY and dynamic properties are fillable.
    // Restricting this protects against unintended mass assignment.
    Q_CLASSINFO("orm:fillable", "name, email, password")

    // Optional: Computed/appended attributes.
    // Not stored in the database, but included in JSON and debug output.
    // Requires a parameterless Q_INVOKABLE accessor with the matching name.
    Q_CLASSINFO("orm:append", "emailHeader")

    // Optional: Eager-loaded relationships.
    // Automatically loaded whenever the model is retrieved.
    // Requires a parameterless Q_INVOKABLE relation method with the matching name.
    Q_CLASSINFO("orm:with", "role")

    // Required when inheriting from a model that already includes ModelHelpers
    // to resolve static helper method ambiguity.
    QELOQUENT_MODEL_HELPERS(User)

public:
    // Database-mapped fields
    int id = 0;
    QString name;
    QString email;
    QString password;

    // Appended (computed) attribute
    Q_INVOKABLE QString emailHeader() const
    {
        // Included in JSON/debug output via "orm:append"
        return name + " <" + email + ">";
    }

    // Many-to-one / one-to-one relationship
    Q_INVOKABLE QEloquent::Relation<UserRole> role() const
    {
        // Key arguments are optional — QEloquent can infer conventional keys automatically
        return belongsTo<UserRole>("role_id", "id");
    }

    // Many-to-many relationship
    Q_INVOKABLE QEloquent::Relation<UserGroup> groups() const
    {
        // Pivot table and key names can also be inferred in standard setups
        return belongsToMany<UserGroup>("UserGroupMembers", "user_id", "group_id");
    }
};
```

---

## Complete `Q_CLASSINFO` Reference {#q_classinfo_ref}

| Logical Field | Description | Supported `Q_CLASSINFO` entries | Example usage |
| :--- | :--- | :--- | :--- |
| `table` | Overrides the database table name associated with the model (scalar entry; always overrides in subclasses). | `orm:table` | `Q_CLASSINFO("orm:table", "articles")` |
| `primary` | Sets the primary key property/column name for the model (scalar entry; overrides in subclasses). | `orm:primary` | `Q_CLASSINFO("orm:primary", "id")` |
| `label` | Specifies the human-readable display/label property used to represent a model record (scalar entry; overrides in subclasses). | `orm:label` | `Q_CLASSINFO("orm:label", "title")` |
| `foreign` | Defines the foreign key property/column name used when inferring relation keys (scalar entry; overrides in subclasses). | `orm:foreign` | `Q_CLASSINFO("orm:foreign", "authorId")` |
| `createdAt` | Sets the property/column name tracked for record creation timestamps (scalar entry; overrides in subclasses). | `orm:createdAt` | `Q_CLASSINFO("orm:createdAt", "createdAt")` |
| `updatedAt` | Sets the property/column name tracked for record update timestamps (scalar entry; overrides in subclasses). | `orm:updatedAt` | `Q_CLASSINFO("orm:updatedAt", "updatedAt")` |
| `deletedAt` | Sets the property/column name used for soft-delete timestamps (scalar entry; overrides in subclasses). | `orm:deletedAt` | `Q_CLASSINFO("orm:deletedAt", "deletedAt")` |
| `dynamic` | **List (supports `+` and `-` deltas):** Declares dynamic attributes registered on the meta-object. Subclasses use `+` / `-` deltas to extend or trim inherited items. | `orm:dynamic`, `orm:dynamic+`, `orm:dynamic-` | `Q_CLASSINFO("orm:dynamic", "meta")`<br>`Q_CLASSINFO("orm:dynamic+", "extraFlags")`<br>`Q_CLASSINFO("orm:dynamic-", "meta")` |
| `computed` | **List (supports `+` and `-` deltas):** Declares explicit computed/appended properties (opt-in). Supports both `computed` and `append` keys, plus `+` / `-` deltas in subclasses. | `orm:computed`, `orm:append`, `orm:computed+`, `orm:append+`, `orm:computed-`, `orm:append-` | `Q_CLASSINFO("orm:append", "fullName")`<br>`Q_CLASSINFO("orm:computed+", "summary")`<br>`Q_CLASSINFO("orm:append-", "fullName")` |
| `fillable` | **List (supports `+` and `-` deltas):** Whitelists properties allowed for mass assignment/hydration. Subclasses use `+` / `-` deltas to add or remove allowed fields. | `orm:fillable`, `orm:fillable+`, `orm:fillable-` | `Q_CLASSINFO("orm:fillable", "title, body")`<br>`Q_CLASSINFO("orm:fillable+", "slug")`<br>`Q_CLASSINFO("orm:fillable-", "body")` |
| `hidden` | **List (supports `+` and `-` deltas):** Hides sensitive or internal properties during serialization. Subclasses use `+` / `-` deltas to adjust hidden fields. | `orm:hidden`, `orm:hidden+`, `orm:hidden-` | `Q_CLASSINFO("orm:hidden", "passwordHash")`<br>`Q_CLASSINFO("orm:hidden+", "internalToken")`<br>`Q_CLASSINFO("orm:hidden-", "passwordHash")` |
| `mapped` | **List (supports `+` and `-` deltas):** Controls which properties participate in database column mapping. Accepts `map` or `mapped`, with `+` / `-` deltas across inheritance. | `orm:map`, `orm:mapped`, `orm:map+`, `orm:mapped+`, `orm:map-`, `orm:mapped-` | `Q_CLASSINFO("orm:map", "id, title")`<br>`Q_CLASSINFO("orm:map+", "status")`<br>`Q_CLASSINFO("orm:map-", "title")` |
| `generated` | **List (supports `+` and `-` deltas):** Marks properties eligible for automatic value generation (such as `QEloquent::Uuid` or `QEloquent::Timestamp`). Subclasses use `+` / `-` deltas. | `orm:generated`, `orm:generated+`, `orm:generated-` | `Q_CLASSINFO("orm:generated", "id, createdAt")`<br>`Q_CLASSINFO("orm:generated+", "updatedAt")`<br>`Q_CLASSINFO("orm:generated-", "createdAt")` |
| `with` | **List (supports `+` and `-` deltas):** Specifies default eager/related items to load with the model. Subclasses use `+` / `-` deltas to add or drop relations. | `orm:with`, `orm:with+`, `orm:with-` | `Q_CLASSINFO("orm:with", "author")`<br>`Q_CLASSINFO("orm:with+", "tags, comments")`<br>`Q_CLASSINFO("orm:with-", "author")` |
| `%1Field` | Overrides the database column name for a specific property `<Prop>` (scalar entry; always overrides in subclasses). | `orm:<Prop>Field` | `Q_CLASSINFO("orm:titleField", "article_headline")` |
| `%1TimeZone` | Overrides the default time zone (`UTC`) with a custom one. <br><br>**Note:** This is particulary important when the database driver return the data as string without time zone data (like the SQLite driver). | `orm:<Prop>TimeZone` | `Q_CLASSINFO("createdAtTimeZone", "Africa/Douala")` |
| `naming` | Sets the naming convention strategy (e.g., `Laravel`, `OneOne`, `snake_case`) for column/identifier resolution (scalar entry; overrides in subclasses). | `orm:naming` | `Q_CLASSINFO("orm:naming", "Laravel")` |
| `connection` | Selects the database connection name used for queries on this model (scalar entry; overrides in subclasses). | `orm:connection` | `Q_CLASSINFO("orm:connection", "primary_db")` |

### Inheritance & Delta Rules
- **Scalar entries** (`table`, `primary`, `label`, `foreign`, `createdAt`, `updatedAt`, `deletedAt`, `<Prop>Field`, `naming`, `connection`) always override parent values when declared in a subclass.
- **Inclusive delta (`+`):** Appends listed items to the inherited list in base-to-child order (`orm:<list>+`).
- **Exclusive delta (`-`):** Removes listed items from the resolved list (`orm:<list>-`).
- **Legacy unprefixed keys:** Still supported for backwards compatibility in v2.1.0, but prefer `orm:` across all new code as unprefixed entries will be removed in a future release.

### Additional Notes
- **Per-property column overrides:** For any property (standard `Q_PROPERTY`, appended attribute, or relation), you can override its serialized/database column name using `Q_CLASSINFO("orm:<propertyName>Field", "custom_field_name")`, bypassing the naming convention for that property.
- **Invokable accessors & relations:** Both `append`/`computed` and `with` require a matching parameterless `Q_INVOKABLE` method with the exact same name so QEloquent can discover and invoke it through Qt's meta-object system.

---

## Easy life with the brand new SmartModel class

`QEloquent::SmartModel` builds on `QEloquent::Model` to cut boilerplate on standard domain models. Instead of repeating primary-key and audit-field declarations on every entity, `SmartModel` provides built-in metadata and fields for a flexible identifier (`id`)—supporting integers, strings, or UUIDs—alongside timestamp auditing fields (`createdAt`, `updatedAt`, and `deletedAt`), convention-over-configuration defaults, and soft-delete or lifecycle hooks.

### What `SmartModel` Gives You Out of the Box

- **Standardized primary key (`id`):** Ready for integer keys, string keys, or `QEloquent::Uuid` depending on how your model or schema is configured.
- **Audit timestamps (`createdAt`, `updatedAt`, `deletedAt`):** Built-in timestamp support for creation tracking, update tracking, and soft deletes.
- **Composable metadata deltas:** Works seamlessly with v2.1.0 list operators (`orm:map+`, `orm:map-`, `orm:fillable+`, `orm:fillable-`, and so on) so subclasses can tailor inherited behavior without redeclaring everything.

> **Note:** By default, only `createdAt` and `updatedAt` are marked for database column mapping. To enable `deletedAt` mapping, opt in explicitly using a delta:
>
> ```cpp
> Q_CLASSINFO("orm:map+", "deletedAt")
> ```
>
> You can also exclude `createdAt` or `updatedAt` on a model or subclass with `orm:map-`:
>
> ```cpp
> Q_CLASSINFO("orm:map-", "updatedAt")
> ```

> Even when built-in property names such as id, createdAt, updatedAt, or deletedAt are fixed on SmartModel, you do not have to match your database column names to them. Use Q_CLASSINFO("`orm:<Prop>Field`", "custom_column_name") to map any property to a custom column name:
> ```cpp
> Q_CLASSINFO("orm:idField", "article_id")
> Q_CLASSINFO("orm:createdAtField", "created_at")
> Q_CLASSINFO("orm:updatedAtField", "updated_at")
> Q_CLASSINFO("orm:deletedAtField", "archived_at")
> ```

### Example Model Inheriting from `SmartModel`

```cpp
#include <QEloquent/smartmodel.h>

class Article : public QEloquent::SmartModel, public QEloquent::ModelHelpers<Article>
{
    Q_GADGET
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString body MEMBER body)

    Q_CLASSINFO("orm:table", "articles")
    Q_CLASSINFO("orm:fillable", "title, body")
    Q_CLASSINFO("orm:map+", "deletedAt")

public:
    QString title;
    QString body;
};
```

Once your model is defined, you can start using it for [CRUD operations](@ref usage).
