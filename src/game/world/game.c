#include "common.h"
#include "ultra64.h"
#include "types/object.h"
#include "types/geometry.h"
#include "types/actor.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static Object *sSwitchOldPlayer; /* player switch (Player_Switch): old player, */
static Object *sSwitchNewPlayer; /* new player, */
static s32 D_800BC978[2];
static f32 sSwitchOldPos[3]; /* their positions, */
static f32 sSwitchNewPos[3];
static s32 sSwitchOldType; /* their types */
static s32 sSwitchNewType;
static s32 sSwitchOldHeading; /* and headings */
static s32 sSwitchNewHeading;
static s32 sSlideStickQuadrant; /* slide: stick quadrant at the start */
static Object *sPickupItem; /* item shown on pickup (PickupItem_Create) */
static s32 D_800BC9B4;
static s32 D_800BC9B8[2];
f32 gViewRotInv[3][3]; /* inverse view rotation */
s32 gStickIdleFrames;
Mtx gCarryMtx; /* copy of that model matrix */
s32 D_800BCA28[2];
s32 gSystemStringsLoaded; /* system strings loaded */
Object *gCandidateMarker; /* second target marker (type 0x43, CandidateMarker_Create) */
Object *gModelSlotObj[0x38]; /* object of each model slot */
s32 D_800BCB18[79];
s32 gHercSheathMtx;
s32 gCurrentArea; /* current area (gLevelTable index) */
Object *gSpellTargets[5]; /* enemies in view, gSpellTargetCount of them (filled by level GosPedestal_Update) */
Object *gHerculesWallObject; /* object the player is pushed by (crushes it, MovingTrap_Update); wall object hit by the current attack */
s32 gDialogPaused;
Object *gSerenaWallObject;
s32 gActorSheathMtx; /* matrix index of the first held-item node (-1: none) */
f32 gFloorY;
s32 D_800BCC88;
s32 gSwitchObjectCount;
Object *gTargetMarker; /* target marker of the player (type 0x44, TargetMarker_Create) */
f32 gWallNormal[3]; /* wall normal from Obj_CollideWalls */
Object *gSectorCamera; /* camera object (gGenObjCameras) of the sector the player is in */
f32 gAimGaugeTargetPitch; /* |pitch| to the locked target, 0..1 (second HUD gauge) */
s32 gWarriorBaseAnimsLoaded;
s32 gNearPlane; /* near plane */
s32 gWolfAnimsLoaded;
s32 gPlayerType; /* player type (1-2 Hercules, 3-4 Iolaus, 5 Serena) */
f32 gReflectAt[3]; /* reflection look-at point */
s32 gFootstepSfx;
s16 gDialogActive; /* a dialog is loaded (Dialog_LoadByName .. DisplayDialog close) */
f32 gReflectUp[3]; /* reflection up vector */
Object *gCamera; /* camera object (position at worldPos) */
Object *gDinarEffect; /* dinar effect at the player (DinarVars: sfx 0x5B pickup, 0x85 theft) */
Object *gWallObject; /* owner of the wall triangle hit by Obj_MoveAndLand, NULL if none */
f32 gProjScale; /* projection scale (focal length in pixels) */
f32 gCameraFov; /* field of view (degrees) */
s32 D_800BCCF8[3];
s32 gHercWeaponMtxLocal;
char gChestDialogNames[16][0x18]; /* chest dialog names "DLCHEST_<area>_<i>" (Area_MakeDialogNames) */
s32 gIconTable[274]; /* resource IDs of images and their TLUTs; [gItems[i].icon], [+1]: item i's icon */
#if defined(VERSION_PAL)
s32 D_pal_800BD8F0[2];
#endif
Object *gPlayer; /* player object */
s32 gSectorWeather; /* weather intensity of the current sector (0..255) */
s32 gWarriorAnimSet1Loaded; /* animation set of Warrior_LoadAnimSet1 loaded */
s32 gFogNear; /* fog start (the fog ends at 1000) */
s32 gSavedCameraRecenterBlocked;
s32 gShadowCount; /* entries in gShadowObjects */
s32 gIolausStaffMtx;
s32 D_800BD2EC;
s32 gMessageColor[3]; /* on-screen message colour (R, G, B) */
Mtx D_800BD300;
s32 D_800BD340;
s32 gSectorMax; /* last sector index */
Object *gEnemyHealthBar; /* enemy health bar (EnemyHealthBarVars) */
s32 D_800BD34C;
s32 *gSfxListenerAngles; /* [2]: view angle used for panning */
s32 gHercSheathMtxLocal; /* model matrix index that OBJ_TYPE_THROWABLE objects attach to */
f32 gPlayerNodePos[3];
s32 gMnemAnimsLoaded;
s32 D_800BD368;
Object *gSfxListener; /* object sounds are heard from */
s32 gViewRoti[3][3]; /* fixed-point (Q15) rotation */
s32 gMenuResIds[40]; /* resource IDs of the front end and the menus */
char gMessageText[24]; /* on-screen message text ("%d Dinars", "5 Dinars stolen!") */
s32 gPlayerHealthByType[3]; /* by player type: 1-2, 3-4, 5 */
s32 gDialogBoxShown; /* a dialog box is shown */
s32 gMnemPalmMtxLocal;
s32 gMusicVolume; /* music volume */
s32 gWarpInCount; /* entries in gWarpInPoints */
f32 gReflectEye[3]; /* reflection eye */
s32 D_800BD47C;
s32 D_800BD480[128];
s32 gAmbientMode; /* ambient fade: 0 off, 1 on, 2 fading out, 3 fading in */
s32 gSceneLights[15];
Sector gSectors[32]; /* sectors */
u16 gZPressFrame;
s16 D_800BD9CA;
Object *gSkyObject; /* sky object (SkyVars): lightMode set by the spells */
s32 D_800BD9D0;
Object *gSegmentHitObject; /* object hit by Collision_SegmentBlocked */
s32 gWeatherState; /* weather state: 0 off, 1 steady, 2 fading */
s32 gPlayerInvulnBlink; /* player blinks while gPlayerInvulnTimer counts down */
#if defined(VERSION_US) || defined(VERSION_P1999) || defined(VERSION_P2000)
s32 D_800BD9E0[2];
#endif
#if defined(VERSION_PAL)
s32 gInteractIconReady; /* dialog shown (set by Dialog_LoadByName, cleared by DisplayDialog) */
#endif
char gDialogNameBuf[24]; /* dialog name buffer */
Object *gFloorObject;
s32 gLockTargetPitch; /* pitch to the locked target, -1 for none */
s32 gSpellTargetCount;
s32 gCameraPreset;
Object *gScrollWallObject; /* wall object touched in Obj_CollideWalls (rumble) */
s32 gSavedCameraAutoTurn;
s32 rot_num; /* model matrices used this frame */
s32 gMusicVolumeMax; /* music volume ceiling */
s32 gFontId; /* current font (Text_SetFont), -1 = none */
s32 D_800BDA24;
Object *gIolausWallObject; /* wall object touched this frame */
s32 gMusicFadeStep; /* music volume change per frame */
s32 gLevelSelectWarp;
f32 gAimGaugePitch; /* camera pitch, 0 (-7000) to 1 (9000) */
Object *gBreakableActors[11]; /* hidden model actors of the breakable objects (Breakables_LoadModels): [kind] for kinds 0..7, [8 + kind] break pieces of kinds 0..2 ([7] is kind 7's) */
f32 gViewRot[3][3]; /* float rotation */
s32 gSavedCameraSnap;
s32 gSpellGlowImage;
s32 D_800BDA94[1];
s32 D_800BDA98[10]; /* cleared on entering an area (Area_ResetState); [0] read by level Chasm_TriggerUpdate */
s32 gMnemHeadMtxLocal;
u16 gZPrevPressFrame;
s16 D_800BDAC6;
Object *gBoss;
Object *gWarpInPoints[20]; /* warp-in points of the area (door destinations, WarpInPointVars.id) */
s32 gRestorePlayerAlpha;
s32 gDemoEnded;
s32 gHercWeaponMtx;
s32 gFallTimer; /* fall timer; -50 after the fall scream */
s32 gDefaultDrawRange; /* default draw range of the area (PropVars.cullRange of mojo objects) */
Object gSavedCamera;
s32 D_800BDCD0[2];
s32 gSavedCameraBlockedFrames;
Object *gWadeRipple; /* wading ripple (Sprite_Animate) */
Object *gSurfaceObject; /* object under the actor, set by the collision code */
s32 gActorWeaponMtx;
s32 gMinotaurAxeMtx;
Object *gSwitchObjects[10]; /* switch objects (SwitchObj_RemovePressed) */
s32 gWarriorAnimSet2Loaded; /* animation set of Warrior_LoadAnimSet2 loaded */
s32 gMessageTimer; /* message frames left */
Object *gSectorCameraTarget; /* player the sector camera gSectorCamera follows */
AimTarget gAimTarget; /* first-person aim target (Player_FindAimTarget) */
s32 gHercGrabRootMtx;
s32 gAPressed; /* A pressed this frame (player updates) */
Object *gStoryPictureObj; /* story-picture actor */
s32 D_800BDD4C;
s32 gCameraSnap;
s32 gMnemPalmMtx;
s32 gSpawnAsDialogTarget;
s32 gSfxVolume; /* effects volume */
s32 gSpawnGroupKills[8]; /* kills per spawn group 1..8 ([group - 1]; Spawner_Update replaces them) */
s32 D_800BDD80[12];
s32 gCameraRestorePending;
f32 gSavedCameraHoldPos[3];
s32 gDialogBoxLoaded; /* dialog box loaded for this unk_4 + 28; -1 = none */
s32 gPlayerSwitchState; /* Player_Switch state */
s32 gSavedCameraDist0;
s32 gDemoPlaying; /* demo playing */
s32 gSavedCameraDist1;
s32 gSavedCameraDist2;
s32 gSavedCameraDist3;
s32 D_800BDDE0[10];
s32 gFrameCount; /* frame counter */
s32 gFogB;
s32 gGameOver; /* game over: the HUD fades to black */
s32 gFogG;
s32 D_800BDE18[4];
Object *gGenObjCameras[10]; /* camera objects of the area */
Object *gLastFloorObject; /* floor object found by Obj_MoveAndLand */
s32 gFogEnabled; /* fog on (1) */
s32 gLanguage; /* language */
s32 gFogR; /* fog color */
Object *gSpellEffects[15];
s32 gUseReflectLookAt; /* use the reflection look-at */
Object *gMnemAimTarget; /* Mnemosyne fight: target the player aims at (MnemTarget_Update) */
s32 gGenObjCameraCount; /* entries in gGenObjCameras */
Mtx gRotMats[0x140][2]; /* model matrices, [index][frame buffer] */
s32 gLevelBoundsMin[3]; /* level bounding box minimum */
s32 gSavedStickIdleFrames;
s32 gLevelBoundsMax[3]; /* level bounding box maximum */
f32 gFloorNormal[3]; /* normal of the floor found by Obj_MoveAndLand */
Object *gShadowObjects[50];
s32 gSfxVolumeMax; /* effects volume ceiling */
char gNpcDialogNames[16][0x18]; /* dialog names, by town person (WarriorVars.variant, NpcVars.dialogIndex) */
s32 gSfxFadeStep; /* effects volume change per frame */
Mtx D_800C8130;
s32 gAimPitch; /* aiming pitch (16-bit angle) */
s32 gWarpActive;
s32 gFarPlane; /* far plane */
s32 gLiftGauge; /* lift gauge, 0..100000: A mashed while lifting (Hercules) */
f32 gAmbientDrift[3]; /* ambient drift velocity */
s32 gPlayerInvulnTimer; /* player invulnerability frames (Obj_TakeDamage; counted down by ModelActor_Draw) */
s32 gSaveSlot; /* checkpoint slot */
s32 gSavedCameraHold;
s32 D_800C8198;
f32 gWeatherDrift[3]; /* weather drift velocity */
s32 gBraxisJawMtxLocal;
Object *gDialogObj; /* dialog object (Dialog_CreateObject) */

#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/gfx/camera.h"
#include "src/game/world/collision.h"
#include "src/game/core/cont.h"
#include "src/game/ui/dialog.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/gfx/fade.h"
#include "src/game/core/heap.h"
#include "src/game/world/level.h"
#include "src/game/core/main.h"
#include "src/game/actors/mnem.h"
#include "src/game/gfx/model.h"
#include "src/game/world/mojo.h"
#include "src/game/world/object.h"
#include "src/game/ui/pause.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/core/rumble.h"
#include "src/game/player/serena.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/actors/satyr.h"
#include "src/game/world/trigger.h"
#include "src/game/player/iolaus.h"
#include "src/game/player/hercules.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"
#include "types/geometry.h"

extern s32 gLevelLowestY;                /* lowest point of the level (LevelBounds_AddModel) */
extern s32 gActiveSpell;                /* hides the elemental item counts in the HUD */
extern s32 gBHeldFrames;
extern s32 gLastShotFrame;
extern s32 gStickAngle;                /* stick angle */
extern s32 D_80145EEC;

s32 gFrontEndSkipIntro = 0; /* back at the front end: FrontEnd_Init skips its intro */
s32 gChasmRestart = 0; /* restarts the chasm sequence of level Chasm_TriggerUpdate when > 0 */
static u32 D_800A8688 = 0;
static s32 sGaugeDrainStep = 0; /* gauge drain step (LiftGauge_Step) */
static s32 sBackAttackTimer = 0; /* frames since a back attack */
static s32 sStickQuadrantTimers[4] = { 0, 0, 0, 0 }; /* frames since the stick was in each quadrant */
static s32 sWarpInPointId = 0; /* warp-in point of the door being used */
static s32 sWarpFadeState = 2; /* fade state the door waits for */
static s32 sSlideOnFlat = 0; /* slide reached flat ground (Player_Slide) */
static s32 sSlideStickMoved = 0; /* slide: stick left its quadrant */
static s32 sSlideStickAngle = 0; /* slide: stick angle at the start */
static s32 sSlideStickStrength = 0; /* slide: stick strength at the start */
static s32 sGameOverTimer = 0; /* game over frames */

/* Busy-waits by computing 100000 integer square roots. */
void DelayLoop(void) {
    s32 i;

    for (i = 0; i < 100000; i++) {
        isqrt(i);
    }
}

/* Per-frame function of the dinar effect: while coinsLeft coins are left to drop, plays sound
 * sfx each time Sprite_Animate moves it out of frame ICON_DINAR_0. */
void DinarEffect_Update(Object *obj) {
    s32 state = obj->vars.dinar.frame;

    if (state != ICON_DINAR_0) {
        Sprite_Animate(obj);
    } else if (obj->vars.dinar.coinsLeft != 0) {
        Sprite_Animate(obj);
        if (obj->vars.dinar.frame != state) {
            obj->vars.dinar.coinsLeft--;
            Audio_PlaySfxAt(obj->vars.dinar.sfx, 0, 5000.0f, obj->worldPos, 0);
        }
    }
}

/* Creates the dinar effect object gDinarEffect. */
void DinarEffect_Create(void) {
    Object *obj = Obj_CreateGeneric();

    obj->type = OBJ_TYPE_UNK_11;
    obj->priority = 13;
    obj->update = DinarEffect_Update;
    obj->draw = Obj_NoOp;
    obj->image = gIconTable[ICON_DINAR_0];
    obj->vars.dinar.frame = ICON_DINAR_0;
    obj->vars.dinar.firstFrame = ICON_DINAR_0;
    obj->vars.dinar.lastFrame = ICON_DINAR_3;
    gDinarEffect = obj;
    obj->vars.dinar.oneShot = 0;
    obj->vars.dinar.frameTicks = 1;
    obj->vars.dinar.coinsLeft = 0;
}

/* Loads the resources kept for the whole game: shared models and images, the HUD pictures,
 * and creates the dinar effect. */
