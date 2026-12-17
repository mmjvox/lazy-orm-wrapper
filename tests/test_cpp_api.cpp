#include <lazyorm_c/lazyorm_c.h>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#define CHECK(expr)                                                                         \
    do {                                                                                    \
        if (!(expr)) {                                                                      \
            std::cerr << "CHECK failed at " << __FILE__ << ":" << __LINE__ << ": " << #expr \
                      << "\n";                                                              \
            std::exit(1);                                                                   \
        }                                                                                   \
    } while (0)

static std::string take_str(char *p) {
    CHECK(p != nullptr);
    std::string s(p);
    lazyorm_string_free(p);
    return s;
}

static void test_variants_lists_and_rows() {
    // Embedded NUL in string_n and blob
    const char raw_bytes[] = {'a', '\0', 'b', 'c'};
    lazyorm_variant_t *v_bin_str = lazyorm_variant_create_string_n(raw_bytes, 4);
    CHECK(lazyorm_variant_length(v_bin_str) == 4);
    size_t s_len = 0;
    char *s_out = lazyorm_variant_to_string_n(v_bin_str, &s_len);
    CHECK(s_len == 4 && std::memcmp(s_out, raw_bytes, 4) == 0);
    lazyorm_string_free(s_out);
    lazyorm_variant_destroy(v_bin_str);

    const uint8_t blob_in[] = {0xDE, 0xAD, 0x00, 0xBE, 0xEF};
    lazyorm_variant_t *v_blob = lazyorm_variant_create_blob(blob_in, sizeof(blob_in));
    CHECK(lazyorm_variant_is_blob(v_blob));
    size_t out_len = 0;
    uint8_t *blob_out = lazyorm_variant_to_blob(v_blob, &out_len);
    CHECK(out_len == sizeof(blob_in));
    CHECK(std::memcmp(blob_in, blob_out, out_len) == 0);
    lazyorm_bytes_free(blob_out);
    lazyorm_variant_destroy(v_blob);

    // Clone independence for variant
    lazyorm_variant_t *orig_v = lazyorm_variant_create_i32(10);
    lazyorm_variant_t *clone_v = lazyorm_variant_clone(orig_v);
    CHECK(lazyorm_variant_set_i32(clone_v, 99) == LAZYORM_OK);
    CHECK(lazyorm_variant_to_i64(orig_v) == 10);
    CHECK(lazyorm_variant_to_i64(clone_v) == 99);
    lazyorm_variant_destroy(clone_v);
    lazyorm_variant_destroy(orig_v);

    // DbList
    lazyorm_variant_t *v1 = lazyorm_variant_create_i32(10);
    lazyorm_variant_t *v2 = lazyorm_variant_create_i32(20);
    lazyorm_list_t *list = lazyorm_list_create();
    CHECK(lazyorm_list_append(list, v1) == LAZYORM_OK);
    CHECK(lazyorm_list_append(list, v2) == LAZYORM_OK);
    CHECK(lazyorm_list_size(list) == 2);
    lazyorm_variant_t *v_list = lazyorm_list_to_variant(list);
    CHECK(lazyorm_variant_is_list(v_list));
    CHECK(lazyorm_variant_list_size(v_list) == 2);
    lazyorm_variant_t *elem = lazyorm_variant_list_at(v_list, 1);
    CHECK(lazyorm_variant_to_i64(elem) == 20);
    lazyorm_variant_destroy(elem);
    lazyorm_variant_destroy(v_list);
    lazyorm_list_destroy(list);

    // Variant Row Keys: set, get, contains, enumerate, clone, transfer to query, remove
    lazyorm_row_t *row = lazyorm_row_create();
    lazyorm_variant_t *int_key = lazyorm_variant_create_i64(123);
    lazyorm_variant_t *val = lazyorm_variant_create_string("Ada");
    CHECK(lazyorm_row_set_variant_key(row, int_key, val) == LAZYORM_OK);
    CHECK(lazyorm_row_contains_variant_key(row, int_key));
    CHECK(lazyorm_row_size(row) == 1);

    lazyorm_variant_t *got = lazyorm_row_get_variant_key(row, int_key);
    CHECK(take_str(lazyorm_variant_to_string(got)) == "Ada");
    lazyorm_variant_destroy(got);

    lazyorm_variant_t *ek = nullptr;
    lazyorm_variant_t *ev = nullptr;
    CHECK(lazyorm_row_entry_at(row, 0, &ek, &ev) == LAZYORM_OK);
    CHECK(lazyorm_variant_kind(ek) == LAZYORM_VARIANT_INT);
    CHECK(lazyorm_variant_to_i64(ek) == 123);
    CHECK(take_str(lazyorm_variant_to_string(ev)) == "Ada");
    lazyorm_variant_destroy(ek);
    lazyorm_variant_destroy(ev);

    // Transfer row into query and verify Variant key kind is preserved
    lazyorm_query_t *q = lazyorm_query_create();
    CHECK(lazyorm_query_set_properties_row(q, row) == LAZYORM_OK);
    lazyorm_row_t *q_props = lazyorm_query_properties(q);
    CHECK(lazyorm_row_contains_variant_key(q_props, int_key));
    lazyorm_row_destroy(q_props);
    lazyorm_query_destroy(q);

    // Clone independence for row
    lazyorm_row_t *row_clone = lazyorm_row_clone(row);
    CHECK(lazyorm_row_remove_variant_key(row_clone, int_key) == LAZYORM_OK);
    CHECK(!lazyorm_row_contains_variant_key(row_clone, int_key));
    CHECK(lazyorm_row_contains_variant_key(row, int_key));
    lazyorm_row_destroy(row_clone);

    lazyorm_variant_destroy(int_key);
    lazyorm_variant_destroy(val);
    lazyorm_variant_destroy(v1);
    lazyorm_variant_destroy(v2);
    lazyorm_row_destroy(row);
}

