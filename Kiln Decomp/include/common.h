#ifndef K22_COMMON_H
#define K22_COMMON_H

/* =========================================================================
 * Kabus 22 (Acknex A6.31) Common Types, Fixed-Point Macros & ABI Assertions
 * ========================================================================= */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef uint8_t  u8;
typedef int8_t   s8;
typedef uint16_t u16;
typedef int16_t  s16;
typedef uint32_t u32;
typedef int32_t  s32;
typedef uint64_t u64;
typedef int64_t  s64;
typedef float    f32;
typedef double   f64;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef ABS
#define ABS(x) ((x) < 0 ? -(x) : (x))
#endif
#ifndef ARRAY_COUNT
#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#endif

#define ACKNEX_FIXED_SCALE_F      1024.0f
#define ACKNEX_ERR_OUT_OF_MEMORY  0x03EC
#define ACKNEX_ERR_WRS_OVERFLOW   0x03EE

#if defined(__i386__) || defined(_M_IX86)
#define K22_ASSERT_X86_LAYOUT(cond, msg) _Static_assert((cond), msg)
#else
#define K22_ASSERT_X86_LAYOUT(cond, msg)
#endif

#endif /* K22_COMMON_H */
