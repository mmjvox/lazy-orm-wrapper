#ifndef LAZYORM_C_CORE_H
#define LAZYORM_C_CORE_H

#include "types.h"

LAZYORM_C_EXTERN_BEGIN

/**
 * Returns the static null-terminated version string of the wrapper library.
 * Do not free the returned pointer.
 */
LAZYORM_C_API const char *lazyorm_wrapper_version(void);

/**
 * Returns the static null-terminated version string of the underlying lazy-orm-cpp library.
 * Do not free the returned pointer.
 */
LAZYORM_C_API const char *lazyorm_library_version(void);

/**
 * Returns the last error message recorded on the current thread, or "" if none.
 * The returned pointer is valid until the next lazyorm_* call on the same thread.
 * Do not free the returned pointer.
 */
LAZYORM_C_API const char *lazyorm_last_error(void);

/**
 * Clears the last error message recorded on the current thread.
 */
LAZYORM_C_API void lazyorm_clear_error(void);

/**
 * Frees a heap-allocated string returned by any lazyorm_* function that transfers ownership.
 * Safe to call with NULL.
 */
LAZYORM_C_API void lazyorm_string_free(char *str);

/**
 * Frees a heap-allocated byte buffer returned by lazyorm_variant_to_blob().
 * Safe to call with NULL.
 */
LAZYORM_C_API void lazyorm_bytes_free(void *ptr);

/**
 * Frees an array of heap-allocated strings (such as column names or keys).
 * Safe to call with NULL.
 */
LAZYORM_C_API void lazyorm_string_array_free(char **arr, size_t count);

LAZYORM_C_EXTERN_END

#endif /* LAZYORM_C_CORE_H */
