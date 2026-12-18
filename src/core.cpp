#include "internal.hpp"
#include "lazyorm_c/core.h"

namespace lazyorm_wrap {

namespace {
thread_local std::string g_last_error;
thread_local const char *g_fallback_error = nullptr;
} // namespace

void set_last_error(const char *msg) noexcept {
    g_fallback_error = nullptr;
    const char *text = msg ? msg : "Operation failed";
    try {
        g_last_error.assign(text);
    } catch (...) {
        g_last_error.clear();
        g_fallback_error = "Out of memory";
    }
}

void set_last_error(const std::string &msg) noexcept {
    g_fallback_error = nullptr;
    try {
        g_last_error.assign(msg.data(), msg.size());
    } catch (...) {
        g_last_error.clear();
        g_fallback_error = "Out of memory";
    }
}

void clear_last_error() noexcept {
    g_fallback_error = nullptr;
    g_last_error.clear();
}

const char *get_last_error() noexcept {
    if (g_fallback_error) {
        return g_fallback_error;
    }
    return g_last_error.c_str();
}

} // namespace lazyorm_wrap

extern "C" {

const char *lazyorm_wrapper_version(void) {
#ifdef WRAPPER_VERSION
    return WRAPPER_VERSION;
#else
    return "0.0.0";
#endif
}

const char *lazyorm_library_version(void) {
    return LazyOrm::AbstractLazy::version ? LazyOrm::AbstractLazy::version : "";
}

const char *lazyorm_last_error(void) {
    return lazyorm_wrap::get_last_error();
}

void lazyorm_clear_error(void) {
    lazyorm_wrap::clear_last_error();
}

void lazyorm_string_free(char *str) {
    std::free(str);
}

void lazyorm_bytes_free(void *ptr) {
    std::free(ptr);
}

void lazyorm_string_array_free(char **arr, size_t count) {
    if (!arr) {
        return;
    }
    for (size_t i = 0; i < count; ++i) {
        std::free(arr[i]);
    }
    std::free(arr);
}

} // extern "C"
