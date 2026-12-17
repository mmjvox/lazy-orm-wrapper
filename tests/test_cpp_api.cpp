#include <lazyorm_c/lazyorm_c.h>

#include <cassert>
#include <cstring>
#include <iostream>
#include <string>

static std::string take_str(char *p) {
    assert(p != nullptr);
    std::string s(p);
    lazyorm_string_free(p);
    return s;
}

static void test_variants_and_lists() {
    // Embedded NUL in string_n and blob
    const char raw_bytes[] = {'a', '\0', 'b', 'c'};
    lazyorm_variant_t *v_bin_str = lazyorm_variant_create_string_n(raw_bytes, 4);
    assert(lazyorm_variant_length(v_bin_str) == 4);
    lazyorm_variant_destroy(v_bin_str);

    const uint8_t blob_in[] = {0xDE, 0xAD, 0x00, 0xBE, 0xEF};
    lazyorm_variant_t *v_blob = lazyorm_variant_create_blob(blob_in, sizeof(blob_in));
    assert(lazyorm_variant_is_blob(v_blob));
    size_t out_len = 0;
    uint8_t *blob_out = lazyorm_variant_to_blob(v_blob, &out_len);
    assert(out_len == sizeof(blob_in));
    assert(std::memcmp(blob_in, blob_out, out_len) == 0);
    lazyorm_bytes_free(blob_out);
    lazyorm_variant_destroy(v_blob);

    // DbList
    lazyorm_variant_t *v1 = lazyorm_variant_create_i32(10);
    lazyorm_variant_t *v2 = lazyorm_variant_create_i32(20);
    lazyorm_list_t *list = lazyorm_list_create();
    assert(lazyorm_list_append(list, v1) == LAZYORM_OK);
    assert(lazyorm_list_append(list, v2) == LAZYORM_OK);
    assert(lazyorm_list_size(list) == 2);
    lazyorm_variant_t *v_list = lazyorm_list_to_variant(list);
    assert(lazyorm_variant_is_list(v_list));
    assert(lazyorm_variant_list_size(v_list) == 2);
    lazyorm_variant_t *elem = lazyorm_variant_list_at(v_list, 1);
    assert(lazyorm_variant_to_i64(elem) == 20);
    lazyorm_variant_destroy(elem);
    lazyorm_variant_destroy(v_list);
    lazyorm_list_destroy(list);
    lazyorm_variant_destroy(v1);
    lazyorm_variant_destroy(v2);

    // Row & Batch
    lazyorm_row_t *row = lazyorm_row_create();
    lazyorm_variant_t *val = lazyorm_variant_create_string("Ada");
    assert(lazyorm_row_set(row, "name", val) == LAZYORM_OK);
    assert(lazyorm_row_contains(row, "name"));
    assert(lazyorm_row_size(row) == 1);
    lazyorm_variant_t *got = lazyorm_row_get(row, "name");
    assert(take_str(lazyorm_variant_to_string(got)) == "Ada");
    lazyorm_variant_destroy(got);
    lazyorm_variant_destroy(val);
    lazyorm_row_destroy(row);
}

static void test_queries_and_conversions() {
    // Bulk insert + conversion across all 3 dialects
    lazyorm_query_t *q = lazyorm_query_create();
    assert(lazyorm_query_set_query_type(q, LAZYORM_QUERY_BULK_INSERT) == LAZYORM_OK);
    assert(lazyorm_query_set_table_name(q, "items") == LAZYORM_OK);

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
    assert(lazyorm_query_set_batch_properties(q, batch) == LAZYORM_OK);
    lazyorm_batch_destroy(batch);

    lazyorm_query_t *maria = lazyorm_query_convert(q, LAZYORM_DBMS_MARIADB);
    lazyorm_query_t *pg = lazyorm_query_convert(q, LAZYORM_DBMS_POSTGRES);
    lazyorm_query_t *sq = lazyorm_query_convert(q, LAZYORM_DBMS_SQLITE3);

    assert(take_str(lazyorm_query_to_sql(maria)).find("`id`") != std::string::npos);
    assert(take_str(lazyorm_query_to_sql(pg)).find("\"id\"") != std::string::npos);
    assert(take_str(lazyorm_query_to_sql(sq)).find("`id`") != std::string::npos);

    // Parameterized PostgreSQL
    lazyorm_parameterized_query_t *pq = lazyorm_query_build_parameterized(pg);
    assert(std::string(lazyorm_parameterized_query_sql(pq)).find("$1") != std::string::npos);
    assert(lazyorm_parameterized_query_param_count(pq) == 4);
    lazyorm_parameterized_query_destroy(pq);

    // Assign preserves destination dialect
    lazyorm_query_t *empty_sq = lazyorm_query_create_for_dbms(LAZYORM_DBMS_SQLITE3);
    assert(lazyorm_query_assign(empty_sq, pg) == LAZYORM_OK);
    assert(lazyorm_query_kind(empty_sq) == LAZYORM_KIND_SQLITE3);
    assert(take_str(lazyorm_query_to_sql(empty_sq)).find("`id`") != std::string::npos);

    lazyorm_query_destroy(empty_sq);
    lazyorm_query_destroy(maria);
    lazyorm_query_destroy(pg);
    lazyorm_query_destroy(sq);
    lazyorm_query_destroy(q);
}

