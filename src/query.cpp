#include "internal.hpp"
#include "lazyorm_c/core.h"
#include "lazyorm_c/query.h"

namespace {

std::unique_ptr<LazyOrm::AbstractLazy> make_query_obj(lazyorm_builder_kind_t kind) {
    switch (kind) {
    case LAZYORM_KIND_GENERIC:
        return std::make_unique<LazyOrm::LazyOrm>();
    case LAZYORM_KIND_POSTGRES:
        return std::make_unique<LazyOrm::PostgreLazy>();
    case LAZYORM_KIND_MARIADB:
        return std::make_unique<LazyOrm::MariadbLazy>();
    case LAZYORM_KIND_SQLITE3:
        return std::make_unique<LazyOrm::SqliteLazy>();
    }
    throw std::invalid_argument("Invalid query builder kind");
}

std::unique_ptr<LazyOrm::AbstractLazy> make_query_obj_with(
    lazyorm_dbms_type_t dbms, const std::string &table, LazyOrm::Query qt) {
    switch (dbms) {
    case LAZYORM_DBMS_POSTGRES:
        return std::make_unique<LazyOrm::PostgreLazy>(table, qt);
    case LAZYORM_DBMS_MARIADB:
        return std::make_unique<LazyOrm::MariadbLazy>(table, qt);
    case LAZYORM_DBMS_SQLITE3:
        return std::make_unique<LazyOrm::SqliteLazy>(table, qt);
    }
    throw std::invalid_argument("Invalid DBMS type");
}

std::unique_ptr<LazyOrm::AbstractLazy> convert_query_obj(
    lazyorm_builder_kind_t kind, const LazyOrm::AbstractLazy &src) {
    switch (kind) {
    case LAZYORM_KIND_GENERIC:
        return std::make_unique<LazyOrm::LazyOrm>(src);
    case LAZYORM_KIND_POSTGRES:
        return std::make_unique<LazyOrm::PostgreLazy>(src);
    case LAZYORM_KIND_MARIADB:
        return std::make_unique<LazyOrm::MariadbLazy>(src);
    case LAZYORM_KIND_SQLITE3:
        return std::make_unique<LazyOrm::SqliteLazy>(src);
    }
    throw std::invalid_argument("Invalid query builder kind");
}

std::unique_ptr<LazyOrm::FilteringAbstractLazy> clone_filter_for_kind(
    lazyorm_builder_kind_t kind, const LazyOrm::FilteringAbstractLazy &src) {
    switch (kind) {
    case LAZYORM_KIND_GENERIC:
        return std::make_unique<LazyOrm::FilteringLazy>(src);
    case LAZYORM_KIND_POSTGRES:
        return std::make_unique<LazyOrm::PostgreFilteringLazy>(src);
    case LAZYORM_KIND_MARIADB:
        return std::make_unique<LazyOrm::MariadbFilteringLazy>(src);
    case LAZYORM_KIND_SQLITE3:
        return std::make_unique<LazyOrm::SqliteFilteringLazy>(src);
    }
    throw std::invalid_argument("Invalid filter kind");
}

void assign_query_obj(lazyorm_query_t *dst, const LazyOrm::AbstractLazy &src) {
    switch (dst->kind) {
    case LAZYORM_KIND_GENERIC:
        *static_cast<LazyOrm::LazyOrm *>(dst->ptr.get()) = src;
        return;
    case LAZYORM_KIND_POSTGRES:
        *static_cast<LazyOrm::PostgreLazy *>(dst->ptr.get()) = src;
        return;
    case LAZYORM_KIND_MARIADB:
        *static_cast<LazyOrm::MariadbLazy *>(dst->ptr.get()) = src;
        return;
    case LAZYORM_KIND_SQLITE3:
        *static_cast<LazyOrm::SqliteLazy *>(dst->ptr.get()) = src;
        return;
    }
    throw std::invalid_argument("Invalid destination query builder kind");
}

} // namespace

