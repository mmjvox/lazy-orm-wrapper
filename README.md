# lazy-orm-wrapper

C11-compatible shared-library wrapper (`liblazy-orm-wrapper`) for [lazy-orm-cpp](external/lazy-orm-cpp) (`v1.2.0`) and [lazy-variant](external/lazy-orm-cpp/lazy-variant), designed for FFI consumption from C, Python, Rust, C#, Java, and similar languages.

## Supported Backends & Scope

- **DBMS Backends**: PostgreSQL (`LAZYORM_DBMS_POSTGRES`), MariaDB (`LAZYORM_DBMS_MARIADB`), and SQLite3 (`LAZYORM_DBMS_SQLITE3`), plus generic `LazyOrm`, `FilteringLazy`, and `LazyTransaction` builders.
- **Query & Filter Features**: All `LazyOrm::Query` operations (`SELECT`, `SELECT_DISTINCT`, `INSERT`, `UPDATE`, `DELETE`, `INSERT_UPDATE`, `BULK_INSERT`, `INSERT_IGNORE`, `BULK_UPDATE`, `CONTAINS`, `COUNT`, `RAW_QUERY`), `WhereFilter` / `WhereFilterPostgre` / `HavingFilter`, `ORDER BY` / `GROUP BY` / `LIMIT`, `ParameterizedQuery`, `RawQuery` placeholder helpers, `Transaction` / `LazyTransaction`, `DbVariant` / `DbList`, and `Result` / `ResultRow`.
- **Known Scope Limits**: `lazy-orm-cpp` is a SQL generation and data-model library (no database connection drivers or query execution). `JoinMariadb` is the only concrete join builder in `lazy-orm-cpp` (`lazyorm_join_create_for_dbms` returns `NULL` for PostgreSQL and SQLite3).

## Building & Testing

Initialize the submodules (including nested `lazy-variant`):

```bash
git submodule update --init --recursive
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

By default, CMake builds against the bundled `external/lazy-orm-cpp` and `external/lazy-orm-cpp/lazy-variant` submodules. To opt into a pre-installed `lazyorm` CMake package instead, pass `-DLAZYORM_WRAPPER_USE_INSTALLED_LAZYORM=ON`.

## Ownership, Lifetime & Error Handling

- **Handles**: Every `lazyorm_*_create*` / `*_clone` / `*_convert` function returns an owned opaque handle that must be released with its matching `*_destroy()` function.
- **Allocated Strings & Buffers**: Functions returning `char *` or `uint8_t *` transfer ownership to the caller; free them with `lazyorm_string_free()`, `lazyorm_string_array_free()`, or `lazyorm_bytes_free()`.
- **Borrowed Strings**: `lazyorm_wrapper_version()`, `lazyorm_library_version()`, `lazyorm_last_error()`, and `lazyorm_parameterized_query_sql()` return borrowed `const char *` pointers; do not free them.
- **Errors**: No C++ exceptions cross the C ABI boundary. Failed calls return a non-zero `lazyorm_status_t` or `NULL` and record a thread-local diagnostic readable via `lazyorm_last_error()` until the next API call on that thread.
- **Generic vs. Concrete Queries**: Generic `LazyOrm` and `LazyTransaction` handles require an explicit DBMS to render SQL (`lazyorm_query_to_sql_for_dbms()`, `lazyorm_query_build_parameterized_for_dbms()`, `lazyorm_transaction_to_sql_for_dbms()`), or conversion via `lazyorm_query_convert()` / `lazyorm_transaction_convert()`.

## Installation & Downstream Consumption

```bash
cmake --install build --prefix /usr/local
```

```cmake
find_package(lazy-orm-wrapper CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE lazy-orm-wrapper::lazy-orm-wrapper)
```

Include `<lazyorm_c/lazyorm_c.h>` in C11 or C++ consumers.