void Game_LoadSharedResources(void) {
    gIconTable[ICON_SHADOW] = Resource_Load(I8_UNK_1952);
    Resource_LoadModelMode0(MSLOT_TARGET_MARKER, MODEL_UNK_2058, 0, 0);
    Resource_LoadModelMode0(MSLOT_CANDIDATE_MARKER, MODEL_UNK_2059, 0, 0);
    Resource_LoadModelMode0(MSLOT_TARGET_MARKER_NO_LOCK, MODEL_UNK_2060, 0, 0);
    Resource_LoadModelMode0(MSLOT_CANDIDATE_MARKER_NO_LOCK, MODEL_UNK_2061, 0, 0);
    Resource_LoadModelMode0(MSLOT_DAZE_FX, MODEL_UNK_2055, 0, 0);
    Resource_LoadModelMode0(MSLOT_WARRIOR_WEAPON_0, MODEL_UNK_1243, 0, 0);
    Resource_LoadModelMode0(MSLOT_WARRIOR_WEAPON_1, MODEL_UNK_1136, 0, 0);
    Resource_LoadModelMode0(MSLOT_WARRIOR_WEAPON_2, MODEL_UNK_1497, 0, 0);
    Resource_LoadModelMode0(MSLOT_WARRIOR_WEAPON_3, MODEL_UNK_468, 0, 0);
    Resource_LoadModelMode0(MSLOT_WARRIOR_WEAPON_4, MODEL_UNK_1229, 0, 0);
    Resource_LoadModelMode0(MSLOT_UNK_98, MODEL_UNK_1864, 0, 0);
    ModelSlot_LoadWithGeom(MSLOT_STONE1, MODEL_STONE1, 0, 0, 0, 1);
    ModelSlot_LoadWithGeom(MSLOT_STONE2, MODEL_STONE2, 0, 0, 0, 1);
    Resource_LoadModelMode0(MSLOT_CUBE, MODEL_CUBE, 0, 0);
    Resource_LoadModelMode0(MSLOT_DINARS, MODEL_UNK_1723, 0, 0);
    Resource_LoadModelMode0(MSLOT_TURKEY, MODEL_TURKEY, 0, 0);
    Resource_LoadModelMode0(MSLOT_APPLE, MODEL_APPLE, 0, 0);
    Resource_LoadModelMode0(MSLOT_BREAD, MODEL_BREAD, 0, 0);
    Resource_LoadModelMode0(MSLOT_ALE, MODEL_ALE, 0, 0);
    Resource_LoadModelMode0(MSLOT_SILVER_KEY, MODEL_UNK_1460, 0, 0);
    gIconTable[ICON_RIPPLE] = Resource_Load(IMAGE_UNK_2174);
    gIconTable[ICON_WADE_RIPPLE_0] = Resource_Load(IMAGE_UNK_2166);
    gIconTable[ICON_WADE_RIPPLE_1] = Resource_Load(IMAGE_UNK_2167);
    gIconTable[ICON_WADE_RIPPLE_2] = Resource_Load(IMAGE_UNK_2168);
    gIconTable[ICON_WADE_RIPPLE_3] = Resource_Load(IMAGE_UNK_2169);
    gIconTable[ICON_WADE_RIPPLE_4] = Resource_Load(IMAGE_UNK_2170);
    gIconTable[ICON_WADE_RIPPLE_5] = Resource_Load(IMAGE_UNK_2171);
    gIconTable[ICON_WADE_RIPPLE_6] = Resource_Load(IMAGE_UNK_2172);
    gIconTable[ICON_WADE_RIPPLE_7] = Resource_Load(IMAGE_UNK_2173);
    gIconTable[ICON_SPLASH_0] = Resource_Load(IMAGE_UNK_1996);
    gIconTable[ICON_SPLASH_1] = Resource_Load(IMAGE_UNK_1997);
    gIconTable[ICON_SPLASH_2] = Resource_Load(IMAGE_UNK_1998);
    gIconTable[ICON_SPLASH_3] = Resource_Load(IMAGE_UNK_1999);
    gIconTable[ICON_HIT_SPARK_0] = Resource_Load(IMAGE_UNK_1209);
    gIconTable[ICON_HIT_SPARK_1] = Resource_Load(IMAGE_UNK_1210);
    gIconTable[ICON_HIT_SPARK_2] = Resource_Load(IMAGE_UNK_1211);
    gIconTable[ICON_HIT_SPARK_3] = Resource_Load(IMAGE_UNK_1212);
    gIconTable[ICON_SPARK_0] = Resource_Load(IMAGE_UNK_1289);
    gIconTable[ICON_SPARK_1] = Resource_Load(IMAGE_UNK_1290);
    gIconTable[ICON_SPARK_2] = Resource_Load(IMAGE_UNK_1291);
    gIconTable[ICON_SPARK_3] = Resource_Load(IMAGE_UNK_1292);
    gIconTable[ICON_SPARK_4] = Resource_Load(IMAGE_UNK_1293);
    gIconTable[ICON_SPARK_5] = Resource_Load(IMAGE_UNK_1294);
    gIconTable[ICON_SPARK_6] = Resource_Load(IMAGE_UNK_1295);
    gIconTable[ICON_SPARK_7] = Resource_Load(IMAGE_UNK_1296);
    gIconTable[ICON_FIRE_BIG_0] = Resource_Load(IMAGE_UNK_908);
    gIconTable[ICON_FIRE_BIG_1] = Resource_Load(IMAGE_UNK_909);
    gIconTable[ICON_FIRE_BIG_2] = Resource_Load(IMAGE_UNK_910);
    gIconTable[ICON_FIRE_BIG_3] = Resource_Load(IMAGE_UNK_911);
    gIconTable[ICON_FIRE_BIG_4] = Resource_Load(IMAGE_UNK_912);
    gIconTable[ICON_FIRE_BIG_5] = Resource_Load(IMAGE_UNK_913);
    gIconTable[ICON_FIRE_BIG_6] = Resource_Load(IMAGE_UNK_914);
    gIconTable[ICON_FIRE_BIG_7] = Resource_Load(IMAGE_UNK_915);
    gIconTable[ICON_FIRE_0] = Resource_Load(IMAGE_UNK_916);
    gIconTable[ICON_FIRE_1] = Resource_Load(IMAGE_UNK_917);
    gIconTable[ICON_FIRE_2] = Resource_Load(IMAGE_UNK_918);
    gIconTable[ICON_FIRE_3] = Resource_Load(IMAGE_UNK_919);
    gIconTable[ICON_FIRE_4] = Resource_Load(IMAGE_UNK_920);
    gIconTable[ICON_FIRE_5] = Resource_Load(IMAGE_UNK_921);
    gIconTable[ICON_FIRE_6] = Resource_Load(IMAGE_UNK_922);
    gIconTable[ICON_FIRE_7] = Resource_Load(IMAGE_UNK_923);
    Model_SetRgba16Repeat(0);
    Resource_LoadModel(MSLOT_CHEST_0, MODEL_UNK_515);
    Resource_LoadModel(MSLOT_CHEST_1, MODEL_UNK_516);
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(ANIM_CHEST_OPEN, SKA_UNK_518, 0);
    Resource_LoadSka(ANIM_CHEST_CLOSE, SKA_UNK_517, 0);
    Hud_LoadPictures();
    SetAllocTag(0);
    DinarEffect_Create();
    Breakables_LoadModels();
}

/* Sets gPlayerType (and gDialogVars.playerType) for an area: playerType -1 gives the area's
 * default; otherwise smpass, alpsius, forge and room19 turn type 1/3 into 2/4, the others turn 2/4
 * into 1/3, and any other type leaves both unchanged. */
void Area_SelectPlayerType(s32 area, s32 playerType) {
    if (playerType == -1) {
        switch (area) {
            case AREA_MNEMLAIR:
            case AREA_BRAXLAIR:
                gPlayerType = gDialogVars.playerType = 5;
                break;
            case AREA_ALPSIUS:
            case AREA_FORGE:
            case AREA_ROOM19:
                gPlayerType = gDialogVars.playerType = 2;
                break;
            case AREA_SMPASS:
                gPlayerType = gDialogVars.playerType = 4;
                break;
            default:
                gPlayerType = gDialogVars.playerType = 1;
                break;
            case AREA_RUINS:
            case AREA_NESPA:
                gPlayerType = gDialogVars.playerType = 3;
                break;
        }
    } else {
        switch (area) {
            case AREA_SMPASS:
            case AREA_ALPSIUS:
            case AREA_FORGE:
            case AREA_ROOM19:
                if (playerType == 1) {
                    gPlayerType = gDialogVars.playerType = 2;
                } else if (playerType == 3) {
                    gPlayerType = gDialogVars.playerType = 4;
                }
                break;
            default:
                if (playerType == 2) {
                    gPlayerType = gDialogVars.playerType = 1;
                } else if (playerType == 4) {
                    gPlayerType = gDialogVars.playerType = 3;
                }
                break;
        }
    }
}

/* Enters an area: keeps the current player's health by player type, frees the menu resources,
 * creates the player of type gPlayerType, loads the level and its scripts, and with `atStart`
 * puts the player on the start camera's path. */
void Area_Enter(s32 area, s32 atStart) {
    s32 i;
    s32 health;
    Object *player;
    Object *cam;

    Rumble_SendCmd(5, 0);
    Rumble_StopNow(0);
    Audio_MuteSfxNow();
    Audio_SendCmd(AUDIO_CMD_STOP_SONG, 0);
    if (gPlayer != NULL) {
        switch (gPlayer->vid) {
            case 1:
            case 2:
                gPlayerHealthByType[0] = gPlayer->health;
                break;
            case 3:
            case 4:
                gPlayerHealthByType[1] = gPlayer->health;
                break;
            case 5:
                gPlayerHealthByType[2] = gPlayer->health;
                break;
        }
    } else {
        gPlayerHealthByType[0] = 2000;
        gPlayerHealthByType[1] = 1500;
        gPlayerHealthByType[2] = 1500;
    }
    for (i = 0; i < 40; i++) {
        Resource_Free(gMenuResIds[i]);
    }
    Area_Leave();
    Area_ResetState();
    gCurrentArea = area;
    func_8000F208();
    Area_MakeDialogNames(gCurrentArea);
    switch (gPlayerType) {
        case 1:
        case 2:
            Hercules_LoadPlayer(gPlayerType);
            player = Hercules_Create(gPlayerType);
            health = gPlayerHealthByType[0];
            gPlayer = player;
            player->health = health;
            break;
        case 3:
        case 4:
            Iolaus_LoadPlayer(gPlayerType);
            player = Iolaus_Create(gPlayerType);
            health = gPlayerHealthByType[1];
            gPlayer = player;
            player->health = health;
            break;
        case 5:
            Serena_LoadPlayer();
            player = Serena_Create();
            health = gPlayerHealthByType[2];
            gPlayer = player;
            player->health = health;
            break;
        default:
            fatal_error("Unknown player type:%d\n", gPlayerType);
            break;
    }
    SetAllocTag(area + 17);
    Level_SetupEnvironment(area, 0);
    Mojo_LoadLevel(gLevelTable[area].mojoId, gLevelTable[area].texBankId, 0);
    Level_InitScripts(area);
    Satyr_InitRanges(area);
    if (gPlayerType == 5) {
        ModifyCamera(5);
    } else {
        ModifyCamera(0);
    }
    if (atStart) {
        for (i = 0; i < gGenObjCameraCount; i++) {
            if (gGenObjCameras[i]->vars.genObjCamera.id != -1) {
                continue;
            }
            if (gGenObjCameras[i]->vars.genObjCamera.path > 0) {
                switch (gPlayer->vid) {
                    case 1:
                    case 2:
                        gPlayer->vars.hercules.move.walk.point = 0;
                        gPlayer->vars.hercules.move.walk.path = gGenObjCameras[i]->vars.genObjCamera.path - 1;
                        gPlayer->update = Hercules_WalkPath;
                        break;
                    case 3:
                    case 4:
                        gPlayer->vars.iolaus.pathPoint = 0;
                        gPlayer->vars.iolaus.move.path = gGenObjCameras[i]->vars.genObjCamera.path - 1;
                        gPlayer->update = Iolaus_WalkPath;
                        break;
                    case 5:
                        gPlayer->vars.serena.pathPoint = 0;
                        gPlayer->vars.serena.path = gGenObjCameras[i]->vars.genObjCamera.path - 1;
                        gPlayer->update = Serena_WalkPath;
                        break;
                }
            }
            cam = gGenObjCameras[i];
            switch (cam->vars.genObjCamera.kind) {
                case 0:
                    Camera_SetMode(gCamera, 12, 0);
                    break;
                case 1:
                    gSectorCamera = cam;
                    gSectorCameraTarget = gPlayer;
                    gCamera->vars.camera.target = gPlayer;
                    gCamera->vars.camera.eye = cam;
                    gCamera->vars.camera.aimY = 0;
                    Camera_SetMode(gCamera, 10, 0);
                    break;
            }
            break;
        }
        if (gSectorCamera == NULL) {
            gCamera->unk_28 = -1;
            Camera_SetMode(gCamera, 2, 1);
        } else {
            gCameraSnap = 0;
        }
    }
    if (area != AREA_TITLELEV) {
        Audio_SetMusicFade(gMusicVolumeMax);
        Audio_SetSfxFade(gSfxVolumeMax);
    }
    Ambient_InitArea(area);
    SetAllocTag(1);
#if defined(VERSION_PAL)
    gPauseHeapReserve = malloc(0x208B0);
#else
    gPauseHeapReserve = malloc(0x1D9C0);
#endif
    gSfxListener = gPlayer;
    gSfxListenerAngles = &gCamera->type;
    Audio_RestoreSfxVolumeNow();
    Audio_PlayAreaSong(area);
}

/* Starts a new game: frees the menu resources, creates the pause object, loads the shared
 * resources, resets items and collision state, and enters AREA_TITLELEV as player type 1. */
void Game_Start(void) {
    s32 unused[8];
    s32 i;
    Object *obj;

    for (i = 0; i < 40; i++) {
        Resource_Free(gMenuResIds[i]);
    }
    SetAllocTag(0);
    gClearFramebuffer = 1;
    obj = Obj_Create(OBJ_TYPE_UNK_8, 0, 0, 0);
    obj->update = Pause_Update;
    obj->timer = 18;
    gPauseScreen = 0;
    Game_LoadSharedResources();
    Items_Reset();
    SetAllocTag(0);
    gFloorNormal[0] = 0.0f;
    gFloorNormal[1] = 0.0f;
    gFloorNormal[2] = 0.0f;
    gWallNormal[0] = 0.0f;
    gWallNormal[1] = 0.0f;
    gWallNormal[2] = 0.0f;
    gPlayerInvulnTimer = 0;
    gLevelSelectWarp = 0;
    Hud_Create();
    gDialogObj = Dialog_CreateObject();
    gDialogVars.playerType = 1;
    gPlayerType = 1;
    Area_Enter(AREA_TITLELEV, 1);
    gLevelLowestY = 0;
    SetAllocTag(1);
}

/* Destroys every object of type 0 and frees the resources of tag 0. */
void Game_FreeSharedResources(void) {
    Obj_DestroyType(OBJ_TYPE_NONE);
    Resource_FreeTag(0);
}

/* Draws a horizontal bar filled to `fraction` inside its frame image: the small red bar
 * (frame ICON_HUD_SMALL_BAR_FRAME) with `small`, else the green one (frame ICON_HUD_BAR_FRAME). */
void Hud_DrawHealthBar(s32 x, s32 y, f32 fraction, s32 small, s32 alpha) {
    u8 red[4] = { 200, 0, 0, alpha };
    u8 green[4] = { 0x3E, 0xB1, 0x16, alpha };
    u8 white[4] = { 255, 255, 255, alpha };
    s32 length = 66;
    s32 frame;

    if (small) {
        DrawScreenRect(x + 8, y + 2, x + (s32)(fraction * length) + 8, y + 7, 3, red);
        frame = gIconTable[ICON_HUD_SMALL_BAR_FRAME];
    } else {
        DrawScreenRect(x + 8, y + 5, x + (s32)(fraction * length) + 8, y + 10, 3, green);
        frame = gIconTable[ICON_HUD_BAR_FRAME];
    }
    DrawImage(rsc_get_data(frame), x, y, 1, 0, 0, 0, white);
}

/* Creates the enemy health bar object gEnemyHealthBar. */
void EnemyHealthBar_Create(void) {
    Object *obj = Obj_Create(OBJ_TYPE_UNK_1, 0, 0, 0);

    obj->alpha = 255;
    obj->priority = 13;
    obj->draw = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->image = gIconTable[ICON_HUD_SMALL_BAR_FRAME];
    obj->vars.enemyHealthBar.unk_54 = 0;
    obj->vars.enemyHealthBar.target = NULL;
    obj->vars.enemyHealthBar.health = 0;
    obj->vars.enemyHealthBar.maxHealth = 0;
    obj->vars.enemyHealthBar.timer = 0;
    gEnemyHealthBar = obj;
}

static const char sGameFilePadMsg[] = "_gamefile_ size:%d  Must add (%d) bytes to pad[]\n";

/* Draws a vertical bar filled to `fraction` inside the frame ICON_HUD_GAUGE_FRAME: green while the
 * player charges (ANIM_HERCULES_CARRY_WALK/_IDLE with busy == 1), else blue; orange behind it in
 * ANIM_HERCULES_LIFT. */
void Hud_DrawLiftGauge(s32 x, s32 y, f32 fraction) {
    u8 blue[4] = { 0x00, 0x64, 0xC8, 0xFF };
    u8 orange[4] = { 0xDC, 0x96, 0x32, 0xFF };
    u8 green[4] = { 0x3C, 0xC8, 0x3C, 0xFF };
    s32 width = 11;
    s32 height = 77;
    s32 borderX = 2;
    s32 borderY = 2;

    if (gPlayer->anim == ANIM_HERCULES_LIFT) {
        DrawScreenRect(x + 2, y + 2, x + 9, y + 75, 3, orange);
    }
    if ((gPlayer->anim == ANIM_HERCULES_CARRY_WALK || gPlayer->anim == ANIM_HERCULES_CARRY_IDLE) && gPlayer->vars.player.busy == 1) {
        DrawScreenRect(x + 2, y - (s32)(fraction * height) + 79, x + 9, y + 75, 3, green);
    } else {
        DrawScreenRect(x + borderX, y + height - (s32)(height * fraction) + borderY, x + width - borderX,
                       y + height - borderY, 3, blue);
    }
    DrawImagePlain(rsc_get_data(gIconTable[ICON_HUD_GAUGE_FRAME]), x, y, 1, 0, 0, 0);
}

/* Draws two vertical bars in the frame ICON_HUD_GAUGE_FRAME: `back` in red behind `front` in green. */
void Hud_DrawAimGauge(s32 x, s32 y, f32 front, f32 back) {
    u8 red[4] = { 0xA1, 0x0F, 0x00, 0xFF };
    u8 green[4] = { 0x00, 0xBF, 0x0F, 0xC0 };
    s32 base = y + 77;
    s32 bottom = y + 75;

    DrawScreenRect(x + 2, base - (s32)(back * 77.0f) + 2, x + 9, bottom, 4, red);
    DrawScreenRect(x + 2, base - (s32)(front * 77.0f) + 2, x + 9, bottom, 3, green);
    DrawImagePlain(rsc_get_data(gIconTable[ICON_HUD_GAUGE_FRAME]), x, y, 1, 0, 0, 0);
}

