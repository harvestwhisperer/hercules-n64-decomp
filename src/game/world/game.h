#ifndef SRC_GAME_WORLD_GAME_H
#define SRC_GAME_WORLD_GAME_H

#include "ultra64.h"
#include "types/object.h"
#include "types/actor.h"
#include "types/geometry.h"

extern s32 gFrontEndSkipIntro;           /* back at the front end: FrontEnd_Init skips its intro */
extern s32 gChasmRestart;           /* restarts the chasm sequence of level Chasm_TriggerUpdate when > 0 */
extern Object *gCandidateMarker;       /* second target marker (type 0x43, CandidateMarker_Create) */
extern s32 gCurrentArea;           /* current area (gLevelTable index) */
extern Object *gHerculesWallObject;       /* object the player is pushed by (crushes it, MovingTrap_Update); wall object hit by the current attack */
/* spell effects: three per target (at most five) and two for the caster */
#define SPELL_EFFECTS_MAX (5 * 3 + 2)
extern Object *gSpellEffects[SPELL_EFFECTS_MAX];
extern Object *gSpellTargets[5];    /* enemies in view, gSpellTargetCount of them (filled by level GosPedestal_Update) */
extern f32 gFloorY;
extern s32 gSwitchObjectCount;
extern Object *gTargetMarker;       /* target marker of the player (type 0x44, TargetMarker_Create) */
extern f32 gWallNormal[3];       /* wall normal from Obj_CollideWalls */
extern Object *gSectorCamera;       /* camera object (gGenObjCameras) of the sector the player is in */
extern f32 gAimGaugeTargetPitch;           /* |pitch| to the locked target, 0..1 (second HUD gauge) */
extern s32 gWarriorBaseAnimsLoaded;
extern s32 gWolfAnimsLoaded;
extern s32 gPlayerType;           /* player type (1-2 Hercules, 3-4 Iolaus, 5 Serena) */
extern s32 gFootstepSfx;
extern s16 gDialogActive;           /* a dialog is loaded (Dialog_LoadByName .. DisplayDialog close) */
extern Object *gCamera;       /* camera object (position at worldPos) */
extern Object *gDinarEffect;       /* dinar effect at the player (DinarVars: sfx 0x5B pickup, 0x85 theft) */
extern Object *gWallObject;     /* owner of the wall triangle hit by Obj_MoveAndLand, NULL if none */
extern f32 gProjScale;           /* projection scale (focal length in pixels) */
extern f32 gCameraFov;           /* field of view (degrees) */
extern char gChestDialogNames[16][0x18]; /* chest dialog names "DLCHEST_<area>_<i>" (Area_MakeDialogNames) */
extern Object *gModelSlotObj[0x38]; /* object of each model slot */
extern s32 gIconTable[ICON_COUNT];  /* resource IDs of images and their TLUTs; [gItems[i].icon], [+1]: item i's icon */
extern Object *gPlayer;       /* player object */
extern s32 gWarriorAnimSet1Loaded;           /* animation set of Warrior_LoadAnimSet1 loaded */
extern s32 gShadowCount;           /* entries in gShadowObjects */
extern s32 D_800BD2EC;
extern s32 gMessageColor[3];        /* on-screen message colour (R, G, B) */
extern s32 gSectorMax;           /* last sector index */
extern Object *gEnemyHealthBar;       /* enemy health bar (EnemyHealthBarVars) */
extern s32 *gSfxListenerAngles;          /* [2]: view angle used for panning */
extern s32 gMnemAnimsLoaded;
extern Object *gSfxListener;       /* object sounds are heard from */
extern s32 gViewRoti[3][3];     /* fixed-point (Q15) rotation */
extern s32 gMenuResIds[40];      /* resource IDs of the front end and the menus */
extern char gMessageText[];        /* on-screen message text ("%d Dinars", "5 Dinars stolen!") */
extern s32 gPlayerHealthByType[3];        /* by player type: 1-2, 3-4, 5 */
extern s32 gMusicVolume;           /* music volume */
extern s32 gWarpInCount;         /* entries in gWarpInPoints */
extern Sector gSectors[]; /* sectors */
extern s32 gPlayerInvulnBlink;           /* player blinks while gPlayerInvulnTimer counts down */
extern Object *gFloorObject;
extern s32 rot_num;              /* model matrices used this frame */
extern s32 gMusicVolumeMax;           /* music volume ceiling */
extern s32 gLevelSelectWarp;
extern f32 gAimGaugePitch;           /* camera pitch, 0 (-7000) to 1 (9000) */
extern Object *gBreakableActors[11];   /* hidden model actors of the breakable objects (Breakables_LoadModels): [kind] for kinds 0..7, [8 + kind] break pieces of kinds 0..2 ([7] is kind 7's) */
extern f32 gViewRot[3][3];     /* float rotation */
extern s32 D_800BDA98[10];       /* cleared on entering an area (Area_ResetState); [0] read by level Chasm_TriggerUpdate */
extern Object *gBoss;
extern Object *gWarpInPoints[];  /* warp-in points of the area (door destinations, WarpInPointVars.id) */
extern s32 gFallTimer;           /* fall timer; -50 after the fall scream */
extern s32 gDefaultDrawRange;           /* default draw range of the area (PropVars.cullRange of mojo objects) */
extern Object *gWadeRipple;       /* wading ripple (Sprite_Animate) */
extern Object *gSurfaceObject;       /* object under the actor, set by the collision code */
extern s32 gMinotaurAxeMtx;
extern s32 gWarriorAnimSet2Loaded;           /* animation set of Warrior_LoadAnimSet2 loaded */
extern s32 gMessageTimer;           /* message frames left */
extern Object *gSectorCameraTarget;       /* player the sector camera gSectorCamera follows */
extern AimTarget gAimTarget; /* first-person aim target (Player_FindAimTarget) */
extern s32 gHercGrabRootMtx;
extern s32 gAPressed;           /* A pressed this frame (player updates) */
extern s32 gCameraSnap;
extern s32 gSpawnGroupKills[8];        /* kills per spawn group 1..8 ([group - 1]; Spawner_Update replaces them) */
extern s32 gCameraRestorePending;
extern s32 gPlayerSwitchState;           /* Player_Switch state */
extern s32 gDemoPlaying;           /* demo playing */
extern s32 gFrameCount;           /* frame counter */
extern s32 gGameOver;           /* game over: the HUD fades to black */
extern Object *gGenObjCameras[]; /* camera objects of the area */
extern s32 gFogEnabled;           /* fog on (1) */
extern Object *gMnemAimTarget;       /* Mnemosyne fight: target the player aims at (MnemTarget_Update) */
extern s32 gGenObjCameraCount;   /* entries in gGenObjCameras */
extern Mtx gRotMats[0x140][2]; /* model matrices, [index][frame buffer] */
extern f32 gFloorNormal[3];      /* normal of the floor found by Obj_MoveAndLand */
extern s32 gSfxVolumeMax;           /* effects volume ceiling */
extern char gNpcDialogNames[][0x18]; /* dialog names, by town person (WarriorVars.variant, NpcVars.dialogIndex) */
extern s32 gWarpActive;
extern s32 gLiftGauge;           /* lift gauge, 0..100000: A mashed while lifting (Hercules) */
extern s32 gPlayerInvulnTimer;           /* player invulnerability frames (Obj_TakeDamage; counted down by ModelActor_Draw) */
extern s32 gBraxisJawMtxLocal;
extern Object *gDialogObj;       /* dialog object (Dialog_CreateObject) */
#if defined(VERSION_PAL)
extern s32 gInteractIconReady;         /* dialog shown (set by Dialog_LoadByName, cleared by DisplayDialog) */
#endif

