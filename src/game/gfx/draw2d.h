#ifndef SRC_GAME_GFX_DRAW2D_H
#define SRC_GAME_GFX_DRAW2D_H

#include "ultra64.h"
#include "types/object.h"
#include "types/rsc.h"

extern s32 gFontId; /* current font (Text_SetFont), -1 = none */
extern void (*gTextCharFunc)(u8 c); /* draws one character of the current font (Text_PutChar) */

void Text_SetFont(s32 font);
void Text_Puts(char *s);
void SetPrimColor(s32 r, s32 g, s32 b, s32 a);
void Text_SetColor(s32 r, s32 g, s32 b);
void Text_SetColorAlpha(s32 r, s32 g, s32 b, s32 a);
void Text_SetColorRGBA(s32 r, s32 g, s32 b, s32 a);
s32 Text_GetWidth(char *s);
void Font_MeasureGlyphs(u8 *glyphs, s32 width, s32 height, s32 count);
void Text_PutsCentered(char *s);
void Text_SetPos(s32 x, s32 y);
void Text_PutChar(u8 c);
void Text_PutInt(s32 n);
void DrawScrollingTile(s32 id, s32 dsdx, s32 dtdy, s32 arg3);
void DrawI8Mask(s32 id, s32 x0, s32 y0, s32 x1, s32 y1);
s32 Dissolve_Update(s32 imageId, s32 tlutId, s32 dir, s32 speed, s32 cmd);
void Tlut_SetAlphaAll(u16 *tlut);
void Tlut_ClearAlphaAt(u16 *tlut, s32 idx);
void Tlut_SetAlphaOnly(u16 *tlut, s32 idx);
void Tlut_ClearAlphaAll(s16 *tlut);
s32 DrawImageCI8Plain(u8 *texels, u16 *tlut, s32 x, s32 y, s32 depth, s32 firstRow, s32 rows, s32 width, s32 height);
s32 DrawImageCI8Scaled(u8 *texels, u16 *tlut, s32 x, s32 y, s32 depth, s32 firstRow, s32 rows, s32 width, s32 height, f32 scale);
s32 DrawImageCI8(u8 *texels, u16 *tlut, s32 x, s32 y, s32 depth, s32 firstRow, s32 rows, s32 width, s32 height, u8 *color);
s32 DrawImagePlain(RscImage *image, s32 x, s32 y, s32 z, s32 firstRow, s32 rows, s32 zoom);
s32 DrawImage(RscImage *image, s32 x, s32 y, s32 z, s32 firstRow, s32 rows, s32 zoom, u8 *color);
void Draw3DSpriteTex32x32x32Max(Object *obj);
void DrawScrollingPanorama(u8 *image, u16 *tlut, s32 y);

#endif
