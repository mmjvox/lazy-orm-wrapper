#ifndef LAZYORM_C_JOIN_H
#define LAZYORM_C_JOIN_H

#include "types.h"

LAZYORM_C_EXTERN_BEGIN

/* =========================================================================
 * JoinAbstract & JoinMariadb (lazyorm_join_t)
 * Note: lazy-orm-cpp currently provides JoinMariadb as the concrete join
 * implementation. lazyorm_join_create_for_dbms(LAZYORM_DBMS_MARIADB) or
 * lazyorm_join_create_mariadb() creates a JoinMariadb instance; other DBMS
 * types return NULL and set LAZYORM_ERR_UNSUPPORTED.
 * ========================================================================= */

LAZYORM_C_API lazyorm_join_t *lazyorm_join_create_mariadb(void);
LAZYORM_C_API lazyorm_join_t *lazyorm_join_create_for_dbms(lazyorm_dbms_type_t dbms);
LAZYORM_C_API lazyorm_join_t *lazyorm_join_clone(const lazyorm_join_t *src);
LAZYORM_C_API lazyorm_status_t lazyorm_join_assign(lazyorm_join_t *dst, const lazyorm_join_t *src);
LAZYORM_C_API void lazyorm_join_destroy(lazyorm_join_t *join);

LAZYORM_C_API lazyorm_status_t lazyorm_join_set_primary(lazyorm_join_t *join, const lazyorm_query_t *primary);
LAZYORM_C_API lazyorm_query_t *lazyorm_join_primary(const lazyorm_join_t *join);

LAZYORM_C_API lazyorm_status_t lazyorm_join_add(lazyorm_join_t *join,
                                                lazyorm_join_role_t role,
                                                const lazyorm_query_t *joined_query,
                                                const char *joined_column,
                                                const char *primary_column);
LAZYORM_C_API size_t lazyorm_join_count(const lazyorm_join_t *join);
LAZYORM_C_API lazyorm_status_t lazyorm_join_entry_at(const lazyorm_join_t *join,
                                                     size_t index,
                                                     lazyorm_join_role_t *out_role,
                                                     lazyorm_query_t **out_joined_query,
                                                     char **out_joined_column,
                                                     char **out_primary_column);
LAZYORM_C_API void lazyorm_join_clear(lazyorm_join_t *join);

LAZYORM_C_API char *lazyorm_join_to_sql(const lazyorm_join_t *join);
LAZYORM_C_API char *lazyorm_join_to_sql_trimmed(const lazyorm_join_t *join);
LAZYORM_C_API char *lazyorm_join_properties_to_joined_string(const lazyorm_join_t *join, const lazyorm_query_t *query);
LAZYORM_C_API char *lazyorm_join_joined_to_string(const lazyorm_join_t *join, size_t index);
LAZYORM_C_API char *lazyorm_join_format_joined(const lazyorm_join_t *join,
                                               lazyorm_join_role_t role,
                                               const lazyorm_query_t *joined_query,
                                               const char *joined_column,
                                               const char *primary_column);

LAZYORM_C_EXTERN_END

#endif /* LAZYORM_C_JOIN_H */
