#ifndef SRC_GAME_CORE_STRING_H
#define SRC_GAME_CORE_STRING_H

#include "PR/ultratypes.h"

/* Glyph bitmaps of font 0 (gFont0). */
extern u8 gFont0Glyphs[];

/* The game's own string and ctype helpers (not libultra's). */
s32 strcmp(char *a, char *b);
u32 strlen(char *s);
char *memcpy(char *dst, char *src, s32 n);
char *strchr(char *s, char c);
char *memmove(char *dst, char *src, s32 n);
char *memset(char *dst, s32 c, s32 n);
char *strcpy(char *dst, char *src);
char *strncpy(char *dst, char *src, s32 n);
char *strcat(char *dst, char *src);
s32 strncmp(char *a, char *b, s32 n);
void itoa(s32 value, char *buf, s32 base);
char *strupr(char *s);
#endif
