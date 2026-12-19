#include <lazyorm_c/lazyorm_c.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr)                                                                 \
    do {                                                                            \
        if (!(expr)) {                                                              \
            fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #expr); \
            return 1;                                                               \
        }                                                                           \
    } while (0)

static int check_str_contains(const char *haystack, const char *needle) {
    return haystack != NULL && strstr(haystack, needle) != NULL;
}

int main(void) {
    /* 1. Core & Versioning */
    const char *wver = lazyorm_wrapper_version();
    const char *lver = lazyorm_library_version();
    CHECK(wver != NULL && strlen(wver) > 0);
    CHECK(lver != NULL && strlen(lver) > 0);

    /* 2. Error handling on NULL and invalid enums */
    lazyorm_clear_error();
    CHECK(strlen(lazyorm_last_error()) == 0);
    CHECK(lazyorm_query_set_table_name(NULL, "users") == LAZYORM_ERR_NULL_HANDLE);
    CHECK(strlen(lazyorm_last_error()) > 0);
    CHECK(lazyorm_query_to_sql(NULL) == NULL);
    CHECK(strlen(lazyorm_last_error()) > 0);
    CHECK(lazyorm_query_create_for_dbms((lazyorm_dbms_type_t)99) == NULL);
    CHECK(strlen(lazyorm_last_error()) > 0);
    lazyorm_clear_error();
    CHECK(strlen(lazyorm_last_error()) == 0);

    /* 3. Variants & Binary-safe strings */
    lazyorm_variant_t *v_str = lazyorm_variant_create_string("Alice");
    lazyorm_variant_t *v_int = lazyorm_variant_create_i64(42);
    lazyorm_variant_t *v_bool = lazyorm_variant_create_bool(true);
    lazyorm_variant_t *v_null = lazyorm_variant_create_null();
    CHECK(lazyorm_variant_kind(v_str) == LAZYORM_VARIANT_STRING);
    CHECK(lazyorm_variant_kind(v_int) == LAZYORM_VARIANT_INT);
    CHECK(lazyorm_variant_kind(v_bool) == LAZYORM_VARIANT_BOOL);
    CHECK(lazyorm_variant_is_null(v_null));
    CHECK(lazyorm_variant_to_i64(v_int) == 42);
    CHECK(lazyorm_variant_to_bool(v_bool) == true);

    char *s = lazyorm_variant_to_string(v_str);
    CHECK(s != NULL && strcmp(s, "Alice") == 0);
    lazyorm_string_free(s);

    const char bin_str[4] = { 'x', '\0', 'y', 'z' };
    lazyorm_variant_t *v_bin = lazyorm_variant_create_string_n(bin_str, 4);
    size_t bin_len = 0;
    char *bin_out = lazyorm_variant_to_string_n(v_bin, &bin_len);
    CHECK(bin_out != NULL && bin_len == 4 && memcmp(bin_out, bin_str, 4) == 0);
    const char bin_sub[3] = { '\0', 'y', 'z' };
    const char bin_miss[3] = { '\0', 'w', 'z' };
    const char bin_pfx[2] = { 'X', '\0' };
    CHECK(lazyorm_variant_contains_n(v_bin, bin_sub, 3));
    CHECK(!lazyorm_variant_contains_n(v_bin, bin_miss, 3));
    CHECK(lazyorm_variant_starts_with_n(v_bin, bin_str, 2, true));
    CHECK(!lazyorm_variant_starts_with_n(v_bin, bin_pfx, 2, true));
    CHECK(lazyorm_variant_starts_with_n(v_bin, bin_pfx, 2, false));
    lazyorm_string_free(bin_out);
    lazyorm_variant_destroy(v_bin);

    /* 4. Variant Row Keys */
    lazyorm_row_t *row = lazyorm_row_create();
    lazyorm_variant_t *v_key = lazyorm_variant_create_i64(77);
    CHECK(lazyorm_row_set_variant_key(row, v_key, v_str) == LAZYORM_OK);
    CHECK(lazyorm_row_contains_variant_key(row, v_key));
    lazyorm_variant_t *v_got = lazyorm_row_get_variant_key(row, v_key);
    CHECK(v_got != NULL);
    char *got_s = lazyorm_variant_to_string(v_got);
    CHECK(got_s != NULL && strcmp(got_s, "Alice") == 0);
    lazyorm_string_free(got_s);
    lazyorm_variant_destroy(v_got);
    CHECK(lazyorm_row_remove_variant_key(row, v_key) == LAZYORM_OK);
    CHECK(!lazyorm_row_contains_variant_key(row, v_key));
    lazyorm_variant_destroy(v_key);
    lazyorm_row_destroy(row);

    /* 5. Generic LazyOrm + conversion to all 3 concrete backends */
    lazyorm_query_t *generic = lazyorm_query_create();
    CHECK(lazyorm_query_kind(generic) == LAZYORM_KIND_GENERIC);
    CHECK(lazyorm_query_set_query_type(generic, LAZYORM_QUERY_SELECT) == LAZYORM_OK);
    CHECK(lazyorm_query_set_table_name(generic, "users") == LAZYORM_OK);
    CHECK(lazyorm_query_add_property_key(generic, "id") == LAZYORM_OK);
    CHECK(lazyorm_query_add_property_key(generic, "name") == LAZYORM_OK);

    lazyorm_variant_t *col = lazyorm_variant_create_string("active");
    lazyorm_variant_t *eq = lazyorm_variant_create_string("=");
    const lazyorm_variant_t *where_toks[3] = { col, eq, v_bool };
    lazyorm_where_t *wf = lazyorm_where_create_tokens(where_toks, 3);
    CHECK(lazyorm_query_set_where(generic, wf) == LAZYORM_OK);

    lazyorm_variant_t *limit_val = lazyorm_variant_create_i64(10);
    CHECK(lazyorm_query_append_filter(generic, LAZYORM_FILTER_LIMIT, limit_val) == LAZYORM_OK);

    /* Generic query cannot render SQL without an explicit DBMS */
    CHECK(lazyorm_query_to_sql(generic) == NULL);
    CHECK(strlen(lazyorm_last_error()) > 0);
    CHECK(lazyorm_query_build_parameterized(generic) == NULL);
    CHECK(strlen(lazyorm_last_error()) > 0);

    char *pg_sql = lazyorm_query_to_sql_for_dbms(generic, LAZYORM_DBMS_POSTGRES);
    char *maria_sql = lazyorm_query_to_sql_for_dbms(generic, LAZYORM_DBMS_MARIADB);
    char *sqlite_sql = lazyorm_query_to_sql_for_dbms(generic, LAZYORM_DBMS_SQLITE3);
    char *sqlite_trimmed = lazyorm_query_to_sql_trimmed_for_dbms(generic, LAZYORM_DBMS_SQLITE3);
    CHECK(check_str_contains(pg_sql, "\"id\"") && check_str_contains(pg_sql, "users"));
    CHECK(check_str_contains(maria_sql, "`id`") && check_str_contains(maria_sql, "users"));
    CHECK(check_str_contains(sqlite_sql, "`id`") && check_str_contains(sqlite_sql, "users"));
    CHECK(check_str_contains(sqlite_trimmed, "`id`"));
    lazyorm_string_free(pg_sql);
    lazyorm_string_free(maria_sql);
    lazyorm_string_free(sqlite_sql);
    lazyorm_string_free(sqlite_trimmed);

    /* Convert generic -> concrete backend */
    lazyorm_query_t *pg_q = lazyorm_query_convert(generic, LAZYORM_DBMS_POSTGRES);
    CHECK(lazyorm_query_kind(pg_q) == LAZYORM_KIND_POSTGRES);
    lazyorm_parameterized_query_t *pq = lazyorm_query_build_parameterized(pg_q);
    CHECK(pq != NULL);
    CHECK(check_str_contains(lazyorm_parameterized_query_sql(pq), "$1"));
    CHECK(lazyorm_parameterized_query_param_count(pq) == 2);
    lazyorm_parameterized_query_destroy(pq);

    /* 6. Transaction */
    lazyorm_transaction_t *tx = lazyorm_transaction_create_for_dbms(LAZYORM_DBMS_SQLITE3);
    CHECK(lazyorm_transaction_append(tx, generic) == LAZYORM_OK);
    char *tx_sql = lazyorm_transaction_to_sql(tx);
    CHECK(check_str_contains(tx_sql, "BEGIN TRANSACTION;"));
    CHECK(check_str_contains(tx_sql, "COMMIT;"));
    lazyorm_string_free(tx_sql);
    lazyorm_transaction_destroy(tx);

    /* 7. Result & ResultRow */
    lazyorm_result_t *res = lazyorm_result_create();
    const char *cols[2] = { "id", "name" };
    CHECK(lazyorm_result_set_column_names(res, cols, 2) == LAZYORM_OK);
    CHECK(lazyorm_result_set_query_state(res, LAZYORM_STATE_SUCCESS) == LAZYORM_OK);
    size_t col_cnt = 0;
    char **col_names = lazyorm_result_column_names(res, &col_cnt);
    CHECK(col_cnt == 2 && col_names != NULL && strcmp(col_names[1], "name") == 0);
    lazyorm_string_array_free(col_names, col_cnt);

    lazyorm_result_row_t *rrow = lazyorm_result_row_create();
    CHECK(lazyorm_result_row_insert(rrow, "id", v_int) == LAZYORM_OK);
    CHECK(lazyorm_result_row_insert(rrow, "name", v_str) == LAZYORM_OK);
    CHECK(lazyorm_result_push_row(res, rrow) == LAZYORM_OK);
    CHECK(lazyorm_result_row_count(res) == 1);
    lazyorm_result_row_t *fetched = lazyorm_result_row_at(res, 0);
    lazyorm_variant_t *cell = lazyorm_result_row_value_by_name(fetched, "name", NULL);
    char *cell_s = lazyorm_variant_to_string(cell);
    CHECK(cell_s != NULL && strcmp(cell_s, "Alice") == 0);
    lazyorm_string_free(cell_s);
    lazyorm_variant_destroy(cell);
    lazyorm_result_row_destroy(fetched);
    lazyorm_result_row_destroy(rrow);
    lazyorm_result_destroy(res);

    /* Trimmed SQL for explicit DBMS */
    {
        char *sql_maria = lazyorm_query_to_sql_trimmed_for_dbms(generic, LAZYORM_DBMS_MARIADB);
        CHECK(sql_maria != NULL && strlen(sql_maria) > 0 && strstr(sql_maria, "  ") == NULL);
        lazyorm_string_free(sql_maria);

        char *sql_pg = lazyorm_query_to_sql_trimmed_for_dbms(generic, LAZYORM_DBMS_POSTGRES);
        CHECK(sql_pg != NULL && strlen(sql_pg) > 0 && strstr(sql_pg, "  ") == NULL);
        lazyorm_string_free(sql_pg);

        char *sql_sqlite = lazyorm_query_to_sql_trimmed_for_dbms(generic, LAZYORM_DBMS_SQLITE3);
        CHECK(sql_sqlite != NULL && strlen(sql_sqlite) > 0 && strstr(sql_sqlite, "  ") == NULL);
        lazyorm_string_free(sql_sqlite);

        CHECK(lazyorm_query_to_sql_trimmed_for_dbms(NULL, LAZYORM_DBMS_MARIADB) == NULL);
        CHECK(strlen(lazyorm_last_error()) > 0);

        CHECK(lazyorm_query_to_sql_trimmed_for_dbms(generic, (lazyorm_dbms_type_t)999) == NULL);
        CHECK(strlen(lazyorm_last_error()) > 0);

        lazyorm_query_t *empty_q = lazyorm_query_create();
        CHECK(lazyorm_query_to_sql_trimmed_for_dbms(empty_q, LAZYORM_DBMS_SQLITE3) == NULL);
        CHECK(strlen(lazyorm_last_error()) > 0);
        lazyorm_query_destroy(empty_q);
    }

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
