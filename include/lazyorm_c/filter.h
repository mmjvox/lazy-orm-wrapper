#ifndef LAZYORM_C_FILTER_H
#define LAZYORM_C_FILTER_H

#include "types.h"

LAZYORM_C_EXTERN_BEGIN

/* =========================================================================
 * WhereFilter & WhereFilterPostgre (lazyorm_where_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_where_t *lazyorm_where_create(void);
LAZYORM_C_API lazyorm_where_t *lazyorm_where_create_raw(const char *sql_fragment);
LAZYORM_C_API lazyorm_where_t *lazyorm_where_create_variant(const lazyorm_variant_t *variant);
LAZYORM_C_API lazyorm_where_t *lazyorm_where_create_tokens(const lazyorm_variant_t *const *tokens, size_t count);
LAZYORM_C_API lazyorm_where_t *lazyorm_where_create_nested(const lazyorm_where_t *const *filters, size_t count);
LAZYORM_C_API lazyorm_where_t *lazyorm_where_clone(const lazyorm_where_t *src);
LAZYORM_C_API void lazyorm_where_destroy(lazyorm_where_t *wf);

LAZYORM_C_API lazyorm_status_t lazyorm_where_append_tokens(lazyorm_where_t *wf, const lazyorm_variant_t *const *tokens, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_where_append_nested(lazyorm_where_t *wf, const lazyorm_where_t *const *filters, size_t count);
/** Appends `other` as a nested condition to `wf` (matching WhereFilter::operator=). */
LAZYORM_C_API lazyorm_status_t lazyorm_where_append_filter(lazyorm_where_t *wf, const lazyorm_where_t *other);
LAZYORM_C_API lazyorm_status_t lazyorm_where_set_nested(lazyorm_where_t *wf, const lazyorm_where_t *const *filters, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_where_clear(lazyorm_where_t *wf);

LAZYORM_C_API bool lazyorm_where_is_empty(const lazyorm_where_t *wf);
LAZYORM_C_API bool lazyorm_where_equals(const lazyorm_where_t *a, const lazyorm_where_t *b);
LAZYORM_C_API char *lazyorm_where_to_string(const lazyorm_where_t *wf);
LAZYORM_C_API char *lazyorm_where_to_postgre_string(const lazyorm_where_t *wf);

LAZYORM_C_API size_t lazyorm_where_nested_count(const lazyorm_where_t *wf);
LAZYORM_C_API lazyorm_where_t *lazyorm_where_nested_at(const lazyorm_where_t *wf, size_t index);
LAZYORM_C_API size_t lazyorm_where_token_group_count(const lazyorm_where_t *wf);
LAZYORM_C_API size_t lazyorm_where_token_group_size(const lazyorm_where_t *wf, size_t group_index);
LAZYORM_C_API lazyorm_variant_t *lazyorm_where_token_at(const lazyorm_where_t *wf, size_t group_index, size_t token_index);

/* =========================================================================
 * HavingFilter (lazyorm_having_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_having_t *lazyorm_having_create(void);
LAZYORM_C_API lazyorm_having_t *lazyorm_having_create_raw(const char *sql_fragment);
LAZYORM_C_API lazyorm_having_t *lazyorm_having_create_variant(const lazyorm_variant_t *variant);
LAZYORM_C_API lazyorm_having_t *lazyorm_having_create_tokens(const lazyorm_variant_t *const *tokens, size_t count);
LAZYORM_C_API lazyorm_having_t *lazyorm_having_create_nested(const lazyorm_having_t *const *filters, size_t count);
LAZYORM_C_API lazyorm_having_t *lazyorm_having_from_where(const lazyorm_where_t *wf);
LAZYORM_C_API lazyorm_where_t *lazyorm_having_to_where(const lazyorm_having_t *hf);
LAZYORM_C_API lazyorm_having_t *lazyorm_having_clone(const lazyorm_having_t *src);
LAZYORM_C_API void lazyorm_having_destroy(lazyorm_having_t *hf);

LAZYORM_C_API lazyorm_status_t lazyorm_having_append_tokens(lazyorm_having_t *hf, const lazyorm_variant_t *const *tokens, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_having_append_nested(lazyorm_having_t *hf, const lazyorm_having_t *const *filters, size_t count);
/** Appends `other` as a nested condition to `hf`. */
LAZYORM_C_API lazyorm_status_t lazyorm_having_append_filter(lazyorm_having_t *hf, const lazyorm_having_t *other);
LAZYORM_C_API lazyorm_status_t lazyorm_having_set_nested(lazyorm_having_t *hf, const lazyorm_having_t *const *filters, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_having_clear(lazyorm_having_t *hf);

LAZYORM_C_API bool lazyorm_having_is_empty(const lazyorm_having_t *hf);
LAZYORM_C_API bool lazyorm_having_equals(const lazyorm_having_t *a, const lazyorm_having_t *b);
LAZYORM_C_API char *lazyorm_having_to_string(const lazyorm_having_t *hf);

/* =========================================================================
 * FilteringAbstractLazy & Dialect Filters (lazyorm_filter_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_filter_t *lazyorm_filter_create(void);
LAZYORM_C_API lazyorm_filter_t *lazyorm_filter_create_for_dbms(lazyorm_dbms_type_t dbms);
LAZYORM_C_API lazyorm_filter_t *lazyorm_filter_convert(const lazyorm_filter_t *src, lazyorm_dbms_type_t dbms);
LAZYORM_C_API lazyorm_filter_t *lazyorm_filter_to_generic(const lazyorm_filter_t *src);
LAZYORM_C_API lazyorm_filter_t *lazyorm_filter_clone(const lazyorm_filter_t *src);
LAZYORM_C_API lazyorm_status_t lazyorm_filter_assign(lazyorm_filter_t *dst, const lazyorm_filter_t *src);
LAZYORM_C_API void lazyorm_filter_destroy(lazyorm_filter_t *filter);

LAZYORM_C_API lazyorm_builder_kind_t lazyorm_filter_kind(const lazyorm_filter_t *filter);
LAZYORM_C_API lazyorm_filter_type_t lazyorm_filter_reserved(const lazyorm_filter_t *filter);

LAZYORM_C_API lazyorm_status_t lazyorm_filter_set_clause(lazyorm_filter_t *filter,
                                                         lazyorm_filter_type_t clause,
                                                         const lazyorm_variant_t *const *values,
                                                         size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_filter_set_scalar(lazyorm_filter_t *filter,
                                                         lazyorm_filter_type_t clause,
                                                         const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_status_t lazyorm_filter_clear_clause(lazyorm_filter_t *filter,
                                                           lazyorm_filter_type_t clause);
LAZYORM_C_API lazyorm_status_t lazyorm_filter_append(lazyorm_filter_t *filter,
                                                     lazyorm_filter_type_t clause,
                                                     const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_status_t lazyorm_filter_set_tagged(lazyorm_filter_t *filter,
                                                         const lazyorm_variant_t *const *values,
                                                         size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_filter_reserve(lazyorm_filter_t *filter,
                                                      lazyorm_filter_type_t clause);
LAZYORM_C_API lazyorm_status_t lazyorm_filter_set_for_reserved(lazyorm_filter_t *filter,
                                                               const lazyorm_variant_t *const *values,
                                                               size_t count);

LAZYORM_C_API lazyorm_status_t lazyorm_filter_set_desc(lazyorm_filter_t *filter, bool desc);
LAZYORM_C_API lazyorm_status_t lazyorm_filter_set_asc(lazyorm_filter_t *filter, bool asc);

LAZYORM_C_API char *lazyorm_filter_orderby_string(const lazyorm_filter_t *filter);
LAZYORM_C_API char *lazyorm_filter_limit_string(const lazyorm_filter_t *filter);
LAZYORM_C_API char *lazyorm_filter_group_string(const lazyorm_filter_t *filter);
LAZYORM_C_API char *lazyorm_filter_conditions_string(lazyorm_filter_t *filter);

LAZYORM_C_API size_t lazyorm_filter_limit_count(const lazyorm_filter_t *filter);
LAZYORM_C_API lazyorm_variant_t *lazyorm_filter_limit_at(const lazyorm_filter_t *filter, size_t index);
LAZYORM_C_API size_t lazyorm_filter_order_count(const lazyorm_filter_t *filter);
LAZYORM_C_API lazyorm_variant_t *lazyorm_filter_order_at(const lazyorm_filter_t *filter, size_t index);
LAZYORM_C_API size_t lazyorm_filter_group_count(const lazyorm_filter_t *filter);
LAZYORM_C_API lazyorm_variant_t *lazyorm_filter_group_at(const lazyorm_filter_t *filter, size_t index);

LAZYORM_C_EXTERN_END

#endif /* LAZYORM_C_FILTER_H */
