# QEloquent 🚀

**QEloquent** is a powerful, flexible, and developer-friendly ORM (Object-Relational Mapping) library for **Qt 6**. Inspired by **Laravel's Eloquent**, it brings a fluent, expressive API to **C++20** and **Qt**, making database interactions clean, predictable, and intuitive.

Built on top of Qt's Meta-Object system (`Q_GADGET`), QEloquent lets you define lightweight models using standard Qt properties and `Q_CLASSINFO` metadata—offering a zero-config experience out of the box while giving you full control when you need it.

---

## ✨ Features

- **Eloquent-like API**: Fluent, expressive syntax that feels immediately familiar to Laravel and Ruby on Rails developers.
- **Native Qt 6 Integration**: Built cleanly around `Q_GADGET`, `Q_PROPERTY`, `Q_CLASSINFO`, and `QSqlDatabase`.
- **Zero-Config Models**: Infers table names, column mappings, and keys automatically, with explicit `orm:` `Q_CLASSINFO` overrides and inheritance deltas (`+` / `-`).
- **Explicit Nullability & Auto-Generation**: Dedicated `QEloquent::DataType<T>` (`Data<T>`) types such as `QEloquent::Uuid` and `QEloquent::Timestamp` distinguish explicit SQL `NULL` values and support automatic value generation.
- **Powerful Relationships**: Built-in support for `hasOne`, `belongsTo`, `hasMany`, and `belongsToMany` relationships with transparent lazy/eager loading.
- **Ergonomic C++ API**: Range-based `for` loop iteration, pointer-like `->` access, and implicit single-record conversion for relations.
- **Fluent Query Builder**: Chainable query construction without dropping down to raw SQL.
- **JSON Serialization**: Seamless conversion to and from `QJsonObject` with `fillable`, `hidden`, and `computed`/`append` support.
- **Readable Debug Output**: `qDebug() << model` outputs structured, human-readable YAML-style dumps.

---

## 📦 Installation

### Requirements

- **Qt 6.9.x** or later (with the `Sql` module)
- **CMake 3.30+**
- **C++20** compliant compiler (GCC 10+, Clang 10+, or MSVC 2019+)

### Building from Source

```bash
git clone https://github.com/commander15/QEloquent.git
cd QEloquent
mkdir build && cd build
cmake -S .. -DCMAKE_PREFIX_PATH=/path/to/Qt6 -DCMAKE_INSTALL_PREFIX=/path/to/prefix
cmake --build . --target install
```

---

## 🚀 Getting Started

### 1. Database Connection

Before using models, register and open a database connection:

```cpp
#include <QEloquent/connection.h>

void setup() {
    // The first registered connection is automatically treated as the default connection.
    auto conn = QEloquent::Connection::addConnection("DB", "sqlite", ":memory:");
    if (!conn.open()) {
        qCritical() << "Failed to open database:" << conn.lastError().text();
        return;
    }
}
```

### 2. Defining Your Model

To define a model in QEloquent, inherit from **`QEloquent::Model`** and **`QEloquent::ModelHelpers<YourModel>`** (which provides static query and persistence helpers such as `find()`, `all()`, `where()`, `query()`, and `create()`).

QEloquent leverages Qt's meta-object system so most configuration happens declaratively via **`Q_PROPERTY`** and **`Q_CLASSINFO`**:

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

See the complete Q_CLASSINFO Reference in [QEloquent Documentation](https://commander15.github.io/QEloquent/model_definition.html#q_classinfo_ref).

---

## 🛠 Usage Guide

### Basic CRUD Operations with Error Handling

#### Create

You can persist a new record directly from a `QJsonObject` using `create()`, or instantiate a model, populate its fields, and call `save()`:

```cpp
QJsonObject data;
data["name"] = "John Doe";

auto result = User::create(data);
if (result) {
    User user = result.value();
    qDebug() << "Created user with ID:" << user.id;
} else {
    qWarning() << "Create failed:" << result.error().text();
}
```

#### Read (Find & Query)

Retrieve records by primary key with `find()`, or filter records with the fluent query helpers:

```cpp
// Find by primary key (returns Result<Model, Error>)
auto result = User::find(1);
if (result) {
    User user = result.value();
    qDebug() << "Found:" << user.name;
} else {
    qWarning() << "User not found or DB error:" << result.error().text();
}

// Find using query builder helpers (returns Result<QList<Model>, Error>)
auto users = User::where("name", "John Doe").get();
if (!users) {
    qWarning() << "Query failed:" << users.error().text();
}
```

#### Update & Delete

Modify properties on a retrieved model and call `save()`, or remove it with `deleteData()`:

```cpp
auto result = User::find(1);
if (result) {
    User user = result.value();
    user.name = "Jane Doe";
    if (!user.save()) {
        qWarning() << "Update failed:" << user.lastError().text();
    }

    if (!user.deleteData()) {
        qWarning() << "Delete failed:" << user.lastError().text();
    }
}
```

---

### 🔗 User-Friendly Relationships

QEloquent relations support **transparent loading**—the underlying SQL query runs automatically the first time you access the relation.

#### One-to-Many (Range-Based Iteration)

```cpp
auto result = Category::find(1);
if (result) {
    Category category = result.value();

    // Transparently loads and iterates related products
    for (const Product &product : category.products()) {
        qDebug() << "Product:" << product.name;
    }
}
```

#### Single Relation (Pointer-Like Access)

For `hasOne` or `belongsTo` relations, use the `->` operator to access the related model's fields directly:

```cpp
auto result = Product::find(1);
if (result) {
    Product product = result.value();

    // Access the related category directly via ->
    qDebug() << "Category Name:" << product.category()->name;
}
```

#### Implicit Conversion

You can assign a single-record relation directly to a model variable. If no related record exists, a default-constructed instance is returned:

```cpp
Stock stock = product.stock(); // Implicitly resolves the first related record
if (stock.exists()) {
    qDebug() << "Stock level:" << stock.quantity;
}
```

---

### 🔍 Advanced Querying

QEloquent's **`Query`** class operates directly on database column names, making it ideal for filtering, ordering, and pagination without writing raw SQL. Calling `Model::query()` creates a pre-configured `Query` targeting the model's table:

```cpp
auto query = User::query()
    .where("active", true)
    .andWhere("age", ">", 18)
    .orderBy("created_at", Qt::DescendingOrder)
    .limit(10);

auto results = query.get();
if (results) {
    for (const User &user : results) {
        qDebug() << "User:" << user.name;
    }
}
```

---


## 📘 Documentation

Need a hand getting started or looking for specific API details?

Browse the [QEloquent Documentation](https://commander15.github.io/QEloquent) to find:
- Getting Started: Installation, CMake setup, and database configuration.
- Core Concepts: Defining models, running queries, and handling relationships.
- Advanced Usage: Model lifecycle hooks, serialization, and API references.

---

## 📄 License

**LGPLv3** (GNU Lesser General Public License version 3)

> **Attribution Note:** If you distribute an application that uses QEloquent under the LGPL, please include a visible acknowledgment—such as in your About dialog or credits screen:
> `"This software uses QEloquent - https://github.com/commander15/QEloquent"`

---

Made with ♥️ by **Amadou Benjamain**