#include <lazyorm_c/lazyorm_c.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void assert_str_contains(const char *haystack, const char *needle) {
    assert(haystack != NULL);
    assert(strstr(haystack, needle) != NULL);
}

int main(void) {
    /* Core & Versioning */
    const char *wver = lazyorm_wrapper_version();
    const char *lver = lazyorm_library_version();
    assert(wver != NULL && strlen(wver) > 0);
    assert(lver != NULL && strlen(lver) > 0);

    /* Error handling on NULL */
    lazyorm_clear_error();
    assert(strlen(lazyorm_last_error()) == 0);
    assert(lazyorm_query_set_table_name(NULL, "users") == LAZYORM_ERR_NULL_HANDLE);
    assert(lazyorm_query_to_sql(NULL) == NULL);
    assert(strlen(lazyorm_last_error()) > 0);
    lazyorm_clear_error();
    assert(strlen(lazyorm_last_error()) == 0);

    /* Variant & List */
    lazyorm_variant_t *v_str = lazyorm_variant_create_string("Alice");
    lazyorm_variant_t *v_int = lazyorm_variant_create_i64(42);
    lazyorm_variant_t *v_bool = lazyorm_variant_create_bool(true);
    lazyorm_variant_t *v_null = lazyorm_variant_create_null();
    assert(lazyorm_variant_kind(v_str) == LAZYORM_VARIANT_STRING);
    assert(lazyorm_variant_kind(v_int) == LAZYORM_VARIANT_INT);
    assert(lazyorm_variant_kind(v_bool) == LAZYORM_VARIANT_BOOL);
    assert(lazyorm_variant_is_null(v_null));
    assert(lazyorm_variant_to_i64(v_int) == 42);
    assert(lazyorm_variant_to_bool(v_bool) == true);

    char *s = lazyorm_variant_to_string(v_str);
    assert(strcmp(s, "Alice") == 0);
    lazyorm_string_free(s);

    /* Generic LazyOrm + conversion to all 3 concrete backends */
    lazyorm_query_t *generic = lazyorm_query_create();
    assert(lazyorm_query_kind(generic) == LAZYORM_KIND_GENERIC);
    assert(lazyorm_query_set_query_type(generic, LAZYORM_QUERY_SELECT) == LAZYORM_OK);
    assert(lazyorm_query_set_table_name(generic, "users") == LAZYORM_OK);
    assert(lazyorm_query_add_property_key(generic, "id") == LAZYORM_OK);
    assert(lazyorm_query_add_property_key(generic, "name") == LAZYORM_OK);

    lazyorm_variant_t *col = lazyorm_variant_create_string("active");
    lazyorm_variant_t *eq = lazyorm_variant_create_string("=");
    const lazyorm_variant_t *where_toks[3] = { col, eq, v_bool };
    lazyorm_where_t *wf = lazyorm_where_create_tokens(where_toks, 3);
    assert(lazyorm_query_set_where(generic, wf) == LAZYORM_OK);

    lazyorm_variant_t *limit_val = lazyorm_variant_create_i64(10);
    assert(lazyorm_query_append_filter(generic, LAZYORM_FILTER_LIMIT, limit_val) == LAZYORM_OK);

    /* Generic queryString() returns empty; queryString(DBMS) renders per backend */
    char *empty_sql = lazyorm_query_to_sql(generic);
    assert(empty_sql != NULL && strlen(empty_sql) == 0);
    lazyorm_string_free(empty_sql);

    char *pg_sql = lazyorm_query_to_sql_for_dbms(generic, LAZYORM_DBMS_POSTGRES);
    char *maria_sql = lazyorm_query_to_sql_for_dbms(generic, LAZYORM_DBMS_MARIADB);
    char *sqlite_sql = lazyorm_query_to_sql_for_dbms(generic, LAZYORM_DBMS_SQLITE3);
    assert_str_contains(pg_sql, "\"id\"");
    assert_str_contains(pg_sql, "users");
    assert_str_contains(maria_sql, "`id`");
    assert_str_contains(maria_sql, "users");
    assert_str_contains(sqlite_sql, "`id`");
    assert_str_contains(sqlite_sql, "users");
    lazyorm_string_free(pg_sql);
    lazyorm_string_free(maria_sql);
    lazyorm_string_free(sqlite_sql);

    /* Convert generic -> concrete backend */
    lazyorm_query_t *pg_q = lazyorm_query_convert(generic, LAZYORM_DBMS_POSTGRES);
    assert(lazyorm_query_kind(pg_q) == LAZYORM_KIND_POSTGRES);
    lazyorm_parameterized_query_t *pq = lazyorm_query_build_parameterized(pg_q);
    assert(pq != NULL);
    assert_str_contains(lazyorm_parameterized_query_sql(pq), "$1");
    assert(lazyorm_parameterized_query_param_count(pq) == 2);
    lazyorm_parameterized_query_destroy(pq);

    /* Transaction */
    lazyorm_transaction_t *tx = lazyorm_transaction_create_for_dbms(LAZYORM_DBMS_SQLITE3);
    assert(lazyorm_transaction_append(tx, generic) == LAZYORM_OK);
    char *tx_sql = lazyorm_transaction_to_sql(tx);
    assert_str_contains(tx_sql, "BEGIN TRANSACTION;");
    assert_str_contains(tx_sql, "COMMIT;");
    lazyorm_string_free(tx_sql);
    lazyorm_transaction_destroy(tx);

    /* Result & ResultRow */
    lazyorm_result_t *res = lazyorm_result_create();
    const char *cols[2] = { "id", "name" };
    assert(lazyorm_result_set_column_names(res, cols, 2) == LAZYORM_OK);
    assert(lazyorm_result_set_query_state(res, LAZYORM_STATE_SUCCESS) == LAZYORM_OK);
    lazyorm_result_row_t *rrow = lazyorm_result_row_create();
    assert(lazyorm_result_row_insert(rrow, "id", v_int) == LAZYORM_OK);
    assert(lazyorm_result_row_insert(rrow, "name", v_str) == LAZYORM_OK);
    assert(lazyorm_result_push_row(res, rrow) == LAZYORM_OK);
    assert(lazyorm_result_row_count(res) == 1);
    lazyorm_result_row_t *fetched = lazyorm_result_row_at(res, 0);
    lazyorm_variant_t *cell = lazyorm_result_row_value_by_name(fetched, "name", NULL);
    char *cell_s = lazyorm_variant_to_string(cell);
    assert(strcmp(cell_s, "Alice") == 0);
    lazyorm_string_free(cell_s);
    lazyorm_variant_destroy(cell);
    lazyorm_result_row_destroy(fetched);
    lazyorm_result_row_destroy(rrow);
    lazyorm_result_destroy(res);

    /* Cleanup */
    lazyorm_query_destroy(pg_q);
    lazyorm_query_destroy(generic);
    lazyorm_where_destroy(wf);
    lazyorm_variant_destroy(limit_val);
    lazyorm_variant_destroy(col);
    lazyorm_variant_destroy(eq);
    lazyorm_variant_destroy(v_str);
    lazyorm_variant_destroy(v_int);
    lazyorm_variant_destroy(v_bool);
    lazyorm_variant_destroy(v_null);

    printf("test_c_consumer passed!\n");
    return 0;
}