/* Draws the count of an elemental item (gItems row) over its icon, with a black shadow. */
#define DRAW_ELEMENT(row, slot, x, y)                                                                     \
    if (gItems[row].count > 0) {                                                                  \
        DrawImageCI8Plain(rsc_get_data(gIconTable[slot]),                                   \
                          rsc_get_data(gIconTable[(slot) + 1]), 238, 16, 1, 0, 0, 64, 64);    \
        if (gItems[row].count >= 2) {                                                             \
            sprintf(buf, "%d", gItems[row].count);                                                \
            Text_SetColorRGBA(0, 0, 0, 255);                                                          \
            Text_SetPos((x) + 1, (y) + 1);                                                        \
            Text_PutsCentered(buf);                                                               \
            Text_SetPos((x) - 1, (y) - 1);                                                        \
            Text_PutsCentered(buf);                                                               \
            Text_SetColorRGBA(255, 255, 255, 255);                                                    \
            Text_SetPos(x, y);                                                                    \
            Text_PutsCentered(buf);                                                               \
        }                                                                                         \
    }

/* HUD (draw function of the object made by Hud_Create): player health bar, enemy health
 * bar, current item, elemental items, charge or aim gauges, dinar count, on-screen message and
 * the timer of trigger gTrigChironPoint8. In the hub areas only the health bar; once gGameOver is set
 * it fades to black and shows the picture in ICON_GAME_OVER. */
void Hud_Update(Object *obj) {
    char buf[64];
    u8 black[4];
    u8 aimColor[4] = { 0xC8, 0x28, 0x28, 0xB4 };
    s32 y;

    obj->priority = 13;
    if (gCurrentArea == AREA_TITLELEV || gCurrentArea == AREA_DEMO1 || gCurrentArea == AREA_DEMO2 || gCurrentArea == AREA_DEMO3 ||
        gCurrentArea == AREA_DEMO4 || gCurrentArea == AREA_DEMO5 || gCurrentArea == AREA_TITLELEV_2) {
        Hud_DrawHealthBar(18, 12, (f32)gPlayer->health / (f32)gPlayer->maxHealth, 0, 0);
        Text_SetColorRGBA(255, 255, 255, 255);
        Text_SetFont(0);
        Text_SetColorRGBA(0, 0, 0, 0);
        return;
    }
    if (gGameOver != 0) {
        black[0] = black[1] = black[2] = 0;
        black[3] = obj->alpha;
        DrawScreenGourQuad(0, 0, 320, 240, black, black, black, black, 1);
        obj->alpha += 10;
        if (obj->alpha >= 255) {
            obj->alpha = 255;
            DrawImageCI8Plain(rsc_get_data(gIconTable[ICON_GAME_OVER]),
                              rsc_get_data(gIconTable[ICON_GAME_OVER + 1]), 26, 108, 0, 0, 0, 320, 31);
        }
        return;
    }
    obj->alpha = 0;
    Hud_DrawHealthBar(18, 12, (f32)gPlayer->health / (f32)gPlayer->maxHealth, 0, 255);
    if (gEnemyHealthBar->vars.enemyHealthBar.timer != 0) {
        gEnemyHealthBar->vars.enemyHealthBar.timer--;
        if (gEnemyHealthBar->vars.enemyHealthBar.health <= 0) {
            gEnemyHealthBar->vars.enemyHealthBar.timer = 0;
        }
        Hud_DrawHealthBar(18, 23, (f32)gEnemyHealthBar->vars.enemyHealthBar.health / (f32)gEnemyHealthBar->vars.enemyHealthBar.maxHealth, 1, 255);
        y = 32;
    } else {
        gEnemyHealthBar->vars.enemyHealthBar.target = NULL;
        y = 23;
    }
    if (gIconTable[ICON_HUD_ITEM] == 0) {
        Item_LoadIcon(ICON_HUD_ITEM, gDialogVars.currentItem);
    }
    DrawImageCI8Scaled(rsc_get_data(gIconTable[ICON_HUD_ITEM]), rsc_get_data(gIconTable[ICON_HUD_ITEM + 1]),
                       22, y + 2, 0, 0, 0, 32, 32, 0.5f);
    if ((gPlayer->vid == 1 || gPlayer->vid == 2) && gPlayer->vars.hercules.magicMode != 0) {
        if (gPlayer->timer <= 0) {
            gActiveSpell = 0;
        }
        DrawImageCI8Plain(rsc_get_data(gIconTable[ICON_UNK_3]), rsc_get_data(gIconTable[ICON_UNK_3 + 1]),
                          238, 16, 1, 0, 0, 64, 64);
        if (gActiveSpell == 0) {
            DRAW_ELEMENT(60, 5, 269, 25);
        }
        if (gActiveSpell == 0) {
            DRAW_ELEMENT(61, 7, 284, 42);
        }
        if (gActiveSpell == 0) {
            DRAW_ELEMENT(62, 9, 269, 59);
        }
        if (gActiveSpell == 0) {
            DRAW_ELEMENT(59, 11, 255, 42);
        }
    }
    if (gPlayer->vid == 5 && gDialogActive == 0) {
        Hud_DrawAimGauge(275, 113, gAimGaugePitch, gAimGaugeTargetPitch);
        if (gCamera->unk_28 == 4) {
            if (gAimTarget.obj != NULL) {
                if (gAimTarget.box == 0) {
                    aimColor[0] = 0xF0;
                    aimColor[1] = 0xF0;
                    aimColor[2] = 0x28;
                }
                DrawImageCI8Plain(rsc_get_data(gIconTable[ICON_UNK_230]), rsc_get_data(gIconTable[ICON_UNK_232]), 144, 104, 0, 0, 0, 32, 32);
            } else {
                DrawImageCI8Plain(rsc_get_data(gIconTable[ICON_UNK_229]), rsc_get_data(gIconTable[ICON_UNK_231]), 144, 104, 0, 0, 0, 32, 32);
            }
        }
        if (gBHeldFrames == 0 && gFrameCount - gLastShotFrame > 12) {
            DrawImagePlain(rsc_get_data(gIconTable[ICON_UNK_227]), 264, 77, 0, 0, 0, 0);
        } else {
            DrawImagePlain(rsc_get_data(gIconTable[ICON_UNK_228]), 264, 77, 0, 0, 0, 0);
        }
    } else if (gPlayer->vars.player.hold.carried != NULL && gPlayer->vars.player.hold.carried->vars.throwable.liftKind == -99) {
        Hud_DrawLiftGauge(275, 113, (f32)gLiftGauge / 100000.0f);
    }
#if defined(VERSION_PAL)
    if (Dialog_CanStart(-2)) {
        gInteractIconReady = 1;
    }
#endif
    if (gPlayer->vars.player.interactIcon != -1 && gDialogActive == 0
#if defined(VERSION_PAL)
        && gInteractIconReady != 0
#endif
    ) {
        if (gPlayer->vars.player.groundState == -1) {
            gPlayer->vars.player.interactIcon = ICON_UNK_19;
        }
        DrawImageCI8Plain(rsc_get_data(gIconTable[gPlayer->vars.player.interactIcon]), rsc_get_data(gIconTable[ICON_INTERACT_TLUT]), 265, 194,
                          0, 0, 0, 32, 32);
    }
    DrawImagePlain(rsc_get_data(gDinarEffect->image), 42, y + 2, 0, 0, 0, 0);
    Text_SetFont(1);
    sprintf(buf, "%d", gItems[ITEM_DINARS].count);
    Text_SetColorRGBA(0, 0, 0, 255);
    Text_SetPos(69, y + 5);
    Text_PutsCentered(buf);
    Text_SetColorRGBA(255, 255, 255, 255);
    Text_SetPos(68, y + 4);
    Text_PutsCentered(buf);
    if (gMessageTimer != 0) {
        Text_SetFont(0);
        Text_SetColorRGBA(0, 0, 0, 255);
        Text_SetPos(161, 21);
        Text_PutsCentered(gMessageText);
        Text_SetColorRGBA(gMessageColor[0], gMessageColor[1], gMessageColor[2], 255);
        Text_SetPos(160, 20);
        Text_PutsCentered(gMessageText);
        gMessageTimer--;
    }
    Text_SetColorRGBA(255, 255, 255, 255);
    Text_SetFont(0);
    if (gCurrentArea == AREA_FARM && gTriggers[gTrigChironPoint8].done != 0 && gDialogVars.chironTimer == 1 && gDialogActive == 0 &&
        gTriggers[gTrigChironSucceed].done == 0 && gTriggers[gTrigChironFail].done == 0) {
        if (gDummyRunTimer > 0) {
            Text_SetFont(0);
            Text_SetColorRGBA(0, 0, 0, 255);
            Text_SetPos(21, 151);
            Text_Puts("Time Left: ");
            Text_PutInt(gDummyRunTimer);
            Text_SetColorRGBA(255, 255, 255, 255);
            Text_SetPos(20, 150);
            Text_Puts("Time Left: ");
            Text_PutInt(gDummyRunTimer);
            gDummyRunTimer--;
        } else {
            gTriggers[gTrigChironFail].activated = gDialogVars.chironTimer;
        }
    }
}

/* Creates the HUD object (draw Hud_Update). */
void Hud_Create(void) {
    Object *obj = Obj_Create(OBJ_TYPE_HUD, 0, 0, 0);

    obj->draw = Hud_Update;
    obj->priority = 13;
    obj->timer = 100;
}

/* Saves the position and rotX..rotZ (restored by Obj_RestorePos). */
void Obj_SavePos(Object *obj) {
    obj->prevPos[0] = obj->worldPos[0];
    obj->prevPos[1] = obj->worldPos[1];
    obj->prevPos[2] = obj->worldPos[2];
    obj->savedRotX = obj->rotX;
    obj->savedRotY = obj->rotY;
    obj->savedRotZ = obj->rotZ;
}

/* Restores the position and rotX..rotZ saved by Obj_SavePos. */
void Obj_RestorePos(Object *obj) {
    obj->worldPos[0] = obj->prevPos[0];
    obj->worldPos[1] = obj->prevPos[1];
    obj->worldPos[2] = obj->prevPos[2];
    obj->rotX = obj->savedRotX;
    obj->rotY = obj->savedRotY;
    obj->rotZ = obj->savedRotZ;
}

/* Restores x, z and rotX..rotZ saved by Obj_SavePos, keeping the height. */
void Obj_RestorePosKeepY(Object *obj) {
    obj->worldPos[0] = obj->prevPos[0];
    obj->worldPos[2] = obj->prevPos[2];
    obj->rotX = obj->savedRotX;
    obj->rotY = obj->savedRotY;
    obj->rotZ = obj->savedRotZ;
}

/* Restores the position saved by Obj_SavePos. */
void Obj_RestorePosKeepRot(Object *obj) {
    obj->worldPos[0] = obj->prevPos[0];
    obj->worldPos[1] = obj->prevPos[1];
    obj->worldPos[2] = obj->prevPos[2];
}

/* Does nothing (draw of a used area exit). */
void AreaExit_Draw(Object *obj) {
}

/* Update of an area exit (MOJO chunk 0x52, MSLOT_CUBE; `area`: area entered): within 700 of the
 * player in every axis it stops updating; within 350 it enters the area. */
void AreaExit_Update(Object *obj) {
    f32 dx = obj->worldPos[0] - gPlayer->worldPos[0];
    f32 dz = obj->worldPos[2] - gPlayer->worldPos[2];
    f32 dy = obj->worldPos[1] - gPlayer->worldPos[1];

    if (fabsf(dx) < 700.0 && fabsf(dy) < 700.0 && fabsf(dz) < 700.0) {
        obj->draw = AreaExit_Draw;
        obj->priority = 7;
    }
    if (fabsf(dx) < 350.0 && fabsf(dy) < 350.0 && fabsf(dz) < 350.0) {
        Area_SelectPlayerType(obj->vars.areaExit.area, -1);
        Area_Enter(obj->vars.areaExit.area, 1);
    } else {
        obj->draw = Obj_NoOp;
    }
}

/* Per-frame function of the target marker (OBJ_TYPE_CANDIDATE_MARKER/OBJ_TYPE_TARGET_MARKER): follows the object `target` above
 * its head, spinning, with the model showing whether it can be locked on; drops the target
 * once it is dead, hidden or held, or the player is dead. */
void TargetMarker_Update(Object *obj) {
    Object *target = obj->vars.targetMarker.target;
    s32 lockable;
    s32 height;

    if (target != NULL) {
        if (target->health <= 0 || gPlayer->vars.player.hold.carried == target || target->draw == Obj_NoOp ||
            target->alpha == 0) {
            if (obj->type != OBJ_TYPE_CANDIDATE_MARKER && gPlayer->vars.player.lockTarget != NULL) {
                Player_DropLockOn(gPlayer);
            }
            obj->vars.targetMarker.target = NULL;
        } else if (target->anim == ANIM_THIEF_FLEE) {
            obj->vars.targetMarker.target = NULL;
        }
    }
    if (gPlayer->health <= 0) {
        if (obj->type != OBJ_TYPE_CANDIDATE_MARKER && gPlayer->vars.player.lockTarget != NULL) {
            Player_DropLockOn(gPlayer);
        }
        obj->vars.targetMarker.target = NULL;
    }
    if (obj->vars.targetMarker.target != NULL) {
        obj->draw = (void (*)(Object *))Obj_DrawModel;
        height = 400;
        switch (target->type) {
            case OBJ_TYPE_CAT:
                lockable = TRUE;
                height = 140;
                break;
            case OBJ_TYPE_HERCULES_NPC:
            case OBJ_TYPE_CHIRON:
            case OBJ_TYPE_SALMONEUS:
            case OBJ_TYPE_IOLAUS_NPC:
            case OBJ_TYPE_APHRODITE:
            case OBJ_TYPE_SCRIBE:
            case OBJ_TYPE_UNK_45:
            case OBJ_TYPE_LITTLE_GIRL:
            case OBJ_TYPE_SERENA_NPC:
            case OBJ_TYPE_MAYOR:
            case OBJ_TYPE_FARMER:
                lockable = TRUE;
                height = 400;
                break;
            case OBJ_TYPE_WARRIOR:
                lockable = target->update == Warrior_WaitDialog;
                break;
            case OBJ_TYPE_CYCLOPS:
                height = 850;
                lockable = gDialogVars.cyclopsState != 2;
                break;
            case OBJ_TYPE_MINOTAUR:
                height = 500;
            default:
                lockable = FALSE;
                break;
        }
        if (lockable) {
            if (obj->type == OBJ_TYPE_CANDIDATE_MARKER) {
                obj->dl = ModelSlot_GetDL(MSLOT_CANDIDATE_MARKER);
                obj->vid = MSLOT_CANDIDATE_MARKER;
            } else {
                obj->dl = ModelSlot_GetDL(MSLOT_TARGET_MARKER);
                obj->vid = MSLOT_TARGET_MARKER;
            }
        } else if (obj->type == OBJ_TYPE_CANDIDATE_MARKER) {
            obj->dl = ModelSlot_GetDL(MSLOT_CANDIDATE_MARKER_NO_LOCK);
            obj->vid = MSLOT_CANDIDATE_MARKER_NO_LOCK;
        } else {
            obj->dl = ModelSlot_GetDL(MSLOT_TARGET_MARKER_NO_LOCK);
            obj->vid = MSLOT_TARGET_MARKER_NO_LOCK;
        }
        obj->rotY = (obj->rotY + 0x600) & 0xFFFF;
        obj->worldPos[0] = target->worldPos[0];
        obj->worldPos[1] = target->worldPos[1] + height;
        obj->worldPos[2] = target->worldPos[2];
    } else {
        obj->draw = Obj_NoOp;
    }
}

/* Creates a static model object (OBJ_TYPE_WEAPON) of model slot `model` at scale 1. */
Object *Weapon_Create(s32 model) {
    Object *obj = Obj_CreateModel(model);

    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_WEAPON;
    obj->vars.weapon.unk_44 = 1;
    obj->alpha = 255;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    return obj;
}

/* Destroy function of a trail effect: frees its two buffers. */
void TrailEffect_Destroy(Object *obj) {
    free(obj->vars.trail.ends);
    free(obj->vars.trail.points);
    Obj_Free(obj);
}

/* Creates a trail effect (drawn by DrawTrailEffect) between the points `start` and `end` of
 * the model matrix `mtxIndex`, `count` segments long (at most 16 points) in `color`. */
Object *TrailEffect_Create(s32 *mtxIndex, f32 *start, f32 *end, u8 *color, s32 count) {
    Object *obj = Obj_CreateGeneric();
    f32 *points;
    s32 n;
    s32 r, g, b, a;

    obj->priority = 8;
    obj->vars.trail.mtxIndex = mtxIndex;
    points = malloc(6 * sizeof(f32));
    points[0] = start[0];
    points[1] = start[1];
    points[2] = start[2];
    points[3] = end[0];
    points[4] = end[1];
    n = count * 2 + 2;
    points[5] = end[2];
    obj->vars.trail.ends = (f32 (*)[3])points;
    if (n > 16) {
        n = 16;
    }
    obj->vars.trail.points = malloc(n * 12);
    obj->vars.trail.pointCount = n;
    r = color[0];
    g = color[1];
    b = color[2];
    a = color[3];
    obj->vars.trail.command = -50;
    obj->draw = (void (*)(Object *))DrawTrailEffect;
    obj->vars.trail.sampleCount = 0;
    obj->vars.trail.fading = 0;
    obj->destroy = TrailEffect_Destroy;
    obj->vars.trail.color = (r << 24) | (g << 16) | (b << 8) | a;
    obj->vars.trail.baseAlpha = a;
    return obj;
}

