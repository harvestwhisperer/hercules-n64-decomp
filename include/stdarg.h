#ifndef STDARG_H
#define STDARG_H

/* Variable arguments as the game's sprintf reads them: `ap` points at the previous argument;
 * va_arg steps to the next 4-byte slot and reads the value right-aligned in it. Int-sized and
 * smaller types only. */
#ifdef MODERN_GCC
/* A current GCC may keep `last` in a register, so its address says nothing about the others. */
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#else
typedef char *va_list;
#define va_start(ap, last) ((ap) = (va_list)&(last))
#define va_arg(ap, type) (((type *)(((ap) = (va_list)(((s32)(ap) + 7) & -4)) + 4))[-1])
#define va_end(ap)
#endif

#endif
