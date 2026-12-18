#include "internal.hpp"
#include "lazyorm_c/filter.h"

namespace {

std::vector<LazyOrm::DbVariant> collect_tokens(const lazyorm_variant_t *const *tokens, size_t count) {
    std::vector<LazyOrm::DbVariant> vec;
    if (count == 0) return vec;
    if (!tokens) throw std::invalid_argument("Null tokens array pointer");
    vec.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        vec.push_back(tokens[i] ? tokens[i]->value : LazyOrm::DbVariant{});
    }
    return vec;
}

template <typename HandleT, typename FilterT>
std::vector<FilterT> collect_nested_filters(const HandleT *const *filters, size_t count) {
    std::vector<FilterT> vec;
    if (count == 0) return vec;
    if (!filters) throw std::invalid_argument("Null nested filter array pointer");
    vec.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        if (!filters[i]) throw std::invalid_argument("Null nested filter element");
        vec.push_back(filters[i]->value);
    }
    return vec;
}

template <typename FilterT>
FilterT make_filter_from_tokens(const lazyorm_variant_t *const *tokens, size_t count) {
    FilterT f;
    if (count > 0) {
        f.append(collect_tokens(tokens, count));
    }
    return f;
}

template <typename HandleT, typename FilterT>
HandleT *clone_where_like(const HandleT *src) {
    return lazyorm_wrap::guard_ptr<HandleT>([src]() -> HandleT * {
        if (!src) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return new HandleT{src->value};
    });
}

std::unique_ptr<LazyOrm::FilteringAbstractLazy> make_concrete_filter(lazyorm_builder_kind_t kind) {
    switch (kind) {
    case LAZYORM_KIND_GENERIC:
        return std::make_unique<LazyOrm::FilteringLazy>();
    case LAZYORM_KIND_POSTGRES:
        return std::make_unique<LazyOrm::PostgreFilteringLazy>();
    case LAZYORM_KIND_MARIADB:
        return std::make_unique<LazyOrm::MariadbFilteringLazy>();
    case LAZYORM_KIND_SQLITE3:
        return std::make_unique<LazyOrm::SqliteFilteringLazy>();
    }
    throw std::invalid_argument("Invalid filter kind");
}

std::unique_ptr<LazyOrm::FilteringAbstractLazy> convert_concrete_filter(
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

template <typename Fn>
auto visit_concrete_filter(const lazyorm_filter_t *f, Fn &&fn) {
    switch (f->kind) {
    case LAZYORM_KIND_GENERIC:
        return fn(dynamic_cast<const LazyOrm::FilteringLazy &>(*f->ptr));
    case LAZYORM_KIND_POSTGRES:
        return fn(dynamic_cast<const LazyOrm::PostgreFilteringLazy &>(*f->ptr));
    case LAZYORM_KIND_MARIADB:
        return fn(dynamic_cast<const LazyOrm::MariadbFilteringLazy &>(*f->ptr));
    case LAZYORM_KIND_SQLITE3:
        return fn(dynamic_cast<const LazyOrm::SqliteFilteringLazy &>(*f->ptr));
    }
    throw std::invalid_argument("Invalid filter kind");
}

lazyorm_variant_t *filter_variant_at(const LazyOrm::FilterVariant &fv, size_t index) {
    const auto vars = fv.toDbVariants();
    if (index >= vars.size()) {
        lazyorm_wrap::set_last_error("Filter condition index out of range");
        return nullptr;
    }
    return new lazyorm_variant{vars[index]};
}

} // namespace

extern "C" {

/* =========================================================================
 * WhereFilter (lazyorm_where_t)
 * ========================================================================= */

lazyorm_where_t *lazyorm_where_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_where_t>([]() {
        return new lazyorm_where{};
    });
}

lazyorm_where_t *lazyorm_where_create_raw(const char *sql_fragment) {
    return lazyorm_wrap::guard_ptr<lazyorm_where_t>([sql_fragment]() -> lazyorm_where_t * {
        if (!sql_fragment) {
            lazyorm_wrap::set_last_error("Null condition text");
            return nullptr;
        }
        return new lazyorm_where{LazyOrm::WhereFilter(sql_fragment)};
    });
}

lazyorm_where_t *lazyorm_where_create_variant(const lazyorm_variant_t *variant) {
    return lazyorm_wrap::guard_ptr<lazyorm_where_t>([variant]() -> lazyorm_where_t * {
        if (!variant) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return new lazyorm_where{LazyOrm::WhereFilter(variant->value)};
    });
}