/* Creates the target marker of the player (MSLOT_TARGET_MARKER) gTargetMarker. */
Object *TargetMarker_Create(void) {
    Object *obj = Obj_CreateModel(MSLOT_TARGET_MARKER);

    obj->update = TargetMarker_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_TARGET_MARKER;
    obj->vars.targetMarker.target = NULL;
    obj->alpha = 255;
    gTargetMarker = obj;
    obj->scale[0] += 128.0f;
    obj->scale[1] += 128.0f;
    obj->scale[2] += 128.0f;
    return obj;
}

/* Creates the second target marker (MSLOT_CANDIDATE_MARKER) gCandidateMarker. */
Object *CandidateMarker_Create(void) {
    Object *obj = Obj_CreateModel(MSLOT_CANDIDATE_MARKER);

    obj->update = TargetMarker_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_CANDIDATE_MARKER;
    obj->vars.targetMarker.target = NULL;
    obj->alpha = 255;
    gCandidateMarker = obj;
    obj->scale[0] += 128.0f;
    obj->scale[1] += 128.0f;
    obj->scale[2] += 128.0f;
    return obj;
}

/* Creates an object of type 6. */
void func_8000BE98(void) {
    Obj_Create(OBJ_TYPE_UNK_6, 0, 0, 0);
}

/* Creates the camera object gCamera. */
void Camera_Create(void) {
    Object *obj = Obj_Create(OBJ_TYPE_CAMERA, 0, 0, 0);

    obj->update = Camera_SetViewRotation;
    gCamera = obj;
}

/* Lands an object on the floor at `floorY`: stops its fall and, for a player that was falling
 * (groundState > 0), runs the landing of its player type. */
void Player_Land(Object *obj, f32 floorY) {
    obj->worldPos[1] = floorY;
    obj->vel[1] = 0.0f;
    if (obj->vars.player.groundState > 0) {
        if (obj->vid > 0) {
            if (obj->vid < 3) {
                Hercules_Actions(obj, 0);
            } else if (obj->vid < 5) {
                Iolaus_Actions(obj, 0);
            }
        }
        if (obj->vars.player.groundState > 0) {
            obj->vars.player.groundState = 0;
        }
    }
}

/* Steps the gauge `value` (0..100000): mode 0 drains it by a growing amount (rate / 16 plus
 * sGaugeDrainStep, which grows every 32 frames); mode A_BUTTON refills it by 10000 - rate when the
 * button A of controller `port` is pressed, else drains it every other frame. Returns the new
 * value (undefined for other modes). */
s32 LiftGauge_Step(s32 port, s32 mode, s32 value, s32 rate) {
    s32 result;
    s32 refill = 10000 - rate;

    rate >>= 4;
    if (mode != 0) {
        if (mode != A_BUTTON) {
            return result;
        }
        result = value;
        if (gContPressed[port] & A_BUTTON) {
            result += refill;
            gAPressed = 0;
            sGaugeDrainStep = 0;
            if (result > 99999) {
                result = 100000;
            }
            return result;
        }
        if (gFrameCount & 1) {
            return result;
        }
        sGaugeDrainStep = rate + sGaugeDrainStep;
        result -= sGaugeDrainStep;
    } else {
        rate += sGaugeDrainStep;
        result = value - rate;
        if (!(gFrameCount & 0x1F)) {
            sGaugeDrainStep = rate;
        }
    }
    if (result < 0) {
        sGaugeDrainStep = 0;
        result = 0;
    }
    return result;
}

/* Empties the level bounding box (gLevelBoundsMin min, gLevelBoundsMax max). */
void LevelBounds_Reset(void) {
    gLevelBoundsMin[0] = 0x7FFFFFFF;
    gLevelBoundsMin[1] = 0x7FFFFFFF;
    gLevelBoundsMin[2] = 0x7FFFFFFF;
    gLevelBoundsMax[0] = -0x7FFFFFFF;
    gLevelBoundsMax[1] = -0x7FFFFFFF;
    gLevelBoundsMax[2] = -0x7FFFFFFF;
}

/* Grows the level bounding box by model slot `slot` placed at (x, y, z); gLevelLowestY tracks
 * the lowest point. */
void LevelBounds_AddModel(s32 slot, s32 x, s32 y, s32 z) {
    if (y + gModelSlotBoundsMin[slot][1] < gLevelLowestY) {
        gLevelLowestY = y + gModelSlotBoundsMin[slot][1];
    }
    if (y + gModelSlotBoundsMin[slot][1] < gLevelLowestY) {
        gLevelLowestY = y + gModelSlotBoundsMin[slot][1];
    }
    if (x + gModelSlotBoundsMin[slot][0] < gLevelBoundsMin[0]) {
        gLevelBoundsMin[0] = x + gModelSlotBoundsMin[slot][0];
    }
    if (x + gModelSlotBoundsMax[slot][0] > gLevelBoundsMax[0]) {
        gLevelBoundsMax[0] = x + gModelSlotBoundsMax[slot][0];
    }
    if (z + gModelSlotBoundsMin[slot][2] < gLevelBoundsMin[2]) {
        gLevelBoundsMin[2] = z + gModelSlotBoundsMin[slot][2];
    }
    if (gLevelBoundsMax[2] < z + gModelSlotBoundsMax[slot][2]) {
        gLevelBoundsMax[2] = z + gModelSlotBoundsMax[slot][2];
    }
}

/* Switches the player character in two steps. State 1 (when `newType` differs from the
 * player's): saves both characters' positions and headings, plays the swap animation on both
 * and points the camera at the player; returns state 2. State 2: turns the player into an NPC
 * at its saved place and the NPC `other` into the player of type `newType`, frees the old
 * player's resources (tag 5/7/9) and restores the camera. The state is kept in gPlayerSwitchState. */
void Player_Switch(Object *player, Object *other, s32 newType, s32 state) {
    Object *obj;
    Object *herc;
    Object *iolaus;
    Object *serena;

    switch (state) {
        case 1:
            gNoAttackerFrames = 0;
            if (player->vid != newType) {
                sSwitchOldPlayer = player;
                sSwitchNewPlayer = other;
                sSwitchNewType = newType;
                sSwitchOldType = player->vid;
                gTriggers[other->vars.npc.triggerIndex].done = state;
                sSwitchOldPos[0] = player->worldPos[0];
                sSwitchOldPos[1] = player->worldPos[1];
                sSwitchOldPos[2] = player->worldPos[2];
                sSwitchOldHeading = player->rotY;
                sSwitchNewPos[0] = other->worldPos[0];
                sSwitchNewPos[1] = other->worldPos[1];
                sSwitchNewPos[2] = other->worldPos[2];
                sSwitchNewHeading = other->rotY;
                switch (sSwitchOldType) {
                    case 1:
                    case 2:
                        ModelActor_SetAnim(sSwitchOldPlayer, ANIM_HERCULES_IDLE, 0x100);
                        gPlayerHealthByType[0] = sSwitchOldPlayer->health;
                        break;
                    case 3:
                    case 4:
                        ModelActor_SetAnim(sSwitchOldPlayer, ANIM_IOLAUS_IDLE, 0x100);
                        gPlayerHealthByType[1] = sSwitchOldPlayer->health;
                        break;
                    case 5:
                        ModelActor_SetAnim(sSwitchOldPlayer, ANIM_SERENA_IDLE, 0x100);
                        gPlayerHealthByType[2] = sSwitchOldPlayer->health;
                        break;
                }
                switch (sSwitchNewType) {
                    case 1:
                    case 2:
                        ModelActor_SetAnim(sSwitchNewPlayer, ANIM_HERCULES_IDLE, 0x100);
                        break;
                    case 3:
                    case 4:
                        ModelActor_SetAnim(sSwitchNewPlayer, ANIM_IOLAUS_IDLE, 0x100);
                        break;
                    case 5:
                        ModelActor_SetAnim(sSwitchNewPlayer, ANIM_SERENA_IDLE, 0x100);
                        break;
                }
                gCamera->vars.camera.target = sSwitchOldPlayer;
                gCamera->unk_28 = -1;
                Camera_SetMode(gCamera, 2, 1);
                state = 2;
            } else {
                state = 0;
            }
            break;
        case 2:
            switch (sSwitchOldType) {
                case 1:
                case 2:
                    obj = Hercules_InitNpc(sSwitchOldPlayer, sSwitchOldPos[0], sSwitchOldPos[1], sSwitchOldPos[2]);
                    obj->rotY = sSwitchOldHeading;
                    Resource_FreeTag(5);
                    DelayLoop();
                    break;
                case 3:
                case 4:
                    obj = Iolaus_InitNpc(sSwitchOldPlayer, sSwitchOldPos[0], sSwitchOldPos[1], sSwitchOldPos[2]);
                    obj->rotY = sSwitchOldHeading;
                    Resource_FreeTag(7);
                    DelayLoop();
                    break;
                case 5:
                    obj = Serena_InitNpc(sSwitchOldPlayer, sSwitchOldPos[0], sSwitchOldPos[1], sSwitchOldPos[2]);
                    obj->rotY = sSwitchOldHeading;
                    Resource_FreeTag(9);
                    DelayLoop();
                    break;
                default:
                    fatal_error("Unknown player idx free:%d\n", sSwitchOldType);
                    break;
            }
            switch (sSwitchNewType) {
                case 1:
                case 2:
                    Hercules_LoadPlayer(sSwitchNewType);
                    DelayLoop();
                    DelayLoop();
                    herc = Hercules_Init(sSwitchNewPlayer);
                    herc->worldPos[0] = sSwitchNewPos[0];
                    herc->worldPos[1] = herc->floorY = sSwitchNewPos[1];
                    herc->worldPos[2] = sSwitchNewPos[2];
                    herc->rotY = sSwitchNewHeading;
                    gPlayer = herc;
                    herc->health = gPlayerHealthByType[0];
                    break;
                case 3:
                case 4:
                    Iolaus_LoadPlayer(sSwitchNewType);
                    DelayLoop();
                    DelayLoop();
                    iolaus = Iolaus_Init(sSwitchNewPlayer);
                    iolaus->worldPos[0] = sSwitchNewPos[0];
                    iolaus->worldPos[1] = iolaus->floorY = sSwitchNewPos[1];
                    iolaus->worldPos[2] = sSwitchNewPos[2];
                    iolaus->rotY = sSwitchNewHeading;
                    gPlayer = iolaus;
                    iolaus->health = gPlayerHealthByType[1];
                    break;
                case 5:
                    Serena_LoadPlayer();
                    DelayLoop();
                    DelayLoop();
                    serena = Serena_Init(sSwitchNewPlayer);
                    serena->worldPos[0] = sSwitchNewPos[0];
                    serena->worldPos[1] = serena->floorY = sSwitchNewPos[1];
                    serena->worldPos[2] = sSwitchNewPos[2];
                    serena->rotY = sSwitchNewHeading;
                    gPlayer = serena;
                    serena->health = gPlayerHealthByType[2];
                    break;
                default:
                    fatal_error("Unknown player idx set:%d\n", sSwitchNewType);
                    break;
            }
            gPlayerType = sSwitchNewType;
            gDialogVars.playerType = sSwitchNewType;
            gCamera->vars.camera.target = gPlayer;
            gCamera->unk_28 = -1;
            Camera_SetMode(gCamera, 2, 0);
            gCameraHoldPos.x = gPlayer->worldPos[0];
            gCameraHoldPos.y = gPlayer->worldPos[1];
            gCameraHold = 1;
            gCameraHoldPos.z = gPlayer->worldPos[2];
            gCandidateMarker->vars.targetMarker.target = NULL;
            Player_GiveControl(gPlayer);
            state = 0;
            gPlayer->vel[1] = 0.0f;
            break;
    }
    gPlayerSwitchState = state;
    gSfxListener = gPlayer;
}

/* Drops the player's lock-on: plays the type's lock animation while alive and clears the
 * target (lockTarget) and the marker gTargetMarker's target. */
void Player_DropLockOn(Object *obj) {
    if (obj->health > 0) {
        switch (obj->vid) {
            case 1:
            case 2:
                ModelActor_SetAnim(obj, ANIM_HERCULES_IDLE, 0x100);
                break;
            case 3:
            case 4:
                ModelActor_SetAnim(obj, ANIM_IOLAUS_IDLE, 0x100);
                break;
            case 5:
                ModelActor_SetAnim(obj, ANIM_SERENA_IDLE, 0x100);
                break;
        }
        obj->vars.player.actionState = 0;
    }
    obj->vars.player.lockTarget = NULL;
    gTargetMarker->vars.targetMarker.target = NULL;
}

/* Chooses the player's attack (attackChoice) against `target`: 2 when the target can be finished
 * (its range >= dist) and is in reach; while locked on (lockTarget) and moving (stickSpeed > 20), 4
 * (5 within 10 frames of a back attack) toward the target or 3 away from it; else 1 when moving, 0
 * standing. Also keeps a 10-frame timer per stick quadrant (sStickQuadrantTimers) while moving. */
void Player_ChooseAttack(Object *obj, Object *targetArg) {
    Object *target;
    s32 inReach;
    s32 dir;
    s32 i;
    s32 diff;
    s32 moving;

    inReach = FALSE;
    dir = 0;
    if (obj->vars.player.busy == 0) {
        for (i = 0; i < 4; i++) {
            if (sStickQuadrantTimers[i] > 0) {
                sStickQuadrantTimers[i]--;
            }
        }
        if (obj->vars.player.stickSpeed > 20) {
            if (IN_RANGE(gStickAngle, 0, 0x4000)) {
                sStickQuadrantTimers[0] = 10;
            } else if (IN_RANGE(gStickAngle, 0x4000, 0x8000)) {
                sStickQuadrantTimers[1] = 10;
            } else if (IN_RANGE(gStickAngle, 0x8000, 0xC000)) {
                sStickQuadrantTimers[2] = 10;
            } else if (IN_RANGE(gStickAngle, 0xC000, 0x10000)) {
                sStickQuadrantTimers[3] = 10;
            }
        }
        if (sBackAttackTimer != 0) {
            sBackAttackTimer--;
        }
        target = targetArg;
        if (obj->vars.player.lockTarget != NULL) {
            diff = WrapAngleS16(gStickAngle + gCamera->rotY -
                                atan2s(target->worldPos[0] - obj->worldPos[0], target->worldPos[2] - obj->worldPos[2]));
            diff = ABS(diff);
            if (diff < 0x3000) {
                dir = 1;
            } else {
                dir = -(diff > 0x5000);
            }
            do {
                inReach = TRUE;
            } while (0);
        } else if (target != NULL) {
            if (!(IN_RANGE(target->type, 31, 36) || target->type == OBJ_TYPE_DUMMY)) {
                inReach = TRUE;
            } else {
                inReach = Obj_InView(obj, target, 0x5000, 0);
            }
            dir = 1;
        }
        if (obj->vars.player.stickSpeed > 20) {
            moving = TRUE;
        } else {
            moving = FALSE;
        }
        if (target == NULL) {
            if (moving) {
                obj->vars.player.attackChoice = 1;
            } else {
                obj->vars.player.attackChoice = 0;
            }
            return;
        }
        if (target->dist <= target->vars.actor.range && inReach) {
            obj->vars.player.attackChoice = 2;
            return;
        }
        if (obj->vars.player.lockTarget == NULL) {
            if (moving) {
                obj->vars.player.attackChoice = 1;
            } else {
                obj->vars.player.attackChoice = 0;
            }
            return;
        }
        if (dir == 1 && moving) {
            if (sBackAttackTimer != 0) {
                obj->vars.player.attackChoice = 5;
            } else {
                obj->vars.player.attackChoice = 4;
            }
            return;
        }
        if (dir == -1 && moving) {
            obj->vars.player.attackChoice = 3;
            sBackAttackTimer = 10;
            return;
        }
        if (moving) {
            obj->vars.player.attackChoice = 1;
        } else {
            obj->vars.player.attackChoice = 0;
        }
    } else {
        obj->vars.player.attackChoice = 0;
    }
}

/* Loads the HUD pictures into their gIconTable slots (allocation tag 3). */
void Hud_LoadPictures(void) {
    SetAllocTag(3);
    gIconTable[ICON_HUD_BAR_FRAME] = Resource_Load(IMAGE_UNK_1174);
    gIconTable[ICON_HUD_SMALL_BAR_FRAME] = Resource_Load(IMAGE_UNK_1175);
    gIconTable[ICON_HUD_GAUGE_FRAME] = Resource_Load(IMAGE_UNK_2054);
    gIconTable[ICON_UNK_15] = Resource_Load(CI8_UNK_369);
    gIconTable[ICON_UNK_16] = Resource_Load(CI8_UNK_373);
    gIconTable[ICON_UNK_17] = Resource_Load(CI8_UNK_367);
    gIconTable[ICON_UNK_18] = Resource_Load(CI8_UNK_370);
    gIconTable[ICON_UNK_19] = Resource_Load(CI8_UNK_368);
    gIconTable[ICON_UNK_20] = Resource_Load(CI8_UNK_374);
    gIconTable[ICON_UNK_21] = Resource_Load(CI8_UNK_371);
    gIconTable[ICON_INTERACT_TLUT] = Resource_Load(TLUT_UNK_372);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_INTERACT_TLUT]), 0);
    gIconTable[ICON_DINAR_0] = Resource_Load(IMAGE_UNK_558);
    gIconTable[ICON_DINAR_1] = Resource_Load(IMAGE_UNK_559);
    gIconTable[ICON_DINAR_2] = Resource_Load(IMAGE_UNK_560);
    gIconTable[ICON_DINAR_3] = Resource_Load(IMAGE_UNK_561);
    SetAllocTag(1);
}

/* Loads the models of the breakable objects (slots MSLOT_BREAKABLE_0..MSLOT_BREAKABLE_7_PIECES) and creates one hidden model
 * actor (OBJ_TYPE_UNK_11, 1/16 scale) for each in gBreakableActors: [kind] for kinds 0..7, then the break
 * pieces of kinds 0..2 in [8..10] ([7] is the piece of kind 7). */
