#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdarg.h>
#include <assert.h>

// Signed integers
typedef int8_t   i8;
typedef int16_t  i16;
typedef int32_t  i32;
typedef int64_t  i64;

// Unsigned integers
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

// Pointer-sized integers
typedef ptrdiff_t isize;
typedef size_t    usize;

// Floating-point types
typedef float  f32;
typedef double f64;

// Compile-time checks to guarantee exact floating-point sizes
_Static_assert(sizeof(f32) == 4, "f32 must be 32 bits");
_Static_assert(sizeof(f64) == 8, "f64 must be 64 bits");

// Logging to stderr with automatic newline.
// C has no variadic templates, so this is printf-style.
// __attribute__((format)) isn't available on MSVC; on GCC/Clang it catches mismatches.
#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 1, 2)))
#endif
static inline void log(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
}

#define check(expr)  do { if (!(expr)) return false; } while (0)
#define checkc(expr) do { if (!(expr)) return 1; } while (0)

#define null NULL


