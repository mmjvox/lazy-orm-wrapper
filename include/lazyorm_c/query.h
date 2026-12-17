#ifndef LAZYORM_C_QUERY_H
#define LAZYORM_C_QUERY_H

#include "types.h"

LAZYORM_C_EXTERN_BEGIN

/* =========================================================================
 * Query Builders: LazyOrm, MariadbLazy, PostgreLazy, SqliteLazy (lazyorm_query_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_query_t *lazyorm_query_create(void);
LAZYORM_C_API lazyorm_query_t *lazyorm_query_create_for_dbms(lazyorm_dbms_type_t dbms);
LAZYORM_C_API lazyorm_query_t *lazyorm_query_create_with(lazyorm_dbms_type_t dbms,
                                                         const char *table_name,
                                                         lazyorm_query_type_t query_type);
LAZYORM_C_API lazyorm_query_t *lazyorm_query_clone(const lazyorm_query_t *src);
LAZYORM_C_API lazyorm_query_t *lazyorm_query_convert(const lazyorm_query_t *src, lazyorm_dbms_type_t target_dbms);
LAZYORM_C_API lazyorm_query_t *lazyorm_query_to_generic(const lazyorm_query_t *src);
LAZYORM_C_API lazyorm_status_t lazyorm_query_assign(lazyorm_query_t *dst, const lazyorm_query_t *src);
LAZYORM_C_API void lazyorm_query_destroy(lazyorm_query_t *q);

LAZYORM_C_API lazyorm_builder_kind_t lazyorm_query_kind(const lazyorm_query_t *q);

/* Table & Query Type */
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_table_name(lazyorm_query_t *q, const char *table_name);
LAZYORM_C_API char *lazyorm_query_table_name(const lazyorm_query_t *q);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_query_type(lazyorm_query_t *q, lazyorm_query_type_t query_type);
LAZYORM_C_API lazyorm_query_type_t lazyorm_query_type(const lazyorm_query_t *q);