void Breakables_LoadModels(void) {
    Object *obj;

    Model_SetRgba16Repeat(0);
    Resource_LoadModel(MSLOT_BREAKABLE_0, MODEL_UNK_2042);
    Resource_LoadModel(MSLOT_BREAKABLE_0_PIECES, MODEL_UNK_2045);
    Resource_LoadModel(MSLOT_BREAKABLE_1, MODEL_UNK_2043);
    Resource_LoadModel(MSLOT_BREAKABLE_1_PIECES, MODEL_UNK_2047);
    Resource_LoadModel(MSLOT_BREAKABLE_2, MODEL_UNK_2044);
    Resource_LoadModel(MSLOT_BREAKABLE_2_PIECES, MODEL_UNK_2049);
    Resource_LoadModel(MSLOT_BREAKABLE_3, MODEL_UNK_2129);
    Resource_LoadModel(MSLOT_BREAKABLE_4, MODEL_UNK_2130);
    Resource_LoadModel(MSLOT_BREAKABLE_5, MODEL_UNK_2131);
    Resource_LoadModel(MSLOT_BREAKABLE_6, MODEL_UNK_1549);
    Resource_LoadModel(MSLOT_BREAKABLE_7_PIECES, MODEL_UNK_426);
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(ANIM_UNK_3, SKA_UNK_2046, 0);
    Resource_LoadSka(ANIM_UNK_4, SKA_UNK_2048, 0);
    Resource_LoadSka(ANIM_UNK_5, SKA_UNK_2050, 0);
    Resource_LoadSka(ANIM_UNK_6, SKA_UNK_427, 0);
    obj = ModelActor_Create(MSLOT_BREAKABLE_0, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    gBreakableActors[0] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_1, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[1] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_2, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[2] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_3, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[3] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_4, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[4] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_5, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[5] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_6, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[6] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_7_PIECES, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[7] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_0_PIECES, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[8] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_1_PIECES, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[9] = obj;
    obj = ModelActor_Create(MSLOT_BREAKABLE_2_PIECES, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_UNK_11;
    obj->collision = 0;
    gBreakableActors[10] = obj;
}

/* Per-frame function set by MOJO_KIND_FALLING_BLOCK: once the player is within range (or at
 * once when range <= 0) it shakes the screen and starts the rumble sound; after delay
 * frames it moves by step per frame for moveFrames frames while shaking; then it stops the
 * sound and, with breakHealth > 0, becomes an OBJ_TYPE_BREAKABLE object of that health. */
void FallingBlock_Update(Object *obj) {
    if (obj->update == Obj_NoOp) {
        obj->update = FallingBlock_Update;
    }
    if (obj->vars.fallingBlock.countdown != 0) {
        if (obj->vars.fallingBlock.countdown >= 3) {
            obj->vars.fallingBlock.countdown--;
        } else if (obj->vars.fallingBlock.moveFrames > 0) {
            obj->vars.fallingBlock.moveFrames--;
            obj->worldPos[1] += obj->vars.fallingBlock.step;
            ScreenShake(obj->vars.fallingBlock.shake);
        } else {
            obj->update = Obj_NoOp;
            obj->sound->destroy(obj->sound);
            if (obj->vars.fallingBlock.breakHealth > 0) {
                obj->type = OBJ_TYPE_BREAKABLE;
                obj->vars.fallingBlock.moveFrames = 0;
                obj->health = obj->maxHealth = obj->vars.fallingBlock.breakHealth;
            }
        }
    } else if (obj->vars.fallingBlock.range <= 0 || obj->vars.fallingBlock.range >= Obj_Distance(gPlayer, obj, 0, 1)) {
        ScreenShake(obj->vars.fallingBlock.shake);
        obj->vars.fallingBlock.countdown = obj->vars.fallingBlock.delay + 1;
        obj->sound = SoundEmitter_Create(SFX0_UNK_21, 0, 0);
    }
}

/* Creates a model actor (OBJ_TYPE_SCENERY) of model slot `model` at (x, y, z). MSLOT_COLLAPSING_HUT also
 * gets its breaking piece (MSLOT_COLLAPSING_HUT_PIECE) and breaks when the player comes near (CollapsingHut_Update). */
Object *CollapsingHut_Create(s32 x, s32 y, s32 z, s32 model) {
    Object *obj = ModelActor_Create(model, x, y, z);
    Object *piece;
    f32 fx, fy, fz;

    obj->priority = 2;
    fx = x;
    fy = y;
    fz = z;
    obj->alpha = 255;
    obj->worldPos[0] = fx;
    obj->worldPos[1] = fy;
    obj->worldPos[2] = fz;
    obj->floorY = fy;
    obj->vars.breakOnApproach.started = 0;
    obj->unk_28 = 0;
    obj->update = Obj_NoOp;
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 1, 0, 1, 0);
    obj->type = OBJ_TYPE_SCENERY;
    obj->scale[0] = 1.0f;
    obj->scale[1] = 1.0f;
    obj->scale[2] = 1.0f;
    if (model == MSLOT_COLLAPSING_HUT) {
        ModelActor_SetAnim(obj, ANIM_UNK_2, 0x100);
        obj->update = CollapsingHut_Update;
        ModelSlot_LoadWithGeom(MSLOT_COLLAPSING_HUT_PIECE, MODEL_UNK_1249, 0, 0, 0, 1);
        piece = Obj_CreateModel(MSLOT_COLLAPSING_HUT_PIECE);
        piece->draw = Obj_NoOp;
        piece->update = Obj_NoOp;
        piece->vars.prop.cullRange = gDefaultDrawRange;
        piece->renderState = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
        piece->type = OBJ_TYPE_UNK_3;
        piece->collision = 0;
        piece->worldPos[0] = fx;
        piece->worldPos[1] = fy;
        piece->worldPos[2] = fz;
        obj->vars.breakOnApproach.piece = piece;
    }
    return obj;
}

/* Per-frame function of MSLOT_COLLAPSING_HUT (CollapsingHut_Create): when the player comes within range it
 * plays its animation once with sound SFX0_UNK_57; at the end it is replaced by its `piece`,
 * which fades out (Obj_StartFadeOut). */
void CollapsingHut_Update(Object *obj) {
    Object *piece;
    s32 done;

    if (obj->vars.breakOnApproach.started == 1) {
        done = ModelActor_AnimOnce(obj);
        if (done == 1) {
            piece = obj->vars.breakOnApproach.piece;
            piece->draw = (void (*)(Object *))Obj_DrawModelProp;
            piece->collision = done;
            piece->rotX = obj->rotX;
            piece->rotY = obj->rotY;
            piece->rotZ = obj->rotZ;
            piece->alpha = 255;
            Obj_StartFadeOut(piece, 10, 6);
            obj->draw = Obj_NoOp;
            obj->destroy(obj);
        }
    } else if (obj->vars.breakOnApproach.range >= Obj_Distance(gPlayer, obj, 0, 1)) {
        Audio_PlaySfxAt(SFX0_UNK_57, 0, 5000.0f, obj->worldPos, 0);
        obj->vars.breakOnApproach.started = 1;
        done = ModelActor_AnimOnce(obj);
    }
}

/* Fade-out (set by Obj_StartFadeOut): waits fadeDelay frames, then lowers the alpha by fadeStep
 * per frame and destroys the object at 0. */
void Obj_FadeOutUpdate(Object *obj) {
    if (obj->vars.fade.fadeDelay == 1) {
        obj->alpha -= obj->vars.fade.fadeStep;
        if (obj->alpha <= 0) {
            obj->alpha = 0;
            obj->destroy(obj);
        }
    } else {
        obj->vars.fade.fadeDelay--;
        if (obj->vars.fade.fadeDelay <= 0) {
            obj->collision = 0;
            obj->priority = 7;
            obj->alpha -= obj->vars.fade.fadeStep;
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                obj->destroy(obj);
                return;
            }
            obj->vars.fade.fadeDelay = 1;
        }
    }
}

/* Makes an object fade out by `step` per frame after `delay` frames (Obj_FadeOutUpdate). */
void Obj_StartFadeOut(Object *obj, s32 delay, s32 step) {
    obj->vars.fade.fadeStep = step;
    obj->vars.fade.fadeDelay = delay;
    obj->update = Obj_FadeOutUpdate;
}

/* Per-frame function of the item shown on pickup (PickupItem_Create): stays 250 units in front of
 * the camera, spinning; after showTimer frames (at once while gDialogActive is clear) it fades out
 * and, for MSLOT_PICKUP_ITEM, destroys itself. */
void PickupItem_Update(Object *obj) {
    s32 pitch = (gCamera->rotX + 0x260) & 0xFFFF;
    s32 yaw = (gCamera->rotY - 0x930) & 0xFFFF;

    obj->worldPos[0] = gCamera->worldPos[0] + MulSin(MulCos(250, pitch), yaw);
    obj->worldPos[1] = gCamera->worldPos[1] + MulSin(250, pitch);
    obj->worldPos[2] = gCamera->worldPos[2] + MulCos(MulCos(250, pitch), yaw);
    if (gDialogActive == 0) {
        obj->vars.pickupItem.showTimer = 0;
    }
    if (obj->vars.pickupItem.showTimer == 0 || --obj->vars.pickupItem.showTimer == 0) {
        if (obj->alpha < 6) {
            obj->draw = Obj_NoOp;
            obj->alpha--;
        } else {
            obj->alpha -= 10;
        }
        if (obj->alpha <= 0) {
            obj->update = Obj_NoOp;
            obj->alpha = 0;
            if (obj->vid == MSLOT_PICKUP_ITEM) {
                obj->destroy(obj);
            }
            return;
        }
    }
    obj->rotY = (obj->rotY + 0x300) & 0xFFFF;
    obj->rotX = gCamera->rotX;
    obj->rotZ = gCamera->rotZ;
}

/* Shows the model of `item` in front of the camera when it is picked up (PickupItem_Create); the
 * item model is loaded into MSLOT_PICKUP_ITEM, some items use a fixed model slot. */
void Item_ShowPickup(s32 item) {
    u32 renderState = 0;
    s32 slot = MSLOT_PICKUP_ITEM;
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(4);
    switch (item) {
        case 3:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1313, 0, 0);
            break;
        case 4:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1316, 0, 0);
            break;
        case 5:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1394, 0, 0);
            break;
        case 6:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1426, 0, 0);
            break;
        case 7:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1441, 0, 0);
            break;
        case 12:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_MEDALLION_ATHENA, 0, 0);
            break;
        case 13:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_MEDALLION_PERSEPHONE, 0, 0);
            break;
        case 14:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_MEDALLION_ARTEMIS, 0, 0);
            break;
        case 15:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_MEDALLION_DEMETER, 0, 0);
            break;
        case 16:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_MEDALLION_APOLLO, 0, 0);
            break;
        case 17:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_MEDALLION_ZEUS, 0, 0);
            break;
        case 18:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1353, 0, 0);
            break;
        case 19:
        case 20:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1364, 0, 0);
            break;
        case 56:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1421, 0, 0);
            break;
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 31:
        case 57:
        case 65:
        case 66:
        case 67:
        case 69:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1367, 0, 0);
            break;
        case 28:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1317, 0, 0);
            break;
        case 29:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1310, 0, 0);
            break;
        case 30:
        case 68:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1356, 0, 0);
            break;
        case 32:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1438, 0, 0);
            break;
        case 33:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1425, 0, 0);
            break;
        case 34:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1320, 0, 0);
            break;
        case 35:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1370, 0, 0);
            break;
        case 36:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1401, 0, 0);
            break;
        case 37:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1402, 0, 0);
            break;
        case 38:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1403, 0, 0);
            break;
        case 39:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1404, 0, 0);
            break;
        case 40:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1405, 0, 0);
            break;
        case 41:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1406, 0, 0);
            break;
        case 50:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1432, 0, 0);
            break;
        case 49:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1435, 0, 0);
            break;
        case 52:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1444, 0, 0);
            break;
        case 51:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1447, 0, 0);
            break;
        case 46:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1424, 0, 0);
            break;
        case 47:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1424, 0, 0);
            break;
        case 48:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1397, 0, 0);
            break;
        case 59:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = MSLOT_EARTH_POTION;
            break;
        case 60:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = MSLOT_FIRE_POTION;
            break;
        case 61:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = MSLOT_LIGHTNING_POTION;
            break;
        case 62:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = MSLOT_ICE_POTION;
            break;
        case 42:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1307, 0, 0);
            break;
        case 43:
            renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1383, 0, 0);
            break;
        case 44:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1391, 0, 0);
            break;
        case 45:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1388, 0, 0);
            break;
        case 71:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1342, 0, 0);
            break;
        case 72:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1333, 0, 0);
            break;
        case 73:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1336, 0, 0);
            break;
        case 74:
            Resource_LoadModelMode0(MSLOT_PICKUP_ITEM, MODEL_UNK_1339, 0, 0);
            break;
        default:
            SetAllocTag(tag);
            return;
    }
    obj = PickupItem_Create(slot);
    if (renderState != 0) {
        obj->renderState = renderState;
    }
    if (sPickupItem != NULL) {
        sPickupItem->vars.pickupItem.showTimer = 0;
    }
    sPickupItem = obj;
    SetAllocTag(tag);
}

/* Destroy function of the item shown on pickup: frees it and the model resources (tag 4). */
void PickupItem_Destroy(Object *obj) {
    if (obj == sPickupItem) {
        sPickupItem = NULL;
    }
    Obj_Free(obj);
    Resource_FreeTag(4);
    DelayLoop();
}

/* Creates the item shown on pickup (type 8) from model slot `slot`, in front of the camera. */
Object *PickupItem_Create(s32 slot) {
    Object *obj = Obj_CreateModel(slot);
    s32 pitch;
    s32 yaw;

    obj->destroy = PickupItem_Destroy;
    obj->priority = 8;
    obj->update = PickupItem_Update;
    obj->draw = (void (*)(Object *))Obj_DrawModel;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->alpha = 255;
    obj->type = OBJ_TYPE_UNK_8;
    obj->vars.pickupItem.showTimer = 240;
    obj->rotY = gCamera->rotY;
    obj->rotX = gCamera->rotX;
    obj->rotZ = gCamera->rotZ;
    pitch = (gCamera->rotX + 0x260) & 0xFFFF;
    yaw = (gCamera->rotY - 0x930) & 0xFFFF;
    obj->worldPos[0] = gCamera->worldPos[0] + MulSin(MulCos(250, pitch), yaw);
    obj->worldPos[1] = gCamera->worldPos[1] + MulSin(250, pitch);
    obj->worldPos[2] = gCamera->worldPos[2] + MulCos(MulCos(250, pitch), yaw);
    return obj;
}

/* Areas AREA_ROOM1..AREA_ROOM25: entering or leaving one fades through black and saves or
 * restores the camera. */
#define AREA_IS_INSIDE(area) (IN_RANGE(area, AREA_ROOM1, AREA_ROOM20 + 1) || IN_RANGE(area, AREA_ROOM21, AREA_ROOM25 + 1))
#define AREA_CROSSES_INSIDE(a, b)                                       \
    (IN_RANGE(a, AREA_ROOM1, AREA_ROOM20 + 1) || IN_RANGE(b, AREA_ROOM1, AREA_ROOM20 + 1) ||              \
     IN_RANGE(a, AREA_ROOM21, AREA_ROOM25 + 1) || IN_RANGE(b, AREA_ROOM21, AREA_ROOM25 + 1))

/* Per-frame function of a warp (MOJO_KIND_WARP, "WARP"/"CUBE"; `area`: area it leads to,
 * `warpInId`: warp-in point id, `fadePlayer` == 1: the player fades out first). By `state`: 0 waits
 * for the player within `range`; 1 starts the fade; 2 waits for it (fade state sWarpFadeState); 3
 * changes the area if needed, puts the player at the warp-in point sWarpInPointId with its path and
 * camera. */