lazyorm_where_t *lazyorm_where_create_tokens(const lazyorm_variant_t *const *tokens, size_t count) {
    return lazyorm_wrap::guard_ptr<lazyorm_where_t>([tokens, count]() {
        return new lazyorm_where{make_filter_from_tokens<LazyOrm::WhereFilter>(tokens, count)};
    });
}

lazyorm_where_t *lazyorm_where_create_nested(const lazyorm_where_t *const *filters, size_t count) {
    return lazyorm_wrap::guard_ptr<lazyorm_where_t>([filters, count]() {
        auto vec = collect_nested_filters<lazyorm_where_t, LazyOrm::WhereFilter>(filters, count);
        return new lazyorm_where{LazyOrm::WhereFilter(std::move(vec))};
    });
}

lazyorm_where_t *lazyorm_where_clone(const lazyorm_where_t *src) {
    return clone_where_like<lazyorm_where_t, LazyOrm::WhereFilter>(src);
}

void lazyorm_where_destroy(lazyorm_where_t *wf) {
    lazyorm_wrap::destroy_ptr(wf);
}

lazyorm_status_t lazyorm_where_append_tokens(lazyorm_where_t *wf, const lazyorm_variant_t *const *tokens, size_t count) {
    return lazyorm_wrap::guard_status([wf, tokens, count]() {
        if (!wf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null where filter handle");
        if (count > 0 && !tokens) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null tokens array");
        wf->value.append(collect_tokens(tokens, count));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_where_append_nested(lazyorm_where_t *wf, const lazyorm_where_t *const *filters, size_t count) {
    return lazyorm_wrap::guard_status([wf, filters, count]() {
        if (!wf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null where filter handle");
        if (count > 0 && !filters) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null nested filter array");
        for (size_t i = 0; i < count; ++i) {
            if (!filters[i]) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null nested filter element");
        }
        wf->value.append(collect_nested_filters<lazyorm_where_t, LazyOrm::WhereFilter>(filters, count));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_where_append_filter(lazyorm_where_t *wf, const lazyorm_where_t *other) {
    return lazyorm_wrap::guard_status([wf, other]() {
        if (!wf || !other) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null where filter handle");
        LazyOrm::WhereFilter copy(other->value);
        wf->value = copy;
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_where_set_nested(lazyorm_where_t *wf, const lazyorm_where_t *const *filters, size_t count) {
    return lazyorm_wrap::guard_status([wf, filters, count]() {
        if (!wf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null where filter handle");
        if (count > 0 && !filters) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null nested filter array");
        for (size_t i = 0; i < count; ++i) {
            if (!filters[i]) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null nested filter element");
        }
        wf->value.setWhereFilterVector(collect_nested_filters<lazyorm_where_t, LazyOrm::WhereFilter>(filters, count));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_where_clear(lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_status([wf]() {
        if (!wf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null where filter handle");
        wf->value.setWhereFilterVector({});
        return LAZYORM_OK;
    });
}

bool lazyorm_where_is_empty(const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_val<bool>(true, [wf]() {
        return wf ? wf->value.empty() : true;
    });
}

bool lazyorm_where_equals(const lazyorm_where_t *a, const lazyorm_where_t *b) {
    return lazyorm_wrap::guard_val<bool>(false, [a, b]() {
        if (a == b) return true;
        if (!a || !b) return false;
        return a->value == b->value;
    });
}

char *lazyorm_where_to_string(const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_ptr<char>([wf]() -> char * {
        if (!wf) {
            lazyorm_wrap::set_last_error("Null where filter handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(wf->value.toString());
    });
}

char *lazyorm_where_to_postgre_string(const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_ptr<char>([wf]() -> char * {
        if (!wf) {
            lazyorm_wrap::set_last_error("Null where filter handle");
            return nullptr;
        }
        LazyOrm::WhereFilterPostgre pg(wf->value);
        return lazyorm_wrap::dup_cstr(pg.toString());
    });
}

size_t lazyorm_where_nested_count(const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_val<size_t>(0, [wf]() -> size_t {
        return wf ? wf->value.nestedWhereFilters().size() : 0;
    });
}

lazyorm_where_t *lazyorm_where_nested_at(const lazyorm_where_t *wf, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_where_t>([wf, index]() -> lazyorm_where_t * {
        if (!wf) {
            lazyorm_wrap::set_last_error("Null where filter handle");
            return nullptr;
        }
        const auto &nested = wf->value.nestedWhereFilters();
        if (index >= nested.size()) {
            lazyorm_wrap::set_last_error("Nested where index out of range");
            return nullptr;
        }
        return new lazyorm_where{nested[index]};
    });
}

size_t lazyorm_where_token_group_count(const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_val<size_t>(0, [wf]() -> size_t {
        return wf ? wf->value.nestedDbVariant().size() : 0;
    });
}

size_t lazyorm_where_token_group_size(const lazyorm_where_t *wf, size_t group_index) {
    return lazyorm_wrap::guard_val<size_t>(0, [wf, group_index]() -> size_t {
        if (!wf) return 0;
        const auto &groups = wf->value.nestedDbVariant();
        if (group_index >= groups.size()) return 0;
        return groups[group_index].size();
    });
}

lazyorm_variant_t *lazyorm_where_token_at(const lazyorm_where_t *wf, size_t group_index, size_t token_index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([wf, group_index, token_index]() -> lazyorm_variant_t * {
        if (!wf) {
            lazyorm_wrap::set_last_error("Null where filter handle");
            return nullptr;
        }
        const auto &groups = wf->value.nestedDbVariant();
        if (group_index >= groups.size() || token_index >= groups[group_index].size()) {
            lazyorm_wrap::set_last_error("Where token index out of range");
            return nullptr;
        }
        return new lazyorm_variant{groups[group_index][token_index]};
    });
}

/* =========================================================================
 * HavingFilter (lazyorm_having_t)
 * ========================================================================= */

lazyorm_having_t *lazyorm_having_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_having_t>([]() {
        return new lazyorm_having{};
    });
}

lazyorm_having_t *lazyorm_having_create_raw(const char *sql_fragment) {
    return lazyorm_wrap::guard_ptr<lazyorm_having_t>([sql_fragment]() -> lazyorm_having_t * {
        if (!sql_fragment) {
            lazyorm_wrap::set_last_error("Null condition text");
            return nullptr;
        }
        return new lazyorm_having{LazyOrm::HavingFilter(sql_fragment)};
    });
}

lazyorm_having_t *lazyorm_having_create_variant(const lazyorm_variant_t *variant) {
    return lazyorm_wrap::guard_ptr<lazyorm_having_t>([variant]() -> lazyorm_having_t * {
        if (!variant) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return new lazyorm_having{LazyOrm::HavingFilter(variant->value)};
    });
}

lazyorm_having_t *lazyorm_having_create_tokens(const lazyorm_variant_t *const *tokens, size_t count) {
    return lazyorm_wrap::guard_ptr<lazyorm_having_t>([tokens, count]() {
        return new lazyorm_having{make_filter_from_tokens<LazyOrm::HavingFilter>(tokens, count)};
    });
}

lazyorm_having_t *lazyorm_having_create_nested(const lazyorm_having_t *const *filters, size_t count) {
    return lazyorm_wrap::guard_ptr<lazyorm_having_t>([filters, count]() {
        auto vec = collect_nested_filters<lazyorm_having_t, LazyOrm::WhereFilter>(filters, count);
        return new lazyorm_having{LazyOrm::HavingFilter(std::move(vec))};
    });
}

lazyorm_having_t *lazyorm_having_from_where(const lazyorm_where_t *wf) {
    return lazyorm_wrap::guard_ptr<lazyorm_having_t>([wf]() -> lazyorm_having_t * {
        if (!wf) {
            lazyorm_wrap::set_last_error("Null where filter handle");
            return nullptr;
        }
        LazyOrm::HavingFilter hf;
        hf.setWhereFilterVector(wf->value.nestedWhereFilters());
        for (const auto &group : wf->value.nestedDbVariant()) {
            hf.append(group);
        }
        return new lazyorm_having{std::move(hf)};
    });
}

lazyorm_where_t *lazyorm_having_to_where(const lazyorm_having_t *hf) {
    return lazyorm_wrap::guard_ptr<lazyorm_where_t>([hf]() -> lazyorm_where_t * {
        if (!hf) {
            lazyorm_wrap::set_last_error("Null having filter handle");
            return nullptr;
        }
        return new lazyorm_where{static_cast<const LazyOrm::WhereFilter &>(hf->value)};
    });
}

lazyorm_having_t *lazyorm_having_clone(const lazyorm_having_t *src) {
    return clone_where_like<lazyorm_having_t, LazyOrm::HavingFilter>(src);
}

void lazyorm_having_destroy(lazyorm_having_t *hf) {
    lazyorm_wrap::destroy_ptr(hf);
}

lazyorm_status_t lazyorm_having_append_tokens(lazyorm_having_t *hf, const lazyorm_variant_t *const *tokens, size_t count) {
    return lazyorm_wrap::guard_status([hf, tokens, count]() {
        if (!hf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null having filter handle");
        if (count > 0 && !tokens) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null tokens array");
        hf->value.append(collect_tokens(tokens, count));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_having_append_nested(lazyorm_having_t *hf, const lazyorm_having_t *const *filters, size_t count) {
    return lazyorm_wrap::guard_status([hf, filters, count]() {
        if (!hf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null having filter handle");
        if (count > 0 && !filters) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null nested filter array");
        for (size_t i = 0; i < count; ++i) {
            if (!filters[i]) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null nested filter element");
        }
        hf->value.append(collect_nested_filters<lazyorm_having_t, LazyOrm::WhereFilter>(filters, count));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_having_append_filter(lazyorm_having_t *hf, const lazyorm_having_t *other) {
    return lazyorm_wrap::guard_status([hf, other]() {
        if (!hf || !other) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null having filter handle");
        LazyOrm::HavingFilter copy(other->value);
        hf->value = copy;
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_having_set_nested(lazyorm_having_t *hf, const lazyorm_having_t *const *filters, size_t count) {
    return lazyorm_wrap::guard_status([hf, filters, count]() {
        if (!hf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null having filter handle");
        if (count > 0 && !filters) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null nested filter array");
        for (size_t i = 0; i < count; ++i) {
            if (!filters[i]) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null nested filter element");
        }
        hf->value.setWhereFilterVector(collect_nested_filters<lazyorm_having_t, LazyOrm::WhereFilter>(filters, count));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_having_clear(lazyorm_having_t *hf) {
    return lazyorm_wrap::guard_status([hf]() {
        if (!hf) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null having filter handle");
        hf->value.setWhereFilterVector({});
        return LAZYORM_OK;
    });
}

bool lazyorm_having_is_empty(const lazyorm_having_t *hf) {
    return lazyorm_wrap::guard_val<bool>(true, [hf]() {
        return hf ? hf->value.empty() : true;
    });
}

bool lazyorm_having_equals(const lazyorm_having_t *a, const lazyorm_having_t *b) {
    return lazyorm_wrap::guard_val<bool>(false, [a, b]() {
        if (a == b) return true;
        if (!a || !b) return false;
        return a->value == b->value;
    });
}

char *lazyorm_having_to_string(const lazyorm_having_t *hf) {
    return lazyorm_wrap::guard_ptr<char>([hf]() -> char * {
        if (!hf) {
            lazyorm_wrap::set_last_error("Null having filter handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(hf->value.toString());
    });
}

/* =========================================================================
 * FilteringAbstractLazy & Dialect Filters (lazyorm_filter_t)
 * ========================================================================= */

lazyorm_filter_t *lazyorm_filter_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_filter_t>([]() {
        return new lazyorm_filter{LAZYORM_KIND_GENERIC, make_concrete_filter(LAZYORM_KIND_GENERIC)};
    });
}

lazyorm_filter_t *lazyorm_filter_create_for_dbms(lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<lazyorm_filter_t>([dbms]() -> lazyorm_filter_t * {
        LazyOrm::LazyOrm::DBMS_TYPE checked;
        if (!lazyorm_wrap::to_dbms_type(dbms, checked)) {
            lazyorm_wrap::set_last_error("Invalid DBMS type");
            return nullptr;
        }
        const auto kind = lazyorm_wrap::kind_from_dbms(dbms);
        return new lazyorm_filter{kind, make_concrete_filter(kind)};
    });
}

lazyorm_filter_t *lazyorm_filter_convert(const lazyorm_filter_t *src, lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<lazyorm_filter_t>([src, dbms]() -> lazyorm_filter_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        LazyOrm::LazyOrm::DBMS_TYPE checked;
        if (!lazyorm_wrap::to_dbms_type(dbms, checked)) {
            lazyorm_wrap::set_last_error("Invalid DBMS type");
            return nullptr;
        }
        const auto kind = lazyorm_wrap::kind_from_dbms(dbms);
        return new lazyorm_filter{kind, convert_concrete_filter(kind, *src->ptr)};
    });
}

lazyorm_filter_t *lazyorm_filter_to_generic(const lazyorm_filter_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_filter_t>([src]() -> lazyorm_filter_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return new lazyorm_filter{LAZYORM_KIND_GENERIC, convert_concrete_filter(LAZYORM_KIND_GENERIC, *src->ptr)};
    });
}

lazyorm_filter_t *lazyorm_filter_clone(const lazyorm_filter_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_filter_t>([src]() -> lazyorm_filter_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return new lazyorm_filter{src->kind, convert_concrete_filter(src->kind, *src->ptr)};
    });
}

lazyorm_status_t lazyorm_filter_assign(lazyorm_filter_t *dst, const lazyorm_filter_t *src) {
    return lazyorm_wrap::guard_status([dst, src]() {
        if (!dst || !dst->ptr || !src || !src->ptr) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter handle");
        }
        *dst->ptr = *src->ptr;
        return LAZYORM_OK;
    });
}

void lazyorm_filter_destroy(lazyorm_filter_t *filter) {
    lazyorm_wrap::destroy_ptr(filter);
}

lazyorm_builder_kind_t lazyorm_filter_kind(const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_val<lazyorm_builder_kind_t>(LAZYORM_KIND_GENERIC, [filter]() {
        return filter ? filter->kind : LAZYORM_KIND_GENERIC;
    });
}

lazyorm_filter_type_t lazyorm_filter_reserved(const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_val<lazyorm_filter_type_t>(LAZYORM_FILTER_NONE, [filter]() {
        if (!filter || !filter->ptr) return LAZYORM_FILTER_NONE;
        return static_cast<lazyorm_filter_type_t>(filter->ptr->reservedFilter());
    });
}

lazyorm_status_t lazyorm_filter_set_clause(lazyorm_filter_t *filter,
                                           lazyorm_filter_type_t clause,
                                           const lazyorm_variant_t *const *values,
                                           size_t count) {
    return lazyorm_wrap::guard_status([filter, clause, values, count]() {
        if (!filter || !filter->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter handle");
        LazyOrm::Filters f;
        if (!lazyorm_wrap::to_filter_type(clause, f)) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid filter clause");
        if (count > 0 && !values) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null values array");
        auto vec = collect_tokens(values, count);
        if (vec.empty()) {
            filter->ptr->setFilter(f, LazyOrm::FilterVariant{});
        } else if (vec.size() == 1) {
            filter->ptr->setFilter(f, LazyOrm::FilterVariant(vec[0]));
        } else {
            filter->ptr->setFilter(f, LazyOrm::FilterVariant(std::move(vec)));
        }
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_filter_set_scalar(lazyorm_filter_t *filter,
                                           lazyorm_filter_type_t clause,
                                           const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([filter, clause, value]() {
        if (!filter || !filter->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter handle");
        LazyOrm::Filters f;
        if (!lazyorm_wrap::to_filter_type(clause, f)) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid filter clause");
        if (!value) {
            filter->ptr->setFilter(f, LazyOrm::FilterVariant{});
        } else {
            filter->ptr->setFilter(f, LazyOrm::FilterVariant(value->value));
        }
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_filter_clear_clause(lazyorm_filter_t *filter, lazyorm_filter_type_t clause) {
    return lazyorm_filter_set_clause(filter, clause, nullptr, 0);
}

lazyorm_status_t lazyorm_filter_append(lazyorm_filter_t *filter,
                                       lazyorm_filter_type_t clause,
                                       const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([filter, clause, value]() {
        if (!filter || !filter->ptr || !value) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter or value handle");
        LazyOrm::Filters f;
        if (!lazyorm_wrap::to_filter_type(clause, f)) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid filter clause");
        LazyOrm::DbVariant copy(value->value);
        filter->ptr->appendFilter(f, copy);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_filter_set_tagged(lazyorm_filter_t *filter,
                                           const lazyorm_variant_t *const *values,
                                           size_t count) {
    return lazyorm_wrap::guard_status([filter, values, count]() {
        if (!filter || !filter->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter handle");
        if (count > 0 && !values) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null values array");
        auto vec = collect_tokens(values, count);
        filter->ptr->setFilter({LazyOrm::FilterVariant(std::move(vec))});
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_filter_reserve(lazyorm_filter_t *filter, lazyorm_filter_type_t clause) {
    return lazyorm_wrap::guard_status([filter, clause]() {
        if (!filter || !filter->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter handle");
        LazyOrm::Filters f;
        if (!lazyorm_wrap::to_filter_type(clause, f)) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid filter clause");
        (*filter->ptr)[f];
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_filter_set_for_reserved(lazyorm_filter_t *filter,
                                                 const lazyorm_variant_t *const *values,
                                                 size_t count) {
    return lazyorm_wrap::guard_status([filter, values, count]() {
        if (!filter || !filter->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter handle");
        if (count > 0 && !values) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null values array");
        auto vec = collect_tokens(values, count);
        if (vec.empty()) {
            filter->ptr->setFilterForReserved(LazyOrm::FilterVariant{});
        } else if (vec.size() == 1) {
            filter->ptr->setFilterForReserved(LazyOrm::FilterVariant(vec[0]));
        } else {
            filter->ptr->setFilterForReserved(LazyOrm::FilterVariant(std::move(vec)));
        }
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_filter_set_desc(lazyorm_filter_t *filter, bool desc) {
    return lazyorm_wrap::guard_status([filter, desc]() {
        if (!filter || !filter->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter handle");
        filter->ptr->setDESC(desc);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_filter_set_asc(lazyorm_filter_t *filter, bool asc) {
    return lazyorm_wrap::guard_status([filter, asc]() {
        if (!filter || !filter->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null filter handle");
        filter->ptr->setASC(asc);
        return LAZYORM_OK;
    });
}

char *lazyorm_filter_orderby_string(const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_ptr<char>([filter]() -> char * {
        if (!filter || !filter->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(visit_concrete_filter(filter, [](const auto &c) {
            return c.orderbyString();
        }));
    });
}

char *lazyorm_filter_limit_string(const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_ptr<char>([filter]() -> char * {
        if (!filter || !filter->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(visit_concrete_filter(filter, [](const auto &c) {
            return c.limitString();
        }));
    });
}

char *lazyorm_filter_group_string(const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_ptr<char>([filter]() -> char * {
        if (!filter || !filter->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(visit_concrete_filter(filter, [](const auto &c) {
            return c.groupString();
        }));
    });
}

char *lazyorm_filter_conditions_string(lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_ptr<char>([filter]() -> char * {
        if (!filter || !filter->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(filter->ptr->filter_conditions_with_trim_consecutive_spaces());
    });
}

size_t lazyorm_filter_limit_count(const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_val<size_t>(0, [filter]() -> size_t {
        if (!filter || !filter->ptr) return 0;
        return filter->ptr->limitConditions().toDbVariants().size();
    });
}

lazyorm_variant_t *lazyorm_filter_limit_at(const lazyorm_filter_t *filter, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([filter, index]() -> lazyorm_variant_t * {
        if (!filter || !filter->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return filter_variant_at(filter->ptr->limitConditions(), index);
    });
}

size_t lazyorm_filter_order_count(const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_val<size_t>(0, [filter]() -> size_t {
        if (!filter || !filter->ptr) return 0;
        return filter->ptr->orderConditions().toDbVariants().size();
    });
}

lazyorm_variant_t *lazyorm_filter_order_at(const lazyorm_filter_t *filter, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([filter, index]() -> lazyorm_variant_t * {
        if (!filter || !filter->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return filter_variant_at(filter->ptr->orderConditions(), index);
    });
}

size_t lazyorm_filter_group_count(const lazyorm_filter_t *filter) {
    return lazyorm_wrap::guard_val<size_t>(0, [filter]() -> size_t {
        if (!filter || !filter->ptr) return 0;
        return filter->ptr->groupConditions().toDbVariants().size();
    });
}

lazyorm_variant_t *lazyorm_filter_group_at(const lazyorm_filter_t *filter, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([filter, index]() -> lazyorm_variant_t * {
        if (!filter || !filter->ptr) {
            lazyorm_wrap::set_last_error("Null filter handle");
            return nullptr;
        }
        return filter_variant_at(filter->ptr->groupConditions(), index);
    });
}

} // extern "C"
