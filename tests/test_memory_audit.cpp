#include <lazyorm_c/lazyorm_c.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <new>
#include <string>
#include <vector>

namespace {

constexpr uint64_t kAllocMagicAlive = 0x4C415A59414C4956ULL; // "LAZYALIV"
constexpr uint64_t kAllocMagicFreed = 0x4C415A5944454144ULL; // "LAZYDEAD"

struct AllocHeader {
    uint64_t magic;
    size_t size;
    uint64_t pad0;
    uint64_t pad1;
};
static_assert(sizeof(AllocHeader) == 32, "AllocHeader must keep max_align_t alignment");

std::atomic<long long> g_live_allocs{0};
std::atomic<long long> g_live_bytes{0};
thread_local int g_fail_countdown = -1; // < 0 means disabled; 0 means fail now

struct FaultScope {
    explicit FaultScope(int fail_after) {
        g_fail_countdown = fail_after;
    }
    ~FaultScope() {
        g_fail_countdown = -1;
    }
};

void *tracked_alloc(std::size_t size) {
    if (g_fail_countdown >= 0) {
        if (g_fail_countdown == 0) {
            throw std::bad_alloc();
        }
        --g_fail_countdown;
    }
    const std::size_t actual = size == 0 ? 1 : size;
    void *raw = std::malloc(sizeof(AllocHeader) + actual);
    if (!raw) {
        throw std::bad_alloc();
    }
    auto *hdr = static_cast<AllocHeader *>(raw);
    hdr->magic = kAllocMagicAlive;
    hdr->size = actual;
    hdr->pad0 = 0;
    hdr->pad1 = 0;
    g_live_allocs.fetch_add(1, std::memory_order_relaxed);
    g_live_bytes.fetch_add(static_cast<long long>(actual), std::memory_order_relaxed);
    return static_cast<char *>(raw) + sizeof(AllocHeader);
}

void tracked_free(void *ptr) noexcept {
    if (!ptr) {
        return;
    }
    void *raw = static_cast<char *>(ptr) - sizeof(AllocHeader);
    auto *hdr = static_cast<AllocHeader *>(raw);
    if (hdr->magic == kAllocMagicFreed) {
        std::cerr << "FATAL: double delete detected at " << ptr << "\n";
        std::abort();
    }
    if (hdr->magic != kAllocMagicAlive) {
        std::cerr << "FATAL: invalid/corrupt delete header at " << ptr << "\n";
        std::abort();
    }
    hdr->magic = kAllocMagicFreed;
    g_live_allocs.fetch_sub(1, std::memory_order_relaxed);
    g_live_bytes.fetch_sub(static_cast<long long>(hdr->size), std::memory_order_relaxed);
    std::free(raw);
}

} // namespace

void *operator new(std::size_t size) {
    return tracked_alloc(size);
}

void *operator new[](std::size_t size) {
    return tracked_alloc(size);
}

void operator delete(void *ptr) noexcept {
    tracked_free(ptr);
}

void operator delete[](void *ptr) noexcept {
    tracked_free(ptr);
}

void operator delete(void *ptr, std::size_t) noexcept {
    tracked_free(ptr);
}

void operator delete[](void *ptr, std::size_t) noexcept {
    tracked_free(ptr);
}

#define CHECK(expr)                                                                         \
    do {                                                                                    \
        if (!(expr)) {                                                                      \
            std::cerr << "CHECK failed at " << __FILE__ << ":" << __LINE__ << ": " << #expr \
                      << "\n";                                                              \
            std::exit(1);                                                                   \
        }                                                                                   \
    } while (0)

