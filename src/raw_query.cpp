#include "internal.hpp"
#include "lazyorm_c/query.h"

extern "C" {

lazyorm_raw_scan_result_t *lazyorm_raw_scan(const char *sql, lazyorm_dbms_type_t dialect) {
    return lazyorm_wrap::guard_ptr<lazyorm_raw_scan_result_t>([sql, dialect]() -> lazyorm_raw_scan_result_t * {
        if (!sql) {
            lazyorm_wrap::set_last_error("Null SQL string");
            return nullptr;
        }
        LazyOrm::RawQuery::Dialect d;
        if (!lazyorm_wrap::to_raw_dialect(dialect, d)) {
            lazyorm_wrap::set_last_error("Invalid dialect");
            return nullptr;
        }
        return new lazyorm_raw_scan_result{LazyOrm::RawQuery::scan(std::string(sql), d)};
    });
}

void lazyorm_raw_scan_result_destroy(lazyorm_raw_scan_result_t *scan) {
    lazyorm_wrap::destroy_ptr(scan);
}

bool lazyorm_raw_scan_result_is_valid(const lazyorm_raw_scan_result_t *scan) {
    return lazyorm_wrap::guard_val<bool>(false, [scan]() {
        return scan ? scan->value.valid : false;
    });
}

size_t lazyorm_raw_scan_result_token_count(const lazyorm_raw_scan_result_t *scan) {
    return lazyorm_wrap::guard_val<size_t>(0, [scan]() -> size_t {
        return scan ? scan->value.tokens.size() : 0;
    });
}

bool lazyorm_raw_scan_result_token_at(const lazyorm_raw_scan_result_t *scan, size_t index, lazyorm_raw_token_t *out_token) {
    return lazyorm_wrap::guard_val<bool>(false, [scan, index, out_token]() {
        if (!scan || !out_token) {
            lazyorm_wrap::set_last_error("Null scan handle or output token pointer");
            return false;
        }
        if (index >= scan->value.tokens.size()) {
            lazyorm_wrap::set_last_error("Scan token index out of range");
            return false;
        }
        const auto &tok = scan->value.tokens[index];
        out_token->position = tok.position;
        out_token->length = tok.length;
        out_token->numbered = tok.numbered;
        out_token->index = static_cast<uint64_t>(tok.index);
        return true;
    });
}

bool lazyorm_raw_numbered_contract_satisfied(const lazyorm_raw_scan_result_t *scan, size_t param_count) {
    return lazyorm_wrap::guard_val<bool>(false, [scan, param_count]() {
        if (!scan) return false;
        return LazyOrm::RawQuery::numberedContractSatisfied(scan->value, param_count);
    });
}

bool lazyorm_raw_positional_contract_satisfied(const lazyorm_raw_scan_result_t *scan, size_t param_count) {
    return lazyorm_wrap::guard_val<bool>(false, [scan, param_count]() {
        if (!scan) return false;
        return LazyOrm::RawQuery::positionalContractSatisfied(scan->value, param_count);
    });
}

lazyorm_raw_resolved_list_t *lazyorm_raw_resolve_parameters(const lazyorm_row_t *properties,
                                                          const char *const *shorthand_keys,
                                                          size_t shorthand_count) {
    return lazyorm_wrap::guard_ptr<lazyorm_raw_resolved_list_t>(
        [properties, shorthand_keys, shorthand_count]() -> lazyorm_raw_resolved_list_t * {
            if (!properties) {
                lazyorm_wrap::set_last_error("Null properties row handle");
                return nullptr;
            }
            if (shorthand_count > 0 && !shorthand_keys) {
                lazyorm_wrap::set_last_error("Null shorthand keys array");
                return nullptr;
            }
            std::set<LazyOrm::DbVariant> shorthand_set;
            for (size_t i = 0; i < shorthand_count; ++i) {
                if (!shorthand_keys[i]) {
                    lazyorm_wrap::set_last_error("Null shorthand key element");
                    return nullptr;
                }
                shorthand_set.emplace(std::string(shorthand_keys[i]));
            }
            return new lazyorm_raw_resolved_list{
                LazyOrm::RawQuery::resolveParameters(properties->value, shorthand_set)};
        });
}

void lazyorm_raw_resolved_list_destroy(lazyorm_raw_resolved_list_t *list) {
    lazyorm_wrap::destroy_ptr(list);
}

size_t lazyorm_raw_resolved_list_size(const lazyorm_raw_resolved_list_t *list) {
    return lazyorm_wrap::guard_val<size_t>(0, [list]() -> size_t {
        return list ? list->value.size() : 0;
    });
}

lazyorm_variant_t *lazyorm_raw_resolved_value_at(const lazyorm_raw_resolved_list_t *list, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([list, index]() -> lazyorm_variant_t * {
        if (!list) {
            lazyorm_wrap::set_last_error("Null resolved parameter list handle");
            return nullptr;
        }
        if (index >= list->value.size()) {
            lazyorm_wrap::set_last_error("Resolved parameter index out of range");
            return nullptr;
        }
        return new lazyorm_variant{list->value[index].value};
    });
}

bool lazyorm_raw_resolved_from_shorthand_at(const lazyorm_raw_resolved_list_t *list, size_t index) {
    return lazyorm_wrap::guard_val<bool>(false, [list, index]() {
        if (!list || index >= list->value.size()) return false;
        return list->value[index].fromShorthand;
    });
}

char *lazyorm_raw_render_parameter(const lazyorm_raw_resolved_list_t *list, size_t index) {
    return lazyorm_wrap::guard_ptr<char>([list, index]() -> char * {
        if (!list) {
            lazyorm_wrap::set_last_error("Null resolved parameter list handle");
            return nullptr;
        }
        if (index >= list->value.size()) {
            lazyorm_wrap::set_last_error("Resolved parameter index out of range");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(LazyOrm::RawQuery::renderParameter(list->value[index]));
    });
}

} // extern "C"
