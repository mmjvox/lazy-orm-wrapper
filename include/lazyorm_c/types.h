#ifndef LAZYORM_C_TYPES_H
#define LAZYORM_C_TYPES_H

#include "export.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

LAZYORM_C_EXTERN_BEGIN

/* Opaque handle types */
typedef struct lazyorm_variant lazyorm_variant_t;
typedef struct lazyorm_list lazyorm_list_t;
typedef struct lazyorm_row lazyorm_row_t;
typedef struct lazyorm_batch lazyorm_batch_t;
typedef struct lazyorm_result_row lazyorm_result_row_t;
typedef struct lazyorm_result lazyorm_result_t;
typedef struct lazyorm_where lazyorm_where_t;
typedef struct lazyorm_having lazyorm_having_t;
typedef struct lazyorm_filter lazyorm_filter_t;
typedef struct lazyorm_query lazyorm_query_t;
typedef struct lazyorm_parameterized_query lazyorm_parameterized_query_t;
typedef struct lazyorm_join lazyorm_join_t;
typedef struct lazyorm_transaction lazyorm_transaction_t;
typedef struct lazyorm_raw_scan_result lazyorm_raw_scan_result_t;
typedef struct lazyorm_raw_resolved_list lazyorm_raw_resolved_list_t;

typedef enum lazyorm_status {
    LAZYORM_OK = 0,
    LAZYORM_ERR_NULL_HANDLE = 1,
    LAZYORM_ERR_INVALID_ARG = 2,
    LAZYORM_ERR_TYPE_MISMATCH = 3,
    LAZYORM_ERR_OUT_OF_RANGE = 4,
    LAZYORM_ERR_UNSUPPORTED = 5,
    LAZYORM_ERR_EXCEPTION = 6
} lazyorm_status_t;

typedef enum lazyorm_dbms_type {
    LAZYORM_DBMS_POSTGRES = 0,
    LAZYORM_DBMS_MARIADB = 1,
    LAZYORM_DBMS_SQLITE3 = 2
} lazyorm_dbms_type_t;

typedef enum lazyorm_builder_kind {
    LAZYORM_KIND_GENERIC = 0,
    LAZYORM_KIND_POSTGRES = 1,
    LAZYORM_KIND_MARIADB = 2,
    LAZYORM_KIND_SQLITE3 = 3
} lazyorm_builder_kind_t;

typedef enum lazyorm_query_type {
    LAZYORM_QUERY_UNDEFINED = -1,
    LAZYORM_QUERY_INIT = 0,
    LAZYORM_QUERY_INSERT = 10,
    LAZYORM_QUERY_SELECT = 11,
    LAZYORM_QUERY_UPDATE = 12,
    LAZYORM_QUERY_DELETE = 13,
    LAZYORM_QUERY_INSERT_UPDATE = 14,
    LAZYORM_QUERY_BULK_INSERT = 15,
    LAZYORM_QUERY_INSERT_IGNORE = 16,
    LAZYORM_QUERY_BULK_UPDATE = 17,
    LAZYORM_QUERY_SELECT_DISTINCT = 18,
    LAZYORM_QUERY_CONTAINS = 19,
    LAZYORM_QUERY_COUNT = 20,
    LAZYORM_QUERY_RAW_QUERY = 21
} lazyorm_query_type_t;

typedef enum lazyorm_filter_type {
    LAZYORM_FILTER_NONE = -10,
    LAZYORM_FILTER_ORDERBY = 1,
    LAZYORM_FILTER_ORDERBY_DESC = 2,
    LAZYORM_FILTER_ORDERBY_ASC = 3,
    LAZYORM_FILTER_LIMIT = 4,
    LAZYORM_FILTER_GROUPBY = 5
} lazyorm_filter_type_t;

typedef enum lazyorm_where_op {
    LAZYORM_WHERE_NONE = -10,
    LAZYORM_WHERE_WHERE = 0,
    LAZYORM_WHERE_AND = 1,
    LAZYORM_WHERE_OR = 2,
    LAZYORM_WHERE_NOT = 3
} lazyorm_where_op_t;

typedef enum lazyorm_having_op {
    LAZYORM_HAVING_NONE = -10,
    LAZYORM_HAVING_HAVING = 0,
    LAZYORM_HAVING_AND = 1,
    LAZYORM_HAVING_OR = 2,
    LAZYORM_HAVING_NOT = 3
} lazyorm_having_op_t;

typedef enum lazyorm_join_role {
    LAZYORM_JOIN_LEFT = 0,
    LAZYORM_JOIN_RIGHT = 1,
    LAZYORM_JOIN_INNER = 2,
    LAZYORM_JOIN_FULL = 3,
    LAZYORM_JOIN_CROSS = 4
} lazyorm_join_role_t;

typedef enum lazyorm_query_state {
    LAZYORM_STATE_UNDEFINED = 0,
    LAZYORM_STATE_SUCCESS = 1,
    LAZYORM_STATE_FAILED = 2,
    LAZYORM_STATE_EXECUTING = 3,
    LAZYORM_STATE_NO_RESULT = 4
} lazyorm_query_state_t;

typedef enum lazyorm_variant_kind {
    LAZYORM_VARIANT_NULL = 0,
    LAZYORM_VARIANT_STRING = 1,
    LAZYORM_VARIANT_UINT = 2,
    LAZYORM_VARIANT_INT = 3,
    LAZYORM_VARIANT_DOUBLE = 4,
    LAZYORM_VARIANT_BOOL = 5,
    LAZYORM_VARIANT_BLOB = 6,
    LAZYORM_VARIANT_LIST = 7
} lazyorm_variant_kind_t;

typedef struct lazyorm_raw_token {
    size_t position;
    size_t length;
    bool numbered;
    uint64_t index;
} lazyorm_raw_token_t;

LAZYORM_C_EXTERN_END

#endif /* LAZYORM_C_TYPES_H */
