#ifndef SRC_GAME_TU_0A450_H
#define SRC_GAME_TU_0A450_H

#include "ultra64.h"
#include "types/object.h"

extern s32 *D_800BD350;          /* [2]: view angle used for panning */
extern Object *D_800BD36C;       /* object sounds are heard from */
extern s32 D_800BD370[3][3];     /* fixed-point (Q15) rotation */
extern f32 D_800BDA68[3][3];     /* float rotation */
extern s32 rot_num;              /* model matrices used this frame */
extern s32 D_800BDA1C;           /* music volume ceiling */
extern Mtx D_800BDEA8[0x140][2]; /* model matrices, [index][frame buffer] */
extern s32 D_800C7FA0;           /* effects volume ceiling */

extern s16 D_800BCCD0;
extern Object *D_800BD2D0;
extern s32 D_800BD2E4;           /* entries in D_800C7ED8 */
extern s32 D_800BDE10;

#endif
