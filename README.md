# lazy-orm-wrapper

C11-compatible shared-library wrapper (`liblazy-orm-wrapper`) for [lazy-orm-cpp](external/lazy-orm-cpp) (v1.2.0) and its `lazy-variant` types, designed for FFI consumption from C, Python, Rust, C#, Java, and similar languages.

## Features

- **Query Builders**: Generic `LazyOrm` (`lazyorm_query_create()`) and concrete dialect builders (`PostgreLazy`, `MariadbLazy`, `SqliteLazy`) with explicit conversion (`lazyorm_query_convert()`) and dialect-preserving assignment (`lazyorm_query_assign()`).
- **All Query Operations**: `SELECT`, `SELECT_DISTINCT`, `INSERT`, `UPDATE`, `DELETE`, `INSERT_UPDATE`, `BULK_INSERT`, `INSERT_IGNORE`, `BULK_UPDATE`, `CONTAINS`, `COUNT`, and `RAW_QUERY`.
- **Parameterized & Raw Queries**: `ParameterizedQuery` (`lazyorm_query_build_parameterized*`) and `RawQuery` placeholder scanning/contract/resolution helpers (`lazyorm_raw_*`).
- **Filtering & Conditions**: `WhereFilter`, `WhereFilterPostgre`, `HavingFilter`, and `FilteringAbstractLazy` / dialect filters (`ORDER BY`, `GROUP BY`, `LIMIT`).
- **Joins & Transactions**: `JoinMariadb` (`lazyorm_join_*`) and `LazyTransaction` / `TransactionPostgre` / `TransactionMariadb` / `TransactionSqlite` (`lazyorm_transaction_*`).
- **Values & Results**: `DbVariant`, `DbList`, property rows/batches, `Result`, and `ResultRow`.
- **C ABI Safety**: Opaque handles, explicit ownership (`lazyorm_string_free`, `lazyorm_bytes_free`, `*_destroy`), no C++ exceptions crossing the ABI boundary, and thread-local error reporting (`lazyorm_last_error()`).

## Building & Testing

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

By default, CMake searches for an installed `lazyorm` package via `find_package(lazyorm CONFIG)` and falls back to the bundled `external/lazy-orm-cpp` submodule if not found.

## Installation

```bash
cmake --install build --prefix /usr/local
```

Consuming from CMake:

```cmake
find_package(lazy-orm-wrapper CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE lazy-orm-wrapper::lazy-orm-wrapper)
```

Include `<lazyorm_c/lazyorm_c.h>` in C or C++ consumers.
