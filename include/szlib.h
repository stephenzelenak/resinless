/*
 *  szlib.h
 *  Steve Zelenak <szelenak@protonmail.com>
 *  Mon May 11 08:53:06 EDT 2026
 *
 *  Lightweight, header-only C/C++ utility library.
 *  Platform/compiler detection, debug helpers, assertions, and common macros.
 *  No dependencies beyond the standard library. Compatible with C99 and C++11 or later.
 */

#ifndef SZLIB_H
#define SZLIB_H

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef __cplusplus
#    include <stdbool.h>
#endif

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

#if defined(__FreeBSD__)
#    define SZ_PLATFORM_FREEBSD 1
#else
#    define SZ_PLATFORM_FREEBSD 0
#endif

#if defined(__APPLE__)
#    define SZ_PLATFORM_APPLE 1
#else
#    define SZ_PLATFORM_APPLE 0
#endif

#define SZ_PLATFORM_UNKNOWN (!SZ_PLATFORM_WINDOWS && !SZ_PLATFORM_LINUX && !SZ_PLATFORM_FREEBSD && !SZ_PLATFORM_APPLE)

/*=========================================================================*
 *  Compiler detection
 *=========================================================================*/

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

#if defined(_MSC_VER) && !defined(__clang__)
#    define SZ_COMPILER_MSVC 1
#else
#    define SZ_COMPILER_MSVC 0
#endif

#define SZ_COMPILER_UNKNOWN (!SZ_COMPILER_MSVC && !SZ_COMPILER_GCC && !SZ_COMPILER_CLANG)

/*=========================================================================*
 *  Constants
 *=========================================================================*/

#define SZ_KIB ((size_t)1024)
#define SZ_MIB (SZ_KIB * SZ_KIB)
#define SZ_GIB (SZ_KIB * SZ_MIB)

/*=========================================================================*
 *  Debug helpers
 *=========================================================================*/

#ifndef SZ_DEBUG_ENABLED
#    if defined(NDEBUG)
#        define SZ_DEBUG_ENABLED 0
#    else
#        define SZ_DEBUG_ENABLED 1
#    endif
#endif

#if SZ_COMPILER_GCC || SZ_COMPILER_CLANG
#    define SZ_PRINTF_LIKE(fmt, args) __attribute__((format(printf, fmt, args)))
#else
#    define SZ_PRINTF_LIKE(fmt, args)
#endif

static inline SZ_PRINTF_LIKE(5, 6) void sz_diagf_(const char* level, const char* file, int line, const char* func,
                                                  const char* fmt, ...)
{
    va_list args;

    fprintf(stderr, "[%s] %s:%d: %s()", level, file, line, func);

    if (fmt != NULL)
    {
        fputs(": ", stderr);

        va_start(args, fmt);
        vfprintf(stderr, fmt, args);
        va_end(args);
    }

    fputc('\n', stderr);
    fflush(stderr);
}

#if SZ_DEBUG_ENABLED
#    define SZ_DBG(...) sz_diagf_("DEBUG", __FILE__, __LINE__, __func__, __VA_ARGS__)
#else
#    define SZ_DBG(...) ((void)0)
#endif

#ifndef SZ_DEBUG_BREAK
#    if SZ_DEBUG_ENABLED
#        if SZ_COMPILER_GCC && (defined(__i386__) || defined(__x86_64__))
#            define SZ_DEBUG_BREAK() __asm__ volatile("int3")
#        elif SZ_COMPILER_CLANG
#            define SZ_DEBUG_BREAK() __builtin_debugtrap()
#        elif SZ_COMPILER_MSVC
#            include <intrin.h>
#            define SZ_DEBUG_BREAK() __debugbreak()
#        elif !SZ_PLATFORM_WINDOWS
#            include <signal.h>
#            define SZ_DEBUG_BREAK() ((void)raise(SIGTRAP))
#        else
#            define SZ_DEBUG_BREAK() ((void)0)
#        endif
#    else
#        define SZ_DEBUG_BREAK() ((void)0)
#    endif
#endif

/*=========================================================================*
 *  Diagnostics
 *=========================================================================*/

#if SZ_DEBUG_ENABLED
#    define SZ_ASSERT(expr)                                                                                            \
        do                                                                                                             \
        {                                                                                                              \
            if (!(expr))                                                                                               \
            {                                                                                                          \
                sz_diagf_("ASSERT", __FILE__, __LINE__, __func__, "%s", #expr);                                        \
                SZ_DEBUG_BREAK();                                                                                      \
                abort();                                                                                               \
            }                                                                                                          \
        } while (0)
#else
#    define SZ_ASSERT(expr) ((void)sizeof(!(expr)))
#endif

#define SZ_PANIC(...)                                                                                                  \
    do                                                                                                                 \
    {                                                                                                                  \
        sz_diagf_("PANIC", __FILE__, __LINE__, __func__, __VA_ARGS__);                                                 \
        SZ_DEBUG_BREAK();                                                                                              \
        abort();                                                                                                       \
    } while (0)

#define SZ_NOT_IMPLEMENTED()                                                                                           \
    do                                                                                                                 \
    {                                                                                                                  \
        sz_diagf_("NOT IMPLEMENTED", __FILE__, __LINE__, __func__, NULL);                                              \
        SZ_DEBUG_BREAK();                                                                                              \
        abort();                                                                                                       \
    } while (0)

#if SZ_DEBUG_ENABLED
#    define SZ_TODO(...) sz_diagf_("TODO", __FILE__, __LINE__, __func__, __VA_ARGS__)
#else
#    define SZ_TODO(...) ((void)0)
#endif

/*=========================================================================*
 *  Helpers
 *=========================================================================*/

#define SZ_UNUSED(x) ((void)(x))
#define SZ_ARRAY_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

#ifdef __cplusplus
template <typename T> constexpr T sz_min(T a, T b)
{
    return a < b ? a : b;
}

template <typename T> constexpr T sz_max(T a, T b)
{
    return a > b ? a : b;
}

template <typename T> constexpr T sz_clamp(T x, T lo, T hi)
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
#endif /* __cplusplus */

static inline char sz_path_separator(void)
{
#if SZ_PLATFORM_WINDOWS
    return '\\';
#else
    return '/';
#endif
}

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

#endif /* SZLIB_H */
