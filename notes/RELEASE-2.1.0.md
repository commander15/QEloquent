# QEloquent v2.1.0 🚀
*Qt6's expressive, Eloquent-inspired C++20 ORM framework.*

We are excited to announce **QEloquent v2.1.0**! This release refines metadata resolution, model inheritance, and nullable/generated field handling so building data-driven Qt6 and C++20 applications feels clean, predictable, and Eloquent-like.

---

## 🌟 Major Highlights in v2.1.0

### 1. Namespaced `orm:` Prefix for `Q_CLASSINFO` Entries
To improve clarity and avoid collisions between ORM directives and your own `Q_CLASSINFO` entries, QEloquent metadata entries now use the `orm:` prefix:

```cpp
class MyModel : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(int maxCount MEMBER maxCount)
    Q_CLASSINFO("orm:table", "my_records")
    Q_CLASSINFO("orm:primary", "id")
    Q_CLASSINFO("orm:foreign", "my_record_id")
    Q_CLASSINFO("orm:fillable", "maxCount")

public:
    int id = 0;
    int maxCount = 0;
};
```

*Deprecation Note:* Unprefixed entries are still supported for backwards compatibility in v2.1.0, 
but please migrate to `orm:`—unprefixed entries will be removed in a future release.

### 2. Multiple Aliases for Shared Metadata Fields
Some metadata concepts can now be declared through multiple Q_CLASSINFO keys—and even mixed across a class or inheritance chain:

| Logical Field | Supported `Q_CLASSINFO` Entries |
| ------------- | ------------------------------- |
| computed      | computed, append                |
| mapped        | map, mapped                     |

For example, `orm:computed` and `orm:append` work together smoothly across your hierarchy so you can declare computed/appended attributes consistently wherever they fit best.

### 3. Enhanced Inheritance & + / - Deltas via Q_CLASSINFO

Previously, subclassing models with list-based metadata required re-specifying parent entries to avoid accidental overrides. In v2.1.0, metadata resolves deterministically down the inheritance chain with explicit `+` (inclusive) and `-` (exclusive) deltas for list-based entries:

```cpp
// Add a property to the list on a derived model
class DerivedModel : public BaseModel
{
    Q_GADGET
    Q_PROPERTY(int maxCount MEMBER maxCount)
    Q_CLASSINFO("orm:fillable+", "maxCount")

public:
    int maxCount = 0;
};
```

You can also exclude properties inherited from a parent using `-`:
```cpp
// Remove an inherited entry on a derived model
class FilteredModel : public BaseModel
{
    Q_GADGET
    Q_PROPERTY(int maxCount MEMBER maxCount)
    Q_CLASSINFO("orm:fillable-", "currentCount")

public:
    int maxCount = 0;
};
```

(Scalar/simple entries such as `orm:table` override directly when redeclared in a subclass, while list-based entries are designed to be extended or trimmed via `+` and `-` deltas rather than replaced wholesale.)

### 4. Explicit Nullability & Value Generation with `Data<T>`

To work cleanly with Qt's `QMetaObject` while distinguishing explicit NULL database values from empty or default values, QEloquent introduces `Data<T>` (`QEloquent::DataType<T>`):

```cpp
class MyModel : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(QEloquent::DataType<int> id MEMBER id)
    Q_PROPERTY(QEloquent::DataType<int> number MEMBER number)

public:
    QEloquent::DataType<int> id = 0; // Explicit value: 0
    QEloquent::DataType<int> number; // Unset / NULL in database
};
```

Key capabilities around `Data<T>` and specialized types:

- Explicit `NULL` handling: Avoids guessing whether an empty string or zero represents `NULL` or a real value.
- First-class `Q_PROPERTY` integration: Works directly inside `Q_GADGET` properties with QEloquent's hydration and serialization pipeline.
- Specialized types & value generation: Types such as `QEloquent::Uuid` and `QEloquent::Timestamp` build on this foundation to support automatic value generation when marked via `orm:generated`, with more specialized types coming in future releases.

Thank you for building with QEloquent! Check the [Documentation Hub](https://commander15.github.io/QEloquent) for full guides, examples, and API references.