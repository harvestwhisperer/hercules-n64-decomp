#include "common.h"
#include "src/game/core/string.h"
#include "src/game/world/motion.h"

static char sDigitChars[32] = "0123456789ABCDEF"; /* "0123456789ABCDEF" */
u8 gFont0Glyphs[24192] = {
#include "assets/code/gFont0Glyphs.inc.c"
};

/* Like the C library's, unless noted. */
s32 strcmp(char *a, char *b) {
    if (*a != *b) {
        return *a - *b;
    }
    if (*a == '\0') {
        return 0;
    }
    return strcmp(a + 1, b + 1);
}

u32 strlen(char *s) {
    s32 n = 0;
loop:
    if (*s++ == '\0') {
        return n;
    }
    n++;
    goto loop;
}

/* Returns the end of `dst`. */
char *memcpy(char *dst, char *src, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        *dst++ = *src++;
    }
    return dst;
}

char *strchr(char *s, char c) {
    char ch;
loop:
    ch = *s++;
    if (ch != '\0') {
        if (ch != c) {
            goto loop;
        }
        return s - 1;
    }
    return NULL;
}

char *memmove(char *dst, char *src, s32 n) {
    char *d = dst;
    char *s = src;
    s32 i;

    if (d != s) {
        if (s < d) {
            d += n;
            s += n;
            for (i = 0; i < n; i++) {
                *--d = *--s;
            }
        } else {
            for (i = 0; i < n; i++) {
                *d++ = *s++;
            }
        }
    }
    return dst;
}

/* Returns the end of `dst`. */
char *memset(char *dst, s32 c, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        *dst++ = c;
    }
    return dst;
}

char *strcpy(char *dst, char *src) {
    char *d = dst;
    char c;

    do {
        c = *src++;
        *d++ = c;
    } while (c != '\0');
    return dst;
}

/* Copies at most `n` characters, then terminates (writes up to n + 1 bytes). */
char *strncpy(char *dst, char *src, s32 n) {
    char *d = dst;
    char c;

    do {
        c = *src++;
        *d++ = c;
        if (c == '\0') {
            return dst;
        }
    } while (--n != 0);
    *d = '\0';
    return dst;
}

char *strcat(char *dst, char *src) {
    char *d = dst;
    char c;

    do {
        c = *d++;
    } while (c != '\0');
    d--;
    do {
        c = *src++;
        *d++ = c;
    } while (c != '\0');
    return dst;
}

s32 stricmp(char *a, char *b) {
loop:
    if (toupper(*a) != toupper(*b)) {
        return toupper(*a) - toupper(*b);
    }
    if (*a++ != '\0') {
        b++;
        goto loop;
    }
    return 0;
}

s32 strnicmp(char *a, char *b, s32 n) {
    while (n > 0) {
        if (toupper(*a) != toupper(*b)) {
            return toupper(*a) - toupper(*b);
        }
        if (*a == '\0') {
            break;
        }
        a++;
        n--;
        b++;
    }
    return 0;
}

s32 strncmp(char *a, char *b, s32 n) {
    while (n > 0) {
        if (*a != *b) {
            return *a - *b;
        }
        if (*a == '\0') {
            break;
        }
        a++;
        n--;
        b++;
    }
    return 0;
}

/* Base 16 prints the bits unsigned; other bases print a sign. At most 10 digits. */
void itoa(s32 value, char *buf, s32 base) {
    char tmp[10];
    s32 i;
    s32 neg = FALSE;

    if (value == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    if (base == 16) {
        u32 u = value;

        for (i = 0; i < 10 && u != 0; i++) {
            tmp[i] = sDigitChars[u & 0xF];
            u >>= 4;
        }
    } else {
        if (value < 0) {
            value = ABS(value);
            neg = TRUE;
        }
        for (i = 0; i < 10 && value != 0; i++) {
            tmp[i] = sDigitChars[value % base];
            value /= base;
        }
        if (neg) {
            *buf++ = '-';
        }
    }
    for (i--; i >= 0; i--) {
        *buf++ = tmp[i];
    }
    *buf = '\0';
}

/* Prints value * 10^decimals as an integer with a '.' inserted `decimals` digits from the right. */
void ftoa(f64 value, char *buf, s32 base, s32 decimals) {
    char tmp[12];
    s32 neg = FALSE;
    s32 n = value * ipow(10, decimals);
    s32 i;

    if (n == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    if (n < 0) {
        n = -n;
        neg = TRUE;
    }
    for (i = 0; i < 12; i++) {
        if (i == decimals) {
            tmp[i] = '.';
        } else {
            tmp[i] = sDigitChars[0];
        }
    }
    for (i = 0; i < 11 && n != 0; i++) {
        if (i == decimals) {
            tmp[i] = '.';
        } else {
            tmp[i] = sDigitChars[n % base];
            n /= base;
        }
    }
    if (neg) {
        *buf++ = '-';
    }
    if (i < decimals + 2) {
        i = decimals + 2;
    }
    for (i--; i >= 0; i--) {
        *buf++ = tmp[i];
    }
    *buf = '\0';
}

s32 isprint(char c) {
    return c >= ' ' && c <= '~';
}

s32 isalpha(char c) {
    s32 ret;

    if (c >= 'A' && c <= 'Z') {
        ret = TRUE;
    } else {
        ret = c >= 'a' && c <= 'z';
    }
    return ret;
}

s32 isdigit(char c) {
    return c >= '0' && c <= '9';
}

char toupper(char c) {
    if (c >= 'a' && c <= 'z') {
        c -= 'a' - 'A';
    }
    return c;
}

char tolower(char c) {
    if (c >= 'A' && c <= 'Z') {
        c += 'a' - 'A';
    }
    return c;
}

char *strlwr(char *s) {
    char *p = s;
    s32 c;

loop:
    c = *p++;
    if (c != '\0') {
        if (c >= 'A' && c <= 'Z') {
            c += 'a' - 'A';
        }
        p[-1] = c;
        goto loop;
    }
    return s;
}

char *strupr(char *s) {
    char *p = s;
    s32 c;

loop:
    c = *p++;
    if (c != '\0') {
        if (c >= 'a' && c <= 'z') {
            c -= 'a' - 'A';
        }
        p[-1] = c;
        goto loop;
    }
    return s;
}

s32 atoi(char *s) {
    s32 n = 0;
    s32 sign = 1;

    if (*s == '-') {
        sign = -1;
        s++;
    }
    while (isdigit(*s)) {
        n *= 10;
        n += *s++ - '0';
    }
    return sign * n;
}

f32 atof(char *s) {
    s32 n = 0;
    f32 sign = 1.0f;
    f32 f;
    s32 div;

    if (*s == '-') {
        sign = -1.0f;
        s++;
    }
    while (isdigit(*s)) {
        n *= 10;
        n += *s++ - '0';
    }
    if (*s++ == '.') {
        f = n;
        div = 1;
        while (isdigit(*s)) {
            div *= 10;
            f += (*s++ - 48.0f) / div;
        }
        return sign * f;
    }
    return sign * n;
}
