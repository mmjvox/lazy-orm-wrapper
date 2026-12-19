#ifndef LAZYORM_C_VARIANT_H
#define LAZYORM_C_VARIANT_H

#include "types.h"

LAZYORM_C_EXTERN_BEGIN

/* =========================================================================
 * DbVariant (lazyorm_variant_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create(void);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_null(void);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_bool(bool value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_i32(int32_t value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_u32(uint32_t value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_i64(int64_t value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_u64(uint64_t value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_float(float value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_double(double value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_string(const char *value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_string_n(const char *value, size_t length);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_blob(const uint8_t *data, size_t size);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_create_list(const lazyorm_variant_t *const *items, size_t count);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_clone(const lazyorm_variant_t *src);
LAZYORM_C_API void lazyorm_variant_destroy(lazyorm_variant_t *v);

/* Mutation */
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_null(lazyorm_variant_t *v);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_bool(lazyorm_variant_t *v, bool value);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_i32(lazyorm_variant_t *v, int32_t value);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_u32(lazyorm_variant_t *v, uint32_t value);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_i64(lazyorm_variant_t *v, int64_t value);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_u64(lazyorm_variant_t *v, uint64_t value);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_float(lazyorm_variant_t *v, float value);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_double(lazyorm_variant_t *v, double value);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_string(lazyorm_variant_t *v, const char *value);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_string_n(lazyorm_variant_t *v, const char *value, size_t length);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_blob(lazyorm_variant_t *v, const uint8_t *data, size_t size);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_list(lazyorm_variant_t *v, const lazyorm_variant_t *const *items, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_set_variant(lazyorm_variant_t *dst, const lazyorm_variant_t *src);

LAZYORM_C_API lazyorm_status_t lazyorm_variant_alter_string_to_best_match(lazyorm_variant_t *v);
LAZYORM_C_API lazyorm_status_t lazyorm_variant_alter_string_to_number(lazyorm_variant_t *v);

/* Inspection & Conversion */
LAZYORM_C_API lazyorm_variant_kind_t lazyorm_variant_kind(const lazyorm_variant_t *v);
LAZYORM_C_API char *lazyorm_variant_type_name(const lazyorm_variant_t *v);
LAZYORM_C_API bool lazyorm_variant_is_null(const lazyorm_variant_t *v);
LAZYORM_C_API bool lazyorm_variant_is_blob(const lazyorm_variant_t *v);
LAZYORM_C_API bool lazyorm_variant_is_list(const lazyorm_variant_t *v);
LAZYORM_C_API bool lazyorm_variant_is_numeric(const lazyorm_variant_t *v);
LAZYORM_C_API bool lazyorm_variant_is_empty(const lazyorm_variant_t *v);
LAZYORM_C_API bool lazyorm_variant_is_update(const lazyorm_variant_t *v);
LAZYORM_C_API size_t lazyorm_variant_length(const lazyorm_variant_t *v);

/** Returns a newly allocated null-terminated string (caller must free with lazyorm_string_free). */
LAZYORM_C_API char *lazyorm_variant_to_string(const lazyorm_variant_t *v);
/** Binary-safe string extraction (preserves embedded NUL bytes). Caller must free with lazyorm_string_free. */
LAZYORM_C_API char *lazyorm_variant_to_string_n(const lazyorm_variant_t *v, size_t *out_length);
LAZYORM_C_API char *lazyorm_variant_to_lower_string(const lazyorm_variant_t *v);
LAZYORM_C_API char *lazyorm_variant_to_lower_string_n(const lazyorm_variant_t *v, size_t *out_length);
LAZYORM_C_API char *lazyorm_variant_to_upper_string(const lazyorm_variant_t *v);
LAZYORM_C_API char *lazyorm_variant_to_upper_string_n(const lazyorm_variant_t *v, size_t *out_length);
LAZYORM_C_API char *lazyorm_variant_trim(const lazyorm_variant_t *v);
LAZYORM_C_API char *lazyorm_variant_trim_n(const lazyorm_variant_t *v, size_t *out_length);
LAZYORM_C_API char *lazyorm_variant_set_quote(const lazyorm_variant_t *v);
LAZYORM_C_API char *lazyorm_variant_set_quote_n(const lazyorm_variant_t *v, size_t *out_length);
LAZYORM_C_API char *lazyorm_variant_set_backtick(const lazyorm_variant_t *v);
LAZYORM_C_API char *lazyorm_variant_set_backtick_n(const lazyorm_variant_t *v, size_t *out_length);
LAZYORM_C_API char *lazyorm_variant_set_double_quote(const lazyorm_variant_t *v);
LAZYORM_C_API char *lazyorm_variant_set_double_quote_n(const lazyorm_variant_t *v, size_t *out_length);
LAZYORM_C_API char *lazyorm_variant_to_clean_string(const lazyorm_variant_t *v);
LAZYORM_C_API char *lazyorm_variant_to_clean_string_n(const lazyorm_variant_t *v, size_t *out_length);

LAZYORM_C_API bool lazyorm_variant_to_bool(const lazyorm_variant_t *v);
LAZYORM_C_API int64_t lazyorm_variant_to_i64(const lazyorm_variant_t *v);
LAZYORM_C_API uint64_t lazyorm_variant_to_u64(const lazyorm_variant_t *v);
LAZYORM_C_API double lazyorm_variant_to_double(const lazyorm_variant_t *v);
LAZYORM_C_API uint8_t *lazyorm_variant_to_blob(const lazyorm_variant_t *v, size_t *out_size);
LAZYORM_C_API size_t lazyorm_variant_list_size(const lazyorm_variant_t *v);
LAZYORM_C_API lazyorm_variant_t *lazyorm_variant_list_at(const lazyorm_variant_t *v, size_t index);

LAZYORM_C_API bool lazyorm_variant_contains(const lazyorm_variant_t *v, const char *substr);
LAZYORM_C_API bool lazyorm_variant_contains_n(const lazyorm_variant_t *v, const char *substr, size_t length);
LAZYORM_C_API bool lazyorm_variant_starts_with(const lazyorm_variant_t *v, const char *prefix, bool case_sensitive);
LAZYORM_C_API bool lazyorm_variant_starts_with_n(const lazyorm_variant_t *v, const char *prefix, size_t length, bool case_sensitive);
LAZYORM_C_API bool lazyorm_variant_equals(const lazyorm_variant_t *a, const lazyorm_variant_t *b);
LAZYORM_C_API char *lazyorm_variant_as(const char *column_name, const char *alias_name);

/* =========================================================================
 * DbList (lazyorm_list_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_list_t *lazyorm_list_create(void);
LAZYORM_C_API lazyorm_list_t *lazyorm_list_create_from_array(const lazyorm_variant_t *const *items, size_t count);
LAZYORM_C_API void lazyorm_list_destroy(lazyorm_list_t *list);
LAZYORM_C_API lazyorm_status_t lazyorm_list_set(lazyorm_list_t *list, const lazyorm_variant_t *const *items, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_list_append(lazyorm_list_t *list, const lazyorm_variant_t *item);
LAZYORM_C_API size_t lazyorm_list_size(const lazyorm_list_t *list);
LAZYORM_C_API lazyorm_variant_t *lazyorm_list_at(const lazyorm_list_t *list, size_t index);
LAZYORM_C_API lazyorm_variant_t *lazyorm_list_to_variant(const lazyorm_list_t *list);

/* =========================================================================
 * Property Map / Row (lazyorm_row_t -> std::map<DbVariant, DbVariant>)
 * ========================================================================= */

LAZYORM_C_API lazyorm_row_t *lazyorm_row_create(void);
LAZYORM_C_API lazyorm_row_t *lazyorm_row_clone(const lazyorm_row_t *src);
LAZYORM_C_API void lazyorm_row_destroy(lazyorm_row_t *row);
LAZYORM_C_API lazyorm_status_t lazyorm_row_set(lazyorm_row_t *row, const char *key, const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_status_t lazyorm_row_set_variant_key(lazyorm_row_t *row, const lazyorm_variant_t *key, const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_status_t lazyorm_row_remove(lazyorm_row_t *row, const char *key);
LAZYORM_C_API lazyorm_status_t lazyorm_row_remove_variant_key(lazyorm_row_t *row, const lazyorm_variant_t *key);
LAZYORM_C_API void lazyorm_row_clear(lazyorm_row_t *row);
LAZYORM_C_API size_t lazyorm_row_size(const lazyorm_row_t *row);
LAZYORM_C_API bool lazyorm_row_contains(const lazyorm_row_t *row, const char *key);
LAZYORM_C_API bool lazyorm_row_contains_variant_key(const lazyorm_row_t *row, const lazyorm_variant_t *key);
LAZYORM_C_API lazyorm_variant_t *lazyorm_row_get(const lazyorm_row_t *row, const char *key);
LAZYORM_C_API lazyorm_variant_t *lazyorm_row_get_variant_key(const lazyorm_row_t *row, const lazyorm_variant_t *key);
LAZYORM_C_API lazyorm_status_t lazyorm_row_entry_at(const lazyorm_row_t *row, size_t index,
                                                    lazyorm_variant_t **out_key,
                                                    lazyorm_variant_t **out_value);

/* =========================================================================
 * Batch of Rows (lazyorm_batch_t -> std::list<std::map<DbVariant, DbVariant>>)
 * ========================================================================= */

LAZYORM_C_API lazyorm_batch_t *lazyorm_batch_create(void);
LAZYORM_C_API lazyorm_batch_t *lazyorm_batch_clone(const lazyorm_batch_t *src);
LAZYORM_C_API void lazyorm_batch_destroy(lazyorm_batch_t *batch);
LAZYORM_C_API lazyorm_status_t lazyorm_batch_append_row(lazyorm_batch_t *batch, const lazyorm_row_t *row);
LAZYORM_C_API void lazyorm_batch_clear(lazyorm_batch_t *batch);
LAZYORM_C_API size_t lazyorm_batch_size(const lazyorm_batch_t *batch);
LAZYORM_C_API lazyorm_row_t *lazyorm_batch_row_at(const lazyorm_batch_t *batch, size_t index);

LAZYORM_C_EXTERN_END

#endif /* LAZYORM_C_VARIANT_H */
