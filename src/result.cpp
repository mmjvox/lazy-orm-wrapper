#include "internal.hpp"
#include "lazyorm_c/result.h"

extern "C" {

/* =========================================================================
 * ResultRow (lazyorm_result_row_t)
 * ========================================================================= */

lazyorm_result_row_t *lazyorm_result_row_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_result_row_t>([]() {
        return new lazyorm_result_row{};
    });
}

lazyorm_result_row_t *lazyorm_result_row_clone(const lazyorm_result_row_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_result_row_t>([src]() -> lazyorm_result_row_t * {
        if (!src) {
            lazyorm_wrap::set_last_error("Null result row handle");
            return nullptr;
        }
        return new lazyorm_result_row{src->value};
    });
}

void lazyorm_result_row_destroy(lazyorm_result_row_t *row) {
    delete row;
}

size_t lazyorm_result_row_size(const lazyorm_result_row_t *row) {
    return row ? row->value.size() : 0;
}

lazyorm_status_t lazyorm_result_row_insert(lazyorm_result_row_t *row, const char *key, const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([row, key, value]() {
        if (!row) return LAZYORM_ERR_NULL_HANDLE;
        if (!key) return LAZYORM_ERR_INVALID_ARG;
        row->value.insert(std::string(key), value ? value->value : LazyOrm::DbVariant{});
        return LAZYORM_OK;
    });
}

lazyorm_variant_t *lazyorm_result_row_value_by_name(const lazyorm_result_row_t *row, const char *key, const lazyorm_variant_t *fallback) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([row, key, fallback]() -> lazyorm_variant_t * {
        if (!row || !key) {
            lazyorm_wrap::set_last_error("Null result row or key");
            return nullptr;
        }
        LazyOrm::DbVariant fb = fallback ? fallback->value : LazyOrm::DbVariant{};
        return new lazyorm_variant{row->value.value(std::string(key), fb)};
    });
}

lazyorm_variant_t *lazyorm_result_row_value_by_index(const lazyorm_result_row_t *row, uint64_t column_index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([row, column_index]() -> lazyorm_variant_t * {
        if (!row) {
            lazyorm_wrap::set_last_error("Null result row handle");
            return nullptr;
        }
        return new lazyorm_variant{row->value.value(static_cast<unsigned long long>(column_index))};
    });
}

