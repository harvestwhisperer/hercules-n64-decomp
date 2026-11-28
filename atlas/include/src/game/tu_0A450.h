#ifndef SRC_GAME_TU_0A450_H
#define SRC_GAME_TU_0A450_H

#include "ultra64.h"
#include "types/object.h"
#include "types/unknown.h"

extern s32 D_800A8680;
extern s32 D_800A8684;
extern Object *D_800BCA34;       /* second target marker (type 0x43, func_8000BDE8) */
extern s32 D_800BCC58;           /* area id, tested like func_80019684's argument */
extern Object *D_800BCC74;       /* object the player is pushed by (crushes it, MovingTrap_Update); wall object hit by the current attack */
extern Object *D_800BCC60[5];    /* enemies in view, D_800BDA08 of them (filled by level func_80038BC8) */
extern f32 gFloorY;
extern s32 D_800BCC8C;
extern Object *gTargetMarker;       /* target marker of the player (type 0x44, func_8000BD38) */
extern f32 gWallNormal[3];       /* wall normal from Obj_CollideWalls */
extern Object *D_800BCCA4;       /* camera object (gGenObjCameras) of the sector the player is in */
extern f32 D_800BCCA8;           /* |pitch| to the locked target, 0..1 (second HUD gauge) */
extern s32 D_800BCCAC;
extern s32 D_800BCCB4;
extern s32 D_800BCCB8;
extern s32 D_800BCCCC;
extern s16 D_800BCCD0;
extern Object *gCamera;       /* camera object (position at unk_FC) */
extern Object *D_800BCCE8;       /* dinar effect at the player (unk_80: 0x5B pickup, 0x85 theft) */
extern s32 gWallObject;
extern f32 D_800BCCF0;           /* projection scale (focal length in pixels) */
extern f32 gCameraFov;           /* field of view (degrees) */
extern char gChestDialogNames[16][0x18]; /* chest dialog names "DLCHEST_<area>_<i>" (Area_MakeDialogNames) */
extern s32 gIconTable[];         /* resource IDs of images and their TLUTs; [gItems[i][5]], [+1]: item i's icon */
extern s32 D_800BCEF4;           /* drop shadow texture (resource ID) */
extern s32 D_800BD214;           /* HUD images loaded by Serena_LoadPlayer: D_800BD214..D_800BD228 */
extern s32 D_800BD218;
extern s32 D_800BD21C;
extern s32 D_800BD220;
extern s32 D_800BD224;
extern s32 D_800BD228;
/* HUD pictures (resource IDs) loaded by Game_LoadSharedResources and drawn by tu_7A8B0: D_800BD22C..D_800BD2CC */
extern s32 D_800BD22C;
extern s32 D_800BD230;
extern s32 D_800BD234;
extern s32 D_800BD238;
extern s32 D_800BD23C;
extern s32 D_800BD240;
extern s32 D_800BD244;
extern s32 D_800BD248;
extern s32 D_800BD24C;
extern s32 D_800BD250;
extern s32 D_800BD254;
extern s32 D_800BD258;
extern s32 D_800BD25C;
extern s32 D_800BD260;
extern s32 D_800BD264;
extern s32 D_800BD268;
extern s32 D_800BD26C;
extern s32 D_800BD270;
extern s32 D_800BD274;
extern s32 D_800BD278;
extern s32 D_800BD27C;
extern s32 D_800BD280;
extern s32 D_800BD284;
extern s32 D_800BD288;
extern s32 D_800BD28C;
extern s32 D_800BD290;
extern s32 D_800BD294;
extern s32 D_800BD298;
extern s32 D_800BD29C;
extern s32 D_800BD2A0;
extern s32 D_800BD2A4;
extern s32 D_800BD2A8;
extern s32 D_800BD2AC;
extern s32 D_800BD2B0;
extern s32 D_800BD2B4;
extern s32 D_800BD2B8;
extern s32 D_800BD2BC;
extern s32 D_800BD2C0;
extern s32 D_800BD2C4;
extern s32 D_800BD2C8;
extern s32 D_800BD2CC;
extern Object *D_800BD2D0;
extern s32 D_800BD2D8;           /* animation set of func_8005175C loaded */
extern s32 D_800BD2E4;           /* entries in gShadowObjects */
extern s32 D_800BD2EC;
extern s32 gMessageColor[3];        /* on-screen message colour (R, G, B) */
extern s32 gSectorMax;           /* last sector index */
extern Object *D_800BD348;       /* enemy health bar: unk_58 enemy, unk_5C/unk_60 health/max, unk_64 frames left */
extern s32 *D_800BD350;          /* [2]: view angle used for panning */
extern s32 D_800BD364;
extern Object *D_800BD36C;       /* object sounds are heard from */
extern s32 D_800BD370[3][3];     /* fixed-point (Q15) rotation */
extern s32 gMenuResIds[40];      /* resource IDs of the front end and the menus */
extern char gMessageText[];        /* on-screen message text ("%d Dinars", "5 Dinars stolen!") */
extern s32 D_800BD450[3];        /* by player type: 1-2, 3-4, 5 */
extern s32 D_800BD454;
extern s32 D_800BD458;
extern s32 D_800BD464;           /* music volume */
extern s32 gWarpInCount;         /* entries in gWarpInPoints */
extern Unk_800BD6C8 gSectors[]; /* sectors */
extern s32 D_800BD9DC;           /* set when a platform crushes the player */
extern Object *gFloorObject;
extern s32 rot_num;              /* model matrices used this frame */
extern s32 D_800BDA1C;           /* music volume ceiling */
extern s32 D_800BDA30;
extern f32 D_800BDA34;           /* camera pitch, 0 (-7000) to 1 (9000) */
extern Object *gItemModelActors[11];   /* hidden actors of the shared item models (func_8000CBF8) */
extern f32 D_800BDA68[3][3];     /* float rotation */
extern s32 D_800BDA98[10];       /* cleared on entering an area (func_8000F264); [0] read by level func_8003A194 */
extern Object *gBoss;
extern Object *gWarpInPoints[];  /* warp-in points of the area (door destinations, unk_30 id) */
extern s32 D_800BDB2C;
extern s32 D_800BDB30;
extern Object *D_800BDCDC;       /* wading ripple (func_8007E1C0) */
extern Object *D_800BDCE0;       /* object under the actor, set by the collision code */
extern s32 D_800BDCE8;
extern s32 D_800BDD18;           /* animation set of func_8005154C loaded */
extern s32 gMessageTimer;           /* message frames left */
extern Object *D_800BDD20;       /* player the sector camera D_800BCCA4 follows */
extern Unk_800BDD28 gAimTarget; /* first-person aim target (Player_FindAimTarget) */
extern s32 D_800BDD30;
extern s32 D_800BDD40;
extern s32 D_800BDD44;
extern s32 D_800BDD50;
extern s32 D_800BDDB0;
extern s32 D_800BDDC8;
extern s32 D_800BDDD0;           /* demo playing */
extern s32 D_800BDE08;           /* frame counter */
extern s32 D_800BDE10;           /* game over: the HUD fades to black */
extern Object *gGenObjCameras[]; /* camera objects of the area */
extern s32 gFogEnabled;           /* fog on (1) */
extern s32 D_800BDEA0;
extern s32 gGenObjCameraCount;   /* entries in gGenObjCameras */
extern Mtx D_800BDEA8[0x140][2]; /* model matrices, [index][frame buffer] */
extern f32 gFloorNormal[3];      /* normal of the floor found by Obj_MoveAndLand */
extern s32 D_800C7FA0;           /* effects volume ceiling */
extern char D_800C7FA8[][0x18]; /* dialog names, by NPC unk_48 */
extern s32 D_800C8174;
extern s32 D_800C817C;
extern s32 D_800C818C;
extern s32 D_800C81AC;
extern Object *gDialogObj;       /* dialog object (Dialog_CreateObject) */
extern Object *D_800BDA54;        /* breaking-object piece model for kind 7 */
extern Object *D_800BDA58[3];     /* breaking-object piece models for kinds 0..2 */
#if defined(VERSION_PAL)
extern s32 D_pal_800BE008;         /* dialog shown (set by Dialog_LoadByName, cleared by DisplayDialog) */
#endif

