#include "common.h"
#include "stdarg.h"
#include "src/game/core/sprintf.h"
#include "src/game/core/string.h"

#ifdef NON_MATCHING
/* Differs in scheduling and register use (fmt lives on the stack: va_start takes its address). */
/* Formats %c/%C, %s, %d, %x and %2d..%5d (right-aligned in at least width + 1 columns). */
char *sprintf(char *buf, const char *fmt, ...) {
    va_list ap;
    char *p = buf;
    char *s;
    u8 width;

    va_start(ap, fmt);
    while (*fmt != '\0') {
        if (*fmt++ == '%') {
            switch (*fmt) {
                case 'C':
                case 'c':
                    *p++ = va_arg(ap, char);
                    break;
                case 's':
                    s = va_arg(ap, char *);
                    memcpy(p, s, strlen(s) + 1);
                    p += strlen(p);
                    break;
                case '2':
                    width = 2;
                    goto skip_width;
                case '3':
                    width = 3;
                    goto skip_width;
                case '4':
                    width = 4;
                    goto skip_width;
                case '5':
                    width = 5;
                skip_width:
                    fmt++;
                    goto print_d;
                case 'd':
                    width = 0;
                print_d:
                    itoa(va_arg(ap, s32), p, 10);
                    while (strlen(p) <= width) {
                        memmove(p + 1, p, strlen(p) + 1);
                        *p = ' ';
                    }
                    p += strlen(p);
                    break;
                case 'x':
                    itoa(va_arg(ap, s32), p, 16);
                    p += strlen(p);
                    break;
            }
            fmt++;
        } else {
            *p++ = fmt[-1];
        }
    }
    *p = '\0';
    return buf;
}
#else
INCLUDE_ASM("src/game/core/sprintf", sprintf);
#endif
