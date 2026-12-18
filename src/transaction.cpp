#include "internal.hpp"
#include "lazyorm_c/transaction.h"

namespace {

std::unique_ptr<LazyOrm::Transaction> make_tx_obj(lazyorm_builder_kind_t kind) {
    switch (kind) {
    case LAZYORM_KIND_GENERIC:
        return std::make_unique<LazyOrm::LazyTransaction>();
    case LAZYORM_KIND_POSTGRES:
        return std::make_unique<LazyOrm::TransactionPostgre>();
    case LAZYORM_KIND_MARIADB:
        return std::make_unique<LazyOrm::TransactionMariadb>();
    case LAZYORM_KIND_SQLITE3:
        return std::make_unique<LazyOrm::TransactionSqlite>();
    }
    throw std::invalid_argument("Invalid transaction kind");
}

std::unique_ptr<LazyOrm::Transaction> convert_tx_obj(
    lazyorm_builder_kind_t kind, const LazyOrm::Transaction &src) {
    switch (kind) {
    case LAZYORM_KIND_GENERIC: {
        auto tx = std::make_unique<LazyOrm::LazyTransaction>();
        for (const auto &q : src.queries()) {
            tx->append(q);
        }
        return tx;
    }
    case LAZYORM_KIND_POSTGRES:
        return std::make_unique<LazyOrm::TransactionPostgre>(src);
    case LAZYORM_KIND_MARIADB:
        return std::make_unique<LazyOrm::TransactionMariadb>(src);
    case LAZYORM_KIND_SQLITE3:
        return std::make_unique<LazyOrm::TransactionSqlite>(src);
    }
    throw std::invalid_argument("Invalid transaction kind");
}

void assign_tx_obj(lazyorm_transaction_t *dst, const LazyOrm::Transaction &src) {
    switch (dst->kind) {
    case LAZYORM_KIND_GENERIC:
        *dst->ptr = src;
        return;
    case LAZYORM_KIND_POSTGRES:
        *static_cast<LazyOrm::TransactionPostgre *>(dst->ptr.get()) = src;
        return;
    case LAZYORM_KIND_MARIADB:
        *static_cast<LazyOrm::TransactionMariadb *>(dst->ptr.get()) = src;
        return;
    case LAZYORM_KIND_SQLITE3:
        *static_cast<LazyOrm::TransactionSqlite *>(dst->ptr.get()) = src;
        return;
    }
    throw std::invalid_argument("Invalid destination transaction kind");
}

LazyOrm::LazyTransaction to_lazy_transaction(const lazyorm_transaction_t *tx) {
    if (tx->kind == LAZYORM_KIND_GENERIC) {
        return *static_cast<const LazyOrm::LazyTransaction *>(tx->ptr.get());
    }
    LazyOrm::LazyTransaction generic;
    for (const auto &q : tx->ptr->queries()) {
        generic.append(q);
    }
    return generic;
}

} // namespace

extern "C" {

lazyorm_transaction_t *lazyorm_transaction_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_transaction_t>([]() {
        return new lazyorm_transaction{LAZYORM_KIND_GENERIC, make_tx_obj(LAZYORM_KIND_GENERIC)};
    });
}

lazyorm_transaction_t *lazyorm_transaction_create_for_dbms(lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<lazyorm_transaction_t>([dbms]() -> lazyorm_transaction_t * {
        LazyOrm::LazyTransaction::DBMS_TYPE checked;
        if (!lazyorm_wrap::to_tx_dbms_type(dbms, checked)) {
            lazyorm_wrap::set_last_error("Invalid DBMS type");
            return nullptr;
        }
        const auto kind = lazyorm_wrap::kind_from_dbms(dbms);
        return new lazyorm_transaction{kind, make_tx_obj(kind)};
    });
}

lazyorm_transaction_t *lazyorm_transaction_clone(const lazyorm_transaction_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_transaction_t>([src]() -> lazyorm_transaction_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        return new lazyorm_transaction{src->kind, convert_tx_obj(src->kind, *src->ptr)};
    });
}

lazyorm_transaction_t *lazyorm_transaction_convert(const lazyorm_transaction_t *src, lazyorm_dbms_type_t target_dbms) {
    return lazyorm_wrap::guard_ptr<lazyorm_transaction_t>([src, target_dbms]() -> lazyorm_transaction_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        LazyOrm::LazyTransaction::DBMS_TYPE checked;
        if (!lazyorm_wrap::to_tx_dbms_type(target_dbms, checked)) {
            lazyorm_wrap::set_last_error("Invalid target DBMS type");
            return nullptr;
        }
        const auto kind = lazyorm_wrap::kind_from_dbms(target_dbms);
        return new lazyorm_transaction{kind, convert_tx_obj(kind, *src->ptr)};
    });
}

lazyorm_transaction_t *lazyorm_transaction_to_generic(const lazyorm_transaction_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_transaction_t>([src]() -> lazyorm_transaction_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        return new lazyorm_transaction{LAZYORM_KIND_GENERIC, convert_tx_obj(LAZYORM_KIND_GENERIC, *src->ptr)};
    });
}

lazyorm_status_t lazyorm_transaction_assign(lazyorm_transaction_t *dst, const lazyorm_transaction_t *src) {
    return lazyorm_wrap::guard_status([dst, src]() {
        if (!dst || !dst->ptr || !src || !src->ptr) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null transaction handle");
        }
        assign_tx_obj(dst, *src->ptr);
        return LAZYORM_OK;
    });
}