void Warp_Update(Object *obj) {
    Object *point = NULL;
    s32 wasInside = FALSE;
    s32 i;
    Object *cam;

    switch (obj->vars.warp.state) {
        case 0:
            if (gPlayer->vars.player.groundState == 0 && obj->vars.warp.range >= Obj_Distance(gPlayer, obj, 1, 1)) {
                sWarpInPointId = obj->vars.warp.warpInId;
                Player_TakeControl(gPlayer);
                if (gCurrentArea == obj->vars.warp.area) {
                    Audio_PlaySfxAt(SFX0_UNK_99, 0, 5000.0f, gPlayer->worldPos, 0);
                }
                gWarpActive = 1;
                obj->vars.warp.state = 1;
            }
            break;
        case 1:
            if (obj->vars.warp.fadePlayer == 1) {
                if (gPlayer->alpha >= 0) {
                    gPlayer->priority = 8;
                    gPlayer->alpha -= 16;
                    if (gPlayer->alpha <= 0) {
                        gPlayer->alpha = 0;
                        if (gCurrentArea != obj->vars.warp.area) {
                            if (AREA_CROSSES_INSIDE(obj->vars.warp.area, gCurrentArea)) {
                                sWarpFadeState = 7;
                                Fade_Start(1, 2);
                                obj->vars.warp.state = 2;
                            } else {
                                sWarpFadeState = 2;
                                Fade_Start(1, 0);
                                obj->vars.warp.state = 2;
                            }
                        } else {
                            obj->vars.warp.state = 3;
                        }
                    }
                }
            } else {
                if (gCurrentArea != obj->vars.warp.area) {
                    if (AREA_CROSSES_INSIDE(obj->vars.warp.area, gCurrentArea)) {
                        sWarpFadeState = 7;
                        Fade_Start(1, 2);
                        obj->vars.warp.state = 2;
                    } else {
                        sWarpFadeState = 2;
                        Fade_Start(1, 0);
                        obj->vars.warp.state = 2;
                    }
                } else {
                    obj->vars.warp.state = 3;
                }
            }
            break;
        case 2:
            if (gFadeState == sWarpFadeState) {
                obj->vars.warp.state = 3;
                if (AREA_IS_INSIDE(obj->vars.warp.area)) {
                    gCamera->type = OBJ_TYPE_CAMERA;
                    Camera_Save();
                }
            }
            break;
        case 3:
            if (AREA_IS_INSIDE(gCurrentArea)) {
                wasInside = TRUE;
            }
            if (gCurrentArea != obj->vars.warp.area) {
                Area_SelectPlayerType(obj->vars.warp.area, gPlayer->vid);
                if (sWarpFadeState == 7) {
                    Area_Enter(obj->vars.warp.area, 0);
                    Fade_Start(0, 2);
                } else {
                    Area_Enter(obj->vars.warp.area, 0);
                    Fade_Start(0, 0);
                }
            }
            gPlayer->alpha = 255;
            gPlayer->priority = 2;
            for (i = 0; i < gWarpInCount; i++) {
                point = gWarpInPoints[i];
                if (point->vars.warpInPoint.id == sWarpInPointId) {
                    gPlayer->worldPos[0] = point->worldPos[0];
                    gPlayer->worldPos[1] = point->worldPos[1];
                    gPlayer->worldPos[2] = point->worldPos[2];
                    gPlayer->floorY = point->worldPos[1];
                    gPlayer->rotY = point->rotY;
                    if (point->vars.warpInPoint.path > 0) {
                        switch (gPlayer->vid) {
                            case 1:
                            case 2:
                                gPlayer->vars.hercules.move.walk.point = 0;
                                gPlayer->vars.hercules.move.walk.path = point->vars.warpInPoint.path - 1;
                                gPlayer->update = Hercules_WalkPath;
                                break;
                            case 3:
                            case 4:
                                gPlayer->vars.iolaus.pathPoint = 0;
                                gPlayer->vars.iolaus.move.path = point->vars.warpInPoint.path - 1;
                                gPlayer->update = Iolaus_WalkPath;
                                break;
                            case 5:
                                gPlayer->vars.serena.pathPoint = 0;
                                gPlayer->vars.serena.path = point->vars.warpInPoint.path - 1;
                                gPlayer->update = Serena_WalkPath;
                                break;
                        }
                    }
                    break;
                }
            }
            if (point != NULL) {
                gSectorCamera = NULL;
                for (i = 0; i < gGenObjCameraCount; i++) {
                    cam = gGenObjCameras[i];
                    if (point->vars.warpInPoint.id == cam->vars.genObjCamera.id) {
                        switch (cam->vars.genObjCamera.kind) {
                            case 0:
                                Camera_SetMode(gCamera, 12, 0);
                                break;
                            case 1:
                                gSectorCamera = cam;
                                gSectorCameraTarget = gPlayer;
                                gCamera->vars.camera.target = gPlayer;
                                gCamera->vars.camera.eye = cam;
                                gCamera->vars.camera.aimY = 0;
                                Camera_SetMode(gCamera, 10, 0);
                                break;
                        }
                        break;
                    }
                }
            }
            if (gSectorCamera == NULL) {
                if (wasInside || gCameraRestorePending != 0) {
                    gCameraRestorePending = 0;
                    Camera_Restore();
                    if (gCurrentArea == AREA_OLYMPUS) {
                        gCamera->vars.camera.target = gPlayer;
                    }
                } else {
                    gCamera->unk_28 = -1;
                    Camera_SetMode(gCamera, 2, 1);
                }
            } else {
                gCameraSnap = 0;
            }
            gWarpActive = 0;
            obj->vars.warp.state = 0;
            Player_GiveControl(gPlayer);
            break;
    }
}

/* Gives the player back its normal per-frame function (unless it walks a path), outside demos
 * and while alive. */
void Player_GiveControl(Object *obj) {
    if (gDemoPlaying == 0 && gPlayer->health > 0) {
        switch (obj->vid) {
            case 1:
            case 2:
                if (obj->update != Hercules_WalkPath) {
                    obj->update = Hercules_Update;
                }
                break;
            case 3:
            case 4:
                if (obj->update != Iolaus_WalkPath) {
                    obj->update = Iolaus_Update;
                }
                break;
            case 5:
                if (obj->update != Serena_WalkPath) {
                    obj->update = Serena_Update;
                }
                break;
        }
    }
}

/* Takes control from the player: clears its groundState (kept at -1, and at -2 in AREA_PORTICUS) and
 * sets the idle per-frame function of its type. */
void Player_TakeControl(Object *obj) {
    if (obj->vars.player.groundState != -1 && (obj->vars.player.groundState != -2 || gCurrentArea != AREA_PORTICUS)) {
        obj->vars.player.groundState = 0;
    }
    switch (obj->vid) {
        case 1:
        case 2:
            obj->update = Hercules_LockedUpdate;
            break;
        case 3:
        case 4:
            obj->update = Iolaus_LockedUpdate;
            break;
        case 5:
            obj->update = Serena_LockedUpdate;
            break;
        default:
            obj->update = Obj_NoOp;
            break;
    }
}

/* Update of an object playing a one-shot animation on the object `host` (copying its position
 * and rotation): at the end it fades out by 10 per frame, then destroys both. */
void BreakAnim_Update(Object *obj) {
    Object *host = NULL;

    if (obj->vars.breakAnim.host != NULL) {
        host = obj->vars.breakAnim.host;
        obj->worldPos[0] = host->worldPos[0];
        obj->worldPos[1] = host->worldPos[1];
        obj->worldPos[2] = host->worldPos[2];
        obj->rotY = host->rotY;
        obj->rotZ = host->rotZ;
        obj->rotX = host->rotX;
    }
    obj->priority = 2;
    if (ModelActor_AnimOnce(obj) == 1) {
        obj->collision = 0;
        if (host != NULL) {
            obj->collision = 0;
        }
        obj->priority = 7;
        if (obj->alpha == 255) {
            Obj_DropItem(host);
        }
        obj->alpha -= 10;
        if (obj->alpha <= 0) {
            obj->alpha = 0;
            obj->draw = Obj_NoOp;
            obj->update = Obj_NoOp;
            obj->vars.breakAnim.host = NULL;
            gThrownObject = 0;
            if (host != NULL) {
                host->destroy(host);
                ModelActor_RewindAnim(obj);
            } else {
                obj->destroy(obj);
            }
        }
    }
}

/* Per-frame function of a chest (MOJO_KIND_CHEST_0/_1, ")CHEST"): plays ANIM_CHEST_OPEN or _CLOSE once
 * when gDialogVars.chestOpen / chestClose name this chest (number). */
void Chest_Update(Object *obj) {
    if (obj->anim == ANIM_CHEST_OPEN || obj->anim == ANIM_CHEST_CLOSE) {
        ModelActor_AnimOnce(obj);
    }
    if (gDialogVars.chestOpen == obj->vars.chest.number) {
        ModelActor_SetAnim(obj, ANIM_CHEST_OPEN, 0x100);
        gDialogVars.chestOpen = -1;
    } else if (gDialogVars.chestClose == obj->vars.chest.number) {
        ModelActor_SetAnim(obj, ANIM_CHEST_CLOSE, 0x100);
        gDialogVars.chestClose = -1;
    }
}

/* Builds the dialog names of an area: gNpcDialogNames[i] "DLROOM_<room>_<i>" in the inside areas
 * (rooms numbered from AREA_ROOM1), else "DLV<first 4 letters of the area name>_<i>", and
 * gChestDialogNames[i] "DLCHEST_<area name>_<i>", for i 0..15. */
void Area_MakeDialogNames(s32 area) {
    char prefix[16];
    s32 i;
    s32 n;

    for (i = 0; i < 16; i++) {
        if ((area >= AREA_ROOM1 && area <= AREA_ROOM20) || (area >= AREA_ROOM21 && area <= AREA_ROOM25)) {
            sprintf(gNpcDialogNames[i], "DLROOM_%d_%d", area - (AREA_ROOM1 - 1), i);
        } else {
            if ((u32)strlen(gLevelTable[area].name) < 5) {
                n = strlen(gLevelTable[area].name);
            } else {
                n = 4;
            }
            strncpy(prefix, strupr(gLevelTable[area].name), n);
            sprintf(gNpcDialogNames[i], "DLV%s_%d", prefix, i);
        }
    }
    for (i = 0; i < 16; i++) {
        sprintf(gChestDialogNames[i], "DLCHEST_%s_%d", strupr(gLevelTable[area].name), i);
    }
}

/* Crushes the player (sound SFX1_HERCULES_HURT + 0..2 at most every 8 frames, a hurt animation). */
#define CRUSH_PLAYER()                                                                         \
    if (gPlayer->cooldown == 0) {                                                             \
        Audio_PlaySfxAt(guRandom() % 3 + SFX1_HERCULES_HURT, 1, 4000.0f, gPlayer->worldPos, 0);             \
        gPlayer->cooldown = 8;                                                                \
    }                                                                                          \
    if (guRandom() & 1) {                                                                      \
        ModelActor_SetAnim(gPlayer, ANIM_HERCULES_STAGGER_1, 0x100);                                          \
    } else {                                                                                   \
        ModelActor_SetAnim(gPlayer, ANIM_HERCULES_STAGGER_2, 0x100);                                          \
    }                                                                                          \
    gPlayerInvulnTimer = 50;                                                                           \
    gPlayerInvulnBlink = 1;                                                                            \
    gPlayer->vars.player.actionState = 7

/* Per-frame function of a moving trap (MOJO_KIND_MOVING_TRAP: "LBBLADE", "LBSLAB", "LBSPIK") along `axis`,
 * `distance` units from its start (startX..startZ) at speed `speedOut` out and `speedBack` back,
 * waiting `waitStart` / `waitFar` ticks at the ends (by `state`; first start after `startDelay`;
 * moves only in the player's `sector`). It carries the player standing on it, pushes the player out
 * of its box, and with damage > 0 crushes the player on its leading side (`crushSides`) for
 * `damage`. sound is its sound emitter. */
void MovingTrap_Update(Object *obj) {
    f32 *pos;
    f32 *vel;
    s32 start;
    s32 carries = FALSE;
    s32 crushes = FALSE;
    s32 snap = 0;
    s32 contact = obj->vars.movingTrap.carrySides;
    s32 side = obj->vars.movingTrap.crushSides;
    s32 prev;
    s32 delay;
    f32 x, y, z;

    switch (obj->vars.movingTrap.axis) {
        case 0:
            vel = &obj->vel[0];
            start = obj->vars.movingTrap.startX;
            pos = &obj->worldPos[0];
            break;
        case 1:
            vel = &obj->vel[1];
            start = obj->vars.movingTrap.startY;
            pos = &obj->worldPos[1];
            break;
        case 2:
            vel = &obj->vel[2];
            pos = &obj->worldPos[2];
            start = obj->vars.movingTrap.startZ;
            break;
    }
    switch (obj->vars.movingTrap.state) {
        case 0:
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
            obj->sound->worldPos[0] = obj->worldPos[0];
            obj->sound->worldPos[1] = obj->worldPos[1];
            obj->sound->worldPos[2] = obj->worldPos[2];
            delay = obj->vars.movingTrap.startDelay;
            obj->vars.movingTrap.waitTicks = 0;
            obj->collision = 1;
            obj->vars.movingTrap.startX = obj->worldPos[0];
            obj->vars.movingTrap.startY = obj->worldPos[1];
            obj->vars.movingTrap.startZ = obj->worldPos[2];
            obj->vars.movingTrap.waitFar = obj->vars.movingTrap.waitFar / 15.0f * 100.0f;
            obj->vars.movingTrap.waitStart = obj->vars.movingTrap.waitStart / 15.0f * 100.0f;
            if (delay > 0) {
                obj->vars.movingTrap.state = 1;
                obj->vars.movingTrap.startDelay = delay / 15.0f * 100.0f;
            } else {
                obj->vars.movingTrap.state = 2;
            }
            break;
        case 1:
            if (obj->vars.movingTrap.startDelay > 0) {
                obj->vars.movingTrap.startDelay -= gDeltaTicks;
            } else {
                obj->vars.movingTrap.state = 2;
            }
            break;
        case 2:
            if (obj->vars.movingTrap.damage > 0 && (side == 0 || side == -2 || side == -3)) {
                crushes = TRUE;
            }
            obj->vars.movingTrap.waitTicks += gDeltaTicks;
            if (obj->vars.movingTrap.waitTicks >= obj->vars.movingTrap.waitStart && (obj->vars.movingTrap.sector == gPlayer->vars.player.sector || obj->vars.movingTrap.sector == -1)) {
                obj->vars.movingTrap.state = 3;
                obj->vars.movingTrap.moved = 0;
                obj->sound->vars.soundEmitter.enabled = 1;
            }
            break;
        case 3:
            if (obj->vars.movingTrap.damage > 0 && (side == 0 || side == 1 || side == 2 || side == -2)) {
                crushes = TRUE;
            }
            if (contact == 0 || contact == 1) {
                carries = TRUE;
            }
            prev = *pos;
            *vel = obj->vars.movingTrap.speedOut * 10.0f;
            Obj_ApplyVelocity(obj);
            obj->vars.movingTrap.moved += ABS((s32)(prev - *pos));
            if (obj->vars.movingTrap.moved >= obj->vars.movingTrap.distance || obj->vars.movingTrap.distance - obj->vars.movingTrap.moved <= 2.0f * gPlayer->radius) {
                snap = 2;
                if (obj->vars.movingTrap.speedOut < 0) {
                    snap = 1;
                }
            }
            if (obj->vars.movingTrap.moved >= obj->vars.movingTrap.distance) {
                if (obj->vars.movingTrap.speedOut < 0) {
                    *pos = start - obj->vars.movingTrap.distance;
                } else {
                    *pos = start + obj->vars.movingTrap.distance;
                }
                obj->vars.movingTrap.state = 4;
                obj->vars.movingTrap.waitTicks = 0;
                obj->sound->vars.soundEmitter.enabled = 0;
            }
            obj->sound->worldPos[0] = obj->worldPos[0];
            obj->sound->worldPos[1] = obj->worldPos[1];
            obj->sound->worldPos[2] = obj->worldPos[2];
            break;
        case 4:
            if (obj->vars.movingTrap.damage > 0 && (side == 0 || side == -2 || side == -3)) {
                crushes = TRUE;
            }
            obj->vars.movingTrap.waitTicks += gDeltaTicks;
            if (obj->vars.movingTrap.waitTicks >= obj->vars.movingTrap.waitFar) {
                obj->vars.movingTrap.state = 5;
                obj->vars.movingTrap.moved = 0;
                obj->sound->vars.soundEmitter.enabled = 1;
            }
            break;
        case 5:
            if (obj->vars.movingTrap.damage > 0 && (side == 0 || side == 1 || side == 3 || side == -3)) {
                crushes = TRUE;
            }
            if (contact == 0 || contact == 2) {
                carries = TRUE;
            }
            prev = *pos;
            *vel = obj->vars.movingTrap.speedBack * 10.0f;
            Obj_ApplyVelocity(obj);
            obj->vars.movingTrap.moved += ABS((s32)(prev - *pos));
            if (obj->vars.movingTrap.moved >= obj->vars.movingTrap.distance || obj->vars.movingTrap.distance - obj->vars.movingTrap.moved <= 2.0f * gPlayer->radius) {
                snap = 4;
                if (obj->vars.movingTrap.speedBack < 0) {
                    snap = 3;
                }
            }
            if (obj->vars.movingTrap.moved >= obj->vars.movingTrap.distance) {
                *pos = start;
                obj->vars.movingTrap.state = 2;
                obj->vars.movingTrap.waitTicks = 0;
                obj->sound->vars.soundEmitter.enabled = 0;
            }
            obj->sound->worldPos[0] = obj->worldPos[0];
            obj->sound->worldPos[1] = obj->worldPos[1];
            obj->sound->worldPos[2] = obj->worldPos[2];
            break;
    }
    if (*vel != 0.0f) {
        x = gPlayer->worldPos[0];
        y = gPlayer->worldPos[1];
        z = gPlayer->worldPos[2];
        Obj_RestorePosKeepRot(gPlayer);
        if (Obj_PushOutOfBox(gPlayer, obj)) {
            if (crushes && gPlayerInvulnTimer == 0 && !Obj_TakeDamage(NULL, gPlayer, obj->vars.movingTrap.damage)) {
                CRUSH_PLAYER();
            }
            switch (snap) {
                case 1:
                    *pos = (start - obj->vars.movingTrap.distance) + 2.0f * gPlayer->radius;
                    break;
                case 2:
                    *pos = (start + obj->vars.movingTrap.distance) - 2.0f * gPlayer->radius;
                    break;
                case 3:
                    *pos = start + 2.0f * gPlayer->radius;
                    break;
                case 4:
                    *pos = start - 2.0f * gPlayer->radius;
                    break;
            }
            if (carries) {
                switch (obj->vars.movingTrap.axis) {
                    case 0:
                        gPlayer->worldPos[0] += *vel * gDeltaTicks / 100.0f;
                        break;
                    case 1:
                        gPlayer->worldPos[1] += *vel * gDeltaTicks / 100.0f;
                        break;
                    case 2:
                        gPlayer->worldPos[2] += *vel * gDeltaTicks / 100.0f;
                        break;
                }
            }
        }
        gPlayer->worldPos[0] = x;
        gPlayer->worldPos[1] = y;
        gPlayer->worldPos[2] = z;
    }
    if (gHerculesWallObject == (s32)obj && crushes && gPlayerInvulnTimer == 0 && !Obj_TakeDamage(NULL, gPlayer, obj->vars.movingTrap.damage)) {
        CRUSH_PLAYER();
    }
    if (gPlayer->health <= 0) {
        obj->update = Obj_NoOp;
    }
}