void DelayLoop(void);
void DinarEffect_Update(Object *obj);
void DinarEffect_Create(void);
void Game_LoadSharedResources(void);
void Area_SelectPlayerType(s32 area, s32 playerType);
void Area_Enter(s32 area, s32 atStart);
void Game_Start(void);
void Hud_DrawHealthBar(s32 x, s32 y, f32 fraction, s32 small, s32 alpha);
void EnemyHealthBar_Create(void);
void Hud_DrawLiftGauge(s32 x, s32 y, f32 fraction);
void Hud_DrawAimGauge(s32 x, s32 y, f32 front, f32 back);
void Hud_Update(Object *obj);
void Hud_Create(void);
void Obj_SavePos(Object *obj);
void Obj_RestorePos(Object *obj);
void Obj_RestorePosKeepY(Object *obj);
void Obj_RestorePosKeepRot(Object *obj);
void AreaExit_Draw(Object *obj);
void AreaExit_Update(Object *obj);
void TargetMarker_Update(Object *obj);
Object *Weapon_Create(s32 model);
void TrailEffect_Destroy(Object *obj);
Object *TrailEffect_Create(s32 *mtxIndex, f32 *start, f32 *end, u8 *color, s32 count);
Object *TargetMarker_Create(void);
Object *CandidateMarker_Create(void);
void func_8000BE98(void);
void Camera_Create(void);
void Player_Land(Object *obj, f32 floorY);
s32 LiftGauge_Step(s32 port, s32 mode, s32 value, s32 rate);
void LevelBounds_Reset(void);
void LevelBounds_AddModel(s32 slot, s32 x, s32 y, s32 z);
void Player_Switch(Object *player, Object *other, s32 newType, s32 state);
void Player_DropLockOn(Object *obj);
void Player_ChooseAttack(Object *obj, Object *target);
void Hud_LoadPictures(void);
void Breakables_LoadModels(void);
void FallingBlock_Update(Object *obj);
Object *CollapsingHut_Create(s32 x, s32 y, s32 z, s32 model);
void CollapsingHut_Update(Object *obj);
void Obj_FadeOutUpdate(Object *obj);
void Obj_StartFadeOut(Object *obj, s32 delay, s32 step);
void PickupItem_Update(Object *obj);
void Item_ShowPickup(s32 item);
void PickupItem_Destroy(Object *obj);
Object *PickupItem_Create(s32 slot);
void Warp_Update(Object *obj);
void Player_GiveControl(Object *obj);
void Player_TakeControl(Object *obj);
void BreakAnim_Update(Object *obj);
void Chest_Update(Object *obj);
void Area_MakeDialogNames(s32 area);
void MovingTrap_Update(Object *obj);
void Area_Leave(void);
void func_8000F208(void);
void Area_ResetState(void);
void MnemTarget_Update(Object *obj);
void MnemTarget_FallenUpdate(Object *obj);
void MnemSpout_Update(Object *obj);
void MnemDoor_Update(Object *obj);
void MnemWater_Update(Object *obj);
void Obj_SubtractHealth(Object *obj, s32 damage);
void Player_Slide(Object *obj);
void Obj_HitPlayerInRange(Object *obj, Object *target);
void GameOver_Update(Object *obj);
void Player_WarpTo(s32 id);
void Item_LoadIcon(s32 slot, s32 item);

#endif
