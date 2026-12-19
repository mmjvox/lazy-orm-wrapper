#include "internal.hpp"
#include "lazyorm_c/variant.h"

namespace {

std::vector<LazyOrm::DbVariant> collect_variants(const lazyorm_variant_t *const *items, size_t count) {
    std::vector<LazyOrm::DbVariant> vec;
    if (count == 0) {
        return vec;
    }
    if (!items) {
        throw std::invalid_argument("Null variant array pointer");
    }
    vec.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        if (!items[i]) {
            vec.emplace_back(std::monostate{});
        } else {
            vec.push_back(items[i]->value);
        }
    }
    return vec;
}

} // namespace

extern "C" {

lazyorm_variant_t *lazyorm_variant_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([]() {
        return new lazyorm_variant{};
    });
}

lazyorm_variant_t *lazyorm_variant_create_null(void) {
    return lazyorm_variant_create();
}

lazyorm_variant_t *lazyorm_variant_create_bool(bool value) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value]() {
        return new lazyorm_variant{LazyOrm::DbVariant(value)};
    });
}

lazyorm_variant_t *lazyorm_variant_create_i32(int32_t value) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value]() {
        return new lazyorm_variant{LazyOrm::DbVariant(static_cast<int>(value))};
    });
}

lazyorm_variant_t *lazyorm_variant_create_u32(uint32_t value) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value]() {
        return new lazyorm_variant{LazyOrm::DbVariant(static_cast<unsigned int>(value))};
    });
}

lazyorm_variant_t *lazyorm_variant_create_i64(int64_t value) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value]() {
        return new lazyorm_variant{LazyOrm::DbVariant(static_cast<long long>(value))};
    });
}

lazyorm_variant_t *lazyorm_variant_create_u64(uint64_t value) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value]() {
        return new lazyorm_variant{LazyOrm::DbVariant(static_cast<unsigned long long>(value))};
    });
}

lazyorm_variant_t *lazyorm_variant_create_float(float value) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value]() {
        return new lazyorm_variant{LazyOrm::DbVariant(value)};
    });
}

lazyorm_variant_t *lazyorm_variant_create_double(double value) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value]() {
        return new lazyorm_variant{LazyOrm::DbVariant(value)};
    });
}

lazyorm_variant_t *lazyorm_variant_create_string(const char *value) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value]() -> lazyorm_variant_t * {
        if (!value) {
            return new lazyorm_variant{};
        }
        return new lazyorm_variant{LazyOrm::DbVariant(std::string(value))};
    });
}

lazyorm_variant_t *lazyorm_variant_create_string_n(const char *value, size_t length) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([value, length]() -> lazyorm_variant_t * {
        if (!value) {
            if (length == 0) {
                return new lazyorm_variant{LazyOrm::DbVariant(std::string())};
            }
            lazyorm_wrap::set_last_error("Null string pointer with non-zero length");
            return nullptr;
        }
        return new lazyorm_variant{LazyOrm::DbVariant(std::string(value, length))};
    });
}

lazyorm_variant_t *lazyorm_variant_create_blob(const uint8_t *data, size_t size) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([data, size]() -> lazyorm_variant_t * {
        if (!data && size > 0) {
            lazyorm_wrap::set_last_error("Null blob pointer with non-zero size");
            return nullptr;
        }
        LazyOrm::BlobType blob;
        blob.reserve(size);
        for (size_t i = 0; i < size; ++i) {
            blob.push_back(static_cast<LazyOrm::ByteType>(data[i]));
        }
        return new lazyorm_variant{LazyOrm::DbVariant(std::move(blob))};
    });
}

lazyorm_variant_t *lazyorm_variant_create_list(const lazyorm_variant_t *const *items, size_t count) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([items, count]() {
        LazyOrm::DbListType list(collect_variants(items, count));
        return new lazyorm_variant{LazyOrm::DbVariant(std::move(list))};
    });
}

lazyorm_variant_t *lazyorm_variant_clone(const lazyorm_variant_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([src]() -> lazyorm_variant_t * {
        if (!src) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return new lazyorm_variant{src->value};
    });
}

void lazyorm_variant_destroy(lazyorm_variant_t *v) {
    lazyorm_wrap::destroy_ptr(v);
}

