#ifndef SRC_GAME_TU_1FCA0_H
#define SRC_GAME_TU_1FCA0_H

#include "ultra64.h"

void Text_SetFont(s32 font);
void Text_Puts(char *s);
void func_8001F1D4(s32 r, s32 g, s32 b, s32 a);
void func_8001F21C(s32 r, s32 g, s32 b);
void func_8001F254(s32 r, s32 g, s32 b, s32 a);
void func_8001F28C(s32 r, s32 g, s32 b, s32 a);
s32 func_8001F2C4(char *s);
void Text_PutsCentered(char *s);
void func_8001F3E4(s32 x, s32 y);
void Text_PutInt(s32 n);
void func_8001F8BC(s32 id, s32 dsdx, s32 dtdy, s32 arg3);
void func_8001FB88(s32 id, s32 x0, s32 y0, s32 x1, s32 y1);
s32 func_8001FF08(s32 imageId, s32 tlutId, s32 arg2, s32 arg3, s32 cmd);
void func_800205C8(u16 *tlut);
void func_800205F0(u16 *tlut, s32 idx);
void func_800206C8(void *texels, void *tlut, s32 x, s32 y, s32 depth, s32 firstRow, s32 rows, s32 width, s32 height);
void DrawImageCI8(void *texels, void *tlut, s32 x, s32 y, s32 depth, s32 firstRow, s32 rows, s32 width, s32 height, u8 *color);
void func_80021470(void *image, s32 x, s32 y, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void DrawImage(void *image, s32 x, s32 y, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *color);

#endif