void DelayLoop(void);
void func_8000989C(Object *obj);
void func_8000992C(void);
void Game_LoadSharedResources(void);
void Area_SelectPlayerType(s32 area, s32 playerType);
void Area_Enter(s32 area, s32 atStart);
void Game_Start(void);
void func_8000A548(void);
void Hud_DrawHealthBar(s32 x, s32 y, f32 fraction, s32 small, s32 alpha);
void EnemyHealthBar_Create(void);
void func_8000A724(s32 x, s32 y, f32 fraction);
void func_8000A8E8(s32 x, s32 y, f32 front, f32 back);
void Hud_Update(Object *obj);
void Hud_Create(void);
void Obj_SavePos(Object *obj);
void Obj_RestorePos(Object *obj);
void func_8000B730(Object *obj);
void func_8000B75C(Object *obj);
void func_8000B778(Object *obj);
void AreaExit_Update(Object *obj);
void TargetMarker_Update(Object *obj);
Object *func_8000BB28(s32 model);
void func_8000BBC0(Object *obj);
Object *TrailEffect_Create(s32 *mtxIndex, f32 *start, f32 *end, u8 *color, s32 count);
Object *func_8000BD38(void);
Object *func_8000BDE8(void);
void func_8000BE98(void);
void Camera_Create(void);
void func_8000BF04(Object *obj, f32 floorY);
s32 func_8000BF78(s32 port, s32 mode, s32 value, s32 rate);
void func_8000C058(void);
void func_8000C0A0(s32 slot, s32 x, s32 y, s32 z);
void Player_Switch(Object *player, Object *other, s32 newType, s32 state);
void func_8000C764(Object *obj);
void Player_ChooseAttack(Object *obj, Object *target);
void func_8000CAC8(void);
void func_8000CBF8(void);
void func_8000D170(Object *obj);
Object *func_8000D298(s32 x, s32 y, s32 z, s32 model);
void func_8000D45C(Object *obj);
void func_8000D550(Object *obj);
void func_8000D5E0(Object *obj, s32 delay, s32 step);
void func_8000D5F8(Object *obj);
void Item_ShowPickup(); /* takes s32 item; dialog.c calls it without the argument */
void func_8000DB3C(Object *obj);
Object *func_8000DB80(s32 slot);
void Warp_Update(Object *obj);
void Player_GiveControl(Object *obj);
void Player_TakeControl(Object *obj);
void func_8000E438(Object *obj);
void Chest_Update(Object *obj);
void Area_MakeDialogNames(s32 area);
void MovingTrap_Update(Object *obj);
void func_8000F0D8(void);
void func_8000F208(void);
void func_8000F264(void);
void MnemTarget_Update(Object *obj);
void func_8000F6D0(Object *obj);
void MnemSpout_Update(Object *obj);
void MnemDoor_Update(Object *obj);
void MnemWater_Update(Object *obj);
void func_8000FF98(Object *obj, s32 damage);
void Player_Slide(Object *obj);
void func_80010800(Object *obj, Object *target);
void GameOver_Update(Object *obj);
void func_80010AB8(void);
void Player_WarpTo(s32 id);
void Item_LoadIcon(s32 slot, s32 item);

#endif
