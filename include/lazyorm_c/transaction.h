#ifndef LAZYORM_C_TRANSACTION_H
#define LAZYORM_C_TRANSACTION_H

#include "types.h"

LAZYORM_C_EXTERN_BEGIN

/* =========================================================================
 * Transaction, LazyTransaction, TransactionMariadb, TransactionPostgre,
 * TransactionSqlite (lazyorm_transaction_t)
 * ========================================================================= */

LAZYORM_C_API lazyorm_transaction_t *lazyorm_transaction_create(void);
LAZYORM_C_API lazyorm_transaction_t *lazyorm_transaction_create_for_dbms(lazyorm_dbms_type_t dbms);
LAZYORM_C_API lazyorm_transaction_t *lazyorm_transaction_clone(const lazyorm_transaction_t *src);
LAZYORM_C_API lazyorm_transaction_t *lazyorm_transaction_convert(const lazyorm_transaction_t *src, lazyorm_dbms_type_t target_dbms);
LAZYORM_C_API lazyorm_transaction_t *lazyorm_transaction_to_generic(const lazyorm_transaction_t *src);
LAZYORM_C_API lazyorm_status_t lazyorm_transaction_assign(lazyorm_transaction_t *dst, const lazyorm_transaction_t *src);
LAZYORM_C_API void lazyorm_transaction_destroy(lazyorm_transaction_t *tx);

LAZYORM_C_API lazyorm_builder_kind_t lazyorm_transaction_kind(const lazyorm_transaction_t *tx);

LAZYORM_C_API lazyorm_status_t lazyorm_transaction_append(lazyorm_transaction_t *tx, const lazyorm_query_t *query);
LAZYORM_C_API size_t lazyorm_transaction_count(const lazyorm_transaction_t *tx);
LAZYORM_C_API lazyorm_query_t *lazyorm_transaction_query_at(const lazyorm_transaction_t *tx, size_t index);

/* SQL Rendering
 * Note: lazyorm_transaction_to_sql, lazyorm_transaction_to_sql_without_beginning,
 * and lazyorm_transaction_to_sql_trimmed require a concrete DBMS transaction;
 * on LAZYORM_KIND_GENERIC or on child query failure they return NULL and set
 * lazyorm_last_error(). Use *_for_dbms for generic transactions.
 */
LAZYORM_C_API char *lazyorm_transaction_to_sql(const lazyorm_transaction_t *tx);
LAZYORM_C_API char *lazyorm_transaction_to_sql_for_dbms(const lazyorm_transaction_t *tx, lazyorm_dbms_type_t dbms);
LAZYORM_C_API char *lazyorm_transaction_to_sql_without_beginning(const lazyorm_transaction_t *tx);
LAZYORM_C_API char *lazyorm_transaction_to_sql_without_beginning_for_dbms(const lazyorm_transaction_t *tx, lazyorm_dbms_type_t dbms);
LAZYORM_C_API char *lazyorm_transaction_to_sql_trimmed(lazyorm_transaction_t *tx);
LAZYORM_C_API char *lazyorm_transaction_to_sql_trimmed_for_dbms(const lazyorm_transaction_t *tx, lazyorm_dbms_type_t dbms);

LAZYORM_C_EXTERN_END

#endif /* LAZYORM_C_TRANSACTION_H */