static void test_where_having_append_and_composition() {
    lazyorm_variant_t *a = lazyorm_variant_create_string("a");
    lazyorm_variant_t *b = lazyorm_variant_create_string("b");
    lazyorm_variant_t *eq = lazyorm_variant_create_string("=");
    lazyorm_variant_t *v1 = lazyorm_variant_create_i32(1);
    lazyorm_variant_t *v2 = lazyorm_variant_create_i32(2);

    const lazyorm_variant_t *t1[3] = {a, eq, v1};
    const lazyorm_variant_t *t2[3] = {b, eq, v2};
    lazyorm_where_t *wf1 = lazyorm_where_create_tokens(t1, 3);
    lazyorm_where_t *wf2 = lazyorm_where_create_tokens(t2, 3);

    CHECK(lazyorm_where_append_filter(wf1, wf2) == LAZYORM_OK);
    std::string combined = take_str(lazyorm_where_to_string(wf1));
    CHECK(combined.find("`a` = '1'") != std::string::npos);
    CHECK(combined.find("`b` = '2'") != std::string::npos);

    // PostgreSQL identifier rendering
    std::string pg_where = take_str(lazyorm_where_to_postgre_string(wf1));
    CHECK(pg_where.find("\"a\" = '1'") != std::string::npos);
    CHECK(pg_where.find("\"b\" = '2'") != std::string::npos);

    // Self-append should also append cleanly
    CHECK(lazyorm_where_append_filter(wf2, wf2) == LAZYORM_OK);
    CHECK(lazyorm_where_nested_count(wf2) == 2);

    // HavingFilter append
    lazyorm_having_t *hf1 = lazyorm_having_create_tokens(t1, 3);
    lazyorm_having_t *hf2 = lazyorm_having_create_tokens(t2, 3);
    CHECK(lazyorm_having_append_filter(hf1, hf2) == LAZYORM_OK);
    std::string h_combined = take_str(lazyorm_having_to_string(hf1));
    CHECK(h_combined.find("HAVING") != std::string::npos);
    CHECK(h_combined.find("`a` = '1'") != std::string::npos);
    CHECK(h_combined.find("`b` = '2'") != std::string::npos);

    // Round-trip Having <-> Where
    lazyorm_where_t *converted_w = lazyorm_having_to_where(hf1);
    CHECK(converted_w != nullptr);
    lazyorm_having_t *converted_h = lazyorm_having_from_where(converted_w);
    CHECK(converted_h != nullptr);
    lazyorm_having_destroy(converted_h);
    lazyorm_where_destroy(converted_w);

    lazyorm_having_destroy(hf1);
    lazyorm_having_destroy(hf2);
    lazyorm_where_destroy(wf1);
    lazyorm_where_destroy(wf2);
    lazyorm_variant_destroy(a);
    lazyorm_variant_destroy(b);
    lazyorm_variant_destroy(eq);
    lazyorm_variant_destroy(v1);
    lazyorm_variant_destroy(v2);
}

