#include "internal.hpp"
#include "lazyorm_c/core.h"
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

lazyorm_status_t lazyorm_result_row_assign(lazyorm_result_row_t *dst, const lazyorm_result_row_t *src) {
    return lazyorm_wrap::guard_status([dst, src]() {
        if (!dst || !src) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result row handle");
        dst->value = src->value;
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_result_row_swap(lazyorm_result_row_t *a, lazyorm_result_row_t *b) {
    return lazyorm_wrap::guard_status([a, b]() {
        if (!a || !b) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result row handle");
        a->value.swap(b->value);
        return LAZYORM_OK;
    });
}

void lazyorm_result_row_clear(lazyorm_result_row_t *row) {
    lazyorm_wrap::guard_void([row]() {
        if (row) row->value.clear();
    });
}

void lazyorm_result_row_destroy(lazyorm_result_row_t *row) {
    lazyorm_wrap::destroy_ptr(row);
}

size_t lazyorm_result_row_size(const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_val<size_t>(0, [row]() -> size_t {
        return row ? row->value.size() : 0;
    });
}

lazyorm_status_t lazyorm_result_row_insert(lazyorm_result_row_t *row, const char *key, const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([row, key, value]() {
        if (!row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result row handle");
        if (!key) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null result row key");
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

lazyorm_status_t lazyorm_result_assign(lazyorm_result_t *dst, const lazyorm_result_t *src) {
    return lazyorm_wrap::guard_status([dst, src]() {
        if (!dst || !src) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result handle");
        dst->value = src->value;
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_result_swap(lazyorm_result_t *a, lazyorm_result_t *b) {
    return lazyorm_wrap::guard_status([a, b]() {
        if (!a || !b) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result handle");
        a->value.swap(b->value);
        return LAZYORM_OK;
    });
}

void lazyorm_result_destroy(lazyorm_result_t *res) {
    lazyorm_wrap::destroy_ptr(res);
}

lazyorm_query_state_t lazyorm_result_query_state(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_val<lazyorm_query_state_t>(LAZYORM_STATE_UNDEFINED, [res]() {
        if (!res) return LAZYORM_STATE_UNDEFINED;
        return static_cast<lazyorm_query_state_t>(res->value.queryState());
    });
}

lazyorm_status_t lazyorm_result_set_query_state(lazyorm_result_t *res, lazyorm_query_state_t state) {
    return lazyorm_wrap::guard_status([res, state]() {
        if (!res) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result handle");
        LazyOrm::QueryState qs;
        if (!lazyorm_wrap::to_query_state(state, qs)) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid query state");
        }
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
        if (!res) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result handle");
        res->value.setError(message ? std::string(message) : std::string());
        return LAZYORM_OK;
    });
}

size_t lazyorm_result_affected_rows(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_val<size_t>(0, [res]() -> size_t {
        return res ? res->value.affectedRows() : 0;
    });
}

lazyorm_status_t lazyorm_result_set_affected_rows(lazyorm_result_t *res, size_t count) {
    return lazyorm_wrap::guard_status([res, count]() {
        if (!res) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result handle");
        res->value.setAffectedRows(count);
        return LAZYORM_OK;
    });
}

uint64_t lazyorm_result_insert_id(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_val<uint64_t>(0, [res]() -> uint64_t {
        return res ? static_cast<uint64_t>(res->value.insertId()) : 0;
    });
}

lazyorm_status_t lazyorm_result_set_insert_id(lazyorm_result_t *res, uint64_t insert_id) {
    return lazyorm_wrap::guard_status([res, insert_id]() {
        if (!res) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result handle");
        res->value.setInsertId(static_cast<unsigned long long>(insert_id));
        return LAZYORM_OK;
    });
}

size_t lazyorm_result_columns_size(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_val<size_t>(0, [res]() -> size_t {
        return res ? res->value.columnsSize() : 0;
    });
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

char **lazyorm_result_column_names(const lazyorm_result_t *res, size_t *out_count) {
    if (out_count) *out_count = 0;
    return lazyorm_wrap::guard_ptr<char *>([res, out_count]() -> char ** {
        if (!res) {
            lazyorm_wrap::set_last_error("Null result handle");
            return nullptr;
        }
        const auto cols = res->value.columnNames();
        if (out_count) *out_count = cols.size();
        if (cols.empty()) {
            return nullptr;
        }
        char **arr = static_cast<char **>(std::calloc(cols.size(), sizeof(char *)));
        if (!arr) {
            if (out_count) *out_count = 0;
            lazyorm_wrap::set_last_error("Out of memory allocating column names array");
            return nullptr;
        }
        for (size_t i = 0; i < cols.size(); ++i) {
            arr[i] = lazyorm_wrap::dup_cstr(cols[i]);
            if (!arr[i]) {
                lazyorm_string_array_free(arr, i);
                if (out_count) *out_count = 0;
                return nullptr;
            }
        }
        return arr;
    });
}

lazyorm_status_t lazyorm_result_set_column_names(lazyorm_result_t *res, const char *const *names, size_t count) {
    return lazyorm_wrap::guard_status([res, names, count]() {
        if (!res) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result handle");
        if (count > 0 && !names) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null column names array");
        std::vector<std::string> cols;
        cols.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            if (!names[i]) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null column name element");
            cols.emplace_back(names[i]);
        }
        res->value.setColumnNames(cols);
        return LAZYORM_OK;
    });
}

size_t lazyorm_result_row_count(const lazyorm_result_t *res) {
    return lazyorm_wrap::guard_val<size_t>(0, [res]() -> size_t {
        return res ? res->value.size() : 0;
    });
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

lazyorm_result_row_t *lazyorm_result_value_at(lazyorm_result_t *res, uint64_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_result_row_t>([res, index]() -> lazyorm_result_row_t * {
        if (!res) {
            lazyorm_wrap::set_last_error("Null result handle");
            return nullptr;
        }
        return new lazyorm_result_row{res->value.value(static_cast<unsigned long long>(index))};
    });
}

lazyorm_status_t lazyorm_result_set_row_at(lazyorm_result_t *res, size_t index, const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_status([res, index, row]() {
        if (!res || !row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result or row handle");
        if (index >= res->value.size()) return lazyorm_wrap::fail_status(LAZYORM_ERR_OUT_OF_RANGE, "Row index out of range");
        res->value[index] = row->value;
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_result_push_row(lazyorm_result_t *res, const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_status([res, row]() {
        if (!res || !row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result or row handle");
        res->value.push_back(row->value);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_result_insert_row(lazyorm_result_t *res, size_t index, const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_status([res, index, row]() {
        if (!res || !row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result or row handle");
        if (index > res->value.size()) return lazyorm_wrap::fail_status(LAZYORM_ERR_OUT_OF_RANGE, "Row insert index out of range");
        res->value.insert(res->value.begin() + static_cast<std::ptrdiff_t>(index), row->value);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_result_assign_fill(lazyorm_result_t *res, size_t count, const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_status([res, count, row]() {
        if (!res || !row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result or row handle");
        res->value.assign(count, row->value);
        return LAZYORM_OK;
    });
}

void lazyorm_result_clear(lazyorm_result_t *res) {
    lazyorm_wrap::guard_void([res]() {
        if (res) res->value.clear();
    });
}

lazyorm_status_t lazyorm_result_resize(lazyorm_result_t *res, size_t count) {
    return lazyorm_wrap::guard_status([res, count]() {
        if (!res) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result handle");
        res->value.resize(count);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_result_resize_with(lazyorm_result_t *res, size_t count, const lazyorm_result_row_t *row) {
    return lazyorm_wrap::guard_status([res, count, row]() {
        if (!res || !row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null result or row handle");
        res->value.resize(count, row->value);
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