/* Properties & Batch Properties */
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_property(lazyorm_query_t *q, const char *key, const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_property_variant(lazyorm_query_t *q, const lazyorm_variant_t *key, const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_status_t lazyorm_query_subscript_set_property(lazyorm_query_t *q, const char *key, const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_variant_t *lazyorm_query_subscript_get_property(lazyorm_query_t *q, const char *key);
LAZYORM_C_API lazyorm_status_t lazyorm_query_add_property_key(lazyorm_query_t *q, const char *key);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_property_keys(lazyorm_query_t *q, const char *const *keys, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_properties_row(lazyorm_query_t *q, const lazyorm_row_t *row);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_batch_properties(lazyorm_query_t *q, const lazyorm_batch_t *batch);
LAZYORM_C_API lazyorm_row_t *lazyorm_query_properties(const lazyorm_query_t *q);
LAZYORM_C_API lazyorm_batch_t *lazyorm_query_batch_properties(const lazyorm_query_t *q);

/* Keys, Counts, Distinct */
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_primary_key(lazyorm_query_t *q, const char *primary_key);
LAZYORM_C_API char *lazyorm_query_primary_key(const lazyorm_query_t *q);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_unique_keys(lazyorm_query_t *q, const char *const *keys, size_t count);
LAZYORM_C_API char **lazyorm_query_unique_keys(const lazyorm_query_t *q, size_t *out_count);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_count_props(lazyorm_query_t *q, const lazyorm_variant_t *const *props, size_t count);
LAZYORM_C_API lazyorm_list_t *lazyorm_query_count_props(const lazyorm_query_t *q);
LAZYORM_C_API lazyorm_status_t lazyorm_query_enable_distinct_select(lazyorm_query_t *q, bool distinct);

/* WHERE & HAVING */
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_where(lazyorm_query_t *q, const lazyorm_where_t *wf);
LAZYORM_C_API lazyorm_status_t lazyorm_query_append_where(lazyorm_query_t *q, const lazyorm_where_t *wf);
LAZYORM_C_API lazyorm_status_t lazyorm_query_replace_where(lazyorm_query_t *q, const lazyorm_where_t *wf);
LAZYORM_C_API lazyorm_where_t *lazyorm_query_where(const lazyorm_query_t *q);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_having(lazyorm_query_t *q, const lazyorm_having_t *hf);
LAZYORM_C_API lazyorm_status_t lazyorm_query_append_having(lazyorm_query_t *q, const lazyorm_having_t *hf);
LAZYORM_C_API lazyorm_status_t lazyorm_query_replace_having(lazyorm_query_t *q, const lazyorm_having_t *hf);
LAZYORM_C_API lazyorm_having_t *lazyorm_query_having(const lazyorm_query_t *q);

/* Filters (ORDER BY, GROUP BY, LIMIT) */
LAZYORM_C_API lazyorm_status_t lazyorm_query_reserve_filter(lazyorm_query_t *q, lazyorm_filter_type_t filter_type);
LAZYORM_C_API lazyorm_status_t lazyorm_query_append_filter(lazyorm_query_t *q, lazyorm_filter_type_t filter_type, const lazyorm_variant_t *value);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_filter_clause(lazyorm_query_t *q, lazyorm_filter_type_t filter_type, const lazyorm_variant_t *const *values, size_t count);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_filter(lazyorm_query_t *q, const lazyorm_filter_t *filter);
LAZYORM_C_API lazyorm_filter_t *lazyorm_query_get_filter(const lazyorm_query_t *q);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_order_desc(lazyorm_query_t *q, bool desc);
LAZYORM_C_API lazyorm_status_t lazyorm_query_set_order_asc(lazyorm_query_t *q, bool asc);

/* SQL Rendering
 * Note: lazyorm_query_to_sql, lazyorm_query_to_sql_trimmed, and
 * lazyorm_query_build_parameterized require a concrete DBMS builder; on a
 * generic query (LAZYORM_KIND_GENERIC) or when SQL generation fails (empty SQL),
 * they return NULL and set lazyorm_last_error(). Use *_for_dbms for generic queries.
 * Returned char* must be freed with lazyorm_string_free().
 */
LAZYORM_C_API char *lazyorm_query_to_sql(const lazyorm_query_t *q);
LAZYORM_C_API char *lazyorm_query_to_sql_for_dbms(const lazyorm_query_t *q, lazyorm_dbms_type_t dbms);
LAZYORM_C_API char *lazyorm_query_to_sql_trimmed(const lazyorm_query_t *q);
LAZYORM_C_API char *lazyorm_query_to_sql_trimmed_for_dbms(const lazyorm_query_t *q, lazyorm_dbms_type_t dbms);
LAZYORM_C_API char *lazyorm_trim_consecutive_spaces(const char *sql);

/* Parameterized Query Generation */
LAZYORM_C_API lazyorm_parameterized_query_t *lazyorm_query_build_parameterized(const lazyorm_query_t *q);
LAZYORM_C_API lazyorm_parameterized_query_t *lazyorm_query_build_parameterized_for_dbms(const lazyorm_query_t *q, lazyorm_dbms_type_t dbms);

/* =========================================================================
 * ParameterizedQuery (lazyorm_parameterized_query_t)
 * ========================================================================= */

LAZYORM_C_API void lazyorm_parameterized_query_destroy(lazyorm_parameterized_query_t *pq);
LAZYORM_C_API const char *lazyorm_parameterized_query_sql(const lazyorm_parameterized_query_t *pq);
LAZYORM_C_API size_t lazyorm_parameterized_query_param_count(const lazyorm_parameterized_query_t *pq);
LAZYORM_C_API lazyorm_variant_t *lazyorm_parameterized_query_param_at(const lazyorm_parameterized_query_t *pq, size_t index);

/* =========================================================================
 * RawQuery Helper (LazyOrm::RawQuery)
 * ========================================================================= */

LAZYORM_C_API lazyorm_raw_scan_result_t *lazyorm_raw_scan(const char *sql, lazyorm_dbms_type_t dialect);
LAZYORM_C_API void lazyorm_raw_scan_result_destroy(lazyorm_raw_scan_result_t *scan);
LAZYORM_C_API bool lazyorm_raw_scan_result_is_valid(const lazyorm_raw_scan_result_t *scan);
LAZYORM_C_API size_t lazyorm_raw_scan_result_token_count(const lazyorm_raw_scan_result_t *scan);
LAZYORM_C_API bool lazyorm_raw_scan_result_token_at(const lazyorm_raw_scan_result_t *scan, size_t index, lazyorm_raw_token_t *out_token);
LAZYORM_C_API bool lazyorm_raw_numbered_contract_satisfied(const lazyorm_raw_scan_result_t *scan, size_t param_count);
LAZYORM_C_API bool lazyorm_raw_positional_contract_satisfied(const lazyorm_raw_scan_result_t *scan, size_t param_count);

LAZYORM_C_API lazyorm_raw_resolved_list_t *lazyorm_raw_resolve_parameters(const lazyorm_row_t *properties,
                                                                          const char *const *shorthand_keys,
                                                                          size_t shorthand_count);
LAZYORM_C_API void lazyorm_raw_resolved_list_destroy(lazyorm_raw_resolved_list_t *list);
LAZYORM_C_API size_t lazyorm_raw_resolved_list_size(const lazyorm_raw_resolved_list_t *list);
LAZYORM_C_API lazyorm_variant_t *lazyorm_raw_resolved_value_at(const lazyorm_raw_resolved_list_t *list, size_t index);
LAZYORM_C_API bool lazyorm_raw_resolved_from_shorthand_at(const lazyorm_raw_resolved_list_t *list, size_t index);
LAZYORM_C_API char *lazyorm_raw_render_parameter(const lazyorm_raw_resolved_list_t *list, size_t index);

LAZYORM_C_EXTERN_END

#endif /* LAZYORM_C_QUERY_H */