/* Leaves the current area: frees its resources and those of the players and effects. */
void Area_Leave(void) {
    gChasmRestart = 1;
    gIconTable[ICON_HUD_ITEM] = 0;
    func_8001B010();
    Level_DestroyObjects(gCurrentArea);
    DelayLoop();
    Resource_FreeTag(gCurrentArea + 17);
    gBreakableActors[0]->nodeMtx = NULL;
    gBreakableActors[1]->nodeMtx = NULL;
    gBreakableActors[2]->nodeMtx = NULL;
    gBreakableActors[3]->nodeMtx = NULL;
    gBreakableActors[4]->nodeMtx = NULL;
    gBreakableActors[5]->nodeMtx = NULL;
    gBreakableActors[6]->nodeMtx = NULL;
    gBreakableActors[7]->nodeMtx = NULL;
    gBreakableActors[8]->nodeMtx = NULL;
    gBreakableActors[9]->nodeMtx = NULL;
    gBreakableActors[10]->nodeMtx = NULL;
    Resource_FreeTag(4);
    Resource_FreeTag(9);
    Resource_FreeTag(7);
    Resource_FreeTag(5);
    Resource_FreeTag(10);
    Resource_FreeTag(8);
    Resource_FreeTag(6);
    Resource_FreeTag(1);
    Resource_FreeTag(14);
    Resource_FreeTag(15);
}

/* Moves the HUD (type 9) to the last draw pass and stops the object of type 6. */
void func_8000F208(void) {
    Object *obj;

    obj = Obj_FindType(9, NULL);
    if (obj != NULL) {
        obj->priority = 15;
    }
    obj = Obj_FindType(6, NULL);
    if (obj != NULL) {
        obj->update = Obj_NoOp;
        obj->draw = Obj_NoOp;
    }
}

/* Resets the per-area state before a level is loaded. */
void Area_ResetState(void) {
    s32 i;

    gGameOver = 0;
    gFallTimer = 0;
    gGenObjCameraCount = 0;
    gSectorCamera = NULL;
    gWarpInCount = 0;
    gCameraSnap = 1;
    gThrownObject = 0;
    gDialogVars.unk_70 = -1;
    gCameraFov = 45.0f;
    memset((char *)gDialogVars.areaVars, 0, sizeof(gDialogVars.areaVars));
    gDialogVars.chestOpen = -1;
    gDialogVars.chestClose = -1;
    gDialogVars.rocksThrown = 0;
    gDialogVars.cameraCut = -1;
    gDialogVars.cameraRestore = 0;
    gIconTable[ICON_GAME_OVER] = 0;
    gIconTable[ICON_GAME_OVER + 1] = 0;
    gWadeRipple = 0;
    gHitEffect = 0;
    gDeltaTicks = 0;
    D_80145EEC = 0;
    gNoAttackerFrames = 0;
    gTriggerCount = 0;
    gShadowCount = 0;
    gSwitchObjectCount = 0;
    gMnemAnimsLoaded = 0;
    gWarriorBaseAnimsLoaded = 0;
    D_800BD2EC = 0;
    gWolfAnimsLoaded = 0;
    gWarriorAnimSet1Loaded = 0;
    gWarriorAnimSet2Loaded = 0;
    memset((char *)gTriggers, 0, sizeof(gTriggers));
    memset((char *)D_800BDA98, 0, 40);
    gSectorMax = 0;
    memset((char *)gSectors, 0, 32 * sizeof(Sector));
    Story_ClearObjects();
    for (i = 7; i >= 0; i--) {
        gSpawnGroupKills[i] = 0;
    }
    gLevelLowestY = -1500;
}

/* Per-frame function of a target in the Mnemosyne fight (MOJO_KIND_MNEM_TARGET, "MNTARGT1-6"; `number`:
 * its number): when broken it advances gDialogVars.mnemStep (at steps 9, 12, 15 and 18 the boss is
 * hurt) and falls with a random spin, bouncing on the floor at -900; it is the aim target
 * gMnemAimTarget while the fight is at its step. */
void MnemTarget_Update(Object *obj) {
    s32 falling = FALSE;
    s32 spin;
    f32 bounce;

    obj->dist = Vec3_Distance(obj->worldPos, gPlayer->worldPos);
    if (obj->vars.mnemTarget.lastHealth != obj->health && obj->health <= 0) {
        gDialogVars.mnemStep++;
        switch (gDialogVars.mnemStep) {
            case 9:
            case 12:
            case 15:
            case 18:
                if (!Obj_TakeDamage(gPlayer, gBoss, gBoss->maxHealth / 4 + 4)) {
                    Mnem_Hurt(gBoss);
                }
                falling = TRUE;
                break;
            default:
                falling = TRUE;
                break;
        }
    }
    obj->vars.mnemTarget.lastHealth = obj->health;
    switch (gDialogVars.mnemStep) {
        case 7:
            if (obj->vars.mnemTarget.number == 1) {
                gMnemAimTarget = obj;
            }
            break;
        case 8:
            if (obj->vars.mnemTarget.number == 2) {
                gMnemAimTarget = obj;
            }
            break;
        case 10:
            if (obj->vars.mnemTarget.number == 3) {
                gMnemAimTarget = obj;
            }
            break;
        case 11:
            if (obj->vars.mnemTarget.number == 4) {
                gMnemAimTarget = obj;
            }
            break;
        case 13:
            if (obj->vars.mnemTarget.number == 5) {
                gMnemAimTarget = obj;
            }
            break;
        case 14:
            if (obj->vars.mnemTarget.number == 6) {
                gMnemAimTarget = obj;
            }
            break;
        case 16:
            if (obj->vars.mnemTarget.number == 7) {
                gMnemAimTarget = obj;
            }
            break;
        case 17:
            if (obj->vars.mnemTarget.number == 8) {
                gMnemAimTarget = obj;
            }
            break;
        case 19:
            gDialogVars.mnemStep = 20;
            gMnemAimTarget = NULL;
            break;
    }
    switch (obj->vars.mnemTarget.state) {
        case 0:
            if (falling) {
                obj->vars.mnemTarget.state = 1;
                obj->vars.mnemTarget.spinX = RandRange(-0x400, 0x400);
                obj->vars.mnemTarget.spinY = obj->vars.mnemTarget.spinX >> 1;
                obj->accel[1] = -1500.0f;
            }
            break;
        case 1:
            Obj_ApplyAccel(obj);
            Obj_ApplyVelocity(obj);
            obj->rotX += obj->vars.mnemTarget.spinX;
            obj->rotY += obj->vars.mnemTarget.spinY;
            if (obj->worldPos[1] <= -900.0f) {
                bounce = -(obj->vel[1] / 2.0f);
                obj->worldPos[1] = -899.0f;
                obj->vel[1] = bounce;
                if (bounce < 50.0f) {
                    obj->update = MnemTarget_FallenUpdate;
                    obj->accel[1] = obj->vel[1] = 0.0f;
                }
                spin = obj->vel[1] * 5.0f;
                if (spin > 0) {
                    obj->vars.mnemTarget.spinX = RandRange(-spin, spin);
                    obj->vars.mnemTarget.spinY = obj->vars.mnemTarget.spinX >> 2;
                } else {
                    obj->vars.mnemTarget.spinX = 0;
                    obj->vars.mnemTarget.spinY = 0;
                }
            }
            break;
    }
}

/* Per-frame function of a fallen target: hidden while the player is within 1000. */
void MnemTarget_FallenUpdate(Object *obj) {
    if (Vec3_Distance(obj->worldPos, gPlayer->worldPos) < 1000.0f) {
        obj->alpha = 0;
    } else {
        obj->alpha = 255;
    }
}

/* Per-frame function of a spout in the Mnemosyne fight (MOJO_KIND_MNEM_SPOUT, "MNSPOUT1-4"; `number`:
 * its number): fires at the boss when gDialogVars.mnemStep reaches 9, 12, 15 or 18 (spouts 1-4),
 * then after 80 frames advances the fight and lets the boss resume. */
void MnemSpout_Update(Object *obj) {
    Object *shot;

    obj->dist = Vec3_Distance(obj->worldPos, gPlayer->worldPos);
    switch (gDialogVars.mnemStep) {
        case 9:
            if (obj->vars.mnemSpout.number == 1 && obj->vars.mnemSpout.state == 0) {
                obj->vars.mnemSpout.state = 1;
            }
            break;
        case 12:
            if (obj->vars.mnemSpout.number == 2 && obj->vars.mnemSpout.state == 0) {
                obj->vars.mnemSpout.state = 1;
            }
            break;
        case 15:
            if (obj->vars.mnemSpout.number == 3 && obj->vars.mnemSpout.state == 0) {
                obj->vars.mnemSpout.state = 1;
            }
            break;
        case 18:
            if (obj->vars.mnemSpout.number == 4 && obj->vars.mnemSpout.state == 0) {
                obj->vars.mnemSpout.state = 1;
            }
            break;
    }
    switch (obj->vars.mnemSpout.state) {
        case 0:
            break;
        case 1:
            obj->vars.mnemSpout.shot = ParticleGen_Create(8, 0, 0, 150, 3, 0, obj, gBoss, 3500, 50, 1000, NULL, 30);
            Audio_PlaySfxAt(SFX2_UNK_14, 2, 7000.0f, obj->worldPos, 0);
            obj->vars.mnemSpout.state = 2;
            break;
        case 2:
            shot = obj->vars.mnemSpout.shot;
            if (gFrameCount - shot->vars.pgen.startFrame > 80) {
                shot->vars.pgen.state = 3;
                gDialogVars.mnemStep++;
                gBoss->update = Mnem_Resume;
                obj->update = Obj_NoOp;
            }
            break;
    }
}

/* Per-frame function of a door of the Mnemosyne arena (MOJO_KIND_MNEM_DOOR, "MNDOOR1-4"; `number`: 1-4,
 * sound: its sound emitter): once gDialogVars.mnemStep reaches 3 it waits 30 frames, then (door 1
 * starting the particle generator `effect`) slides outwards 2300 units, advancing the fight; once
 * mnemStep reaches 20 it snaps back to its end position with sound SFX2_UNK_92. */
void MnemDoor_Update(Object *obj) {
    f32 offset[3] = { -14.0f, -1263.0f, -23.0f };
    s32 state = obj->vars.mnemDoor.state;

    switch (state) {
        case 0:
            if (gDialogVars.mnemStep >= 3) {
                Audio_PlaySfxAt(SFX1_UNK_26, 1, 7000.0f, gBoss->worldPos, 0);
                state = 1;
                obj->vars.mnemDoor.counter = gFrameCount;
            }
            break;
        case 1:
            if (gDialogVars.mnemStep >= 20) {
                if (obj->vars.mnemDoor.number == 1) {
                    obj->vars.mnemDoor.effect = ParticleGen_Create(78, offset, 0, 150, 10, 2, (Object *)0x47E, NULL,
                                                     300, 200, 1000, (void *)8, 4);
                }
                state = 3;
            } else if (gFrameCount - obj->vars.mnemDoor.counter > 30) {
                if (obj->vars.mnemDoor.number == 1) {
                    obj->vars.mnemDoor.effect = ParticleGen_Create(78, offset, 0, 150, 10, 2, NULL, NULL, 300, 200,
                                                     1000, (void *)8, 4);
                }
                obj->vars.mnemDoor.counter = 0;
                state = 2;
            }
            break;
        case 2:
            obj->vars.mnemDoor.counter += 20;
            if (obj->vars.mnemDoor.counter > 2300) {
                state = 4;
                gDialogVars.mnemStep++;
            }
            if (obj->sound != NULL) {
                obj->sound->vars.soundEmitter.enabled = 1;
            }
            if (obj->vars.mnemDoor.number == 1) {
                obj->vars.mnemDoor.effect->vars.pgen.cfg.rise.spawnRadius += 10;
            }
            switch (obj->vars.mnemDoor.number) {
                case 1:
                    obj->worldPos[0] -= 20.0f;
                    break;
                case 2:
                    obj->worldPos[2] -= 20.0f;
                    break;
                case 3:
                    obj->worldPos[0] += 20.0f;
                    break;
                case 4:
                    obj->worldPos[2] += 20.0f;
                    break;
            }
            break;
        case 3:
            switch (obj->vars.mnemDoor.number) {
                case 1:
                    obj->worldPos[0] = -2300.0f;
                    break;
                case 2:
                    obj->worldPos[2] = 2300.0f;
                    break;
                case 3:
                    obj->worldPos[0] = 2300.0f;
                    break;
                case 4:
                    obj->worldPos[2] = -2300.0f;
                    break;
            }
            obj->update = Obj_NoOp;
            if (obj->sound != NULL) {
                obj->sound->vars.soundEmitter.enabled = 0;
                obj->sound->destroy(obj->sound);
            }
            Audio_PlaySfxAt(SFX2_UNK_92, 2, 7000.0f, obj->worldPos, 0);
            break;
    }
    obj->vars.mnemDoor.state = state;
}

/* Per-frame function of a water column in the Mnemosyne fight (MOJO_KIND_MNEM_WATER, "MNGWATR1-6";
 * `number`: 1-14): at fight steps 8, 9, 11, 12, 14, 15 and 17 the next two columns start in turn
 * (gDialogVars.mnemPillars counts the started ones), each growing to 26880 in x scale over 26 frames
 * with sound SFX2_UNK_21. */
void MnemWater_Update(Object *obj) {
    f32 maxScale;
    f32 growStep;

    switch (gDialogVars.mnemStep) {
        case 8:
            if (obj->vars.mnemWater.number == 1 && gDialogVars.mnemPillars == 0) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            } else if (obj->vars.mnemWater.number == 2 && gDialogVars.mnemPillars == 1) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 9:
            if (obj->vars.mnemWater.number == 3 && gDialogVars.mnemPillars == 2) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            } else if (obj->vars.mnemWater.number == 4 && gDialogVars.mnemPillars == 3) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 11:
            if (obj->vars.mnemWater.number == 5 && gDialogVars.mnemPillars == 4) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            } else if (obj->vars.mnemWater.number == 6 && gDialogVars.mnemPillars == 5) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 12:
            if (obj->vars.mnemWater.number == 7 && gDialogVars.mnemPillars == 6) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            } else if (obj->vars.mnemWater.number == 8 && gDialogVars.mnemPillars == 7) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 14:
            if (obj->vars.mnemWater.number == 9 && gDialogVars.mnemPillars == 8) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            } else if (obj->vars.mnemWater.number == 10 && gDialogVars.mnemPillars == 9) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 15:
            if (obj->vars.mnemWater.number == 11 && gDialogVars.mnemPillars == 10) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            } else if (obj->vars.mnemWater.number == 12 && gDialogVars.mnemPillars == 11) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 17:
            if (obj->vars.mnemWater.number == 13 && gDialogVars.mnemPillars == 12) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            } else if (obj->vars.mnemWater.number == 14 && gDialogVars.mnemPillars == 13) {
                Audio_PlaySfxAt(SFX2_UNK_21, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
    }
    if (obj->vars.mnemWater.growing == 1) {
        /* Final x scale and growth per frame of each column (the same for all). */
        switch (obj->vars.mnemWater.number) {
            case 1:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 2:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 3:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 4:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 5:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 6:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 7:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 8:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 9:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 10:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 11:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 12:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            case 13:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
            default:
                maxScale = 26880.0f;
                growStep = 1024.0f;
                break;
        }
        obj->scale[0] += growStep;
        if (obj->scale[0] > maxScale) {
            obj->vars.mnemWater.fullFrames++;
            if (obj->vars.mnemWater.fullFrames > 25) {
                obj->scale[0] = maxScale;
                gDialogVars.mnemPillars++;
                obj->update = Obj_NoOp;
            }
        }
    }
}

/* Subtracts `damage` from the health, down to 0. */
void Obj_SubtractHealth(Object *obj, s32 damage) {
    obj->health -= damage;
    if (obj->health < 0) {
        obj->health = 0;
    }
}

/* Stick quadrant (0..3 counterclockwise from angle 0) of a 16-bit stick angle, -1 outside. */
#define STICK_QUADRANT(q, angle)                    \
    if (IN_RANGE(angle, 0, 0x4000)) {               \
        q = 0;                                      \
    } else if (IN_RANGE(angle, 0x4000, 0x8000)) {   \
        q = 1;                                      \
    } else if (IN_RANGE(angle, 0x8000, 0xC000)) {   \
        q = 2;                                      \
    } else if (IN_RANGE(angle, 0xC000, 0x10000)) {  \
        q = 3;                                      \
    } else {                                        \
        q = -1;                                     \
    }

/* Per-frame function of a player sliding down a slope: until it reaches flat ground
 * (sSlideOnFlat) the slope pushes it (gravity minus 1.1 times its component along the floor
 * normal); then it plays its walk or run animation by stick strength until the stick leaves
 * the quadrant it held when the slide started (sSlideStickQuadrant) or is released, and gets its
 * normal per-frame function back. */