char *lazyorm_result_row_to_string(const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_ptr<char>([row]() -> char * {
        if (!row) {
            lazyorm_wrap::set_last_error("Null result row handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(row->value.toString());
    });
}

char *lazyorm_result_row_to_indented_string(const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_ptr<char>([row]() -> char * {
        if (!row) {
            lazyorm_wrap::set_last_error("Null result row handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(row->value.toIndentedString());
    });
}

/* =========================================================================
 * Result (lazyorm_result_t)
 * ========================================================================= */

lazyorm_result_t *lazyorm_result_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_result_t>([]() {
        return new lazyorm_result{};
    });
}

lazyorm_result_t *lazyorm_result_clone(const lazyorm_result_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_result_t>([src]() -> lazyorm_result_t * {
        if (!src) {
            lazyorm_wrap::set_last_error("Null result handle");
            return nullptr;
        }
        return new lazyorm_result{src->value};
    });
}

void lazyorm_result_destroy(lazyorm_result_t *res) {
    delete res;
}

lazyorm_query_state_t lazyorm_result_query_state(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_val<lazyorm_query_state_t>(LAZYORM_STATE_UNDEFINED, [res]() {
        if (!res) return LAZYORM_STATE_UNDEFINED;
        return static_cast<lazyorm_query_state_t>(res->value.queryState());
    });
}

lazyorm_status_t lazyorm_result_set_query_state(lazyorm_result_t *res, lazyorm_query_state_t state) {
    return lazyorm_wrap::guard_status([res, state]() {
        if (!res) return LAZYORM_ERR_NULL_HANDLE;
        LazyOrm::QueryState qs;
        if (!lazyorm_wrap::to_query_state(state, qs)) return LAZYORM_ERR_INVALID_ARG;
        res->value.setQueryState(qs);
        return LAZYORM_OK;
    });
}

bool lazyorm_result_has_error(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_val<bool>(false, [res]() {
        return res ? res->value.hasError() : false;
    });
}

char *lazyorm_result_error_message(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_ptr<char>([res]() -> char * {
        if (!res) {
            lazyorm_wrap::set_last_error("Null result handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(res->value.errorMessage());
    });
}

lazyorm_status_t lazyorm_result_set_error(lazyorm_result_t *res, const char *message) {
    return lazyorm_wrap::guard_status([res, message]() {
        if (!res) return LAZYORM_ERR_NULL_HANDLE;
        res->value.setError(message ? std::string(message) : std::string());
        return LAZYORM_OK;
    });
}

size_t lazyorm_result_affected_rows(const lazyorm_result_t *res) {
    return res ? res->value.affectedRows() : 0;
}

lazyorm_status_t lazyorm_result_set_affected_rows(lazyorm_result_t *res, size_t count) {
    return lazyorm_wrap::guard_status([res, count]() {
        if (!res) return LAZYORM_ERR_NULL_HANDLE;
        res->value.setAffectedRows(count);
        return LAZYORM_OK;
    });
}

uint64_t lazyorm_result_insert_id(const lazyorm_result_t *res) {
    return res ? static_cast<uint64_t>(res->value.insertId()) : 0;
}

lazyorm_status_t lazyorm_result_set_insert_id(lazyorm_result_t *res, uint64_t insert_id) {
    return lazyorm_wrap::guard_status([res, insert_id]() {
        if (!res) return LAZYORM_ERR_NULL_HANDLE;
        res->value.setInsertId(static_cast<unsigned long long>(insert_id));
        return LAZYORM_OK;
    });
}

size_t lazyorm_result_columns_size(const lazyorm_result_t *res) {
    return res ? res->value.columnsSize() : 0;
}

char *lazyorm_result_column_name(const lazyorm_result_t *res, size_t index) {
    return lazyorm_wrap::guard_ptr<char>([res, index]() -> char * {
        if (!res) {
            lazyorm_wrap::set_last_error("Null result handle");
            return nullptr;
        }
        if (index >= res->value.columnsSize()) {
            lazyorm_wrap::set_last_error("Column index out of range");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(res->value.columnName(index));
    });
}

lazyorm_status_t lazyorm_result_set_column_names(lazyorm_result_t *res, const char *const *names, size_t count) {
    return lazyorm_wrap::guard_status([res, names, count]() {
        if (!res) return LAZYORM_ERR_NULL_HANDLE;
        if (count > 0 && !names) return LAZYORM_ERR_INVALID_ARG;
        std::vector<std::string> cols;
        cols.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            if (!names[i]) return LAZYORM_ERR_INVALID_ARG;
            cols.emplace_back(names[i]);
        }
        res->value.setColumnNames(cols);
        return LAZYORM_OK;
    });
}

size_t lazyorm_result_row_count(const lazyorm_result_t *res) {
    return res ? res->value.size() : 0;
}

lazyorm_result_row_t *lazyorm_result_row_at(const lazyorm_result_t *res, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_result_row_t>([res, index]() -> lazyorm_result_row_t * {
        if (!res) {
            lazyorm_wrap::set_last_error("Null result handle");
            return nullptr;
        }
        if (index >= res->value.size()) {
            lazyorm_wrap::set_last_error("Row index out of range");
            return nullptr;
        }
        return new lazyorm_result_row{res->value.at(index)};
    });
}

lazyorm_status_t lazyorm_result_push_row(lazyorm_result_t *res, const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_status([res, row]() {
        if (!res || !row) return LAZYORM_ERR_NULL_HANDLE;
        res->value.push_back(row->value);
        return LAZYORM_OK;
    });
}

void lazyorm_result_clear(lazyorm_result_t *res) {
    if (res) res->value.clear();
}

lazyorm_status_t lazyorm_result_resize(lazyorm_result_t *res, size_t count) {
    return lazyorm_wrap::guard_status([res, count]() {
        if (!res) return LAZYORM_ERR_NULL_HANDLE;
        res->value.resize(count);
        return LAZYORM_OK;
    });
}

char *lazyorm_result_to_string(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_ptr<char>([res]() -> char * {
        if (!res) {
            lazyorm_wrap::set_last_error("Null result handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(res->value.toString());
    });
}

char *lazyorm_result_to_indented_string(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_ptr<char>([res]() -> char * {
        if (!res) {
            lazyorm_wrap::set_last_error("Null result handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(res->value.toIndentedString());
    });
}

} // extern "C"
