#ifndef LAZYORM_C_EXPORT_H
#define LAZYORM_C_EXPORT_H

#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(LAZYORM_WRAPPER_BUILDING)
#    define LAZYORM_C_API __declspec(dllexport)
#  elif defined(LAZYORM_WRAPPER_STATIC)
#    define LAZYORM_C_API
#  else
#    define LAZYORM_C_API __declspec(dllimport)
#  endif
#else
#  if defined(__GNUC__) && __GNUC__ >= 4
#    define LAZYORM_C_API __attribute__((visibility("default")))
#  else
#    define LAZYORM_C_API
#  endif
#endif

#ifdef __cplusplus
#  define LAZYORM_C_EXTERN_BEGIN extern "C" {
#  define LAZYORM_C_EXTERN_END }
#else
#  define LAZYORM_C_EXTERN_BEGIN
#  define LAZYORM_C_EXTERN_END
#endif

#endif /* LAZYORM_C_EXPORT_H */