void Player_Slide(Object *obj) {
    s32 cancel = FALSE;
    s32 quadrant;
    s32 angle;
    s32 landed;
    s32 speed;
    f32 accel[3];
    f32 push[3];

    if (obj->update != Player_Slide) {
        obj->update = Player_Slide;
        sSlideStickAngle = iatan2(gContStickX[CONTROLLER_1], gContStickY[CONTROLLER_1]);
        sSlideStickMoved = 0;
        sSlideOnFlat = 0;
        sSlideStickStrength = obj->vars.player.stickSpeed;
        STICK_QUADRANT(sSlideStickQuadrant, sSlideStickAngle);
        return;
    }
    if (sSlideStickMoved == 0) {
        obj->vars.player.stickSpeed = isqrt(gContStickX[CONTROLLER_1] * gContStickX[CONTROLLER_1] + gContStickY[CONTROLLER_1] * gContStickY[CONTROLLER_1]);
        if (obj->vars.player.stickSpeed > 20) {
            angle = iatan2(gContStickX[CONTROLLER_1], gContStickY[CONTROLLER_1]);
            STICK_QUADRANT(quadrant, angle);
            if (quadrant != sSlideStickQuadrant) {
                sSlideStickMoved = 1;
            }
        } else {
            sSlideStickMoved = 1;
        }
    }
    Obj_SavePos(obj);
    if (sSlideOnFlat != 0) {
        switch (obj->vid) {
            case 1:
            case 2:
                Hercules_Jump(obj);
                if (cancel) {
                    obj->vel[0] = obj->vel[2] = 0.0f;
                    Obj_ApplyVelocityDt(obj);
                    obj->vars.player.actionState = 0;
                    obj->update = Hercules_Update;
                    return;
                }
                speed = obj->vars.player.stickSpeed;
                if (speed >= 6) {
                    if (speed > 60) {
                        ModelActor_SwitchAnim(obj, ANIM_HERCULES_SPRINT, speed * 4);
                    } else if (speed > 30) {
                        if (obj->lastAnim == ANIM_HERCULES_WALK || obj->lastAnim == ANIM_HERCULES_WADE) {
                            ModelActor_SwitchAnimBlend(obj, ANIM_HERCULES_RUN, speed * 8, 2, 1.0f);
                        } else {
                            ModelActor_SwitchAnim(obj, ANIM_HERCULES_RUN, speed * 8);
                        }
                    } else if (obj->lastAnim == ANIM_HERCULES_IDLE) {
                        if (obj->vars.player.groundState == -4) {
                            ModelActor_RestartAnim(obj, ANIM_HERCULES_WADE, speed * 13);
                        } else {
                            ModelActor_RestartAnim(obj, ANIM_HERCULES_WALK, speed * 13);
                        }
                    } else if (obj->vars.player.groundState == -4) {
                        ModelActor_SwitchAnim(obj, ANIM_HERCULES_WADE, speed * 13);
                    } else {
                        ModelActor_SwitchAnim(obj, ANIM_HERCULES_WALK, speed * 13);
                    }
                } else {
                    ModelActor_SwitchAnim(obj, ANIM_HERCULES_IDLE, 0x100);
                }
                ModelActor_AnimLoop(obj);
                if (sSlideStickMoved != 0 || cancel) {
                    obj->vars.player.actionState = 0;
                    obj->update = Hercules_Update;
                }
                break;
            case 3:
            case 4:
                Iolaus_Jump(obj);
                if (cancel) {
                    obj->vel[0] = obj->vel[2] = 0.0f;
                    Obj_ApplyVelocityDt(obj);
                    obj->vars.player.actionState = 0;
                    obj->update = Iolaus_Update;
                    return;
                }
                speed = obj->vars.player.stickSpeed;
                if (speed >= 6) {
                    if (speed > 60) {
                        ModelActor_SwitchAnim(obj, ANIM_IOLAUS_RUN, speed * 4);
                    } else if (speed > 25) {
                        if (obj->lastAnim == ANIM_IOLAUS_WALK) {
                            ModelActor_SwitchAnimBlend(obj, ANIM_IOLAUS_JOG, speed * 8, 2, 1.0f);
                        } else {
                            ModelActor_SwitchAnim(obj, ANIM_IOLAUS_JOG, speed * 8);
                        }
                    } else if (obj->lastAnim == ANIM_IOLAUS_IDLE) {
                        ModelActor_RestartAnim(obj, ANIM_IOLAUS_WALK, speed * 19);
                    } else {
                        ModelActor_SwitchAnim(obj, ANIM_IOLAUS_WALK, speed * 19);
                    }
                } else {
                    ModelActor_SwitchAnim(obj, ANIM_IOLAUS_IDLE, 0x100);
                }
                ModelActor_AnimLoop(obj);
                if (sSlideStickMoved != 0) {
                    obj->vars.player.actionState = 0;
                    obj->update = Iolaus_Update;
                }
                break;
            case 5:
                Serena_Jump(obj);
                if (cancel) {
                    obj->vel[0] = obj->vel[2] = 0.0f;
                    Obj_ApplyVelocityDt(obj);
                    obj->vars.player.actionState = 0;
                    obj->update = Serena_Update;
                    return;
                }
                speed = obj->vars.player.stickSpeed;
                if (speed >= 6) {
                    if (speed > 50) {
                        ModelActor_SwitchAnim(obj, ANIM_SERENA_RUN, speed * 8);
                    } else if (speed > 20) {
                        if (obj->lastAnim == ANIM_SERENA_WALK) {
                            ModelActor_SwitchAnimBlend(obj, ANIM_SERENA_RUN, speed * 12, 2, 1.0f);
                        } else {
                            ModelActor_SwitchAnim(obj, ANIM_SERENA_RUN, speed * 12);
                        }
                    } else if (obj->lastAnim == ANIM_SERENA_IDLE) {
                        ModelActor_RestartAnim(obj, ANIM_SERENA_WALK, speed * 26);
                    } else {
                        ModelActor_SwitchAnim(obj, ANIM_SERENA_WALK, speed * 26);
                    }
                } else {
                    ModelActor_SwitchAnim(obj, ANIM_SERENA_IDLE, 0x100);
                }
                ModelActor_AnimLoop(obj);
                if (sSlideStickMoved != 0) {
                    obj->vars.player.actionState = 0;
                    obj->update = Serena_Update;
                }
                break;
        }
    } else {
        ModelActor_AnimOnce(obj);
        accel[0] = 0.0f;
        accel[2] = 0.0f;
        accel[1] = -7000.0f;
        Vec3_Scale(push, obj->floorNormal, Vec3_Dot(accel, obj->floorNormal) * -1.1);
        Vec3_Add(accel, accel, push);
        if (accel[1] >= 0.0) {
            accel[1] = -7000.0f;
        }
        obj->vel[0] += accel[0] * gDeltaTime;
        obj->vel[1] += accel[1] * gDeltaTime;
        obj->vel[2] += accel[2] * gDeltaTime;
        obj->vel[0] = gDeltaTime * obj->vel[0];
        obj->vel[1] = gDeltaTime * obj->vel[1];
        obj->vel[2] = gDeltaTime * obj->vel[2];
        obj->worldPos[0] += obj->vel[0];
        obj->worldPos[1] += obj->vel[1];
        obj->worldPos[2] += obj->vel[2];
        Obj_ApplyVelocityDt(obj);
        gFloorY = obj->floorY;
        obj->vel[0] /= gDeltaTime;
        obj->vel[1] /= gDeltaTime;
        obj->vel[2] /= gDeltaTime;
        landed = Obj_MoveAndLand(obj, 0);
        obj->floorY = gFloorY;
        obj->floorNormal[0] = gFloorNormal[0];
        obj->floorNormal[1] = gFloorNormal[1];
        obj->floorNormal[2] = gFloorNormal[2];
        if (landed || gFloorObject != NULL) {
            obj->worldPos[1] = gFloorY;
            if (gFloorObject == NULL || obj->floorNormal[1] >= 0.8) {
                sSlideOnFlat = 1;
            }
        } else {
            obj->floorNormal[0] = 0.0f;
            obj->floorNormal[1] = 0.0f;
            obj->floorNormal[2] = 0.0f;
        }
    }
}

/* Hits `target` (a player) from `obj` when it is alive and within 450: 360 damage through
 * Obj_TakeDamage, else the hit reaction of its player type; plays sound SFX1_UNK_26 on a hit at most
 * every 5 frames (cooldown). */
void Obj_HitPlayerInRange(Object *obj, Object *target) {
    s32 health;
    s32 hit;

    if (target->health > 0 && gPlayerInvulnTimer == 0 && Obj_Distance(obj, target, 1, 0) < 450) {
        health = target->health;
        target->unk_28 = 170;
        target->vars.player.flashStep = 30;
        if (Obj_TakeDamage(obj, target, 360)) {
            target->unk_28 = 0;
            return;
        }
        switch (target->vid) {
            case 1:
            case 2:
                hit = Hercules_TakeHit(obj, target, health);
                break;
            case 3:
            case 4:
                hit = Iolaus_TakeHit(obj, target, health);
                break;
            case 5:
                hit = Serena_TakeHit(obj, target, health);
                break;
        }
        if (hit && obj->cooldown == 0) {
            Audio_PlaySfxAt(SFX1_UNK_26, 1, 0.0f, NULL, 0);
            obj->cooldown = 5;
        }
    }
}

/* Game over (per-frame function of the dead player): stops rumble and sound, frees the HUD
 * pictures and loads the game-over picture; the screen fades to black (Hud_Update) and
 * after 120 frames the game restarts in AREA_TITLELEV. */
void GameOver_Update(Object *obj) {
    if (gIconTable[ICON_GAME_OVER] == 0) {
        Rumble_SendCmd(5, 0);
        gCameraFov = 45.0f;
        Audio_SendCmd(AUDIO_CMD_STOP_SONG, 0);
        gGameOver = 1;
        sGameOverTimer = 0;
        obj->update = GameOver_Update;
        Resource_FreeTag(3);
        DelayLoop();
        free(gPauseHeapReserve);
        SetAllocTag(3);
        gIconTable[ICON_GAME_OVER] = Resource_Load(CI8_UNK_1069);
        gIconTable[ICON_GAME_OVER + 1] = Resource_Load(TLUT_UNK_1068);
        Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_GAME_OVER + 1]), 0);
        SetAllocTag(1);
    }
    if (sGameOverTimer > 110) {
        SetClearColor(0, 0, 0);
    }
    if (sGameOverTimer++ > 120) {
        Items_Reset();
        gGameOver = 0;
        Resource_FreeTag(3);
        DelayLoop();
        DelayLoop();
        Hud_LoadPictures();
        gPlayer = NULL;
        Game_ResetProgress();
        gFrontEndSkipIntro = 1;
        Area_Enter(AREA_TITLELEV, 1);
    }
}

/* Does nothing. */
void func_80010AB8(void) {
}

/* Puts the player at warp-in point `id` (with its path) and selects the camera of that point;
 * without one the camera follows the player. */
void Player_WarpTo(s32 id) {
    Object *point;
    Object *cam;
    s32 i;

    Player_GiveControl(gPlayer);
    for (i = 0; i < gWarpInCount; i++) {
        point = gWarpInPoints[i];
        if (point->vars.warpInPoint.id == id) {
            gPlayer->worldPos[0] = point->worldPos[0];
            gPlayer->worldPos[1] = point->worldPos[1];
            gPlayer->worldPos[2] = point->worldPos[2];
            gPlayer->floorY = point->worldPos[1];
            gPlayer->rotY = point->rotY;
            gPlayer->vel[1] = 0.0f;
            if (point->vars.warpInPoint.path > 0) {
                switch (gPlayer->vid) {
                    case 1:
                    case 2:
                        gPlayer->vars.hercules.move.walk.point = 0;
                        gPlayer->vars.hercules.move.walk.path = point->vars.warpInPoint.path - 1;
                        gPlayer->update = Hercules_WalkPath;
                        break;
                    case 3:
                    case 4:
                        gPlayer->vars.iolaus.pathPoint = 0;
                        gPlayer->vars.iolaus.move.path = point->vars.warpInPoint.path - 1;
                        gPlayer->update = Iolaus_WalkPath;
                        break;
                    case 5:
                        gPlayer->vars.serena.pathPoint = 0;
                        gPlayer->vars.serena.path = point->vars.warpInPoint.path - 1;
                        gPlayer->update = Serena_WalkPath;
                        break;
                }
            }
            break;
        }
    }
    if (point != NULL) {
        for (i = 0; i < gGenObjCameraCount; i++) {
            cam = gGenObjCameras[i];
            if (id == cam->vars.genObjCamera.id) {
                switch (cam->vars.genObjCamera.kind) {
                    case 0:
                        Camera_SetMode(gCamera, 12, 0);
                        break;
                    case 1:
                        gSectorCamera = cam;
                        gSectorCameraTarget = gPlayer;
                        gCamera->vars.camera.target = gPlayer;
                        gCamera->vars.camera.eye = cam;
                        gCamera->vars.camera.aimY = 0;
                        Camera_SetMode(gCamera, 10, 0);
                        break;
                }
                break;
            }
        }
    }
    if (gSectorCamera == NULL) {
        gCameraRestorePending = 0;
        gCamera->unk_28 = -1;
        Camera_SetMode(gCamera, 2, 1);
    } else {
        gCameraSnap = 0;
    }
}

/* Loads the icon of `item` (an image and its TLUT) into gIconTable[slot] and [slot + 1] and
 * makes the TLUT opaque; items without an icon of their own share one. */
void Item_LoadIcon(s32 slot, s32 item) {
    s32 unused[2];
    s32 opaque = TRUE;

    switch (item) {
        case 0:
            gIconTable[slot] = Resource_Load(CI8_UNK_1374);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1373);
            break;
        case 4:
            gIconTable[slot] = Resource_Load(CI8_UNK_1315);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1314);
            break;
        case 5:
            gIconTable[slot] = Resource_Load(CI8_UNK_1393);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1392);
            break;
        case 6:
            gIconTable[slot] = Resource_Load(CI8_UNK_1372);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1371);
            break;
        case 7:
            gIconTable[slot] = Resource_Load(CI8_UNK_1440);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1439);
            break;
        case 8:
            gIconTable[slot] = Resource_Load(CI8_UNK_1428);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1427);
            break;
        case 28:
            gIconTable[slot] = Resource_Load(CI8_UNK_1312);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1311);
            break;
        case 68:
            gIconTable[slot] = Resource_Load(CI8_UNK_1359);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1358);
            break;
        case 30:
            gIconTable[slot] = Resource_Load(CI8_UNK_1361);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1360);
            break;
        case 63:
            gIconTable[slot] = Resource_Load(CI8_UNK_1366);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1365);
            break;
        case 64:
            gIconTable[slot] = Resource_Load(CI8_UNK_1366);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1365);
            break;
        case 70:
            gIconTable[slot] = Resource_Load(CI8_UNK_1366);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1365);
            break;
        case 19:
            gIconTable[slot] = Resource_Load(CI8_UNK_1366);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1365);
            break;
        case 35:
            gIconTable[slot] = Resource_Load(CI8_UNK_1369);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1368);
            break;
        case 21:
        case 22:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 23:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 24:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 25:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 26:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 27:
        case 53:
        case 54:
        case 58:
        case 65:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 66:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 67:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 69:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 71:
            gIconTable[slot] = Resource_Load(CI8_UNK_1341);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1340);
            break;
        case 72:
            gIconTable[slot] = Resource_Load(CI8_UNK_1332);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1331);
            break;
        case 73:
            gIconTable[slot] = Resource_Load(CI8_UNK_1335);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1334);
            break;
        case 74:
            gIconTable[slot] = Resource_Load(CI8_UNK_1338);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1337);
            break;
        case 31:
        case 57:
        case 75:
        case 76:
        case 77:
        case 78:
        case 79:
        case 80:
        case 81:
        case 82:
        case 83:
        case 84:
        case 85:
        case 86:
        case 87:
        case 88:
        case 89:
        case 90:
            gIconTable[slot] = Resource_Load(CI8_UNK_1363);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1362);
            break;
        case 32:
            gIconTable[slot] = Resource_Load(CI8_UNK_1437);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1436);
            break;
        case 33:
            gIconTable[slot] = Resource_Load(CI8_UNK_1344);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1343);
            break;
        case 34:
            gIconTable[slot] = Resource_Load(CI8_UNK_1319);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1318);
            break;
        case 47:
            gIconTable[slot] = Resource_Load(CI8_UNK_1423);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1422);
            break;
        case 46:
            gIconTable[slot] = Resource_Load(CI8_UNK_1423);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1422);
            break;
        case 48:
            gIconTable[slot] = Resource_Load(CI8_UNK_1396);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1395);
            break;
        case 56:
            gIconTable[slot] = Resource_Load(CI8_UNK_1420);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1419);
            break;
        case 20:
            gIconTable[slot] = Resource_Load(CI8_UNK_1366);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1365);
            break;
        case 49:
            gIconTable[slot] = Resource_Load(CI8_UNK_1434);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1433);
            break;
        case 50:
            gIconTable[slot] = Resource_Load(CI8_UNK_1431);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1430);
            break;
        case 51:
            gIconTable[slot] = Resource_Load(CI8_UNK_1446);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1445);
            break;
        case 52:
            gIconTable[slot] = Resource_Load(CI8_UNK_1443);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1442);
            break;
        case 42:
            gIconTable[slot] = Resource_Load(CI8_UNK_1306);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1305);
            break;
        case 43:
            gIconTable[slot] = Resource_Load(CI8_UNK_1382);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1381);
            break;
        case 44:
            gIconTable[slot] = Resource_Load(CI8_UNK_1390);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1389);
            break;
        case 45:
            gIconTable[slot] = Resource_Load(CI8_UNK_1387);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1386);
            break;
        case 18:
            gIconTable[slot] = Resource_Load(CI8_UNK_1355);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1354);
            break;
        case 1:
        case 2:
        case 3:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 29:
        case 59:
        case 60:
        case 61:
        case 62:
            gIconTable[slot] = Resource_Load(CI8_UNK_1309);
            gIconTable[slot + 1] = Resource_Load(TLUT_UNK_1308);
            break;
    }
    if (opaque) {
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[slot + 1]));
    }
}
