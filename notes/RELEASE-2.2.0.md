# QEloquent v2.2.0 🚀

*Qt6's expressive, Eloquent-inspired C++20 ORM framework.*

We are excited to announce **QEloquent v2.2.0**! 

This release introduces per-property time zone support via class info, a new `Collection<Object>` container, `QueryGenerator` / `Queryable` / `MetaPropertyBuilder` refactors, dirty/non-null property filtering on writes, and a modular CMake + Google Test/CTest suite.

---

## 🌟 Major Highlights in v2.2.0

### Per-Property Time Zones & UTC Timestamp Defaults

* Added `<Prop>TimeZone` (`%1TimeZone`) class-info support defaulting to `UTC`, helping normalize strings without embedded time zone data (such as SQLite timestamps) into the target `QTimeZone`.


* Added `MetaProperty::timeZone()` and updated `QDateTime` string parsing across `Qt::ISODateWithMs`, `Qt::ISODate`, `Qt::RFC2822Date`, and `Qt::TextDate` to handle explicit time specs and naive timestamps consistently.


* Added `MySQLDriver::currentTimestamp()` (`UTC_TIMESTAMP()`) and `PostgresDriver::currentTimestamp()` (`CURRENT_TIMESTAMP AT TIME ZONE 'UTC'`).



### `Collection<Object>` & Query Chaining Ergonomics

* Introduced `QEloquent::Collection<Object>`, inheriting from `QList<Object>` and `Serializable`, with `find()`, `only()`, `except()`, `fresh()`, `load()`, `serialize()`, and `fromList()` helpers.


* Updated `QueryBuilder` query methods (`get()`, `getOr()`, `paginate()`, `paginateOr()`, and `operator Collection<Model>()`) to return `Collection<Model>`.


* Added `QueryBuilder::select(...)`.


* Extracted shared query-chaining methods into `Queryable<T>` and bound `Relation` and `RelationBuilder` queries cleanly.



### Metadata, Dirty Tracking & Value Fixing

* Added `MetaObject::DirtyPropertiesOnly` and `MetaObject::NonNullProperiesOnly` property filters, and updated `Model::doInsert()` and `Model::doUpdate()` to read dirty/non-null fields accordingly.


* Added `MetaProperty::fixValue()` with `MetaValue` type-matching helpers to auto-parse `QDateTime`, `QDate`, `QTime`, `QJsonObject`, and `QJsonArray` values.


* Extended `AbstractData`, `Data<T>`, and `ID` with `isDirty()`, `setDirty()`, `clone()`, `cloneInVariant()`, and `dump()` / `QDebug` formatting, and updated `Uuid::generateUuid()` to default to version 7.


* Added `QELOQUENT_MODEL(Class[, ID])` and `GenericID` (`SmartModelData::preserveIdType`) support for smart models.



### Naming Conventions & Error Handling

* Added `NamingConvention::conventionName()`, `NamingConvention::registerConvention()`, and `NamingConvention::setDefault()` along with `One One` convention refinements.


* Expanded `Dictionary::singular()` and `Dictionary::plural()` with irregular noun mappings, uncountable nouns, vowel/sibilant suffix rules, and case preservation.


* Added `Error::UnknownError`, moved `Error::message()` out-of-line, and added a `con.isOpen()` check in `TransactionGuard`.



### Build System, Docs & Test Suite

* Renamed `QueryBuilder` SQL generation to `QueryGenerator` across query, migration, and runner modules.



---

## ⚠️ Breaking Changes & Removals

* Renamed SQL statement generation class `QueryBuilder` to `QueryGenerator`.


* Replaced `QueryHelper` with `QueryBuilder` (inheriting `Queryable`).


* Renamed `QELOQUENT_HELPERS(Class)` to `QELOQUENT_MODEL_HELPERS(Class)` and changed `QELOQUENT_DATA(Type)` macro usage to `QELOQUENT_DATA`.


* Replaced `ID::operator==` / `operator!=` with `std::strong_ordering operator<=>` and `ID::swap()`.


* Removed legacy `src/models/user.h`, `src/models/user.cpp`, and superseded test files under `tests/`.



---

Thank you for building with QEloquent! Check the [Documentation Hub](https://commander15.github.io/QEloquent) for full guides, examples, and API references.