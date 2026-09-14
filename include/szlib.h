/*
 *  szlib.h
 *  Steve Zelenak <szelenak@protonmail.com>
 *  Mon May 11 08:53:06 EDT 2026
 *
 *  Lightweight, header-only C/C++ utility library.
 *  Platform/compiler detection, debug helpers, assertions, and common macros.
 *  No external dependencies. Compatible with C99 and C++11 or later.
 */

#ifndef SZLIB_H
#define SZLIB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*=========================================================================*
 *  Platform detection
 *=========================================================================*/

#if defined(_WIN32)
#    define SZ_PLATFORM_WINDOWS 1
#else
#    define SZ_PLATFORM_WINDOWS 0
#endif

#if defined(__linux__)
#    define SZ_PLATFORM_LINUX 1
#else
#    define SZ_PLATFORM_LINUX 0
#endif

#if defined(__APPLE__)
#    define SZ_PLATFORM_MACOS 1
#else
#    define SZ_PLATFORM_MACOS 0
#endif

/*=========================================================================*
 *  Compiler detection
 *=========================================================================*/

#if defined(_MSC_VER)
#    define SZ_COMPILER_MSVC 1
#else
#    define SZ_COMPILER_MSVC 0
#endif

#if defined(__GNUC__) && !defined(__clang__)
#    define SZ_COMPILER_GCC 1
#else
#    define SZ_COMPILER_GCC 0
#endif

#if defined(__clang__)
#    define SZ_COMPILER_CLANG 1
#else
#    define SZ_COMPILER_CLANG 0
#endif

/*=========================================================================*
 *  Constants
 *=========================================================================*/

#define SZ_KIB ((size_t)1024)
#define SZ_MIB (SZ_KIB * SZ_KIB)
#define SZ_GIB (SZ_KIB * SZ_MIB)

/*=========================================================================*
 *  General helpers
 *=========================================================================*/

#define SZ_UNUSED(x) ((void)(x))
#define SZ_ARRAY_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

/*=========================================================================*
 *  Debug helpers
 *=========================================================================*/

#if defined(SZ_DEBUG) || defined(_DEBUG)
#    define SZ_DBG(...)                                                                                                \
        do                                                                                                             \
        {                                                                                                              \
            fprintf(stderr, "[DEBUG] %s:%d: ", __FILE__, __LINE__);                                                    \
            fprintf(stderr, __VA_ARGS__);                                                                              \
            fprintf(stderr, "\n");                                                                                     \
        } while (0)
#else
#    define SZ_DBG(...) ((void)0)
#endif

#if SZ_PLATFORM_WINDOWS && SZ_COMPILER_MSVC && (defined(SZ_DEBUG) || defined(_DEBUG))
#    include <wchar.h>

#    define SZ_DBGW(...)                                                                                               \
        do                                                                                                             \
        {                                                                                                              \
            fwprintf(stderr, L"[DEBUG] %ls:%d: %ls(): ", __FILEW__, __LINE__, __FUNCTIONW__);                          \
            fwprintf(stderr, __VA_ARGS__);                                                                             \
            fwprintf(stderr, L"\n");                                                                                   \
        } while (0)
#else
#    define SZ_DBGW(...) ((void)0)
#endif

#if SZ_COMPILER_MSVC
#    define SZ_DEBUG_BREAK() __debugbreak()
#elif SZ_COMPILER_CLANG
#    define SZ_DEBUG_BREAK() __builtin_debugtrap()
#elif SZ_COMPILER_GCC
#    define SZ_DEBUG_BREAK() __builtin_trap()
#else
#    define SZ_DEBUG_BREAK() ((void)0)
#endif

/*=========================================================================*
 *  Diagnostics
 *=========================================================================*/

#define SZ_NOT_IMPLEMENTED()                                                                                           \
    do                                                                                                                 \
    {                                                                                                                  \
        fprintf(stderr, "[NOT IMPLEMENTED] %s:%d: %s()\n", __FILE__, __LINE__, __func__);                              \
        SZ_DEBUG_BREAK();                                                                                              \
        abort();                                                                                                       \
    } while (0)

/*=========================================================================*
 *  Assertions
 *=========================================================================*/

#if defined(NDEBUG)

#    define SZ_ASSERT(expr) ((void)sizeof((expr)))

#else

#    define SZ_ASSERT(expr)                                                                                            \
        do                                                                                                             \
        {                                                                                                              \
            if (!(expr))                                                                                               \
            {                                                                                                          \
                fprintf(stderr, "[ASSERT] %s:%d: %s\n", __FILE__, __LINE__, #expr);                                    \
                SZ_DEBUG_BREAK();                                                                                      \
                abort();                                                                                               \
            }                                                                                                          \
        } while (0)

#endif

#define SZ_TODO(msg)                                                                                                   \
    do                                                                                                                 \
    {                                                                                                                  \
        fprintf(stderr, "[TODO] %s:%d: %s\n", __FILE__, __LINE__, msg);                                                \
    } while (0)

/*=========================================================================*
 *  Helpers
 *=========================================================================*/

#ifdef __cplusplus
template <typename T> inline T sz_min(T a, T b)
{
    return a < b ? a : b;
}
template <typename T> inline T sz_max(T a, T b)
{
    return a > b ? a : b;
}
template <typename T> inline T sz_clamp(T x, T lo, T hi)
{
    return sz_max(lo, sz_min(x, hi));
}

#    define SZ_MIN(a, b) sz_min((a), (b))
#    define SZ_MAX(a, b) sz_max((a), (b))
#    define SZ_CLAMP(x, lo, hi) sz_clamp((x), (lo), (hi))
#else
#    define SZ_MIN(a, b) ((a) < (b) ? (a) : (b))
#    define SZ_MAX(a, b) ((a) > (b) ? (a) : (b))
#    define SZ_CLAMP(x, lo, hi) SZ_MAX((lo), SZ_MIN((x), (hi)))
#endif

static inline char sz_path_separator(void)
{
#if SZ_PLATFORM_WINDOWS
    return '\\';
#else
    return '/';
#endif
}

#ifdef __cplusplus
extern "C"
{
#endif

    static inline bool sz_is_null_or_empty(const char* str)
    {
        return str == NULL || str[0] == '\0';
    }

    static inline bool sz_streq(const char* a, const char* b)
    {
        if (a == NULL || b == NULL)
        {
            return false;
        }

        return strcmp(a, b) == 0;
    }

#ifdef __cplusplus
}
#endif

#endif /* SZLIB_H */