static void test_filters_having_and_join() {
    lazyorm_filter_t *f = lazyorm_filter_create_for_dbms(LAZYORM_DBMS_POSTGRES);
    lazyorm_variant_t *col = lazyorm_variant_create_string("score");
    lazyorm_variant_t *lim = lazyorm_variant_create_i32(5);
    lazyorm_variant_t *off = lazyorm_variant_create_i32(10);
    const lazyorm_variant_t *lim_pair[2] = {lim, off};
    assert(lazyorm_filter_set_scalar(f, LAZYORM_FILTER_ORDERBY_DESC, col) == LAZYORM_OK);
    assert(lazyorm_filter_set_clause(f, LAZYORM_FILTER_LIMIT, lim_pair, 2) == LAZYORM_OK);
    assert(take_str(lazyorm_filter_orderby_string(f)).find("ORDER BY \"score\" DESC") != std::string::npos);
    assert(take_str(lazyorm_filter_limit_string(f)).find("LIMIT 5 OFFSET 10") != std::string::npos);

    lazyorm_filter_t *f_maria = lazyorm_filter_convert(f, LAZYORM_DBMS_MARIADB);
    assert(take_str(lazyorm_filter_orderby_string(f_maria)).find("ORDER BY `score` DESC") != std::string::npos);
    lazyorm_filter_destroy(f_maria);
    lazyorm_filter_destroy(f);
    lazyorm_variant_destroy(col);
    lazyorm_variant_destroy(lim);
    lazyorm_variant_destroy(off);

    // HavingFilter
    lazyorm_variant_t *h_col = lazyorm_variant_create_string("[func]COUNT(*)");
    lazyorm_variant_t *h_op = lazyorm_variant_create_string(">");
    lazyorm_variant_t *h_val = lazyorm_variant_create_i32(2);
    const lazyorm_variant_t *h_toks[3] = {h_col, h_op, h_val};
    lazyorm_having_t *hf = lazyorm_having_create_tokens(h_toks, 3);
    std::string hf_sql = take_str(lazyorm_having_to_string(hf));
    assert(hf_sql.find("HAVING") != std::string::npos);
    assert(hf_sql.find("COUNT(*)") != std::string::npos);
    lazyorm_having_destroy(hf);
    lazyorm_variant_destroy(h_col);
    lazyorm_variant_destroy(h_op);
    lazyorm_variant_destroy(h_val);

    // JoinMariadb (and unsupported check for Postgres)
    assert(lazyorm_join_create_for_dbms(LAZYORM_DBMS_POSTGRES) == nullptr);
    lazyorm_join_t *join = lazyorm_join_create_for_dbms(LAZYORM_DBMS_MARIADB);
    assert(join != nullptr);
    lazyorm_query_t *p = lazyorm_query_create_with(LAZYORM_DBMS_MARIADB, "orders", LAZYORM_QUERY_SELECT);
    lazyorm_query_add_property_key(p, "id");
    lazyorm_query_t *u = lazyorm_query_create_with(LAZYORM_DBMS_MARIADB, "users", LAZYORM_QUERY_SELECT);
    lazyorm_query_add_property_key(u, "name");
    assert(lazyorm_join_set_primary(join, p) == LAZYORM_OK);
    assert(lazyorm_join_add(join, LAZYORM_JOIN_LEFT, u, "id", "user_id") == LAZYORM_OK);
    std::string jsql = take_str(lazyorm_join_to_sql(join));
    assert(jsql.find("LEFT JOIN") != std::string::npos);
    assert(jsql.find("`users`") != std::string::npos);
    lazyorm_query_destroy(p);
    lazyorm_query_destroy(u);
    lazyorm_join_destroy(join);
}

static void test_raw_query_helper() {
    lazyorm_raw_scan_result_t *scan =
        lazyorm_raw_scan("SELECT * FROM users WHERE id = $1 AND active = $2", LAZYORM_DBMS_POSTGRES);
    assert(lazyorm_raw_scan_result_is_valid(scan));
    assert(lazyorm_raw_scan_result_token_count(scan) == 2);
    assert(lazyorm_raw_numbered_contract_satisfied(scan, 2));
    assert(!lazyorm_raw_numbered_contract_satisfied(scan, 1));
    assert(!lazyorm_raw_positional_contract_satisfied(scan, 2));

    lazyorm_raw_token_t tok{};
    assert(lazyorm_raw_scan_result_token_at(scan, 0, &tok));
    assert(tok.numbered == true);
    assert(tok.index == 1);
    lazyorm_raw_scan_result_destroy(scan);
}

static void test_transactions() {
    lazyorm_transaction_t *tx = lazyorm_transaction_create();
    lazyorm_query_t *q = lazyorm_query_create();
    lazyorm_query_set_query_type(q, LAZYORM_QUERY_DELETE);
    lazyorm_query_set_table_name(q, "logs");
    lazyorm_transaction_append(tx, q);

    std::string pg_tx = take_str(lazyorm_transaction_to_sql_for_dbms(tx, LAZYORM_DBMS_POSTGRES));
    assert(pg_tx.find("BEGIN TRANSACTION;") != std::string::npos);
    assert(pg_tx.find("COMMIT TRANSACTION;") != std::string::npos);
    assert(pg_tx.find("DELETE FROM") != std::string::npos);
    assert(pg_tx.find("logs") != std::string::npos);

    lazyorm_transaction_t *maria_tx = lazyorm_transaction_convert(tx, LAZYORM_DBMS_MARIADB);
    std::string m_tx = take_str(lazyorm_transaction_to_sql(maria_tx));
    assert(m_tx.find("START TRANSACTION;") != std::string::npos);
    assert(m_tx.find("DELETE FROM") != std::string::npos);
    assert(m_tx.find("logs") != std::string::npos);

    lazyorm_transaction_destroy(maria_tx);
    lazyorm_transaction_destroy(tx);
    lazyorm_query_destroy(q);
}

int main() {
    test_variants_and_lists();
    test_queries_and_conversions();
    test_filters_having_and_join();
    test_raw_query_helper();
    test_transactions();
    std::cout << "test_cpp_api passed!\n";
    return 0;
}
