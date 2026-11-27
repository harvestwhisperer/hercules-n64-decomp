#ifndef MACROS_H
#define MACROS_H

/* Compile-time size/offset checks usable by GCC 2.7.2 (no _Static_assert). */
#define ATLAS_CAT_(a, b) a##b
#define ATLAS_CAT(a, b) ATLAS_CAT_(a, b)
#define STATIC_ASSERT(cond, tag) typedef char ATLAS_CAT(static_assert_, tag)[(cond) ? 1 : -1]
#define SIZE_ASSERT(type, size) STATIC_ASSERT(sizeof(type) == (size), size_##type)
#define OFFSET_ASSERT(type, field, off) \
    STATIC_ASSERT((unsigned long)&((type *)0)->field == (off), off_##type##_##field)

#define ARRAY_COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))
#define ABS(x) ((x) >= 0 ? (x) : -(x))

#endif
