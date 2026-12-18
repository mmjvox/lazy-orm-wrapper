#include "internal.hpp"
#include "lazyorm_c/join.h"

extern "C" {

lazyorm_join_t *lazyorm_join_create_mariadb(void) {
    return lazyorm_wrap::guard_ptr<lazyorm_join_t>([]() {
        return new lazyorm_join{LAZYORM_KIND_MARIADB, std::make_unique<LazyOrm::JoinMariadb>()};
    });
}

lazyorm_join_t *lazyorm_join_create_for_dbms(lazyorm_dbms_type_t dbms) {
    return lazyorm_wrap::guard_ptr<lazyorm_join_t>([dbms]() -> lazyorm_join_t * {
        switch (dbms) {
        case LAZYORM_DBMS_MARIADB:
            return new lazyorm_join{LAZYORM_KIND_MARIADB, std::make_unique<LazyOrm::JoinMariadb>()};
        case LAZYORM_DBMS_POSTGRES:
        case LAZYORM_DBMS_SQLITE3:
            lazyorm_wrap::set_last_error("Join builder is only supported for MariaDB in lazy-orm-cpp");
            return nullptr;
        }
        lazyorm_wrap::set_last_error("Invalid DBMS type");
        return nullptr;
    });
}

lazyorm_join_t *lazyorm_join_clone(const lazyorm_join_t *src) {
    return lazyorm_wrap::guard_ptr<lazyorm_join_t>([src]() -> lazyorm_join_t * {
        if (!src || !src->ptr) {
            lazyorm_wrap::set_last_error("Null join handle");
            return nullptr;
        }
        const auto *mj = static_cast<const LazyOrm::JoinMariadb *>(src->ptr.get());
        return new lazyorm_join{src->kind, std::make_unique<LazyOrm::JoinMariadb>(*mj)};
    });
}

lazyorm_status_t lazyorm_join_assign(lazyorm_join_t *dst, const lazyorm_join_t *src) {
    return lazyorm_wrap::guard_status([dst, src]() {
        if (!dst || !dst->ptr || !src || !src->ptr) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null join handle");
        }
        *dst->ptr = *src->ptr;
        return LAZYORM_OK;
    });
}

void lazyorm_join_destroy(lazyorm_join_t *join) {
    lazyorm_wrap::destroy_ptr(join);
}

lazyorm_status_t lazyorm_join_set_primary(lazyorm_join_t *join, const lazyorm_query_t *primary) {
    return lazyorm_wrap::guard_status([join, primary]() {
        if (!join || !join->ptr || !primary || !primary->ptr) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null join or primary query handle");
        }
        (*join->ptr)[LazyOrm::Primary] = LazyOrm::LazyOrm(*primary->ptr);
        return LAZYORM_OK;
    });
}

lazyorm_query_t *lazyorm_join_primary(const lazyorm_join_t *join) {
    return lazyorm_wrap::guard_ptr<lazyorm_query_t>([join]() -> lazyorm_query_t * {
        if (!join || !join->ptr) {
            lazyorm_wrap::set_last_error("Null join handle");
            return nullptr;
        }
        return new lazyorm_query{LAZYORM_KIND_GENERIC,
                                 std::make_unique<LazyOrm::LazyOrm>(join->ptr->primaryOne())};
    });
}

lazyorm_status_t lazyorm_join_add(lazyorm_join_t *join,
                                  lazyorm_join_role_t role,
                                  const lazyorm_query_t *joined_query,
                                  const char *joined_column,
                                  const char *primary_column) {
    return lazyorm_wrap::guard_status([join, role, joined_query, joined_column, primary_column]() {
        if (!join || !join->ptr || !joined_query || !joined_query->ptr) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null join or query handle");
        }
        if (!joined_column || !primary_column) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Null join column name");
        }
        LazyOrm::JoinRole jr;
        if (!lazyorm_wrap::to_join_role(role, jr)) {
            return lazyorm_wrap::fail_status(LAZYORM_ERR_INVALID_ARG, "Invalid join role");
        }
        (*join->ptr)[LazyOrm::Joins].emplace_back(
            jr,
            LazyOrm::LazyOrm(*joined_query->ptr),
            std::string(joined_column),
            std::string(primary_column));
        return LAZYORM_OK;
    });
}

size_t lazyorm_join_count(const lazyorm_join_t *join) {
    return lazyorm_wrap::guard_val<size_t>(0, [join]() -> size_t {
        if (!join || !join->ptr) return 0;
        return (*join->ptr)[LazyOrm::Joins].size();
    });
}

