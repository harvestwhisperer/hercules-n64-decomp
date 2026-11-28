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
extern Object *gCamera;       /* camera object (position at unk_FC) */
extern f32 D_800BCCF0;           /* projection scale (focal length in pixels) */
extern Object *D_800BD2D0;
extern s32 D_800BD2E4;           /* entries in gShadowObjects */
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
extern s32 gSectorMax;           /* last sector index */
extern Unk_800BD6C8 gSectors[]; /* sectors */
extern f32 gFloorY;
extern s32 gWallObject;
extern Object *D_800BCCE8;       /* dinar effect at the player (unk_80: 0x5B pickup, 0x85 theft) */
extern char gMessageText[];        /* on-screen message text ("%d Dinars", "5 Dinars stolen!") */
extern s32 gMessageColor[3];        /* on-screen message colour (R, G, B) */
extern s32 gMessageTimer;           /* message frames left */
extern f32 gCameraFov;           /* field of view (degrees) */
extern s32 gIconTable[];         /* resource IDs of images and their TLUTs; [gItems[i][5]], [+1]: item i's icon */
extern Object *gFloorObject;
extern Object *gBoss;
extern s32 D_800C81AC;
extern s32 D_800BCCCC;
extern Object *D_800BDCE0;       /* object under the actor, set by the collision code */
extern s32 D_800BDCE8;
extern s32 D_800BDD40;
extern s32 D_800C818C;
extern s32 D_800BCCB8;
extern f32 D_800BDA34;           /* camera pitch, 0 (-7000) to 1 (9000) */
extern Unk_800BDD28 gAimTarget; /* first-person aim target (Player_FindAimTarget) */
extern char D_800C7FA8[][0x18]; /* dialog names, by NPC unk_48 */
extern s32 D_800BD2D8;           /* animation set of func_8005175C loaded */
extern s32 D_800BD2E4;           /* entries in gShadowObjects */
extern s32 D_800BDE10;
extern s32 D_800BDD18;           /* animation set of func_8005154C loaded */
extern s32 D_800C818C;
extern s32 D_800BCEF4;           /* drop shadow texture (resource ID) */
extern Object *D_800BD348;       /* enemy health bar: unk_58 enemy, unk_5C/unk_60 health/max, unk_64 frames left */
extern char D_800C7FA8[][0x18]; /* dialog names, by NPC unk_48 */

void func_80009850(void);

void func_80009850(void);
void func_80009E74(s32 area, s32 playerType);
void func_80009F54(s32 area, s32 arg1);
void func_8000A418(void);
void func_8000A570(s32 x, s32 y, f32 fraction, s32 arg3, s32 alpha);
void func_8000B6C8(Object *obj);
void func_8000B6FC(Object *obj);
void func_8000B730(Object *obj);
void func_8000B75C(Object *obj);
void func_8000B780(Object *obj);
Object *func_8000BB28(s32 model);
Object *func_8000BC04(s32 *mtxIndex, f32 *start, f32 *end, u8 *color, s32 count);
void func_8000BE98(void);
void func_8000BEC4(void);
void func_8000BF04(Object *obj, f32 floorY);
void func_8000C058(void);
void func_8000C0A0(s32 slot, s32 x, s32 y, s32 z);
void func_8000C1B4(void *arg0, void *arg1, s32 arg2, s32 arg3);
void func_8000C764(Object *obj);
void func_8000C7F8(Object *obj, Object *target);
void func_8000CAC8(void);
void func_8000D170(Object *obj);
Object *func_8000D298(s32 x, s32 y, s32 z, s32 model);
void func_8000D78C(void);
void func_8000DCF0(Object *obj);
void func_8000E2E8(Object *obj);
void func_8000E3A4(Object *obj);
void func_8000E54C(Object *obj);
void func_8000E750(Object *obj);
void func_8000F40C(Object *obj);
void func_8000F72C(Object *obj);
void func_8000F908(Object *obj);
void func_8000FCA0(Object *obj);
void func_8000FF98(Object *obj, s32 damage);
void func_8000FFB4(Object *obj);
void func_80010800(Object *obj, Object *target);
void func_80010938(Object *obj);
void func_80010AC0(s32 arg0);
void Item_LoadIcon(s32 slot, s32 item);

#endif