extern "C" {

lazyorm_query_t *lazyorm_query_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_query_t>([]() {
        return new lazyorm_query{LAZYORM_KIND_GENERIC, make_query_obj(LAZYORM_KIND_GENERIC)};
    });
}

lazyorm_query_t *lazyorm_query_create_for_dbms(lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<lazyorm_query_t>([dbms]() -> lazyorm_query_t * {
        LazyOrm::LazyOrm::DBMS_TYPE checked;
        if (!lazyorm_wrap::to_dbms_type(dbms, checked)) {
            lazyorm_wrap::set_last_error("Invalid DBMS type");
            return nullptr;
        }
        const auto kind = lazyorm_wrap::kind_from_dbms(dbms);
        return new lazyorm_query{kind, make_query_obj(kind)};
    });
}

lazyorm_query_t *lazyorm_query_create_with(lazyorm_dbms_type_t dbms,
                                           const char *table_name,
                                           lazyorm_query_type_t query_type) {
    return lazyorm_wrap::guard_ptr<lazyorm_query_t>([dbms, table_name, query_type]() -> lazyorm_query_t * {
        LazyOrm::LazyOrm::DBMS_TYPE checked_dbms;
        LazyOrm::Query checked_qt;
        if (!lazyorm_wrap::to_dbms_type(dbms, checked_dbms) ||
            !lazyorm_wrap::to_query_type(query_type, checked_qt) ||
            !table_name) {
            lazyorm_wrap::set_last_error("Invalid argument for query creation");
            return nullptr;
        }
        const auto kind = lazyorm_wrap::kind_from_dbms(dbms);
        return new lazyorm_query{kind, make_query_obj_with(dbms, std::string(table_name), checked_qt)};
    });
}

lazyorm_query_t *lazyorm_query_clone(const lazyorm_query_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_query_t>([src]() -> lazyorm_query_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return new lazyorm_query{src->kind, convert_query_obj(src->kind, *src->ptr)};
    });
}

lazyorm_query_t *lazyorm_query_convert(const lazyorm_query_t *src, lazyorm_dbms_type_t target_dbms) {
    return lazyorm_wrap::guard_ptr<lazyorm_query_t>([src, target_dbms]() -> lazyorm_query_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        LazyOrm::LazyOrm::DBMS_TYPE checked;
        if (!lazyorm_wrap::to_dbms_type(target_dbms, checked)) {
            lazyorm_wrap::set_last_error("Invalid target DBMS type");
            return nullptr;
        }
        const auto kind = lazyorm_wrap::kind_from_dbms(target_dbms);
        return new lazyorm_query{kind, convert_query_obj(kind, *src->ptr)};
    });
}

lazyorm_query_t *lazyorm_query_to_generic(const lazyorm_query_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_query_t>([src]() -> lazyorm_query_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return new lazyorm_query{LAZYORM_KIND_GENERIC, convert_query_obj(LAZYORM_KIND_GENERIC, *src->ptr)};
    });
}

lazyorm_status_t lazyorm_query_assign(lazyorm_query_t *dst, const lazyorm_query_t *src) {
    return lazyorm_wrap::guard_status([dst, src]() {
        if (!dst || !dst->ptr || !src || !src->ptr) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        }
        assign_query_obj(dst, *src->ptr);
        return LAZYORM_OK;
    });
}

void lazyorm_query_destroy(lazyorm_query_t *q) {
    lazyorm_wrap::destroy_ptr(q);
}

lazyorm_builder_kind_t lazyorm_query_kind(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_val<lazyorm_builder_kind_t>(LAZYORM_KIND_GENERIC, [q]() {
        return q ? q->kind : LAZYORM_KIND_GENERIC;
    });
}

lazyorm_status_t lazyorm_query_set_table_name(lazyorm_query_t *q, const char *table_name) {
    return lazyorm_wrap::guard_status([q, table_name]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        if (!table_name) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null table name");
        q->ptr->setTableName(std::string(table_name));
        return LAZYORM_OK;
    });
}