lazyorm_status_t lazyorm_join_entry_at(const lazyorm_join_t *join,
                                       size_t index,
                                       lazyorm_join_role_t *out_role,
                                       lazyorm_query_t **out_joined_query,
                                       char **out_joined_column,
                                       char **out_primary_column) {
    if (out_joined_query) *out_joined_query = nullptr;
    if (out_joined_column) *out_joined_column = nullptr;
    if (out_primary_column) *out_primary_column = nullptr;
    return lazyorm_wrap::guard_status(
        [join, index, out_role, out_joined_query, out_joined_column, out_primary_column]() {
            if (!join || !join->ptr) return lazyorm_wrap::fail_status(LAZYORM_ERR_NULL_HANDLE, "Null join handle");
            const auto &vec = (*join->ptr)[LazyOrm::Joins];
            if (index >= vec.size()) return lazyorm_wrap::fail_status(LAZYORM_ERR_OUT_OF_RANGE, "Join entry index out of range");
            const auto &entry = vec[index];

            std::unique_ptr<lazyorm_query> q_guard;
            char *jc_ptr = nullptr;
            char *pc_ptr = nullptr;
            if (out_joined_query) {
                q_guard = std::make_unique<lazyorm_query>(lazyorm_query{
                    LAZYORM_KIND_GENERIC,
                    std::make_unique<LazyOrm::LazyOrm>(entry.joinedOne)});
            }
            if (out_joined_column) {
                jc_ptr = lazyorm_wrap::dup_cstr(entry.joinedColumn);
                if (!jc_ptr) return LAZYORM_ERR_EXCEPTION;
            }
            if (out_primary_column) {
                pc_ptr = lazyorm_wrap::dup_cstr(entry.primaryColumn);
                if (!pc_ptr) {
                    std::free(jc_ptr);
                    return LAZYORM_ERR_EXCEPTION;
                }
            }

            if (out_role) *out_role = static_cast<lazyorm_join_role_t>(entry.joinRole);
            if (out_joined_query) *out_joined_query = q_guard.release();
            if (out_joined_column) *out_joined_column = jc_ptr;
            if (out_primary_column) *out_primary_column = pc_ptr;
            return LAZYORM_OK;
        });
}

void lazyorm_join_clear(lazyorm_join_t *join) {
    lazyorm_wrap::guard_void([join]() {
        if (join && join->ptr) {
            (*join->ptr)[LazyOrm::Joins].clear();
        }
    });
}

char *lazyorm_join_to_sql(const lazyorm_join_t *join) {
    return lazyorm_wrap::guard_ptr<char>([join]() -> char * {
        if (!join || !join->ptr) {
            lazyorm_wrap::set_last_error("Null join handle");
            return nullptr;
        }
        const std::string sql = join->ptr->queryString();
        if (sql.empty()) {
            lazyorm_wrap::set_last_error("Join SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_join_to_sql_trimmed(const lazyorm_join_t *join) {
    return lazyorm_wrap::guard_ptr<char>([join]() -> char * {
        if (!join || !join->ptr) {
            lazyorm_wrap::set_last_error("Null join handle");
            return nullptr;
        }
        const std::string sql = join->ptr->query_with_trim_consecutive_spaces();
        if (sql.empty()) {
            lazyorm_wrap::set_last_error("Join SQL generation failed (empty SQL produced)");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(sql);
    });
}

char *lazyorm_join_properties_to_joined_string(const lazyorm_join_t *join, const lazyorm_query_t *query) {
    return lazyorm_wrap::guard_ptr<char>([join, query]() -> char * {
        if (!join || !join->ptr || !query || !query->ptr) {
            lazyorm_wrap::set_last_error("Null join or query handle");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(
            join->ptr->propertiesToJoinedString(LazyOrm::LazyOrm(*query->ptr)));
    });
}

char *lazyorm_join_joined_to_string(const lazyorm_join_t *join, size_t index) {
    return lazyorm_wrap::guard_ptr<char>([join, index]() -> char * {
        if (!join || !join->ptr) {
            lazyorm_wrap::set_last_error("Null join handle");
            return nullptr;
        }
        const auto &vec = (*join->ptr)[LazyOrm::Joins];
        if (index >= vec.size()) {
            lazyorm_wrap::set_last_error("Join entry index out of range");
            return nullptr;
        }
        return lazyorm_wrap::dup_cstr(join->ptr->joinedToString(vec[index]));
    });
}

char *lazyorm_join_format_joined(const lazyorm_join_t *join,
                                 lazyorm_join_role_t role,
                                 const lazyorm_query_t *joined_query,
                                 const char *joined_column,
                                 const char *primary_column) {
    return lazyorm_wrap::guard_ptr<char>([join, role, joined_query, joined_column, primary_column]() -> char * {
        if (!join || !join->ptr || !joined_query || !joined_query->ptr) {
            lazyorm_wrap::set_last_error("Null join or query handle");
            return nullptr;
        }
        if (!joined_column || !primary_column) {
            lazyorm_wrap::set_last_error("Null join column name");
            return nullptr;
        }
        LazyOrm::JoinRole jr;
        if (!lazyorm_wrap::to_join_role(role, jr)) {
            lazyorm_wrap::set_last_error("Invalid join role");
            return nullptr;
        }
        LazyOrm::Joined entry(jr, LazyOrm::LazyOrm(*joined_query->ptr),
                              std::string(joined_column), std::string(primary_column));
        return lazyorm_wrap::dup_cstr(join->ptr->joinedToString(entry));
    });
}

} // extern "C"