static void test_queries_and_conversions() {
    // Bulk insert + conversion across all 3 dialects
    lazyorm_query_t *q = lazyorm_query_create();
    CHECK(lazyorm_query_set_query_type(q, LAZYORM_QUERY_BULK_INSERT) == LAZYORM_OK);
    CHECK(lazyorm_query_set_table_name(q, "items") == LAZYORM_OK);

    lazyorm_batch_t *batch = lazyorm_batch_create();
    for (int i = 1; i <= 2; ++i) {
        lazyorm_row_t *r = lazyorm_row_create();
        lazyorm_variant_t *vi = lazyorm_variant_create_i32(i);
        lazyorm_variant_t *vn = lazyorm_variant_create_string(i == 1 ? "A" : "B");
        lazyorm_row_set(r, "id", vi);
        lazyorm_row_set(r, "name", vn);
        lazyorm_batch_append_row(batch, r);
        lazyorm_variant_destroy(vi);
        lazyorm_variant_destroy(vn);
        lazyorm_row_destroy(r);
    }
    CHECK(lazyorm_query_set_batch_properties(q, batch) == LAZYORM_OK);
    lazyorm_batch_destroy(batch);

    lazyorm_query_t *maria = lazyorm_query_convert(q, LAZYORM_DBMS_MARIADB);
    lazyorm_query_t *pg = lazyorm_query_convert(q, LAZYORM_DBMS_POSTGRES);
    lazyorm_query_t *sq = lazyorm_query_convert(q, LAZYORM_DBMS_SQLITE3);

    CHECK(take_str(lazyorm_query_to_sql(maria)).find("`id`") != std::string::npos);
    CHECK(take_str(lazyorm_query_to_sql(pg)).find("\"id\"") != std::string::npos);
    CHECK(take_str(lazyorm_query_to_sql(sq)).find("`id`") != std::string::npos);

    // Parameterized PostgreSQL
    lazyorm_parameterized_query_t *pq = lazyorm_query_build_parameterized(pg);
    CHECK(pq != nullptr);
    CHECK(std::string(lazyorm_parameterized_query_sql(pq)).find("$1") != std::string::npos);
    CHECK(lazyorm_parameterized_query_param_count(pq) == 4);
    lazyorm_parameterized_query_destroy(pq);

    // Assign preserves destination dialect
    lazyorm_query_t *empty_sq = lazyorm_query_create_for_dbms(LAZYORM_DBMS_SQLITE3);
    CHECK(lazyorm_query_assign(empty_sq, pg) == LAZYORM_OK);
    CHECK(lazyorm_query_kind(empty_sq) == LAZYORM_KIND_SQLITE3);
    CHECK(take_str(lazyorm_query_to_sql(empty_sq)).find("`id`") != std::string::npos);

    // Failed SQL generation returns NULL + sets last_error
    lazyorm_query_t *invalid_q = lazyorm_query_create_for_dbms(LAZYORM_DBMS_MARIADB);
    CHECK(lazyorm_query_to_sql(invalid_q) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    CHECK(lazyorm_query_build_parameterized(invalid_q) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    lazyorm_query_destroy(invalid_q);

    lazyorm_query_destroy(empty_sq);
    lazyorm_query_destroy(maria);
    lazyorm_query_destroy(pg);
    lazyorm_query_destroy(sq);
    lazyorm_query_destroy(q);
}

static void test_filters_and_generic_set_filter() {
    lazyorm_filter_t *f = lazyorm_filter_create_for_dbms(LAZYORM_DBMS_POSTGRES);
    lazyorm_variant_t *col = lazyorm_variant_create_string("score");
    lazyorm_variant_t *grp = lazyorm_variant_create_string("team");
    lazyorm_variant_t *lim = lazyorm_variant_create_i32(5);
    lazyorm_variant_t *off = lazyorm_variant_create_i32(10);
    const lazyorm_variant_t *lim_pair[2] = {lim, off};
    CHECK(lazyorm_filter_set_scalar(f, LAZYORM_FILTER_ORDERBY_DESC, col) == LAZYORM_OK);
    CHECK(lazyorm_filter_set_scalar(f, LAZYORM_FILTER_GROUPBY, grp) == LAZYORM_OK);
    CHECK(lazyorm_filter_set_clause(f, LAZYORM_FILTER_LIMIT, lim_pair, 2) == LAZYORM_OK);
    CHECK(take_str(lazyorm_filter_orderby_string(f)).find("ORDER BY \"score\" DESC") != std::string::npos);
    CHECK(take_str(lazyorm_filter_group_string(f)).find("GROUP BY \"team\"") != std::string::npos);
    CHECK(take_str(lazyorm_filter_limit_string(f)).find("LIMIT 5 OFFSET 10") != std::string::npos);

    // Apply full filter state onto a generic query and verify all 3 clauses transfer
    lazyorm_query_t *gq = lazyorm_query_create();
    CHECK(lazyorm_query_set_query_type(gq, LAZYORM_QUERY_SELECT) == LAZYORM_OK);
    CHECK(lazyorm_query_set_table_name(gq, "players") == LAZYORM_OK);
    CHECK(lazyorm_query_add_property_key(gq, "team") == LAZYORM_OK);
    CHECK(lazyorm_query_set_filter(gq, f) == LAZYORM_OK);
    std::string gsql = take_str(lazyorm_query_to_sql_for_dbms(gq, LAZYORM_DBMS_MARIADB));
    CHECK(gsql.find("GROUP BY `team`") != std::string::npos);
    CHECK(gsql.find("ORDER BY `score` DESC") != std::string::npos);
    CHECK(gsql.find("LIMIT 5, 10") != std::string::npos || gsql.find("LIMIT 5 OFFSET 10") != std::string::npos);
    lazyorm_query_destroy(gq);

    lazyorm_filter_t *f_maria = lazyorm_filter_convert(f, LAZYORM_DBMS_MARIADB);
    CHECK(take_str(lazyorm_filter_orderby_string(f_maria)).find("ORDER BY `score` DESC") != std::string::npos);
    lazyorm_filter_destroy(f_maria);
    lazyorm_filter_destroy(f);
    lazyorm_variant_destroy(col);
    lazyorm_variant_destroy(grp);
    lazyorm_variant_destroy(lim);
    lazyorm_variant_destroy(off);
}

static void test_join_raw_and_transactions() {
    // JoinMariadb (and unsupported check for Postgres)
    CHECK(lazyorm_join_create_for_dbms(LAZYORM_DBMS_POSTGRES) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    lazyorm_join_t *join = lazyorm_join_create_for_dbms(LAZYORM_DBMS_MARIADB);
    CHECK(join != nullptr);
    lazyorm_query_t *p = lazyorm_query_create_with(LAZYORM_DBMS_MARIADB, "orders", LAZYORM_QUERY_SELECT);
    CHECK(lazyorm_query_add_property_key(p, "id") == LAZYORM_OK);
    lazyorm_query_t *u = lazyorm_query_create_with(LAZYORM_DBMS_MARIADB, "users", LAZYORM_QUERY_SELECT);
    CHECK(lazyorm_query_add_property_key(u, "name") == LAZYORM_OK);
    CHECK(lazyorm_join_set_primary(join, p) == LAZYORM_OK);
    CHECK(lazyorm_join_add(join, LAZYORM_JOIN_LEFT, u, "id", "user_id") == LAZYORM_OK);
    std::string jsql = take_str(lazyorm_join_to_sql(join));
    CHECK(jsql.find("LEFT JOIN") != std::string::npos);
    CHECK(jsql.find("`users`") != std::string::npos);
    lazyorm_query_destroy(p);
    lazyorm_query_destroy(u);
    lazyorm_join_destroy(join);

    // RawQueryHelper
    lazyorm_raw_scan_result_t *scan =
        lazyorm_raw_scan("SELECT * FROM users WHERE id = $1 AND active = $2", LAZYORM_DBMS_POSTGRES);
    CHECK(lazyorm_raw_scan_result_is_valid(scan));
    CHECK(lazyorm_raw_scan_result_token_count(scan) == 2);
    CHECK(lazyorm_raw_numbered_contract_satisfied(scan, 2));
    CHECK(!lazyorm_raw_numbered_contract_satisfied(scan, 1));
    CHECK(!lazyorm_raw_positional_contract_satisfied(scan, 2));

    lazyorm_raw_token_t tok{};
    CHECK(lazyorm_raw_scan_result_token_at(scan, 0, &tok));
    CHECK(tok.numbered == true);
    CHECK(tok.index == 1);
    lazyorm_raw_scan_result_destroy(scan);

    // Transactions
    lazyorm_transaction_t *tx = lazyorm_transaction_create();
    CHECK(lazyorm_transaction_to_sql(tx) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);

    lazyorm_query_t *q = lazyorm_query_create();
    CHECK(lazyorm_query_set_query_type(q, LAZYORM_QUERY_DELETE) == LAZYORM_OK);
    CHECK(lazyorm_query_set_table_name(q, "logs") == LAZYORM_OK);
    CHECK(lazyorm_transaction_append(tx, q) == LAZYORM_OK);

    std::string pg_tx = take_str(lazyorm_transaction_to_sql_for_dbms(tx, LAZYORM_DBMS_POSTGRES));
    CHECK(pg_tx.find("BEGIN TRANSACTION;") != std::string::npos);
    CHECK(pg_tx.find("COMMIT TRANSACTION;") != std::string::npos);
    CHECK(pg_tx.find("DELETE FROM") != std::string::npos);

    lazyorm_transaction_t *maria_tx = lazyorm_transaction_convert(tx, LAZYORM_DBMS_MARIADB);
    std::string m_tx = take_str(lazyorm_transaction_to_sql(maria_tx));
    CHECK(m_tx.find("START TRANSACTION;") != std::string::npos);
    CHECK(m_tx.find("DELETE FROM") != std::string::npos);

    lazyorm_transaction_destroy(maria_tx);
    lazyorm_transaction_destroy(tx);
    lazyorm_query_destroy(q);
}

static void test_error_handling_edges() {
    const lazyorm_variant_t *dummy = nullptr;
    lazyorm_where_t *wf = lazyorm_where_create();
    CHECK(lazyorm_where_append_tokens(wf, &dummy + 1, 0) == LAZYORM_OK);
    CHECK(lazyorm_where_append_tokens(wf, nullptr, 1) == LAZYORM_ERR_INVALID_ARG);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    CHECK(lazyorm_where_set_nested(wf, nullptr, 1) == LAZYORM_ERR_INVALID_ARG);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    lazyorm_where_destroy(wf);

    lazyorm_row_t *row = lazyorm_row_create();
    lazyorm_variant_t *k = nullptr;
    lazyorm_variant_t *v = nullptr;
    CHECK(lazyorm_row_entry_at(row, 0, &k, &v) == LAZYORM_ERR_OUT_OF_RANGE);
    CHECK(k == nullptr && v == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    lazyorm_row_destroy(row);

    /* Trimmed SQL for explicit DBMS */
    lazyorm_query_t *q = lazyorm_query_create();
    CHECK(lazyorm_query_set_table_name(q, "users") == LAZYORM_OK);
    CHECK(lazyorm_query_set_query_type(q, LAZYORM_QUERY_SELECT) == LAZYORM_OK);
    CHECK(lazyorm_query_add_property_key(q, "id") == LAZYORM_OK);

    for (lazyorm_dbms_type_t dbms : {LAZYORM_DBMS_MARIADB, LAZYORM_DBMS_POSTGRES, LAZYORM_DBMS_SQLITE3}) {
        char *sql = lazyorm_query_to_sql_trimmed_for_dbms(q, dbms);
        CHECK(sql != nullptr);
        CHECK(std::strlen(sql) > 0);
        CHECK(std::strstr(sql, "  ") == nullptr);
        lazyorm_string_free(sql);
    }

    CHECK(lazyorm_query_to_sql_trimmed_for_dbms(nullptr, LAZYORM_DBMS_POSTGRES) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);

    CHECK(lazyorm_query_to_sql_trimmed_for_dbms(q, static_cast<lazyorm_dbms_type_t>(999)) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);

    lazyorm_query_t *empty_q = lazyorm_query_create();
    CHECK(lazyorm_query_to_sql_trimmed_for_dbms(empty_q, LAZYORM_DBMS_MARIADB) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    lazyorm_query_destroy(empty_q);
    lazyorm_query_destroy(q);
}

int main() {
    test_variants_lists_and_rows();
    test_where_having_append_and_composition();
    test_queries_and_conversions();
    test_filters_and_generic_set_filter();
    test_join_raw_and_transactions();
    test_error_handling_edges();
    std::cout << "test_cpp_api passed!\n";
    return 0;
}
