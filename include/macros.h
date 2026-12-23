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

/* Alignment of a variable the hardware reads or writes (DMA, RSP, RDP) or a thread's stack: a
 * current GCC only aligns by element type. The SN toolchain aligns every variable by its size. */
#ifdef MODERN_GCC
#define ALIGNED(n) __attribute__((aligned(n)))
#else
#define ALIGNED(n)
#endif

/* lo <= x < hi as two compares: cc1n64 folds `x >= lo && x < hi` into one unsigned test. */
#define IN_RANGE(x, lo, hi) ((x) >= (lo) ? (x) < (hi) : FALSE)

/* Cartridge address of a ROM offset (PI domain 1 through KSEG1), e.g. CART(<segment>_ROM_START). */
#define CART(rom) ((u32)(rom) + 0xB0000000)

/* Global symbol `name` at `base` + `off`: a field the code reaches through a symbol of its own. */
#define FIELD_SYMBOL(name, base, off) __asm__(".globl " #name "\n" #name " = " #base " + " #off "\n")

#endif