lazyorm_status_t lazyorm_variant_set_null(lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_status([v]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value = std::monostate{};
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_bool(lazyorm_variant_t *v, bool value) {
    return lazyorm_wrap::guard_status([v, value]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.set(value);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_i32(lazyorm_variant_t *v, int32_t value) {
    return lazyorm_wrap::guard_status([v, value]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.set(static_cast<int>(value));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_u32(lazyorm_variant_t *v, uint32_t value) {
    return lazyorm_wrap::guard_status([v, value]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.set(static_cast<unsigned int>(value));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_i64(lazyorm_variant_t *v, int64_t value) {
    return lazyorm_wrap::guard_status([v, value]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.set(static_cast<long long>(value));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_u64(lazyorm_variant_t *v, uint64_t value) {
    return lazyorm_wrap::guard_status([v, value]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.set(static_cast<unsigned long long>(value));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_float(lazyorm_variant_t *v, float value) {
    return lazyorm_wrap::guard_status([v, value]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.set(value);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_double(lazyorm_variant_t *v, double value) {
    return lazyorm_wrap::guard_status([v, value]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.set(value);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_string(lazyorm_variant_t *v, const char *value) {
    return lazyorm_wrap::guard_status([v, value]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        if (!value) {
            v->value = std::monostate{};
        } else {
            v->value.set(std::string(value));
        }
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_string_n(lazyorm_variant_t *v, const char *value, size_t length) {
    return lazyorm_wrap::guard_status([v, value, length]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        if (!value && length > 0) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null string pointer with non-zero length");
        v->value.set(value ? std::string(value, length) : std::string());
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_blob(lazyorm_variant_t *v, const uint8_t *data, size_t size) {
    return lazyorm_wrap::guard_status([v, data, size]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        if (!data && size > 0) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null blob pointer with non-zero size");
        LazyOrm::BlobType blob;
        blob.reserve(size);
        for (size_t i = 0; i < size; ++i) {
            blob.push_back(static_cast<LazyOrm::ByteType>(data[i]));
        }
        v->value.set(std::move(blob));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_list(lazyorm_variant_t *v, const lazyorm_variant_t *const *items, size_t count) {
    return lazyorm_wrap::guard_status([v, items, count]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        if (count > 0 && !items) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null variant array pointer");
        v->value.set(LazyOrm::DbListType(collect_variants(items, count)));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_set_variant(lazyorm_variant_t *dst, const lazyorm_variant_t *src) {
    return lazyorm_wrap::guard_status([dst, src]() {
        if (!dst || !src) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        dst->value.set(src->value);
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_alter_string_to_best_match(lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_status([v]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.alterStringToBestMatchType();
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_variant_alter_string_to_number(lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_status([v]() {
        if (!v) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null variant handle");
        v->value.alterStringToNumber();
        return LAZYORM_OK;
    });
}

lazyorm_variant_kind_t lazyorm_variant_kind(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<lazyorm_variant_kind_t>(LAZYORM_VARIANT_NULL, [v]() {
        if (!v || v->value.valueless_by_exception()) return LAZYORM_VARIANT_NULL;
        const size_t idx = v->value.index();
        if (idx <= static_cast<size_t>(LAZYORM_VARIANT_LIST)) {
            return static_cast<lazyorm_variant_kind_t>(idx);
        }
        return LAZYORM_VARIANT_NULL;
    });
}

char *lazyorm_variant_type_name(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_ptr<char>([v]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(v->value.typeName());
    });
}

bool lazyorm_variant_is_null(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<bool>(true, [v]() {
        if (!v) return true;
        return std::holds_alternative<std::monostate>(v->value);
    });
}

bool lazyorm_variant_is_blob(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<bool>(false, [v]() {
        return v ? v->value.isBlob() : false;
    });
}

bool lazyorm_variant_is_list(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<bool>(false, [v]() {
        return v ? v->value.isList() : false;
    });
}

bool lazyorm_variant_is_numeric(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<bool>(false, [v]() {
        return v ? v->value.isNumeric() : false;
    });
}

bool lazyorm_variant_is_empty(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<bool>(true, [v]() {
        if (!v) return true;
        LazyOrm::DbVariant copy(v->value);
        return copy.empty();
    });
}

bool lazyorm_variant_is_update(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<bool>(false, [v]() {
        return v ? v->value.isUpdate() : false;
    });
}

size_t lazyorm_variant_length(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<size_t>(0, [v]() -> size_t {
        return v ? v->value.length() : 0;
    });
}

char *lazyorm_variant_to_string(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_ptr<char>([v]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(v->value.toString());
    });
}

char *lazyorm_variant_to_string_n(const lazyorm_variant_t *v, size_t *out_length) {
    if (out_length) *out_length = 0;
    return lazyorm_wrap::guard_ptr<char>([v, out_length]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr_n(v->value.toString(), out_length);
    });
}

char *lazyorm_variant_to_lower_string(const lazyorm_variant_t *v) {
    return lazyorm_variant_to_lower_string_n(v, nullptr);
}

char *lazyorm_variant_to_lower_string_n(const lazyorm_variant_t *v, size_t *out_length) {
    if (out_length) *out_length = 0;
    return lazyorm_wrap::guard_ptr<char>([v, out_length]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr_n(v->value.toLowerString(), out_length);
    });
}

char *lazyorm_variant_to_upper_string(const lazyorm_variant_t *v) {
    return lazyorm_variant_to_upper_string_n(v, nullptr);
}

char *lazyorm_variant_to_upper_string_n(const lazyorm_variant_t *v, size_t *out_length) {
    if (out_length) *out_length = 0;
    return lazyorm_wrap::guard_ptr<char>([v, out_length]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr_n(v->value.toUpperString(), out_length);
    });
}

char *lazyorm_variant_trim(const lazyorm_variant_t *v) {
    return lazyorm_variant_trim_n(v, nullptr);
}

char *lazyorm_variant_trim_n(const lazyorm_variant_t *v, size_t *out_length) {
    if (out_length) *out_length = 0;
    return lazyorm_wrap::guard_ptr<char>([v, out_length]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr_n(v->value.trim(), out_length);
    });
}

char *lazyorm_variant_set_quote(const lazyorm_variant_t *v) {
    return lazyorm_variant_set_quote_n(v, nullptr);
}

char *lazyorm_variant_set_quote_n(const lazyorm_variant_t *v, size_t *out_length) {
    if (out_length) *out_length = 0;
    return lazyorm_wrap::guard_ptr<char>([v, out_length]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr_n(v->value.setQuote(), out_length);
    });
}

char *lazyorm_variant_set_backtick(const lazyorm_variant_t *v) {
    return lazyorm_variant_set_backtick_n(v, nullptr);
}

char *lazyorm_variant_set_backtick_n(const lazyorm_variant_t *v, size_t *out_length) {
    if (out_length) *out_length = 0;
    return lazyorm_wrap::guard_ptr<char>([v, out_length]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr_n(v->value.setBackTick(), out_length);
    });
}

char *lazyorm_variant_set_double_quote(const lazyorm_variant_t *v) {
    return lazyorm_variant_set_double_quote_n(v, nullptr);
}

char *lazyorm_variant_set_double_quote_n(const lazyorm_variant_t *v, size_t *out_length) {
    if (out_length) *out_length = 0;
    return lazyorm_wrap::guard_ptr<char>([v, out_length]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr_n(v->value.setDoubleQuote(), out_length);
    });
}

char *lazyorm_variant_to_clean_string(const lazyorm_variant_t *v) {
    return lazyorm_variant_to_clean_string_n(v, nullptr);
}

char *lazyorm_variant_to_clean_string_n(const lazyorm_variant_t *v, size_t *out_length) {
    if (out_length) *out_length = 0;
    return lazyorm_wrap::guard_ptr<char>([v, out_length]() -> char * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr_n(v->value.toCleanString(), out_length);
    });
}

bool lazyorm_variant_to_bool(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<bool>(false, [v]() {
        return v ? v->value.toBool() : false;
    });
}

int64_t lazyorm_variant_to_i64(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<int64_t>(0, [v]() -> int64_t {
        return v ? static_cast<int64_t>(v->value.toLongLong()) : 0;
    });
}

uint64_t lazyorm_variant_to_u64(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<uint64_t>(0, [v]() -> uint64_t {
        return v ? static_cast<uint64_t>(v->value.toULongLong()) : 0;
    });
}

double lazyorm_variant_to_double(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<double>(0.0, [v]() -> double {
        return v ? static_cast<double>(v->value.toLongDouble()) : 0.0;
    });
}

uint8_t *lazyorm_variant_to_blob(const lazyorm_variant_t *v, size_t *out_size) {
    if (out_size) *out_size = 0;
    return lazyorm_wrap::guard_ptr<uint8_t>([v, out_size]() -> uint8_t * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        const LazyOrm::BlobType blob = v->value.toBlob();
        if (out_size) *out_size = blob.size();
        const size_t alloc_size = blob.empty() ? 1 : blob.size();
        uint8_t *buf = static_cast<uint8_t *>(std::malloc(alloc_size));
        if (!buf) {
            if (out_size) *out_size = 0;
            lazyorm_wrap::set_last_error("Out of memory allocating blob buffer");
            return nullptr;
        }
        if (!blob.empty()) {
            std::memcpy(buf, blob.data(), blob.size());
        }
        return buf;
    });
}

size_t lazyorm_variant_list_size(const lazyorm_variant_t *v) {
    return lazyorm_wrap::guard_val<size_t>(0, [v]() -> size_t {
        if (!v || !v->value.isList()) return 0;
        return v->value.toList().size();
    });
}

lazyorm_variant_t *lazyorm_variant_list_at(const lazyorm_variant_t *v, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([v, index]() -> lazyorm_variant_t * {
        if (!v) {
            lazyorm_wrap::set_last_error("Null variant handle");
            return nullptr;
        }
        if (!v->value.isList()) {
            lazyorm_wrap::set_last_error("Variant is not a list");
            return nullptr;
        }
        const auto list = v->value.toList();
        if (index >= list.size()) {
            lazyorm_wrap::set_last_error("List index out of range");
            return nullptr;
        }
        return new lazyorm_variant{list.at(index)};
    });
}

bool lazyorm_variant_contains(const lazyorm_variant_t *v, const char *substr) {
    return lazyorm_wrap::guard_val<bool>(false, [v, substr]() {
        if (!v || !substr) return false;
        return v->value.contains(std::string(substr));
    });
}

bool lazyorm_variant_contains_n(const lazyorm_variant_t *v, const char *substr, size_t length) {
    return lazyorm_wrap::guard_val<bool>(false, [v, substr, length]() {
        if (!v) return false;
        if (!substr) {
            if (length == 0) return v->value.contains(std::string());
            lazyorm_wrap::set_last_error("Null substring pointer with non-zero length");
            return false;
        }
        return v->value.contains(std::string(substr, length));
    });
}

bool lazyorm_variant_starts_with(const lazyorm_variant_t *v, const char *prefix, bool case_sensitive) {
    return lazyorm_wrap::guard_val<bool>(false, [v, prefix, case_sensitive]() {
        if (!v || !prefix) return false;
        return v->value.startsWith(std::string(prefix), case_sensitive);
    });
}

bool lazyorm_variant_starts_with_n(const lazyorm_variant_t *v, const char *prefix, size_t length, bool case_sensitive) {
    return lazyorm_wrap::guard_val<bool>(false, [v, prefix, length, case_sensitive]() {
        if (!v) return false;
        if (!prefix) {
            if (length == 0) return v->value.startsWith(std::string(), case_sensitive);
            lazyorm_wrap::set_last_error("Null prefix pointer with non-zero length");
            return false;
        }
        return v->value.startsWith(std::string(prefix, length), case_sensitive);
    });
}

bool lazyorm_variant_equals(const lazyorm_variant_t *a, const lazyorm_variant_t *b) {
    return lazyorm_wrap::guard_val<bool>(false, [a, b]() {
        if (a == b) return true;
        if (!a || !b) return false;
        return static_cast<const LazyOrm::DbVariant::Base &>(a->value) ==
               static_cast<const LazyOrm::DbVariant::Base &>(b->value);
    });
}

char *lazyorm_variant_as(const char *column_name, const char *alias_name) {
    return lazyorm_wrap::guard_ptr<char>([column_name, alias_name]() -> char * {
        if (!column_name || !alias_name) {
            lazyorm_wrap::set_last_error("Null column or alias name");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(LazyOrm::DbVariant::as(column_name, alias_name));
    });
}

/* =========================================================================
 * DbList (lazyorm_list_t)
 * ========================================================================= */

lazyorm_list_t *lazyorm_list_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_list_t>([]() {
        return new lazyorm_list{};
    });
}

lazyorm_list_t *lazyorm_list_create_from_array(const lazyorm_variant_t *const *items, size_t count) {
    return lazyorm_wrap::guard_ptr<lazyorm_list_t>([items, count]() {
        auto vec = collect_variants(items, count);
        auto list = std::make_unique<lazyorm_list>();
        list->value.setList(std::move(vec));
        return list.release();
    });
}

void lazyorm_list_destroy(lazyorm_list_t *list) {
    lazyorm_wrap::destroy_ptr(list);
}

lazyorm_status_t lazyorm_list_set(lazyorm_list_t *list, const lazyorm_variant_t *const *items, size_t count) {
    return lazyorm_wrap::guard_status([list, items, count]() {
        if (!list) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null list handle");
        if (count > 0 && !items) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null items array");
        list->value.setList(collect_variants(items, count));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_list_append(lazyorm_list_t *list, const lazyorm_variant_t *item) {
    return lazyorm_wrap::guard_status([list, item]() {
        if (!list || !item) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null list or item handle");
        std::vector<LazyOrm::DbVariant> vec;
        if (list->value.isList()) {
            const auto existing = list->value.toList();
            vec.assign(existing.begin(), existing.end());
        }
        vec.push_back(item->value);
        list->value.setList(std::move(vec));
        return LAZYORM_OK;
    });
}

size_t lazyorm_list_size(const lazyorm_list_t *list) {
    return lazyorm_wrap::guard_val<size_t>(0, [list]() -> size_t {
        if (!list || !list->value.isList()) return 0;
        return list->value.toList().size();
    });
}

lazyorm_variant_t *lazyorm_list_at(const lazyorm_list_t *list, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([list, index]() -> lazyorm_variant_t * {
        if (!list) {
            lazyorm_wrap::set_last_error("Null list handle");
            return nullptr;
        }
        const auto inner = list->value.toList();
        if (index >= inner.size()) {
            lazyorm_wrap::set_last_error("List index out of range");
            return nullptr;
        }
        return new lazyorm_variant{inner.at(index)};
    });
}

lazyorm_variant_t *lazyorm_list_to_variant(const lazyorm_list_t *list) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([list]() -> lazyorm_variant_t * {
        if (!list) {
            lazyorm_wrap::set_last_error("Null list handle");
            return nullptr;
        }
        return new lazyorm_variant{list->value};
    });
}

/* =========================================================================
 * Property Map / Row (lazyorm_row_t)
 * ========================================================================= */

lazyorm_row_t *lazyorm_row_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_row_t>([]() {
        return new lazyorm_row{};
    });
}

lazyorm_row_t *lazyorm_row_clone(const lazyorm_row_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_row_t>([src]() -> lazyorm_row_t * {
        if (!src) {
            lazyorm_wrap::set_last_error("Null row handle");
            return nullptr;
        }
        return new lazyorm_row{src->value};
    });
}

void lazyorm_row_destroy(lazyorm_row_t *row) {
    lazyorm_wrap::destroy_ptr(row);
}

lazyorm_status_t lazyorm_row_set(lazyorm_row_t *row, const char *key, const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([row, key, value]() {
        if (!row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null row handle");
        if (!key) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null row key");
        row->value[LazyOrm::DbVariant(std::string(key))] = value ? value->value : LazyOrm::DbVariant{};
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_row_set_variant_key(lazyorm_row_t *row, const lazyorm_variant_t *key, const lazyorm_variant_t *value) {
    return lazyorm_wrap::guard_status([row, key, value]() {
        if (!row || !key) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null row or key handle");
        row->value[key->value] = value ? value->value : LazyOrm::DbVariant{};
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_row_remove(lazyorm_row_t *row, const char *key) {
    return lazyorm_wrap::guard_status([row, key]() {
        if (!row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null row handle");
        if (!key) return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null row key");
        row->value.erase(LazyOrm::DbVariant(std::string(key)));
        return LAZYORM_OK;
    });
}

lazyorm_status_t lazyorm_row_remove_variant_key(lazyorm_row_t *row, const lazyorm_variant_t *key) {
    return lazyorm_wrap::guard_status([row, key]() {
        if (!row || !key) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null row or key handle");
        row->value.erase(key->value);
        return LAZYORM_OK;
    });
}

void lazyorm_row_clear(lazyorm_row_t *row) {
    lazyorm_wrap::guard_void([row]() {
        if (row) row->value.clear();
    });
}

size_t lazyorm_row_size(const lazyorm_row_t *row) {
    return lazyorm_wrap::guard_val<size_t>(0, [row]() -> size_t {
        return row ? row->value.size() : 0;
    });
}

bool lazyorm_row_contains(const lazyorm_row_t *row, const char *key) {
    return lazyorm_wrap::guard_val<bool>(false, [row, key]() {
        if (!row || !key) return false;
        return row->value.find(LazyOrm::DbVariant(std::string(key))) != row->value.end();
    });
}

bool lazyorm_row_contains_variant_key(const lazyorm_row_t *row, const lazyorm_variant_t *key) {
    return lazyorm_wrap::guard_val<bool>(false, [row, key]() {
        if (!row || !key) return false;
        return row->value.find(key->value) != row->value.end();
    });
}

lazyorm_variant_t *lazyorm_row_get(const lazyorm_row_t *row, const char *key) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([row, key]() -> lazyorm_variant_t * {
        if (!row || !key) {
            lazyorm_wrap::set_last_error("Null row or key");
            return nullptr;
        }
        auto it = row->value.find(LazyOrm::DbVariant(std::string(key)));
        if (it == row->value.end()) {
            lazyorm_wrap::set_last_error("Key not found in row");
            return nullptr;
        }
        return new lazyorm_variant{it->second};
    });
}

lazyorm_variant_t *lazyorm_row_get_variant_key(const lazyorm_row_t *row, const lazyorm_variant_t *key) {
    return lazyorm_wrap::guard_ptr<lazyorm_variant_t>([row, key]() -> lazyorm_variant_t * {
        if (!row || !key) {
            lazyorm_wrap::set_last_error("Null row or key handle");
            return nullptr;
        }
        auto it = row->value.find(key->value);
        if (it == row->value.end()) {
            lazyorm_wrap::set_last_error("Variant key not found in row");
            return nullptr;
        }
        return new lazyorm_variant{it->second};
    });
}

lazyorm_status_t lazyorm_row_entry_at(const lazyorm_row_t *row, size_t index,
                                      lazyorm_variant_t **out_key,
                                      lazyorm_variant_t **out_value) {
    if (out_key) *out_key = nullptr;
    if (out_value) *out_value = nullptr;
    return lazyorm_wrap::guard_status([row, index, out_key, out_value]() {
        if (!row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null row handle");
        if (index >= row->value.size()) return lazyorm_wrap::fail_status(LAZYORM_ERR_OUT_OF_RANGE, "Row entry index out of range");
        auto it = row->value.begin();
        std::advance(it, static_cast<std::ptrdiff_t>(index));
        std::unique_ptr<lazyorm_variant> k_guard;
        std::unique_ptr<lazyorm_variant> v_guard;
        if (out_key) k_guard = std::make_unique<lazyorm_variant>(lazyorm_variant{it->first});
        if (out_value) v_guard = std::make_unique<lazyorm_variant>(lazyorm_variant{it->second});
        if (out_key) *out_key = k_guard.release();
        if (out_value) *out_value = v_guard.release();
        return LAZYORM_OK;
    });
}

/* =========================================================================
 * Batch of Rows (lazyorm_batch_t)
 * ========================================================================= */

lazyorm_batch_t *lazyorm_batch_create(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_batch_t>([]() {
        return new lazyorm_batch{};
    });
}

lazyorm_batch_t *lazyorm_batch_clone(const lazyorm_batch_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_batch_t>([src]() -> lazyorm_batch_t * {
        if (!src) {
            lazyorm_wrap::set_last_error("Null batch handle");
            return nullptr;
        }
        return new lazyorm_batch{src->value};
    });
}

void lazyorm_batch_destroy(lazyorm_batch_t *batch) {
    lazyorm_wrap::destroy_ptr(batch);
}

lazyorm_status_t lazyorm_batch_append_row(lazyorm_batch_t *batch, const lazyorm_row_t *row) {
    return lazyorm_wrap::guard_status([batch, row]() {
        if (!batch || !row) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null batch or row handle");
        batch->value.push_back(row->value);
        return LAZYORM_OK;
    });
}

void lazyorm_batch_clear(lazyorm_batch_t *batch) {
    lazyorm_wrap::guard_void([batch]() {
        if (batch) batch->value.clear();
    });
}

size_t lazyorm_batch_size(const lazyorm_batch_t *batch) {
    return lazyorm_wrap::guard_val<size_t>(0, [batch]() -> size_t {
        return batch ? batch->value.size() : 0;
    });
}

lazyorm_row_t *lazyorm_batch_row_at(const lazyorm_batch_t *batch, size_t index) {
    return lazyorm_wrap::guard_ptr<lazyorm_row_t>([batch, index]() -> lazyorm_row_t * {
        if (!batch) {
            lazyorm_wrap::set_last_error("Null batch handle");
            return nullptr;
        }
        if (index >= batch->value.size()) {
            lazyorm_wrap::set_last_error("Batch index out of range");
            return nullptr;
        }
        auto it = batch->value.begin();
        std::advance(it, static_cast<std::ptrdiff_t>(index));
        return new lazyorm_row{*it};
    });
}

} // extern "C"
