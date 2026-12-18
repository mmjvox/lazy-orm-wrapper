#ifndef LAZYORM_WRAPPER_INTERNAL_HPP
#define LAZYORM_WRAPPER_INTERNAL_HPP

#include "lazyorm_c/types.h"

#include <AbstractLazy.h>
#include <DbList.h>
#include <DbVariant.h>
#include <FilteringAbstractLazy.h>
#include <FilteringLazy.h>
#include <HavingFilter.h>
#include <JoinAbstract.h>
#include <JoinMariadb.h>
#include <LazyOrm.h>
#include <LazyTransaction.h>
#include <MariadbFilteringLazy.h>
#include <MariadbLazy.h>
#include <ParameterizedQuery.h>
#include <PostgreFilteringLazy.h>
#include <PostgreLazy.h>
#include <RawQueryHelper.h>
#include <Result.h>
#include <ResultRow.h>
#include <SqliteFilteringLazy.h>
#include <SqliteLazy.h>
#include <Transaction.h>
#include <TransactionMariadb.h>
#include <TransactionPostgre.h>
#include <TransactionSqlite.h>
#include <WhereFilter.h>
#include <WhereFilterPostgre.h>

#include <cstdlib>
#include <cstring>
#include <exception>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

struct lazyorm_variant {
    LazyOrm::DbVariant value;
};

struct lazyorm_list {
    LazyOrm::DbList value;
};

struct lazyorm_row {
    std::map<LazyOrm::DbVariant, LazyOrm::DbVariant> value;
};

struct lazyorm_batch {
    std::list<std::map<LazyOrm::DbVariant, LazyOrm::DbVariant>> value;
};

struct lazyorm_result_row {
    LazyOrm::ResultRow value;
};

struct lazyorm_result {
    LazyOrm::Result value;
};

struct lazyorm_where {
    LazyOrm::WhereFilter value;
};

struct lazyorm_having {
    LazyOrm::HavingFilter value;
};

struct lazyorm_filter {
    lazyorm_builder_kind_t kind;
    std::unique_ptr<LazyOrm::FilteringAbstractLazy> ptr;
};

struct lazyorm_query {
    lazyorm_builder_kind_t kind;
    std::unique_ptr<LazyOrm::AbstractLazy> ptr;
};

struct lazyorm_parameterized_query {
    LazyOrm::ParameterizedQuery value;
};

struct lazyorm_join {
    lazyorm_builder_kind_t kind;
    std::unique_ptr<LazyOrm::JoinAbstract> ptr;
};

struct lazyorm_transaction {
    lazyorm_builder_kind_t kind;
    std::unique_ptr<LazyOrm::Transaction> ptr;
};

struct lazyorm_raw_scan_result {
    LazyOrm::RawQuery::ScanResult value;
};

struct lazyorm_raw_resolved_list {
    std::vector<LazyOrm::RawQuery::ResolvedParameter> value;
};