char *lazyorm_query_table_name(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<char>([q]() -> char * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(q->ptr->tableName());
    });
}

lazyorm_status_t lazyorm_query_set_query_type(lazyorm_query_t *q, lazyorm_query_type_t query_type) {
    return lazyorm_wrap::guard_status([q, query_type]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        LazyOrm::Query qt;
        if (!lazyorm_wrap::to_query_type(query_type, qt)) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid query type");
        }
        q->ptr->setQueryType(qt);
        return LAZYORM_OK;
    });
}

lazyorm_query_type_t lazyorm_query_type(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_val<lazyorm_query_type_t>(LAZYORM_QUERY_UNDEFINED, [q]() {
        if (!q || !q->ptr) return LAZYORM_QUERY_UNDEFINED;
        return static_cast<lazyorm_query_type_t>(q->ptr->queryType());
    });
}

lazyorm_status_t lazyorm_query_set_property(lazyorm_query_t *q, const char *key, const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([q, key, value]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        if (!key) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null property key");
        q->ptr->setProperty(std::string(key), value ? value->value : LazyOrm::DbVariant{});
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_set_property_variant(lazyorm_query_t *q, const lazyorm_variant_t *key, const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([q, key, value]() {
        if (!q || !q->ptr || !key) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or key handle");
        *q->ptr << std::pair<LazyOrm::DbVariant, LazyOrm::DbVariant>(
            key->value, value ? value->value : LazyOrm::DbVariant{});
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_subscript_set_property(lazyorm_query_t *q, const char *key, const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([q, key, value]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        if (!key) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null property key");
        (*q->ptr)[std::string(key)] = value ? value->value : LazyOrm::DbVariant{};
        return LAZYORM_OK;
    });
}

lazyorm_variant_t *lazyorm_query_subscript_get_property(lazyorm_query_t *q, const char *key) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([q, key]() -> lazyorm_variant_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        if (!key) {
            lazyorm_wrap::set_last_error("Null property key");
            return nullptr;
        }
        return new lazyorm_variant{(*q->ptr)[std::string(key)]};
    });
}

lazyorm_status_t lazyorm_query_add_property_key(lazyorm_query_t *q, const char *key) {
    return lazyorm_wrap::guard_status([q, key]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        if (!key) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null property key");
        *q->ptr << std::string(key);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_set_property_keys(lazyorm_query_t *q, const char *const *keys, size_t count) {
    return lazyorm_wrap::guard_status([q, keys, count]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        if (count > 0 && !keys) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null property keys array");
        std::vector<std::string> vec;
        vec.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            if (!keys[i]) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null property key element");
            vec.emplace_back(keys[i]);
        }
        q->ptr->setProperties(vec);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_set_properties_row(lazyorm_query_t *q, const lazyorm_row_t *row) {
    return lazyorm_wrap::guard_status([q, row]() {
        if (!q || !q->ptr || !row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or row handle");
        for (const auto &entry : row->value) {
            *q->ptr << std::pair<LazyOrm::DbVariant, LazyOrm::DbVariant>(entry.first, entry.second);
        }
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_set_batch_properties(lazyorm_query_t *q, const lazyorm_batch_t *batch) {
    return lazyorm_wrap::guard_status([q, batch]() {
        if (!q || !q->ptr || !batch) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or batch handle");
        q->ptr->setProperties(batch->value);
        return LAZYORM_OK;
    });
}

lazyorm_row_t *lazyorm_query_properties(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<lazyorm_row_t>([q]() -> lazyorm_row_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return new lazyorm_row{q->ptr->properties()};
    });
}

lazyorm_batch_t *lazyorm_query_batch_properties(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<lazyorm_batch_t>([q]() -> lazyorm_batch_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return new lazyorm_batch{q->ptr->batchProperties()};
    });
}

lazyorm_status_t lazyorm_query_set_primary_key(lazyorm_query_t *q, const char *primary_key) {
    return lazyorm_wrap::guard_status([q, primary_key]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        if (!primary_key) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null primary key");
        q->ptr->setPrimaryKey(std::string(primary_key));
        return LAZYORM_OK;
    });
}

char *lazyorm_query_primary_key(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<char>([q]() -> char * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(q->ptr->primaryKey());
    });
}

lazyorm_status_t lazyorm_query_set_unique_keys(lazyorm_query_t *q, const char *const *keys, size_t count) {
    return lazyorm_wrap::guard_status([q, keys, count]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        if (count > 0 && !keys) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null unique keys array");
        std::vector<std::string> vec;
        vec.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            if (!keys[i]) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null unique key element");
            vec.emplace_back(keys[i]);
        }
        (*q->ptr)[LazyOrm::UniqueKeys] = std::move(vec);
        return LAZYORM_OK;
    });
}

char **lazyorm_query_unique_keys(const lazyorm_query_t *q, size_t *out_count) {
    if (out_count) *out_count = 0;
    return lazyorm_wrap::guard_ptr<char *>([q, out_count]() -> char ** {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        const auto keys = q->ptr->uniqueKeys();
        if (out_count) *out_count = keys.size();
        if (keys.empty()) {
            return nullptr;
        }
        char **arr = static_cast<char **>(std::calloc(keys.size(), sizeof(char *)));
        if (!arr) {
            if (out_count) *out_count = 0;
            lazyorm_wrap::set_last_error("Out of memory allocating string array");
            return nullptr;
        }
        for (size_t i = 0; i < keys.size(); ++i) {
            arr[i] = lazyorm_wrap::dup_cstr(keys[i]);
            if (!arr[i]) {
                lazyorm_string_array_free(arr, i);
                if (out_count) *out_count = 0;
                return nullptr;
            }
        }
        return arr;
    });
}

lazyorm_status_t lazyorm_query_set_count_props(lazyorm_query_t *q, const lazyorm_variant_t *const *props, size_t count) {
    return lazyorm_wrap::guard_status([q, props, count]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        if (count > 0 && !props) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null count props array");
        std::list<LazyOrm::DbVariant> list;
        for (size_t i = 0; i < count; ++i) {
            list.push_back(props[i] ? props[i]->value : LazyOrm::DbVariant{});
        }
        (*q->ptr)[LazyOrm::COUNT_PROPS] = std::move(list);
        return LAZYORM_OK;
    });
}

lazyorm_list_t *lazyorm_query_count_props(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<lazyorm_list_t>([q]() -> lazyorm_list_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        auto &mutable_q = const_cast<LazyOrm::AbstractLazy &>(*q->ptr);
        const auto &counts = mutable_q[LazyOrm::COUNT_PROPS];
        std::vector<LazyOrm::DbVariant> vec(counts.begin(), counts.end());
        auto list = std::make_unique<lazyorm_list>();
        list->value.setList(std::move(vec));
        return list.release();
    });
}

lazyorm_status_t lazyorm_query_enable_distinct_select(lazyorm_query_t *q, bool distinct) {
    return lazyorm_wrap::guard_status([q, distinct]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        q->ptr->enableDistinctSelect(distinct);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_set_where(lazyorm_query_t *q, const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_status([q, wf]() {
        if (!q || !q->ptr || !wf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or where handle");
        q->ptr->setNestedWhere(wf->value);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_append_where(lazyorm_query_t *q, const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_status([q, wf]() {
        if (!q || !q->ptr || !wf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or where handle");
        (*q->ptr)[LazyOrm::WHERE] = wf->value;
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_replace_where(lazyorm_query_t *q, const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_status([q, wf]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        auto &target = (*q->ptr)[LazyOrm::WHERE];
        target.setWhereFilterVector({});
        if (wf && !wf->value.empty()) {
            if (!wf->value.nestedWhereFilters().empty()) {
                target.setWhereFilterVector(wf->value.nestedWhereFilters());
            } else {
                for (const auto &group : wf->value.nestedDbVariant()) {
                    target.append(group);
                }
            }
        }
        return LAZYORM_OK;
    });
}

lazyorm_where_t *lazyorm_query_where(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<lazyorm_where_t>([q]() -> lazyorm_where_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return new lazyorm_where{q->ptr->whereFilter()};
    });
}

lazyorm_status_t lazyorm_query_set_having(lazyorm_query_t *q, const lazyorm_having_t *hf) {
    return lazyorm_wrap::guard_status([q, hf]() {
        if (!q || !q->ptr || !hf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or having handle");
        q->ptr->setNestedHaving(hf->value);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_append_having(lazyorm_query_t *q, const lazyorm_having_t *hf) {
    return lazyorm_wrap::guard_status([q, hf]() {
        if (!q || !q->ptr || !hf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or having handle");
        (*q->ptr)[LazyOrm::Having::HAVING] = hf->value;
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_replace_having(lazyorm_query_t *q, const lazyorm_having_t *hf) {
    return lazyorm_wrap::guard_status([q, hf]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        auto &target = (*q->ptr)[LazyOrm::Having::HAVING];
        target.setWhereFilterVector({});
        if (hf && !hf->value.empty()) {
            if (!hf->value.nestedWhereFilters().empty()) {
                target.setWhereFilterVector(hf->value.nestedWhereFilters());
            } else {
                for (const auto &group : hf->value.nestedDbVariant()) {
                    target.append(group);
                }
            }
        }
        return LAZYORM_OK;
    });
}

lazyorm_having_t *lazyorm_query_having(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<lazyorm_having_t>([q]() -> lazyorm_having_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return new lazyorm_having{q->ptr->havingFilter()};
    });
}

lazyorm_status_t lazyorm_query_reserve_filter(lazyorm_query_t *q, lazyorm_filter_type_t filter_type) {
    return lazyorm_wrap::guard_status([q, filter_type]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        LazyOrm::Filters f;
        if (!lazyorm_wrap::to_filter_type(filter_type, f)) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid filter type");
        }
        (*q->ptr)[f];
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_append_filter(lazyorm_query_t *q, lazyorm_filter_type_t filter_type, const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([q, filter_type, value]() {
        if (!q || !q->ptr || !value) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or value handle");
        LazyOrm::Filters f;
        if (!lazyorm_wrap::to_filter_type(filter_type, f)) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid filter type");
        }
        LazyOrm::DbVariant copy(value->value);
        (*q->ptr)[f].appendFilter(f, copy);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_set_filter_clause(lazyorm_query_t *q,
                                                 lazyorm_filter_type_t filter_type,
                                                 const lazyorm_variant_t *const *values,
                                                 size_t count) {
    return lazyorm_wrap::guard_status([q, filter_type, values, count]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        LazyOrm::Filters f;
        if (!lazyorm_wrap::to_filter_type(filter_type, f)) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid filter type");
        }
        if (count > 0 && !values) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null values array");
        }
        std::vector<LazyOrm::DbVariant> vec;
        vec.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            vec.push_back(values[i] ? values[i]->value : LazyOrm::DbVariant{});
        }
        if (vec.empty()) {
            (*q->ptr)[f].setFilter(f, LazyOrm::FilterVariant{});
        } else if (vec.size() == 1) {
            (*q->ptr)[f].setFilter(f, LazyOrm::FilterVariant(vec[0]));
        } else {
            (*q->ptr)[f].setFilter(f, LazyOrm::FilterVariant(std::move(vec)));
        }
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_set_filter(lazyorm_query_t *q, const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_status([q, filter]() {
        if (!q || !q->ptr || !filter || !filter->ptr) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query or filter handle");
        }
        switch (q->kind) {
        case LAZYORM_KIND_POSTGRES:
            static_cast<LazyOrm::PostgreLazy *>(q->ptr.get())->setFilter(LazyOrm::PostgreFilteringLazy(*filter->ptr));
            return LAZYORM_OK;
        case LAZYORM_KIND_MARIADB:
            static_cast<LazyOrm::MariadbLazy *>(q->ptr.get())->setFilter(LazyOrm::MariadbFilteringLazy(*filter->ptr));
            return LAZYORM_OK;
        case LAZYORM_KIND_SQLITE3:
            static_cast<LazyOrm::SqliteLazy *>(q->ptr.get())->setFilter(LazyOrm::SqliteFilteringLazy(*filter->ptr));
            return LAZYORM_OK;
        case LAZYORM_KIND_GENERIC: {
            auto &target = (*q->ptr)[LazyOrm::None];
            target = *filter->ptr;
            return LAZYORM_OK;
        }
        }
        return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid query builder kind");
    });
}

lazyorm_filter_t *lazyorm_query_get_filter(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<lazyorm_filter_t>([q]() -> lazyorm_filter_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        return new lazyorm_filter{q->kind, clone_filter_for_kind(q->kind, q->ptr->getFilter())};
    });
}

lazyorm_status_t lazyorm_query_set_order_desc(lazyorm_query_t *q, bool desc) {
    return lazyorm_wrap::guard_status([q, desc]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        (*q->ptr)[LazyOrm::None].setDESC(desc);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_query_set_order_asc(lazyorm_query_t *q, bool asc) {
    return lazyorm_wrap::guard_status([q, asc]() {
        if (!q || !q->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null query handle");
        (*q->ptr)[LazyOrm::None].setASC(asc);
        return LAZYORM_OK;
    });
}

char *lazyorm_query_to_sql(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<char>([q]() -> char * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        if (q->kind == LAZYORM_KIND_GENERIC) {
            lazyorm_wrap::set_last_error(
                "Generic query requires an explicit DBMS; use lazyorm_query_to_sql_for_dbms or convert to a concrete backend");
            return nullptr;
        }
        const std::string sql = q->ptr->queryString();
        if (sql.empty()) {
            lazyorm_wrap::set_last_error("SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

namespace {

bool build_sql_for_dbms(const lazyorm_query_t *q, lazyorm_dbms_type_t dbms, std::string &sql) {
    if (!q || !q->ptr) {
        lazyorm_wrap::set_last_error("Null query handle");
        return false;
    }
    LazyOrm::LazyOrm::DBMS_TYPE target;
    if (!lazyorm_wrap::to_dbms_type(dbms, target)) {
        lazyorm_wrap::set_last_error("Invalid DBMS type");
        return false;
    }
    if (q->kind == LAZYORM_KIND_GENERIC) {
        sql = static_cast<const LazyOrm::LazyOrm *>(q->ptr.get())->queryString(target);
    } else if (q->kind == lazyorm_wrap::kind_from_dbms(dbms)) {
        sql = q->ptr->queryString();
    } else {
        LazyOrm::LazyOrm generic(*q->ptr);
        sql = generic.queryString(target);
    }
    if (sql.empty()) {
        lazyorm_wrap::set_last_error("SQL generation failed (empty SQL produced)");
        return false;
    }
    return true;
}

} // namespace

char *lazyorm_query_to_sql_for_dbms(const lazyorm_query_t *q, lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<char>([q, dbms]() -> char * {
        std::string sql;
        if (!build_sql_for_dbms(q, dbms, sql)) {
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_query_to_sql_trimmed(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<char>([q]() -> char * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        if (q->kind == LAZYORM_KIND_GENERIC) {
            lazyorm_wrap::set_last_error(
                "Generic query requires an explicit DBMS; use lazyorm_query_to_sql_trimmed_for_dbms or convert to a concrete backend");
            return nullptr;
        }
        const std::string sql = q->ptr->query_with_trim_consecutive_spaces();
        if (sql.empty()) {
            lazyorm_wrap::set_last_error("SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_query_to_sql_trimmed_for_dbms(const lazyorm_query_t *q, lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<char>([q, dbms]() -> char * {
        std::string sql;
        if (!build_sql_for_dbms(q, dbms, sql)) {
            return nullptr;
        }
        LazyOrm::AbstractLazy::trim_consecutive_spaces(sql);
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_trim_consecutive_spaces(const char *sql) {
    return lazyorm_wrap::guard_ptr<char>([sql]() -> char * {
        if (!sql) {
            lazyorm_wrap::set_last_error("Null SQL string");
            return nullptr;
        }
        std::string s(sql);
        LazyOrm::AbstractLazy::trim_consecutive_spaces(s);
        return lazyorm_wrap::dup_cstr(s);
    });
}

lazyorm_parameterized_query_t *lazyorm_query_build_parameterized(const lazyorm_query_t *q) {
    return lazyorm_wrap::guard_ptr<lazyorm_parameterized_query_t>([q]() -> lazyorm_parameterized_query_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        if (q->kind == LAZYORM_KIND_GENERIC) {
            lazyorm_wrap::set_last_error(
                "Generic query requires an explicit DBMS; use lazyorm_query_build_parameterized_for_dbms or convert to a concrete backend");
            return nullptr;
        }
        auto pq = q->ptr->buildParameterized();
        if (pq.sql.empty()) {
            lazyorm_wrap::set_last_error("Parameterized SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return new lazyorm_parameterized_query{std::move(pq)};
    });
}

lazyorm_parameterized_query_t *lazyorm_query_build_parameterized_for_dbms(const lazyorm_query_t *q, lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<lazyorm_parameterized_query_t>([q, dbms]() -> lazyorm_parameterized_query_t * {
        if (!q || !q->ptr) {
            lazyorm_wrap::set_last_error("Null query handle");
            return nullptr;
        }
        LazyOrm::LazyOrm::DBMS_TYPE target;
        if (!lazyorm_wrap::to_dbms_type(dbms, target)) {
            lazyorm_wrap::set_last_error("Invalid DBMS type");
            return nullptr;
        }
        LazyOrm::ParameterizedQuery pq;
        if (q->kind == LAZYORM_KIND_GENERIC) {
            pq = static_cast<const LazyOrm::LazyOrm *>(q->ptr.get())->buildParameterized(target);
        } else if (q->kind == lazyorm_wrap::kind_from_dbms(dbms)) {
            pq = q->ptr->buildParameterized();
        } else {
            LazyOrm::LazyOrm generic(*q->ptr);
            pq = generic.buildParameterized(target);
        }
        if (pq.sql.empty()) {
            lazyorm_wrap::set_last_error("Parameterized SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return new lazyorm_parameterized_query{std::move(pq)};
    });
}

/* =========================================================================
 * ParameterizedQuery (lazyorm_parameterized_query_t)
 * ========================================================================= */

void lazyorm_parameterized_query_destroy(lazyorm_parameterized_query_t *pq) {
    lazyorm_wrap::destroy_ptr(pq);
}

const char *lazyorm_parameterized_query_sql(const lazyorm_parameterized_query_t *pq) {
    return lazyorm_wrap::guard_val<const char *>("", [pq]() -> const char * {
        if (!pq) return "";
        return pq->value.sql.c_str();
    });
}

size_t lazyorm_parameterized_query_param_count(const lazyorm_parameterized_query_t *pq) {
    return lazyorm_wrap::guard_val<size_t>(0, [pq]() -> size_t {
        return pq ? pq->value.params.size() : 0;
    });
}

lazyorm_variant_t *lazyorm_parameterized_query_param_at(const lazyorm_parameterized_query_t *pq, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([pq, index]() -> lazyorm_variant_t * {
        if (!pq) {
            lazyorm_wrap::set_last_error("Null parameterized query handle");
            return nullptr;
        }
        if (index >= pq->value.params.size()) {
            lazyorm_wrap::set_last_error("Parameter index out of range");
            return nullptr;
        }
        return new lazyorm_variant{pq->value.params[index]};
    });
}

} // extern "C"
