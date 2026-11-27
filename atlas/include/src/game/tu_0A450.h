#ifndef SRC_GAME_TU_0A450_H
#define SRC_GAME_TU_0A450_H

#include "ultra64.h"
#include "types/object.h"
#include "types/unknown.h"

extern s32 *D_800BD350;          /* [2]: view angle used for panning */
extern Object *D_800BD36C;       /* object sounds are heard from */
extern s32 D_800BD370[3][3];     /* fixed-point (Q15) rotation */
extern f32 D_800BDA68[3][3];     /* float rotation */
extern s32 rot_num;              /* model matrices used this frame */
extern s32 D_800BDA1C;           /* music volume ceiling */
extern Mtx D_800BDEA8[0x140][2]; /* model matrices, [index][frame buffer] */
extern s32 D_800C7FA0;           /* effects volume ceiling */

extern s16 D_800BCCD0;
extern Object *D_800BCCE4;       /* camera object (position at unk_FC) */
extern f32 D_800BCCF0;           /* projection scale (focal length in pixels) */
extern Object *D_800BD2D0;
extern s32 D_800BD2E4;           /* entries in D_800C7ED8 */
extern s32 D_800BDE10;
extern s32 D_800BCC58;           /* area id, tested like func_80019684's argument */
extern s32 D_800BD450[3];        /* by player type: 1-2, 3-4, 5 */
extern s32 D_800BD454;
extern s32 D_800BD458;
extern s32 D_800BD464;           /* music volume */
extern s32 D_800BDDB0;
extern s32 D_800BDDC8;
extern s32 D_800BDDD0;           /* demo playing */
extern s32 D_800BDE08;           /* frame counter */
extern s32 gFogEnabled;           /* fog on (1) */
extern s32 D_800BDEA0;
extern s32 D_800C8174;

void func_8000BE98(void);
void func_8000BEC4(void);

extern s32 gSectorMax;           /* last sector index */
extern Unk_800BD6C8 gSectors[]; /* sectors */
extern f32 D_800BCC84;
extern s32 D_800BCCEC;
extern f32 D_800BCCF4;           /* field of view (degrees) */
extern Object *D_800BDA00;
extern Object *gBraxis;
extern s32 D_800C81AC;

void func_8000B6C8(Object *obj);
void func_8000B6FC(Object *obj);
extern s32 D_800BCCB8;
extern s32 D_800BDA34;
extern s32 D_800BDD28;
void func_80009850(void);
void func_80009E74(s32 area, s32 playerType);
void func_80009F54(s32 area, s32 arg1);
void func_8000C1B4(void *arg0, void *arg1, s32 arg2, s32 arg3);
void func_8000E2E8(Object *obj);
void func_8000E3A4(Object *obj);
void func_80010AC0(s32 arg0);

#endif