namespace lazyorm_wrap {

void set_last_error(const char *msg) noexcept;
void set_last_error(const std::string &msg) noexcept;
void clear_last_error() noexcept;
const char *get_last_error() noexcept;

inline lazyorm_status_t fail_status(lazyorm_status_t code, const char *msg) noexcept {
    set_last_error(msg ? msg : "Operation failed");
    return code;
}

inline char *dup_cstr_n(const std::string &s, size_t *out_length) noexcept {
    if (out_length) *out_length = 0;
    const size_t len = s.size();
    char *out = static_cast<char *>(std::malloc(len + 1));
    if (!out) {
        set_last_error("Out of memory allocating string");
        return nullptr;
    }
    if (len > 0) {
        std::memcpy(out, s.data(), len);
    }
    out[len] = '\0';
    if (out_length) *out_length = len;
    return out;
}

inline char *dup_cstr(const std::string &s) noexcept {
    return dup_cstr_n(s, nullptr);
}

template <typename T>
inline void destroy_ptr(T *ptr) noexcept {
    try {
        delete ptr;
    } catch (...) {
    }
}

template <typename Fn>
inline lazyorm_status_t guard_status(Fn &&fn) noexcept {
    clear_last_error();
    try {
        return fn();
    } catch (const std::exception &e) {
        set_last_error(e.what());
        return LAZYORM_ERR_EXCEPTION;
    } catch (const char *msg) {
        set_last_error(msg ? msg : "Unknown C++ exception");
        return LAZYORM_ERR_EXCEPTION;
    } catch (...) {
        set_last_error("Unknown C++ exception");
        return LAZYORM_ERR_EXCEPTION;
    }
}

template <typename T, typename Fn>
inline T *guard_ptr(Fn &&fn) noexcept {
    clear_last_error();
    try {
        return fn();
    } catch (const std::exception &e) {
        set_last_error(e.what());
        return nullptr;
    } catch (const char *msg) {
        set_last_error(msg ? msg : "Unknown C++ exception");
        return nullptr;
    } catch (...) {
        set_last_error("Unknown C++ exception");
        return nullptr;
    }
}

template <typename T, typename Fn>
inline T guard_val(T fallback, Fn &&fn) noexcept {
    clear_last_error();
    try {
        return fn();
    } catch (const std::exception &e) {
        set_last_error(e.what());
        return fallback;
    } catch (const char *msg) {
        set_last_error(msg ? msg : "Unknown C++ exception");
        return fallback;
    } catch (...) {
        set_last_error("Unknown C++ exception");
        return fallback;
    }
}

template <typename Fn>
inline void guard_void(Fn &&fn) noexcept {
    clear_last_error();
    try {
        fn();
    } catch (const std::exception &e) {
        set_last_error(e.what());
    } catch (const char *msg) {
        set_last_error(msg ? msg : "Unknown C++ exception");
    } catch (...) {
        set_last_error("Unknown C++ exception");
    }
}

inline bool to_dbms_type(lazyorm_dbms_type_t dbms, LazyOrm::LazyOrm::DBMS_TYPE &out) noexcept {
    switch (dbms) {
    case LAZYORM_DBMS_POSTGRES:
        out = LazyOrm::LazyOrm::Postgres;
        return true;
    case LAZYORM_DBMS_MARIADB:
        out = LazyOrm::LazyOrm::MariaDB;
        return true;
    case LAZYORM_DBMS_SQLITE3:
        out = LazyOrm::LazyOrm::Sqlite3;
        return true;
    }
    return false;
}

inline bool to_tx_dbms_type(lazyorm_dbms_type_t dbms, LazyOrm::LazyTransaction::DBMS_TYPE &out) noexcept {
    switch (dbms) {
    case LAZYORM_DBMS_POSTGRES:
        out = LazyOrm::LazyTransaction::Postgres;
        return true;
    case LAZYORM_DBMS_MARIADB:
        out = LazyOrm::LazyTransaction::MariaDB;
        return true;
    case LAZYORM_DBMS_SQLITE3:
        out = LazyOrm::LazyTransaction::Sqlite3;
        return true;
    }
    return false;
}

inline bool to_raw_dialect(lazyorm_dbms_type_t dbms, LazyOrm::RawQuery::Dialect &out) noexcept {
    switch (dbms) {
    case LAZYORM_DBMS_POSTGRES:
        out = LazyOrm::RawQuery::Dialect::PostgreSQL;
        return true;
    case LAZYORM_DBMS_MARIADB:
        out = LazyOrm::RawQuery::Dialect::MariaDB;
        return true;
    case LAZYORM_DBMS_SQLITE3:
        out = LazyOrm::RawQuery::Dialect::SQLite;
        return true;
    }
    return false;
}

inline lazyorm_builder_kind_t kind_from_dbms(lazyorm_dbms_type_t dbms) noexcept {
    switch (dbms) {
    case LAZYORM_DBMS_POSTGRES:
        return LAZYORM_KIND_POSTGRES;
    case LAZYORM_DBMS_MARIADB:
        return LAZYORM_KIND_MARIADB;
    case LAZYORM_DBMS_SQLITE3:
        return LAZYORM_KIND_SQLITE3;
    }
    return LAZYORM_KIND_GENERIC;
}

inline bool to_query_type(lazyorm_query_type_t qt, LazyOrm::Query &out) noexcept {
    switch (qt) {
    case LAZYORM_QUERY_UNDEFINED:
    case LAZYORM_QUERY_INIT:
    case LAZYORM_QUERY_INSERT:
    case LAZYORM_QUERY_SELECT:
    case LAZYORM_QUERY_UPDATE:
    case LAZYORM_QUERY_DELETE:
    case LAZYORM_QUERY_INSERT_UPDATE:
    case LAZYORM_QUERY_BULK_INSERT:
    case LAZYORM_QUERY_INSERT_IGNORE:
    case LAZYORM_QUERY_BULK_UPDATE:
    case LAZYORM_QUERY_SELECT_DISTINCT:
    case LAZYORM_QUERY_CONTAINS:
    case LAZYORM_QUERY_COUNT:
    case LAZYORM_QUERY_RAW_QUERY:
        out = static_cast<LazyOrm::Query>(qt);
        return true;
    }
    return false;
}

inline bool to_filter_type(lazyorm_filter_type_t ft, LazyOrm::Filters &out) noexcept {
    switch (ft) {
    case LAZYORM_FILTER_NONE:
    case LAZYORM_FILTER_ORDERBY:
    case LAZYORM_FILTER_ORDERBY_DESC:
    case LAZYORM_FILTER_ORDERBY_ASC:
    case LAZYORM_FILTER_LIMIT:
    case LAZYORM_FILTER_GROUPBY:
        out = static_cast<LazyOrm::Filters>(ft);
        return true;
    }
    return false;
}

inline bool to_join_role(lazyorm_join_role_t role, LazyOrm::JoinRole &out) noexcept {
    switch (role) {
    case LAZYORM_JOIN_LEFT:
    case LAZYORM_JOIN_RIGHT:
    case LAZYORM_JOIN_INNER:
    case LAZYORM_JOIN_FULL:
    case LAZYORM_JOIN_CROSS:
        out = static_cast<LazyOrm::JoinRole>(role);
        return true;
    }
    return false;
}

inline bool to_query_state(lazyorm_query_state_t st, LazyOrm::QueryState &out) noexcept {
    switch (st) {
    case LAZYORM_STATE_UNDEFINED:
    case LAZYORM_STATE_SUCCESS:
    case LAZYORM_STATE_FAILED:
    case LAZYORM_STATE_EXECUTING:
    case LAZYORM_STATE_NO_RESULT:
        out = static_cast<LazyOrm::QueryState>(st);
        return true;
    }
    return false;
}

} // namespace lazyorm_wrap

#endif /* LAZYORM_WRAPPER_INTERNAL_HPP */