void lazyorm_transaction_destroy(lazyorm_transaction_t *tx) {
    lazyorm_wrap::destroy_ptr(tx);
}

lazyorm_builder_kind_t lazyorm_transaction_kind(const lazyorm_transaction_t *tx) {
    return lazyorm_wrap::guard_val<lazyorm_builder_kind_t>(LAZYORM_KIND_GENERIC, [tx]() {
        return tx ? tx->kind : LAZYORM_KIND_GENERIC;
    });
}

lazyorm_status_t lazyorm_transaction_append(lazyorm_transaction_t *tx, const lazyorm_query_t *query) {
    return lazyorm_wrap::guard_status([tx, query]() {
        if (!tx || !tx->ptr || !query || !query->ptr) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null transaction or query handle");
        }
        tx->ptr->append(LazyOrm::LazyOrm(*query->ptr));
        return LAZYORM_OK;
    });
}

size_t lazyorm_transaction_count(const lazyorm_transaction_t *tx) {
    return lazyorm_wrap::guard_val<size_t>(0, [tx]() -> size_t {
        return tx && tx->ptr ? tx->ptr->queries().size() : 0;
    });
}

lazyorm_query_t *lazyorm_transaction_query_at(const lazyorm_transaction_t *tx, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_query_t>([tx, index]() -> lazyorm_query_t * {
        if (!tx || !tx->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        const auto queries = tx->ptr->queries();
        if (index >= queries.size()) {
            lazyorm_wrap::set_last_error("Transaction query index out of range");
            return nullptr;
        }
        return new lazyorm_query{LAZYORM_KIND_GENERIC, std::make_unique<LazyOrm::LazyOrm>(queries[index])};
    });
}

char *lazyorm_transaction_to_sql(const lazyorm_transaction_t *tx) {
    return lazyorm_wrap::guard_ptr<char>([tx]() -> char * {
        if (!tx || !tx->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        if (tx->kind == LAZYORM_KIND_GENERIC) {
            lazyorm_wrap::set_last_error(
                "Generic transaction requires an explicit DBMS; use lazyorm_transaction_to_sql_for_dbms or convert to a concrete backend");
            return nullptr;
        }
        const std::string sql = tx->ptr->queryString();
        if (sql.empty()) {
            lazyorm_wrap::set_last_error("Transaction SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_transaction_to_sql_for_dbms(const lazyorm_transaction_t *tx, lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<char>([tx, dbms]() -> char * {
        if (!tx || !tx->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        LazyOrm::LazyTransaction::DBMS_TYPE target;
        if (!lazyorm_wrap::to_tx_dbms_type(dbms, target)) {
            lazyorm_wrap::set_last_error("Invalid DBMS type");
            return nullptr;
        }
        const std::string sql = to_lazy_transaction(tx).queryString(target);
        if (sql.empty()) {
            lazyorm_wrap::set_last_error("Transaction SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_transaction_to_sql_without_beginning(const lazyorm_transaction_t *tx) {
    return lazyorm_wrap::guard_ptr<char>([tx]() -> char * {
        if (!tx || !tx->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        if (tx->kind == LAZYORM_KIND_GENERIC) {
            lazyorm_wrap::set_last_error(
                "Generic transaction requires an explicit DBMS; use lazyorm_transaction_to_sql_without_beginning_for_dbms or convert to a concrete backend");
            return nullptr;
        }
        const std::string sql = tx->ptr->queryStringWithoutBegining();
        if (sql.empty() && !tx->ptr->queries().empty()) {
            lazyorm_wrap::set_last_error("Transaction SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_transaction_to_sql_without_beginning_for_dbms(const lazyorm_transaction_t *tx, lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<char>([tx, dbms]() -> char * {
        if (!tx || !tx->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        LazyOrm::LazyTransaction::DBMS_TYPE target;
        if (!lazyorm_wrap::to_tx_dbms_type(dbms, target)) {
            lazyorm_wrap::set_last_error("Invalid DBMS type");
            return nullptr;
        }
        const std::string sql = to_lazy_transaction(tx).queryStringWithoutBegining(target);
        if (sql.empty() && !tx->ptr->queries().empty()) {
            lazyorm_wrap::set_last_error("Transaction SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_transaction_to_sql_trimmed(lazyorm_transaction_t *tx) {
    return lazyorm_wrap::guard_ptr<char>([tx]() -> char * {
        if (!tx || !tx->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        if (tx->kind == LAZYORM_KIND_GENERIC) {
            lazyorm_wrap::set_last_error(
                "Generic transaction requires an explicit DBMS; use lazyorm_transaction_to_sql_trimmed_for_dbms or convert to a concrete backend");
            return nullptr;
        }
        const std::string sql = tx->ptr->query_with_trim_consecutive_spaces();
        if (sql.empty()) {
            lazyorm_wrap::set_last_error("Transaction SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_transaction_to_sql_trimmed_for_dbms(const lazyorm_transaction_t *tx, lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<char>([tx, dbms]() -> char * {
        if (!tx || !tx->ptr) {
            lazyorm_wrap::set_last_error("Null transaction handle");
            return nullptr;
        }
        LazyOrm::LazyTransaction::DBMS_TYPE target;
        if (!lazyorm_wrap::to_tx_dbms_type(dbms, target)) {
            lazyorm_wrap::set_last_error("Invalid DBMS type");
            return nullptr;
        }
        const std::string sql = to_lazy_transaction(tx).query_with_trim_consecutive_spaces(target);
        if (sql.empty()) {
            lazyorm_wrap::set_last_error("Transaction SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

} // extern "C"