static void test_list_create_from_array_no_leak_on_failure() {
    // Warm up thread_local error string so baseline is steady.
    lazyorm_query_to_sql(nullptr);
    lazyorm_clear_error();

    const long long base_allocs = g_live_allocs.load();
    const long long base_bytes = g_live_bytes.load();

    // Regression: count > 0 with items == nullptr threw std::invalid_argument after raw `new lazyorm_list{}`
    lazyorm_list_t *bad = lazyorm_list_create_from_array(nullptr, 3);
    CHECK(bad == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    lazyorm_clear_error();

    // Note: g_last_error string buffer capacity may stay reserved; verify by repeating 50 times
    const long long after_first_allocs = g_live_allocs.load();
    const long long after_first_bytes = g_live_bytes.load();
    for (int i = 0; i < 50; ++i) {
        CHECK(lazyorm_list_create_from_array(nullptr, 3) == nullptr);
    }
    lazyorm_clear_error();
    CHECK(g_live_allocs.load() == after_first_allocs);
    CHECK(g_live_bytes.load() == after_first_bytes);
    CHECK(g_live_allocs.load() <= base_allocs + 1);
    (void)base_bytes;
}

static void test_oom_exception_containment_and_noexcept_error_reporting() {
    // Pre-build valid handles while allocation succeeds
    lazyorm_query_t *q = lazyorm_query_create_with(LAZYORM_DBMS_POSTGRES, "users", LAZYORM_QUERY_SELECT);
    CHECK(q != nullptr);
    CHECK(lazyorm_query_add_property_key(q, "id") == LAZYORM_OK);
    CHECK(lazyorm_query_add_property_key(q, "email") == LAZYORM_OK);

    lazyorm_variant_t *c1 = lazyorm_variant_create_string("id");
    lazyorm_variant_t *c2 = lazyorm_variant_create_string("email");
    const lazyorm_variant_t *cprops[2] = {c1, c2};
    CHECK(lazyorm_query_set_count_props(q, cprops, 2) == LAZYORM_OK);

    lazyorm_transaction_t *tx = lazyorm_transaction_create_for_dbms(LAZYORM_DBMS_POSTGRES);
    CHECK(lazyorm_transaction_append(tx, q) == LAZYORM_OK);
    CHECK(lazyorm_transaction_append(tx, q) == LAZYORM_OK);

    lazyorm_row_t *row = lazyorm_row_create();
    CHECK(lazyorm_row_set(row, "alpha_long_key_name_exceeding_sso", c1) == LAZYORM_OK);

    lazyorm_join_t *join = lazyorm_join_create_mariadb();
    CHECK(lazyorm_join_set_primary(join, q) == LAZYORM_OK);
    CHECK(lazyorm_join_add(join, LAZYORM_JOIN_LEFT, q, "user_id", "id") == LAZYORM_OK);

    // Clear and shrink error state, then test immediate OOM (fail_after = 0):
    // Even if g_last_error needs to grow > SSO for a long error message, set_last_error
    // must NEVER std::terminate() and must report a non-empty fallback message.
    lazyorm_clear_error();
    const long long steady_allocs = g_live_allocs.load();

    {
        FaultScope oom(0);
        // 1. Regression: lazyorm_transaction_count previously called value-returning
        //    Transaction::queries() with no try/catch across extern "C"!
        size_t cnt = lazyorm_transaction_count(tx);
        CHECK(cnt == 0);
        CHECK(std::strlen(lazyorm_last_error()) > 0);
    }

    {
        FaultScope oom(0);
        // 2. Long error message (> 60 chars, well beyond SSO) under complete OOM
        lazyorm_query_t *generic = nullptr;
        (void)generic;
        CHECK(lazyorm_variant_create_list(nullptr, 2) == nullptr);
        CHECK(std::strlen(lazyorm_last_error()) > 0);
    }

    // 3. Step-by-step fault injection across multi-allocation C ABI functions:
    //    verify zero leaks at every possible allocation failure point k = 0..15.
    for (int step = 0; step < 16; ++step) {
        const long long before = g_live_allocs.load();
        {
            FaultScope fault(step);
            lazyorm_variant_t *out_k = nullptr;
            lazyorm_variant_t *out_v = nullptr;
            lazyorm_status_t st = lazyorm_row_entry_at(row, 0, &out_k, &out_v);
            if (st == LAZYORM_OK) {
                lazyorm_variant_destroy(out_k);
                lazyorm_variant_destroy(out_v);
            } else {
                CHECK(out_k == nullptr && out_v == nullptr);
            }
        }
        lazyorm_clear_error();
        CHECK(g_live_allocs.load() == before);

        {
            FaultScope fault(step);
            lazyorm_list_t *lst = lazyorm_list_create_from_array(cprops, 2);
            if (lst) {
                lazyorm_list_destroy(lst);
            }
        }
        lazyorm_clear_error();
        CHECK(g_live_allocs.load() == before);

        {
            FaultScope fault(step);
            lazyorm_list_t *cnt_list = lazyorm_query_count_props(q);
            if (cnt_list) {
                lazyorm_list_destroy(cnt_list);
            }
        }
        lazyorm_clear_error();
        CHECK(g_live_allocs.load() == before);

        {
            FaultScope fault(step);
            lazyorm_join_role_t role_out = LAZYORM_JOIN_LEFT;
            lazyorm_query_t *jq_out = nullptr;
            char *jc_out = nullptr;
            char *pc_out = nullptr;
            lazyorm_status_t st = lazyorm_join_entry_at(join, 0, &role_out, &jq_out, &jc_out, &pc_out);
            if (st == LAZYORM_OK) {
                lazyorm_query_destroy(jq_out);
                lazyorm_string_free(jc_out);
                lazyorm_string_free(pc_out);
            } else {
                CHECK(jq_out == nullptr && jc_out == nullptr && pc_out == nullptr);
            }
        }
        lazyorm_clear_error();
        CHECK(g_live_allocs.load() == before);

        {
            FaultScope fault(step);
            lazyorm_query_t *cloned = lazyorm_query_clone(q);
            if (cloned) {
                lazyorm_query_destroy(cloned);
            }
        }
        lazyorm_clear_error();
        CHECK(g_live_allocs.load() == before);
    }

    CHECK(g_live_allocs.load() >= steady_allocs);

    lazyorm_join_destroy(join);
    lazyorm_row_destroy(row);
    lazyorm_transaction_destroy(tx);
    lazyorm_variant_destroy(c2);
    lazyorm_variant_destroy(c1);
    lazyorm_query_destroy(q);
}

static void test_stale_error_clearing_and_null_destroy_safety() {
    // Null destroy / free calls must be safe no-ops and must NOT clobber active last_error
    CHECK(lazyorm_query_to_sql(nullptr) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    std::string saved_err = lazyorm_last_error();

    lazyorm_variant_destroy(nullptr);
    lazyorm_list_destroy(nullptr);
    lazyorm_row_destroy(nullptr);
    lazyorm_batch_destroy(nullptr);
    lazyorm_result_row_destroy(nullptr);
    lazyorm_result_destroy(nullptr);
    lazyorm_where_destroy(nullptr);
    lazyorm_having_destroy(nullptr);
    lazyorm_filter_destroy(nullptr);
    lazyorm_query_destroy(nullptr);
    lazyorm_parameterized_query_destroy(nullptr);
    lazyorm_raw_scan_result_destroy(nullptr);
    lazyorm_raw_resolved_list_destroy(nullptr);
    lazyorm_join_destroy(nullptr);
    lazyorm_transaction_destroy(nullptr);
    lazyorm_string_free(nullptr);
    lazyorm_bytes_free(nullptr);
    lazyorm_string_array_free(nullptr, 0);

    CHECK(std::string(lazyorm_last_error()) == saved_err);

    // Every operational getter/clear function must clear stale last_error on success
    lazyorm_row_t *row = lazyorm_row_create();
    CHECK(lazyorm_query_to_sql(nullptr) == nullptr);
    CHECK(std::strlen(lazyorm_last_error()) > 0);
    CHECK(lazyorm_row_size(row) == 0);
    CHECK(std::strlen(lazyorm_last_error()) == 0);

    CHECK(lazyorm_query_to_sql(nullptr) == nullptr);
    lazyorm_row_clear(row);
    CHECK(std::strlen(lazyorm_last_error()) == 0);
    lazyorm_row_destroy(row);

    lazyorm_result_t *res = lazyorm_result_create();
    CHECK(lazyorm_query_to_sql(nullptr) == nullptr);
    CHECK(lazyorm_result_row_count(res) == 0);
    CHECK(std::strlen(lazyorm_last_error()) == 0);

    CHECK(lazyorm_query_to_sql(nullptr) == nullptr);
    CHECK(lazyorm_result_columns_size(res) == 0);
    CHECK(std::strlen(lazyorm_last_error()) == 0);
    lazyorm_result_destroy(res);

    lazyorm_join_t *join = lazyorm_join_create_mariadb();
    CHECK(lazyorm_query_to_sql(nullptr) == nullptr);
    CHECK(lazyorm_join_count(join) == 0);
    CHECK(std::strlen(lazyorm_last_error()) == 0);
    lazyorm_join_destroy(join);

    lazyorm_transaction_t *tx = lazyorm_transaction_create();
    CHECK(lazyorm_query_to_sql(nullptr) == nullptr);
    CHECK(lazyorm_transaction_count(tx) == 0);
    CHECK(std::strlen(lazyorm_last_error()) == 0);
    lazyorm_transaction_destroy(tx);
}

static void test_binary_safe_variant_strings_and_parent_child_lifetimes() {
    const long long before = g_live_allocs.load();

    const char padded_bin[] = {' ', 'A', 'b', '\0', 'C', 'd', ' '};
    lazyorm_variant_t *v = lazyorm_variant_create_string_n(padded_bin, sizeof(padded_bin));
    CHECK(v != nullptr);

    size_t len = 0;
    char *lower = lazyorm_variant_to_lower_string_n(v, &len);
    const char expected_lower[] = {' ', 'a', 'b', '\0', 'c', 'd', ' '};
    CHECK(lower != nullptr && len == sizeof(expected_lower));
    CHECK(std::memcmp(lower, expected_lower, len) == 0);
    lazyorm_string_free(lower);

    char *upper = lazyorm_variant_to_upper_string_n(v, &len);
    const char expected_upper[] = {' ', 'A', 'B', '\0', 'C', 'D', ' '};
    CHECK(upper != nullptr && len == sizeof(expected_upper));
    CHECK(std::memcmp(upper, expected_upper, len) == 0);
    lazyorm_string_free(upper);

    char *trimmed = lazyorm_variant_trim_n(v, &len);
    const char expected_trim[] = {'A', 'b', '\0', 'C', 'd'};
    CHECK(trimmed != nullptr && len == sizeof(expected_trim));
    CHECK(std::memcmp(trimmed, expected_trim, len) == 0);
    lazyorm_string_free(trimmed);
    lazyorm_variant_destroy(v);

    const char func_bin[] = {'[', 'f', 'u', 'n', 'c', ']', 'X', '\0', 'Y'};
    lazyorm_variant_t *vf = lazyorm_variant_create_string_n(func_bin, sizeof(func_bin));
    char *clean = lazyorm_variant_to_clean_string_n(vf, &len);
    const char expected_clean[] = {'X', '\0', 'Y'};
    CHECK(clean != nullptr && len == 3 && std::memcmp(clean, expected_clean, 3) == 0);
    lazyorm_string_free(clean);

    char *bt = lazyorm_variant_set_backtick_n(vf, &len);
    CHECK(bt != nullptr && len == 3 && std::memcmp(bt, expected_clean, 3) == 0);
    lazyorm_string_free(bt);

    char *dq = lazyorm_variant_set_double_quote_n(vf, &len);
    CHECK(dq != nullptr && len == 3 && std::memcmp(dq, expected_clean, 3) == 0);
    lazyorm_string_free(dq);
    lazyorm_variant_destroy(vf);

    // Parent destroyed BEFORE child: Result -> ResultRow (shared schema via std::shared_ptr)
    lazyorm_result_t *res = lazyorm_result_create();
    const char *cols[2] = {"id", "name"};
    CHECK(lazyorm_result_set_column_names(res, cols, 2) == LAZYORM_OK);
    lazyorm_result_row_t *rrow = lazyorm_result_row_create();
    lazyorm_variant_t *v_id = lazyorm_variant_create_i32(7);
    lazyorm_variant_t *v_nm = lazyorm_variant_create_string("Grace");
    CHECK(lazyorm_result_row_insert(rrow, "id", v_id) == LAZYORM_OK);
    CHECK(lazyorm_result_row_insert(rrow, "name", v_nm) == LAZYORM_OK);
    CHECK(lazyorm_result_push_row(res, rrow) == LAZYORM_OK);
    lazyorm_variant_destroy(v_id);
    lazyorm_variant_destroy(v_nm);
    lazyorm_result_row_destroy(rrow);

    lazyorm_result_row_t *child_row = lazyorm_result_row_at(res, 0);
    lazyorm_result_row_t *oob_row = lazyorm_result_value_at(res, 99);
    // Destroy parent Result first!
    lazyorm_result_destroy(res);

    // Child ResultRow and schema-attached OOB ResultRow must remain 100% valid!
    lazyorm_variant_t *cell = lazyorm_result_row_value_by_name(child_row, "name", nullptr);
    CHECK(cell != nullptr);
    char *cell_str = lazyorm_variant_to_string(cell);
    CHECK(cell_str != nullptr && std::strcmp(cell_str, "Grace") == 0);
    lazyorm_string_free(cell_str);
    lazyorm_variant_destroy(cell);

    char *row_json = lazyorm_result_row_to_string(child_row);
    CHECK(row_json != nullptr && std::strstr(row_json, "Grace") != nullptr);
    lazyorm_string_free(row_json);

    lazyorm_variant_t *v_oob = lazyorm_variant_create_string("Attached");
    CHECK(lazyorm_result_row_insert(oob_row, "name", v_oob) == LAZYORM_OK);
    lazyorm_variant_destroy(v_oob);
    lazyorm_variant_t *oob_at1 = lazyorm_result_row_value_by_index(oob_row, 1);
    char *oob_s = lazyorm_variant_to_string(oob_at1);
    CHECK(oob_s != nullptr && std::strcmp(oob_s, "Attached") == 0);
    lazyorm_string_free(oob_s);
    lazyorm_variant_destroy(oob_at1);

    lazyorm_result_row_destroy(oob_row);
    lazyorm_result_row_destroy(child_row);

    CHECK(g_live_allocs.load() == before);
}

int main() {
    test_list_create_from_array_no_leak_on_failure();
    test_oom_exception_containment_and_noexcept_error_reporting();
    test_stale_error_clearing_and_null_destroy_safety();
    test_binary_safe_variant_strings_and_parent_child_lifetimes();
    std::cout << "test_memory_audit passed!\n";
    return 0;
}
