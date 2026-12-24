# AGENTS.md — QEloquent

## Project Overview

QEloquent is a C++20 / Qt6 ORM and database toolkit (namespace `QEloquent`) built with CMake and Ninja, including core library targets, unit/integration tests, a sample application (`examples/store`), Doxygen documentation, and CPack packaging.

## Repository Layout

* `src/` — Library implementation, public/private headers, and `src/CMakeLists.txt`.

* `cmake/` — Custom CMake modules and helper scripts (`Utils.cmake`).

* `tests/` — Test suites (built when `QELOQUENT_BUILD_TESTS=ON`).

* `examples/store/` — Sample application (built when `QELOQUENT_BUILD_EXAMPLES=ON` and `Qt6Widgets` is available).

* `testdata/` — Fixtures and test data.

* `doc/` — Documentation sources and Doxygen configuration (built when `QELOQUENT_BUILD_DOC=ON`).

* `notes/` — Release notes (`RELEASE-<version>.md`) and design docs.

* `build/` — Out-of-tree / kit-specific build directories (e.g., `Desktop_Qt_6_10_2_Debug`). **Never edit generated files here.**

## Namespace & Feature Flags

* **Namespace:** All public library types, helpers, and extensions live under `namespace QEloquent`. Do not introduce parallel top-level ORM namespaces without explicit agreement.

* **CMake build toggles (root `CMakeLists.txt`):**

  * `QELOQUENT_BUILD_TESTS` (default `OFF`)

  * `QELOQUENT_BUILD_DOC` (default `ON`)

  * `QELOQUENT_BUILD_EXAMPLES` (default `ON`; appends `Widgets` to optional Qt6 components)

* **Feature options (root `CMakeLists.txt`):**

  * `QELOQUENT_SUPPORT_MIGRATIONS` (default `ON`)

  * `QELOQUENT_SUPPORT_SEEDING` (default `ON`)

  * *Note:* Verify how `src/CMakeLists.txt` forwards these options into C++ compile definitions or a generated config header before relying on preprocessor guards.

## Build, Test & Docs Commands

```
# Configure with tests enabled
cmake -S . -B build/Desktop_Qt_6_10_2_Debug -G Ninja -DQELOQUENT_BUILD_TESTS=ON

# Build library, examples, docs, and tests
cmake --build build/Desktop_Qt_6_10_2_Debug

# Run tests
ctest --test-dir build/Desktop_Qt_6_10_2_Debug --output-on-failure

```

* **Packaging:** Only run CPack targets (`ZIP`, `TGZ`, `DEB`) when explicitly requested.

## Coding & Architecture Guidelines

* **C++20 & Qt6 hygiene:** Target C++20 and Qt6 (`Core`, `Sql`; `Widgets` only when examples are enabled). Respect `AUTOMOC`/`AUTORCC` and never edit generated `moc_*` or `*_autogen` files.

* **Public vs. private boundaries:** Keep internal implementation headers separate from installed `QEloquent` public headers.

* **Database & feature parity:** Check SQLite, MySQL/MariaDB, and PostgreSQL paths when altering query builders, schemas, migrations, or seeding.

* **Tests:** Add or update targeted tests under `tests/` (and `testdata/` if needed) for ORM, migration, or seeding changes.

## Agent Boundaries & Guardrails

* **Do not touch build artifacts:** Never commit or manually edit files under `build/` (including `bin/`, `lib/`, `_deps/`, `packages/`, or stray `test.db` files).

* **Watch source-tree generation:** Root `CMakeLists.txt` currently renders `.github/workflows/ci-cd.yml` via `configure_file()` into the source tree—do not leave unintended workflow diffs in commits.

* **Minimal, scoped diffs:** Keep changes focused on the requested task and report exact CMake/CTest commands run (plus any skipped DB-dependent tests).