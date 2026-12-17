#ifndef LAZYORM_C_RESULT_H
#define LAZYORM_C_RESULT_H

#include "types.h"

LAZYORM_C_EXTERN_BEGIN

/* =========================================================================
 * ResultRow (lazyorm_result_row_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_result_row_t *lazyorm_result_row_create(void);
LAZYORM_C_API lazyorm_result_row_t *lazyorm_result_row_clone(const lazyorm_result_row_t *src);
LAZYORM_C_API lazyorm_status_t lazyorm_result_row_assign(lazyorm_result_row_t *dst, const lazyorm_result_row_t *src);
LAZYORM_C_API lazyorm_status_t lazyorm_result_row_swap(lazyorm_result_row_t *a, lazyorm_result_row_t *b);
LAZYORM_C_API void lazyorm_result_row_clear(lazyorm_result_row_t *row);
LAZYORM_C_API void lazyorm_result_row_destroy(lazyorm_result_row_t *row);

LAZYORM_C_API size_t lazyorm_result_row_size(const lazyorm_result_row_t *row);
LAZYORM_C_API lazyorm_status_t lazyorm_result_row_insert(lazyorm_result_row_t *row, const char *key, const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_result_row_value_by_name(const lazyorm_result_row_t *row, const char *key, const lazyorm_variant_t *fallback);
LAZYORM_C_API lazyorm_variant_t *lazyorm_result_row_value_by_index(const lazyorm_result_row_t *row, uint64_t column_index);
LAZYORM_C_API char *lazyorm_result_row_to_string(const lazyorm_result_row_t *row);
LAZYORM_C_API char *lazyorm_result_row_to_indented_string(const lazyorm_result_row_t *row);

/* =========================================================================
 * Result (lazyorm_result_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_result_t *lazyorm_result_create(void);
LAZYORM_C_API lazyorm_result_t *lazyorm_result_clone(const lazyorm_result_t *src);
LAZYORM_C_API lazyorm_status_t lazyorm_result_assign(lazyorm_result_t *dst, const lazyorm_result_t *src);
LAZYORM_C_API lazyorm_status_t lazyorm_result_swap(lazyorm_result_t *a, lazyorm_result_t *b);
LAZYORM_C_API void lazyorm_result_destroy(lazyorm_result_t *res);

LAZYORM_C_API lazyorm_query_state_t lazyorm_result_query_state(const lazyorm_result_t *res);
LAZYORM_C_API lazyorm_status_t lazyorm_result_set_query_state(lazyorm_result_t *res, lazyorm_query_state_t state);

LAZYORM_C_API bool lazyorm_result_has_error(const lazyorm_result_t *res);
LAZYORM_C_API char *lazyorm_result_error_message(const lazyorm_result_t *res);
LAZYORM_C_API lazyorm_status_t lazyorm_result_set_error(lazyorm_result_t *res, const char *message);

LAZYORM_C_API size_t lazyorm_result_affected_rows(const lazyorm_result_t *res);
LAZYORM_C_API lazyorm_status_t lazyorm_result_set_affected_rows(lazyorm_result_t *res, size_t count);

LAZYORM_C_API uint64_t lazyorm_result_insert_id(const lazyorm_result_t *res);
LAZYORM_C_API lazyorm_status_t lazyorm_result_set_insert_id(lazyorm_result_t *res, uint64_t insert_id);

LAZYORM_C_API size_t lazyorm_result_columns_size(const lazyorm_result_t *res);
LAZYORM_C_API char *lazyorm_result_column_name(const lazyorm_result_t *res, size_t index);
LAZYORM_C_API char **lazyorm_result_column_names(const lazyorm_result_t *res, size_t *out_count);
LAZYORM_C_API lazyorm_status_t lazyorm_result_set_column_names(lazyorm_result_t *res, const char *const *names, size_t count);

LAZYORM_C_API size_t lazyorm_result_row_count(const lazyorm_result_t *res);
LAZYORM_C_API lazyorm_result_row_t *lazyorm_result_row_at(const lazyorm_result_t *res, size_t index);
LAZYORM_C_API lazyorm_result_row_t *lazyorm_result_value_at(lazyorm_result_t *res, uint64_t index);
LAZYORM_C_API lazyorm_status_t lazyorm_result_set_row_at(lazyorm_result_t *res, size_t index, const lazyorm_result_row_t *row);
LAZYORM_C_API lazyorm_status_t lazyorm_result_push_row(lazyorm_result_t *res, const lazyorm_result_row_t *row);
LAZYORM_C_API lazyorm_status_t lazyorm_result_insert_row(lazyorm_result_t *res, size_t index, const lazyorm_result_row_t *row);
LAZYORM_C_API lazyorm_status_t lazyorm_result_assign_fill(lazyorm_result_t *res, size_t count, const lazyorm_result_row_t *row);
LAZYORM_C_API void lazyorm_result_clear(lazyorm_result_t *res);
LAZYORM_C_API lazyorm_status_t lazyorm_result_resize(lazyorm_result_t *res, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_result_resize_with(lazyorm_result_t *res, size_t count, const lazyorm_result_row_t *row);

LAZYORM_C_API char *lazyorm_result_to_string(const lazyorm_result_t *res);
LAZYORM_C_API char *lazyorm_result_to_indented_string(const lazyorm_result_t *res);

LAZYORM_C_EXTERN_END

#endif /* LAZYORM_C_RESULT_H */
