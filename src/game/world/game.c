#include "common.h"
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

/* Resource IDs: the prototypes' archive lacks two entries before ID 2006, PAL numbers its own. */
#if defined(VERSION_PAL)
#define RES(us, pal) (pal)
#elif defined(VERSION_P1999)
#define RES(us, pal) ((us) >= 2006 ? (us) - 2 : (us))
#elif defined(VERSION_P2000)
#define RES(us, pal) ((us) >= 2006 ? (us) - 2 : (us))
#else
#define RES(us, pal) (us)
#endif

/* Slots of gIconTable (resource IDs: an image, then its TLUT). PAL inserts two slots at 78. */
#define SLOT_HUD_ITEM 13 /* icon of the current item, 0 = load it again */
#if defined(VERSION_PAL)
#define SLOT_GAME_OVER 84
#else
#define SLOT_GAME_OVER 82 /* 320x31 picture shown once the screen has faded out */
#endif

/* gIconTable slot of a us slot from 78 on: PAL inserts two slots at 78. */
#if defined(VERSION_PAL)
#define ICON(us) ((us) + 2)
#else
#define ICON(us) (us)
#endif

extern s32 D_800B5410;                /* lowest point of the level (LevelBounds_AddModel) */
extern s32 D_801460D4;                /* hides the elemental item counts in the HUD */
extern s32 gBHeldFrames;
extern s32 D_80146100;
extern s32 sGaugeDrainStep;                /* gauge drain step (LiftGauge_Step) */
extern s32 gLevelBoundsMin[3];             /* level bounding box minimum */
extern s32 gLevelBoundsMax[3];             /* level bounding box maximum */
extern Object *sSwitchOldPlayer;            /* player switch (Player_Switch): old player, */
extern Object *sSwitchNewPlayer;            /* new player, */
extern f32 sSwitchOldPos[3];             /* their positions, */
extern f32 sSwitchNewPos[3];
extern s32 sSwitchOldType;                /* their types */
extern s32 sSwitchNewType;
extern s32 sSwitchOldHeading;                /* and headings */
extern s32 sSwitchNewHeading;
extern s32 gStickAngle;                /* stick angle */
extern s32 sBackAttackTimer;                /* frames since a back attack */
extern s32 sStickQuadrantTimers[4];             /* frames since the stick was in each quadrant */
extern Object *sPickupItem;            /* item shown on pickup (PickupItem_Create) */
extern s32 sWarpInPointId;                /* warp-in point of the door being used */
extern s32 sWarpFadeState;                /* fade state the door waits for */
extern s32 D_80145EEC;
extern s32 sSlideOnFlat;                /* slide reached flat ground (Player_Slide) */
extern s32 sSlideStickMoved;                /* slide: stick left its quadrant */
extern s32 sSlideStickAngle;                /* slide: stick angle at the start */
extern s32 sSlideStickStrength;                /* slide: stick strength at the start */
extern s32 sSlideStickQuadrant;                /* slide: stick quadrant at the start */
extern s32 sGameOverTimer;                /* game over frames */

/* Busy-waits by computing 100000 integer square roots. */
void DelayLoop(void) {
    s32 i;

    for (i = 0; i < 100000; i++) {
        isqrt(i);
    }
}

/* Per-frame function of the dinar effect: while coinsLeft coins are left to drop, plays sound
 * sfx each time Sprite_Animate moves it out of frame 0x17. */
void DinarEffect_Update(Object *obj) {
    s32 state = obj->vars.dinar.frame;

    if (state != 0x17) {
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

    obj->type = 0xB;
    obj->priority = 13;
    obj->update = DinarEffect_Update;
    obj->draw = Obj_NoOp;
    obj->image = gIconTable[23];
    obj->vars.dinar.frame = 0x17;
    obj->vars.dinar.firstFrame = 0x17;
    obj->vars.dinar.lastFrame = 0x1A;
    gDinarEffect = obj;
    obj->vars.dinar.oneShot = 0;
    obj->vars.dinar.frameTicks = 1;
    obj->vars.dinar.coinsLeft = 0;
}

/* Loads the resources kept for the whole game: shared models and images, the HUD pictures,
 * and creates the dinar effect. */
void Game_LoadSharedResources(void) {
    gIconTable[27] = Resource_Load(RES(0x7A0, 0x781));
    Resource_LoadModelMode0(0x4E, RES(0x80A, 0x7EA), 0, 0);
    Resource_LoadModelMode0(0x4F, RES(0x80B, 0x7EB), 0, 0);
    Resource_LoadModelMode0(0x50, RES(0x80C, 0x7EC), 0, 0);
    Resource_LoadModelMode0(0x51, RES(0x80D, 0x7ED), 0, 0);
    Resource_LoadModelMode0(0x52, RES(0x807, 0x7E7), 0, 0);
    Resource_LoadModelMode0(0x5D, RES(0x4DB, 0x4BD), 0, 0);
    Resource_LoadModelMode0(0x5E, RES(0x470, 0x452), 0, 0);
    Resource_LoadModelMode0(0x5F, RES(0x5D9, 0x5BA), 0, 0);
    Resource_LoadModelMode0(0x60, RES(0x1D4, 0x1D6), 0, 0);
    Resource_LoadModelMode0(0x61, RES(0x4CD, 0x4AF), 0, 0);
    Resource_LoadModelMode0(0x62, RES(0x748, 0x729), 0, 0);
    ModelSlot_LoadWithGeom(0x63, RES(0x7F7, 0x7D7), 0, 0, 0, 1);
    ModelSlot_LoadWithGeom(0x64, RES(0x7F8, 0x7D8), 0, 0, 0, 1);
    Resource_LoadModelMode0(0x4D, RES(0x224, 0x225), 0, 0);
    Resource_LoadModelMode0(0x53, RES(0x6BB, 0x69C), 0, 0);
    Resource_LoadModelMode0(0x54, RES(0x6BD, 0x69E), 0, 0);
    Resource_LoadModelMode0(0x55, RES(0x6B9, 0x69A), 0, 0);
    Resource_LoadModelMode0(0x56, RES(0x6BA, 0x69B), 0, 0);
    Resource_LoadModelMode0(0x57, RES(0x6B8, 0x699), 0, 0);
    Resource_LoadModelMode0(0x58, RES(0x5B4, 0x595), 0, 0);
    gIconTable[ICON(0x10D)] = Resource_Load(RES(0x87E, 0x85E));
    gIconTable[ICON(0x105)] = Resource_Load(RES(0x876, 0x856));
    gIconTable[ICON(0x106)] = Resource_Load(RES(0x877, 0x857));
    gIconTable[ICON(0x107)] = Resource_Load(RES(0x878, 0x858));
    gIconTable[ICON(0x108)] = Resource_Load(RES(0x879, 0x859));
    gIconTable[ICON(0x109)] = Resource_Load(RES(0x87A, 0x85A));
    gIconTable[ICON(0x10A)] = Resource_Load(RES(0x87B, 0x85B));
    gIconTable[ICON(0x10B)] = Resource_Load(RES(0x87C, 0x85C));
    gIconTable[ICON(0x10C)] = Resource_Load(RES(0x87D, 0x85D));
    gIconTable[ICON(0x10E)] = Resource_Load(RES(0x7CC, 0x7AC));
    gIconTable[ICON(0x10F)] = Resource_Load(RES(0x7CD, 0x7AD));
    gIconTable[ICON(0x110)] = Resource_Load(RES(0x7CE, 0x7AE));
    gIconTable[ICON(0x111)] = Resource_Load(RES(0x7CF, 0x7AF));
    gIconTable[ICON(0xF1)] = Resource_Load(RES(0x4B9, 0x49B));
    gIconTable[ICON(0xF2)] = Resource_Load(RES(0x4BA, 0x49C));
    gIconTable[ICON(0xF3)] = Resource_Load(RES(0x4BB, 0x49D));
    gIconTable[ICON(0xF4)] = Resource_Load(RES(0x4BC, 0x49E));
    gIconTable[ICON(0xE9)] = Resource_Load(RES(0x509, 0x4EB));
    gIconTable[ICON(0xEA)] = Resource_Load(RES(0x50A, 0x4EC));
    gIconTable[ICON(0xEB)] = Resource_Load(RES(0x50B, 0x4ED));
    gIconTable[ICON(0xEC)] = Resource_Load(RES(0x50C, 0x4EE));
    gIconTable[ICON(0xED)] = Resource_Load(RES(0x50D, 0x4EF));
    gIconTable[ICON(0xEE)] = Resource_Load(RES(0x50E, 0x4F0));
    gIconTable[ICON(0xEF)] = Resource_Load(RES(0x50F, 0x4F1));
    gIconTable[ICON(0xF0)] = Resource_Load(RES(0x510, 0x4F2));
    gIconTable[ICON(0xF5)] = Resource_Load(RES(0x38C, 0x36E));
    gIconTable[ICON(0xF6)] = Resource_Load(RES(0x38D, 0x36F));
    gIconTable[ICON(0xF7)] = Resource_Load(RES(0x38E, 0x370));
    gIconTable[ICON(0xF8)] = Resource_Load(RES(0x38F, 0x371));
    gIconTable[ICON(0xF9)] = Resource_Load(RES(0x390, 0x372));
    gIconTable[ICON(0xFA)] = Resource_Load(RES(0x391, 0x373));
    gIconTable[ICON(0xFB)] = Resource_Load(RES(0x392, 0x374));
    gIconTable[ICON(0xFC)] = Resource_Load(RES(0x393, 0x375));
    gIconTable[ICON(0xFD)] = Resource_Load(RES(0x394, 0x376));
    gIconTable[ICON(0xFE)] = Resource_Load(RES(0x395, 0x377));
    gIconTable[ICON(0xFF)] = Resource_Load(RES(0x396, 0x378));
    gIconTable[ICON(0x100)] = Resource_Load(RES(0x397, 0x379));
    gIconTable[ICON(0x101)] = Resource_Load(RES(0x398, 0x37A));
    gIconTable[ICON(0x102)] = Resource_Load(RES(0x399, 0x37B));
    gIconTable[ICON(0x103)] = Resource_Load(RES(0x39A, 0x37C));
    gIconTable[ICON(0x104)] = Resource_Load(RES(0x39B, 0x37D));
    Model_SetRgba16Repeat(0);
    Resource_LoadModel(0x3A, RES(0x203, 0x205));
    Resource_LoadModel(0x3B, RES(0x204, 0x206));
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(7, RES(0x206, 0x208), 0);
    Resource_LoadSka(8, RES(0x205, 0x207), 0);
    Hud_LoadPictures();
    SetAllocTag(0);
    DinarEffect_Create();
    Breakables_LoadModels();
}

/* Picks the player type for an area: playerType -1 gives the area's default; otherwise areas
 * 8, 9, 0x15 and 0x2A turn type 1/3 into 2/4, the others turn 2/4 into 1/3. */
/* NON_MATCHING: the cases share fewer blocks than in the ROM (cross-jumping) */
#ifdef NON_MATCHING
void Area_SelectPlayerType(s32 area, s32 playerType) {
    s32 type;

    if (playerType == -1) {
        switch (area) {
            case 0x14:
            case 0x33:
                type = 5;
                break;
            case 9:
            case 0x15:
            case 0x2A:
                type = 2;
                break;
            case 8:
                type = 4;
                break;
            default:
                type = 1;
                break;
            case 3:
            case 4:
                type = 3;
                break;
        }
    } else {
        switch (area) {
            case 8:
            case 9:
            case 0x15:
            case 0x2A:
                if (playerType == 1) {
                    type = 2;
                } else if (playerType == 3) {
                    type = 4;
                } else {
                    return;
                }
                break;
            default:
                if (playerType == 2) {
                    type = 1;
                } else if (playerType == 4) {
                    type = 3;
                } else {
                    return;
                }
                break;
        }
    }
    gDialogVars.playerType = type;
    gPlayerType = type;
}
#else
INCLUDE_ASM("src/game/world/game", Area_SelectPlayerType);
#endif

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
    Audio_SendCmd(4, 0);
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
    SetAllocTag(area + 0x11);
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
            D_800BDD50 = 0;
        }
    }
    if (area != 0x2C) {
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
    D_800BD36C = gPlayer;
    D_800BD350 = &gCamera->type;
    Audio_RestoreSfxVolumeNow();
    Audio_PlayAreaSong(area);
}

/* Starts a new game: frees the menu resources, creates the pause object, loads the shared
 * resources, resets items and collision state, and enters area 0x2C as player type 1. */
void Game_Start(void) {
    s32 unused[8];
    s32 i;
    Object *obj;

    for (i = 0; i < 40; i++) {
        Resource_Free(gMenuResIds[i]);
    }
    SetAllocTag(0);
    gClearFramebuffer = 1;
    obj = Obj_Create(8, 0, 0, 0);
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
    D_800BDA30 = 0;
    Hud_Create();
    gDialogObj = Dialog_CreateObject();
    gDialogVars.playerType = 1;
    gPlayerType = 1;
    Area_Enter(0x2C, 1);
    D_800B5410 = 0;
    SetAllocTag(1);
}

/* Destroys every object of type 0 and frees the resources of tag 0. */
void Game_FreeSharedResources(void) {
    Obj_DestroyType(0);
    Resource_FreeTag(0);
}

/* Draws a horizontal bar filled to `fraction` inside its frame image: the small red bar
 * (frame gIconTable[1]) with `small`, else the green one (frame gIconTable[0]). */
void Hud_DrawHealthBar(s32 x, s32 y, f32 fraction, s32 small, s32 alpha) {
    u8 red[4] = { 200, 0, 0, alpha };
    u8 green[4] = { 0x3E, 0xB1, 0x16, alpha };
    u8 white[4] = { 255, 255, 255, alpha };
    s32 length = 66;
    s32 frame;

    if (small) {
        DrawScreenRect(x + 8, y + 2, x + (s32)(fraction * length) + 8, y + 7, 3, red);
        frame = gIconTable[1];
    } else {
        DrawScreenRect(x + 8, y + 5, x + (s32)(fraction * length) + 8, y + 10, 3, green);
        frame = gIconTable[0];
    }
    DrawImage(rsc_get_data(frame), x, y, 1, 0, 0, 0, white);
}

/* Creates the enemy health bar object gEnemyHealthBar. */
void EnemyHealthBar_Create(void) {
    Object *obj = Obj_Create(1, 0, 0, 0);

    obj->alpha = 255;
    obj->priority = 13;
    obj->draw = Obj_NoOp;
    obj->update = Obj_NoOp;
    obj->image = gIconTable[1];
    obj->vars.enemyHealthBar.unk_54 = 0;
    obj->vars.enemyHealthBar.target = NULL;
    obj->vars.enemyHealthBar.health = 0;
    obj->vars.enemyHealthBar.maxHealth = 0;
    obj->vars.enemyHealthBar.timer = 0;
    gEnemyHealthBar = obj;
}

INCLUDE_RODATA("src/game/world/game", D_80000594);

/* Draws a vertical bar filled to `fraction` inside the frame gIconTable[2]: green while the
 * player charges (animation 0x15E/0x15F with busy == 1), else blue; orange behind it in
 * animation 0x15D. */
void Hud_DrawLiftGauge(s32 x, s32 y, f32 fraction) {
    u8 blue[4] = { 0x00, 0x64, 0xC8, 0xFF };
    u8 orange[4] = { 0xDC, 0x96, 0x32, 0xFF };
    u8 green[4] = { 0x3C, 0xC8, 0x3C, 0xFF };
    s32 width = 11;
    s32 height = 77;
    s32 borderX = 2;
    s32 borderY = 2;

    if (gPlayer->anim == 0x15D) {
        DrawScreenRect(x + 2, y + 2, x + 9, y + 75, 3, orange);
    }
    if ((gPlayer->anim == 0x15E || gPlayer->anim == 0x15F) && gPlayer->vars.player.busy == 1) {
        DrawScreenRect(x + 2, y - (s32)(fraction * height) + 79, x + 9, y + 75, 3, green);
    } else {
        DrawScreenRect(x + borderX, y + height - (s32)(height * fraction) + borderY, x + width - borderX,
                       y + height - borderY, 3, blue);
    }
    DrawImagePlain(rsc_get_data(gIconTable[2]), x, y, 1, 0, 0, 0);
}

INCLUDE_RODATA("src/game/world/game", D_800005D4);

INCLUDE_RODATA("src/game/world/game", D_800005D8);

/* Draws two vertical bars in the frame gIconTable[2]: `back` in red behind `front` in green. */
/* NON_MATCHING: $s4/$s5 swapped */
#ifdef NON_MATCHING
void Hud_DrawAimGauge(s32 x, s32 y, f32 front, f32 back) {
    u8 red[4] = { 0xA1, 0x0F, 0x00, 0xFF };
    u8 green[4] = { 0x00, 0xBF, 0x0F, 0xC0 };
    s32 base = y + 77;
    s32 bottom = y + 75;
    s32 right = x + 9;
    s32 left = x + 2;

    DrawScreenRect(left, base - (s32)(back * 77.0f) + 2, right, bottom, 4, red);
    DrawScreenRect(left, base - (s32)(front * 77.0f) + 2, right, bottom, 3, green);
    DrawImagePlain(rsc_get_data(gIconTable[2]), x, y, 1, 0, 0, 0);
}
#else
INCLUDE_ASM("src/game/world/game", Hud_DrawAimGauge);
#endif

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
 * it fades to black and shows the picture in SLOT_GAME_OVER. */
void Hud_Update(Object *obj) {
    char buf[64];
    u8 black[4];
    u8 aimColor[4] = { 0xC8, 0x28, 0x28, 0xB4 };
    s32 y;

    obj->priority = 13;
    if (gCurrentArea == 0x2C || gCurrentArea == 0x30 || gCurrentArea == 0x3C || gCurrentArea == 0x3D ||
        gCurrentArea == 0x3E || gCurrentArea == 0x3F || gCurrentArea == 0x31) {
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
            DrawImageCI8Plain(rsc_get_data(gIconTable[SLOT_GAME_OVER]),
                              rsc_get_data(gIconTable[SLOT_GAME_OVER + 1]), 26, 108, 0, 0, 0, 320, 31);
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
    if (gIconTable[SLOT_HUD_ITEM] == 0) {
        Item_LoadIcon(SLOT_HUD_ITEM, gDialogVars.currentItem);
    }
    DrawImageCI8Scaled(rsc_get_data(gIconTable[SLOT_HUD_ITEM]), rsc_get_data(gIconTable[SLOT_HUD_ITEM + 1]),
                       22, y + 2, 0, 0, 0, 32, 32, 0.5f);
    if ((gPlayer->vid == 1 || gPlayer->vid == 2) && gPlayer->vars.hercules.magicMode != 0) {
        if (gPlayer->timer <= 0) {
            D_801460D4 = 0;
        }
        DrawImageCI8Plain(rsc_get_data(gIconTable[3]), rsc_get_data(gIconTable[3 + 1]),
                          238, 16, 1, 0, 0, 64, 64);
        if (D_801460D4 == 0) {
            DRAW_ELEMENT(60, 5, 269, 25);
        }
        if (D_801460D4 == 0) {
            DRAW_ELEMENT(61, 7, 284, 42);
        }
        if (D_801460D4 == 0) {
            DRAW_ELEMENT(62, 9, 269, 59);
        }
        if (D_801460D4 == 0) {
            DRAW_ELEMENT(59, 11, 255, 42);
        }
    }
    if (gPlayer->vid == 5 && gDialogActive == 0) {
        Hud_DrawAimGauge(275, 113, D_800BDA34, D_800BCCA8);
        if (gCamera->unk_28 == 4) {
            if (gAimTarget.obj != NULL) {
                if (gAimTarget.box == 0) {
                    aimColor[0] = 0xF0;
                    aimColor[1] = 0xF0;
                    aimColor[2] = 0x28;
                }
                DrawImageCI8Plain(rsc_get_data(gIconTable[ICON(0xE6)]), rsc_get_data(gIconTable[ICON(0xE8)]), 144, 104, 0, 0, 0, 32, 32);
            } else {
                DrawImageCI8Plain(rsc_get_data(gIconTable[ICON(0xE5)]), rsc_get_data(gIconTable[ICON(0xE7)]), 144, 104, 0, 0, 0, 32, 32);
            }
        }
        if (gBHeldFrames == 0 && gFrameCount - D_80146100 > 12) {
            DrawImagePlain(rsc_get_data(gIconTable[ICON(0xE3)]), 264, 77, 0, 0, 0, 0);
        } else {
            DrawImagePlain(rsc_get_data(gIconTable[ICON(0xE4)]), 264, 77, 0, 0, 0, 0);
        }
    } else if (gPlayer->vars.player.hold.carried != NULL && gPlayer->vars.player.hold.carried->vars.throwable.liftKind == -99) {
        Hud_DrawLiftGauge(275, 113, (f32)gLiftGauge / 100000.0f);
    }
#if defined(VERSION_PAL)
    if (Dialog_CanStart(-2)) {
        D_pal_800BE008 = 1;
    }
#endif
    if (gPlayer->vars.player.interactIcon != -1 && gDialogActive == 0
#if defined(VERSION_PAL)
        && D_pal_800BE008 != 0
#endif
    ) {
        if (gPlayer->vars.player.groundState == -1) {
            gPlayer->vars.player.interactIcon = 19;
        }
        DrawImageCI8Plain(rsc_get_data(gIconTable[gPlayer->vars.player.interactIcon]), rsc_get_data(gIconTable[22]), 265, 194,
                          0, 0, 0, 32, 32);
    }
    DrawImagePlain(rsc_get_data(gDinarEffect->image), 42, y + 2, 0, 0, 0, 0);
    Text_SetFont(1);
    sprintf(buf, "%d", gItems[1].count);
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
    if (gCurrentArea == 0 && gTriggers[gTrigChironPoint8].done != 0 && gDialogVars.chironTimer == 1 && gDialogActive == 0 &&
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
    Object *obj = Obj_Create(9, 0, 0, 0);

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

/* Update of an area exit (mojo kind 0x52, model slot 0x4D; `area`: area entered): within 700 of the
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

/* Per-frame function of the target marker (types 0x43/0x44): follows the object `target` above
 * its head, spinning, with the model showing whether it can be locked on; drops the target
 * once it is dead, hidden or held, or the player is dead. */
void TargetMarker_Update(Object *obj) {
    Object *target = obj->vars.targetMarker.target;
    s32 lockable;
    s32 height;

    if (target != NULL) {
        if (target->health <= 0 || gPlayer->vars.player.hold.carried == target || target->draw == Obj_NoOp ||
            target->alpha == 0) {
            if (obj->type != 0x43 && gPlayer->vars.player.lockTarget != NULL) {
                Player_DropLockOn(gPlayer);
            }
            obj->vars.targetMarker.target = NULL;
        } else if (target->anim == 0x113) {
            obj->vars.targetMarker.target = NULL;
        }
    }
    if (gPlayer->health <= 0) {
        if (obj->type != 0x43 && gPlayer->vars.player.lockTarget != NULL) {
            Player_DropLockOn(gPlayer);
        }
        obj->vars.targetMarker.target = NULL;
    }
    if (obj->vars.targetMarker.target != NULL) {
        obj->draw = (void (*)(Object *))Obj_DrawModel;
        height = 400;
        switch (target->type) {
            case 0x2E:
                lockable = TRUE;
                height = 140;
                break;
            case 0x27:
            case 0x28:
            case 0x29:
            case 0x2A:
            case 0x2B:
            case 0x2C:
            case 0x2D:
            case 0x30:
            case 0x31:
            case 0x32:
            case 0x36:
                lockable = TRUE;
                height = 400;
                break;
            case 0x18:
                lockable = target->update == Warrior_WaitDialog;
                break;
            case 0x16:
                height = 850;
                lockable = gDialogVars.cyclopsState != 2;
                break;
            case 0x15:
                height = 500;
            default:
                lockable = FALSE;
                break;
        }
        if (lockable) {
            if (obj->type == 0x43) {
                obj->dl = ModelSlot_GetDL(0x4F);
                obj->vid = 0x4F;
            } else {
                obj->dl = ModelSlot_GetDL(0x4E);
                obj->vid = 0x4E;
            }
        } else if (obj->type == 0x43) {
            obj->dl = ModelSlot_GetDL(0x51);
            obj->vid = 0x51;
        } else {
            obj->dl = ModelSlot_GetDL(0x50);
            obj->vid = 0x50;
        }
        obj->rotY = (obj->rotY + 0x600) & 0xFFFF;
        obj->worldPos[0] = target->worldPos[0];
        obj->worldPos[1] = target->worldPos[1] + height;
        obj->worldPos[2] = target->worldPos[2];
    } else {
        obj->draw = Obj_NoOp;
    }
}

/* Creates a static model object (type 0x42) of model slot `model` at scale 1. */
Object *Weapon_Create(s32 model) {
    Object *obj = Obj_CreateModel(model);

    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x42;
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

/* Creates the target marker of the player (type 0x44, model slot 0x4E) gTargetMarker. */
Object *TargetMarker_Create(void) {
    Object *obj = Obj_CreateModel(0x4E);

    obj->update = TargetMarker_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x44;
    obj->vars.targetMarker.target = NULL;
    obj->alpha = 255;
    gTargetMarker = obj;
    obj->scale[0] += 128.0f;
    obj->scale[1] += 128.0f;
    obj->scale[2] += 128.0f;
    return obj;
}

/* Creates the second target marker (type 0x43, model slot 0x4F) gCandidateMarker. */
Object *CandidateMarker_Create(void) {
    Object *obj = Obj_CreateModel(0x4F);

    obj->update = TargetMarker_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x43;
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
    Obj_Create(6, 0, 0, 0);
}

/* Creates the camera object gCamera. */
void Camera_Create(void) {
    Object *obj = Obj_Create(7, 0, 0, 0);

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
 * sGaugeDrainStep, which grows every 32 frames); mode 0x8000 refills it by 10000 - rate when the
 * button A of controller `port` is pressed, else drains it every other frame. Returns the new
 * value (undefined for other modes). */
s32 LiftGauge_Step(s32 port, s32 mode, s32 value, s32 rate) {
    s32 result;
    s32 refill = 10000 - rate;

    rate >>= 4;
    if (mode != 0) {
        if (mode != 0x8000) {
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

/* Grows the level bounding box by model slot `slot` placed at (x, y, z); D_800B5410 tracks
 * the lowest point. */
void LevelBounds_AddModel(s32 slot, s32 x, s32 y, s32 z) {
    if (y + gModelSlotBoundsMin[slot][1] < D_800B5410) {
        D_800B5410 = y + gModelSlotBoundsMin[slot][1];
    }
    if (y + gModelSlotBoundsMin[slot][1] < D_800B5410) {
        D_800B5410 = y + gModelSlotBoundsMin[slot][1];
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
/* NON_MATCHING: the ROM reloads the player type after clearing D_801460E8 */
#ifdef NON_MATCHING
void Player_Switch(Object *player, Object *other, s32 newType, s32 state) {
    Object *obj;
    s32 oldType;

    switch (state) {
        case 1:
            D_801460E8 = 0;
            if (player->vid == newType) {
                state = 0;
                break;
            }
            oldType = player->vid;
            gTriggers[other->vars.npc.triggerIndex].done = state;
            sSwitchOldPos[0] = player->worldPos[0];
            sSwitchOldPos[1] = player->worldPos[1];
            sSwitchOldPos[2] = player->worldPos[2];
            sSwitchNewPos[0] = other->worldPos[0];
            sSwitchNewPos[1] = other->worldPos[1];
            sSwitchNewPos[2] = other->worldPos[2];
            sSwitchOldPlayer = player;
            sSwitchNewPlayer = other;
            sSwitchNewType = newType;
            sSwitchOldType = oldType;
            sSwitchOldHeading = player->rotY;
            sSwitchNewHeading = other->rotY;
            switch (oldType) {
                case 1:
                case 2:
                    ModelActor_SetAnim(sSwitchOldPlayer, 0x156, 0x100);
                    gPlayerHealthByType[0] = sSwitchOldPlayer->health;
                    break;
                case 3:
                case 4:
                    ModelActor_SetAnim(sSwitchOldPlayer, 0x73, 0x100);
                    gPlayerHealthByType[1] = sSwitchOldPlayer->health;
                    break;
                case 5:
                    ModelActor_SetAnim(sSwitchOldPlayer, 0x62, 0x100);
                    gPlayerHealthByType[2] = sSwitchOldPlayer->health;
                    break;
            }
            switch (sSwitchNewType) {
                case 1:
                case 2:
                    ModelActor_SetAnim(sSwitchNewPlayer, 0x156, 0x100);
                    break;
                case 3:
                case 4:
                    ModelActor_SetAnim(sSwitchNewPlayer, 0x73, 0x100);
                    break;
                case 5:
                    ModelActor_SetAnim(sSwitchNewPlayer, 0x62, 0x100);
                    break;
            }
            gCamera->vars.camera.target = sSwitchOldPlayer;
            gCamera->unk_28 = -1;
            Camera_SetMode(gCamera, 2, 1);
            state = 2;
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
                    obj = Hercules_Init(sSwitchNewPlayer);
                    obj->worldPos[0] = sSwitchNewPos[0];
                    obj->floorY = sSwitchNewPos[1];
                    obj->worldPos[1] = sSwitchNewPos[1];
                    obj->rotY = sSwitchNewHeading;
                    obj->worldPos[2] = sSwitchNewPos[2];
                    gPlayer = obj;
                    obj->health = gPlayerHealthByType[0];
                    break;
                case 3:
                case 4:
                    Iolaus_LoadPlayer(sSwitchNewType);
                    DelayLoop();
                    DelayLoop();
                    obj = Iolaus_Init(sSwitchNewPlayer);
                    obj->worldPos[0] = sSwitchNewPos[0];
                    obj->floorY = sSwitchNewPos[1];
                    obj->worldPos[1] = sSwitchNewPos[1];
                    obj->rotY = sSwitchNewHeading;
                    obj->worldPos[2] = sSwitchNewPos[2];
                    gPlayer = obj;
                    obj->health = gPlayerHealthByType[1];
                    break;
                case 5:
                    Serena_LoadPlayer();
                    DelayLoop();
                    DelayLoop();
                    obj = Serena_Init(sSwitchNewPlayer);
                    obj->worldPos[0] = sSwitchNewPos[0];
                    obj->floorY = sSwitchNewPos[1];
                    obj->worldPos[1] = sSwitchNewPos[1];
                    obj->rotY = sSwitchNewHeading;
                    obj->worldPos[2] = sSwitchNewPos[2];
                    gPlayer = obj;
                    obj->health = gPlayerHealthByType[2];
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
            D_800B5050.x = gPlayer->worldPos[0];
            D_800B5050.y = gPlayer->worldPos[1];
            D_800B53F8 = 1;
            D_800B5050.z = gPlayer->worldPos[2];
            gCandidateMarker->vars.targetMarker.target = NULL;
            Player_GiveControl(gPlayer);
            state = 0;
            gPlayer->vel[1] = 0.0f;
            break;
    }
    gPlayerSwitchState = state;
    D_800BD36C = gPlayer;
}
#else
INCLUDE_ASM("src/game/world/game", Player_Switch);
#endif

/* Drops the player's lock-on: plays the type's lock animation while alive and clears the
 * target (lockTarget) and the marker gTargetMarker's target. */
void Player_DropLockOn(Object *obj) {
    if (obj->health > 0) {
        switch (obj->vid) {
            case 1:
            case 2:
                ModelActor_SetAnim(obj, 0x156, 0x100);
                break;
            case 3:
            case 4:
                ModelActor_SetAnim(obj, 0x73, 0x100);
                break;
            case 5:
                ModelActor_SetAnim(obj, 0x62, 0x100);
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
/* NON_MATCHING: `target` is copied to $s1 at entry, in the ROM only before its first use */
#ifdef NON_MATCHING
void Player_ChooseAttack(Object *obj, Object *target) {
    s32 inReach = FALSE;
    s32 dir = 0;
    s32 i;
    s32 diff;
    s32 moving;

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
        if (obj->vars.player.lockTarget != NULL) {
            diff = WrapAngleS16(gStickAngle + gCamera->rotY -
                                atan2s(target->worldPos[0] - obj->worldPos[0], target->worldPos[2] - obj->worldPos[2]));
            diff = ABS(diff);
            dir = 1;
            if (diff >= 0x3000) {
                dir = -(diff > 0x5000);
            }
            inReach = TRUE;
        } else if (target != NULL) {
            if (IN_RANGE(target->type, 0x1F, 0x24)) {
                inReach = Obj_InView(obj, target, 0x5000, 0);
            } else {
                inReach = TRUE;
                if (target->type == 0x1E) {
                    inReach = Obj_InView(obj, target, 0x5000, 0);
                }
            }
            dir = 1;
        }
        moving = obj->vars.player.stickSpeed > 20;
        if (target != NULL) {
            if (target->dist <= target->vars.actor.range && inReach) {
                obj->vars.player.attackChoice = 2;
                return;
            }
            if (obj->vars.player.lockTarget != NULL) {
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
            }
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
#else
INCLUDE_ASM("src/game/world/game", Player_ChooseAttack);
#endif

/* Loads the HUD pictures into their gIconTable slots (allocation tag 3). */
void Hud_LoadPictures(void) {
    SetAllocTag(3);
    gIconTable[0] = Resource_Load(RES(0x496, 0x478));
    gIconTable[1] = Resource_Load(RES(0x497, 0x479));
    gIconTable[2] = Resource_Load(RES(0x806, 0x7E6));
    gIconTable[15] = Resource_Load(RES(0x171, 0x173));
    gIconTable[16] = Resource_Load(RES(0x175, 0x177));
    gIconTable[17] = Resource_Load(RES(0x16F, 0x171));
    gIconTable[18] = Resource_Load(RES(0x172, 0x174));
    gIconTable[19] = Resource_Load(RES(0x170, 0x172));
    gIconTable[20] = Resource_Load(RES(0x176, 0x178));
    gIconTable[21] = Resource_Load(RES(0x173, 0x175));
    gIconTable[22] = Resource_Load(RES(0x174, 0x176));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[22]), 0);
    gIconTable[23] = Resource_Load(RES(0x22E, 0x22F));
    gIconTable[24] = Resource_Load(RES(0x22F, 0x230));
    gIconTable[25] = Resource_Load(RES(0x230, 0x231));
    gIconTable[26] = Resource_Load(RES(0x231, 0x232));
    SetAllocTag(1);
}

/* Loads the models of the breakable objects (slots 0x40..0x4A) and creates one hidden model
 * actor (type 0xB, 1/16 scale) for each in gBreakableActors: [kind] for kinds 0..7, then the break
 * pieces of kinds 0..2 in [8..10] ([7] is the piece of kind 7). */
void Breakables_LoadModels(void) {
    Object *obj;

    Model_SetRgba16Repeat(0);
    Resource_LoadModel(0x40, RES(0x7FA, 0x7DA));
    Resource_LoadModel(0x41, RES(0x7FD, 0x7DD));
    Resource_LoadModel(0x42, RES(0x7FB, 0x7DB));
    Resource_LoadModel(0x43, RES(0x7FF, 0x7DF));
    Resource_LoadModel(0x44, RES(0x7FC, 0x7DC));
    Resource_LoadModel(0x45, RES(0x801, 0x7E1));
    Resource_LoadModel(0x46, RES(0x851, 0x831));
    Resource_LoadModel(0x47, RES(0x852, 0x832));
    Resource_LoadModel(0x48, RES(0x853, 0x833));
    Resource_LoadModel(0x49, RES(0x60D, 0x5EE));
    Resource_LoadModel(0x4A, RES(0x1AA, 0x1AC));
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(3, RES(0x7FE, 0x7DE), 0);
    Resource_LoadSka(4, RES(0x800, 0x7E0), 0);
    Resource_LoadSka(5, RES(0x802, 0x7E2), 0);
    Resource_LoadSka(6, RES(0x1AB, 0x1AD), 0);
    obj = ModelActor_Create(0x40, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    gBreakableActors[0] = obj;
    obj = ModelActor_Create(0x42, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[1] = obj;
    obj = ModelActor_Create(0x44, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[2] = obj;
    obj = ModelActor_Create(0x46, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[3] = obj;
    obj = ModelActor_Create(0x47, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[4] = obj;
    obj = ModelActor_Create(0x48, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[5] = obj;
    obj = ModelActor_Create(0x49, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[6] = obj;
    obj = ModelActor_Create(0x4A, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[7] = obj;
    obj = ModelActor_Create(0x41, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[8] = obj;
    obj = ModelActor_Create(0x43, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[9] = obj;
    obj = ModelActor_Create(0x45, 0, 0, 0);
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->type = 0xB;
    obj->collision = 0;
    gBreakableActors[10] = obj;
}

/* Per-frame function set by mojo kind 0x56 (a falling block): once the player is within range (or at
 * once when range <= 0) it shakes the screen and starts the rumble sound; after delay
 * frames it moves by step per frame for moveFrames frames while shaking; then it stops the
 * sound and, with breakHealth > 0, becomes a breakable object (type 0x40) of that health. */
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
                obj->type = 0x40;
                obj->vars.fallingBlock.moveFrames = 0;
                obj->health = obj->maxHealth = obj->vars.fallingBlock.breakHealth;
            }
        }
    } else if (obj->vars.fallingBlock.range <= 0 || obj->vars.fallingBlock.range >= Obj_Distance(gPlayer, obj, 0, 1)) {
        ScreenShake(obj->vars.fallingBlock.shake);
        obj->vars.fallingBlock.countdown = obj->vars.fallingBlock.delay + 1;
        obj->sound = SoundEmitter_Create(0x15, 0, 0);
    }
}

/* Creates a model actor (type 0x48) of model slot `model` at (x, y, z). Model 0x38 also gets
 * its breaking piece (model slot 0x39) and breaks when the player comes near (CollapsingHut_Update). */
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
    obj->type = 0x48;
    obj->scale[0] = 1.0f;
    obj->scale[1] = 1.0f;
    obj->scale[2] = 1.0f;
    if (model == 0x38) {
        ModelActor_SetAnim(obj, 2, 0x100);
        obj->update = CollapsingHut_Update;
        ModelSlot_LoadWithGeom(0x39, RES(0x4E1, 0x4C3), 0, 0, 0, 1);
        piece = Obj_CreateModel(0x39);
        piece->draw = Obj_NoOp;
        piece->update = Obj_NoOp;
        piece->vars.prop.cullRange = gDefaultDrawRange;
        piece->renderState = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
        piece->type = 3;
        piece->collision = 0;
        piece->worldPos[0] = fx;
        piece->worldPos[1] = fy;
        piece->worldPos[2] = fz;
        obj->vars.breakOnApproach.piece = piece;
    }
    return obj;
}

/* Per-frame function of model 0x38 (CollapsingHut_Create): when the player comes within range it
 * plays its animation once with sound 0x39; at the end it is replaced by its `piece`,
 * which fades out (Obj_StartFadeOut). */
/* NON_MATCHING: the ROM stores the piece's collision from a copy of the return value, not 1 */
#ifdef NON_MATCHING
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
            piece->alpha = 255;
            piece->rotZ = obj->rotZ;
            Obj_StartFadeOut(piece, 10, 6);
            obj->draw = Obj_NoOp;
            obj->destroy(obj);
        }
    } else if (obj->vars.breakOnApproach.range >= Obj_Distance(gPlayer, obj, 0, 1)) {
        Audio_PlaySfxAt(0x39, 0, 5000.0f, obj->worldPos, 0);
        obj->vars.breakOnApproach.started = 1;
        ModelActor_AnimOnce(obj);
    }
}
#else
INCLUDE_ASM("src/game/world/game", CollapsingHut_Update);
#endif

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
 * and, for model slot 0x69, destroys itself. */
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
            if (obj->vid == 0x69) {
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
 * item model is loaded into slot 0x69, some items use a fixed model slot. */
void Item_ShowPickup(s32 item) {
    u32 renderState = 0;
    s32 slot = 0x69;
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(4);
    switch (item) {
        case 0x3:
            Resource_LoadModelMode0(0x69, RES(0x521, 0x503), 0, 0);
            break;
        case 0x4:
            Resource_LoadModelMode0(0x69, RES(0x524, 0x506), 0, 0);
            break;
        case 0x5:
            Resource_LoadModelMode0(0x69, RES(0x572, 0x553), 0, 0);
            break;
        case 0x6:
            Resource_LoadModelMode0(0x69, RES(0x592, 0x573), 0, 0);
            break;
        case 0x7:
            Resource_LoadModelMode0(0x69, RES(0x5A1, 0x582), 0, 0);
            break;
        case 0xC:
            Resource_LoadModelMode0(0x69, RES(0x55F, 0x540), 0, 0);
            break;
        case 0xD:
            Resource_LoadModelMode0(0x69, RES(0x560, 0x541), 0, 0);
            break;
        case 0xE:
            Resource_LoadModelMode0(0x69, RES(0x561, 0x542), 0, 0);
            break;
        case 0xF:
            Resource_LoadModelMode0(0x69, RES(0x562, 0x543), 0, 0);
            break;
        case 0x10:
            Resource_LoadModelMode0(0x69, RES(0x563, 0x544), 0, 0);
            break;
        case 0x11:
            Resource_LoadModelMode0(0x69, RES(0x564, 0x545), 0, 0);
            break;
        case 0x12:
            Resource_LoadModelMode0(0x69, RES(0x549, 0x52A), 0, 0);
            break;
        case 0x13:
        case 0x14:
            Resource_LoadModelMode0(0x69, RES(0x554, 0x535), 0, 0);
            break;
        case 0x38:
            Resource_LoadModelMode0(0x69, RES(0x58D, 0x56E), 0, 0);
            break;
        case 0x15:
        case 0x16:
        case 0x17:
        case 0x18:
        case 0x19:
        case 0x1A:
        case 0x1B:
        case 0x1F:
        case 0x39:
        case 0x41:
        case 0x42:
        case 0x43:
        case 0x45:
            Resource_LoadModelMode0(0x69, RES(0x557, 0x538), 0, 0);
            break;
        case 0x1C:
            Resource_LoadModelMode0(0x69, RES(0x525, 0x507), 0, 0);
            break;
        case 0x1D:
            Resource_LoadModelMode0(0x69, RES(0x51E, 0x500), 0, 0);
            break;
        case 0x1E:
        case 0x44:
            Resource_LoadModelMode0(0x69, RES(0x54C, 0x52D), 0, 0);
            break;
        case 0x20:
            Resource_LoadModelMode0(0x69, RES(0x59E, 0x57F), 0, 0);
            break;
        case 0x21:
            Resource_LoadModelMode0(0x69, RES(0x591, 0x572), 0, 0);
            break;
        case 0x22:
            Resource_LoadModelMode0(0x69, RES(0x528, 0x50A), 0, 0);
            break;
        case 0x23:
            Resource_LoadModelMode0(0x69, RES(0x55A, 0x53B), 0, 0);
            break;
        case 0x24:
            Resource_LoadModelMode0(0x69, RES(0x579, 0x55A), 0, 0);
            break;
        case 0x25:
            Resource_LoadModelMode0(0x69, RES(0x57A, 0x55B), 0, 0);
            break;
        case 0x26:
            Resource_LoadModelMode0(0x69, RES(0x57B, 0x55C), 0, 0);
            break;
        case 0x27:
            Resource_LoadModelMode0(0x69, RES(0x57C, 0x55D), 0, 0);
            break;
        case 0x28:
            Resource_LoadModelMode0(0x69, RES(0x57D, 0x55E), 0, 0);
            break;
        case 0x29:
            Resource_LoadModelMode0(0x69, RES(0x57E, 0x55F), 0, 0);
            break;
        case 0x32:
            Resource_LoadModelMode0(0x69, RES(0x598, 0x579), 0, 0);
            break;
        case 0x31:
            Resource_LoadModelMode0(0x69, RES(0x59B, 0x57C), 0, 0);
            break;
        case 0x34:
            Resource_LoadModelMode0(0x69, RES(0x5A4, 0x585), 0, 0);
            break;
        case 0x33:
            Resource_LoadModelMode0(0x69, RES(0x5A7, 0x588), 0, 0);
            break;
        case 0x2E:
            Resource_LoadModelMode0(0x69, RES(0x590, 0x571), 0, 0);
            break;
        case 0x2F:
            Resource_LoadModelMode0(0x69, RES(0x590, 0x571), 0, 0);
            break;
        case 0x30:
            Resource_LoadModelMode0(0x69, RES(0x575, 0x556), 0, 0);
            break;
        case 0x3B:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = 0x59;
            break;
        case 0x3C:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = 0x5A;
            break;
        case 0x3D:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = 0x5B;
            break;
        case 0x3E:
            renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            slot = 0x5C;
            break;
        case 0x2A:
            Resource_LoadModelMode0(0x69, RES(0x51B, 0x4FD), 0, 0);
            break;
        case 0x2B:
            renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
            Resource_LoadModelMode0(0x69, RES(0x567, 0x548), 0, 0);
            break;
        case 0x2C:
            Resource_LoadModelMode0(0x69, RES(0x56F, 0x550), 0, 0);
            break;
        case 0x2D:
            Resource_LoadModelMode0(0x69, RES(0x56C, 0x54D), 0, 0);
            break;
        case 0x47:
            Resource_LoadModelMode0(0x69, RES(0x53E, 0x51F), 0, 0);
            break;
        case 0x48:
            Resource_LoadModelMode0(0x69, RES(0x535, 0x516), 0, 0);
            break;
        case 0x49:
            Resource_LoadModelMode0(0x69, RES(0x538, 0x519), 0, 0);
            break;
        case 0x4A:
            Resource_LoadModelMode0(0x69, RES(0x53B, 0x51C), 0, 0);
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
    obj->type = 8;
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

/* Areas 0x18..0x2B and 0x37..0x3B: entering or leaving one fades through black and saves or
 * restores the camera. */
#define AREA_IS_INSIDE(area) (IN_RANGE(area, 0x18, 0x2C) || IN_RANGE(area, 0x37, 0x3C))
#define AREA_CROSSES_INSIDE(a, b)                                       \
    (IN_RANGE(a, 0x18, 0x2C) || IN_RANGE(b, 0x18, 0x2C) ||              \
     IN_RANGE(a, 0x37, 0x3C) || IN_RANGE(b, 0x37, 0x3C))

/* Per-frame function of a warp (mojo kind 0x53, "WARP"/"CUBE"; `area`: area it leads to,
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
                    Audio_PlaySfxAt(0x63, 0, 5000.0f, gPlayer->worldPos, 0);
                }
                D_800C8174 = 1;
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
                    gCamera->type = 7;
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
                if (wasInside || D_800BDDB0 != 0) {
                    D_800BDDB0 = 0;
                    Camera_Restore();
                    if (gCurrentArea == 0x12) {
                        gCamera->vars.camera.target = gPlayer;
                    }
                } else {
                    gCamera->unk_28 = -1;
                    Camera_SetMode(gCamera, 2, 1);
                }
            } else {
                D_800BDD50 = 0;
            }
            D_800C8174 = 0;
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

/* Takes control from the player: clears its groundState (kept at -1, and at -2 in area 0xC) and
 * sets the idle per-frame function of its type. */
void Player_TakeControl(Object *obj) {
    if (obj->vars.player.groundState != -1 && (obj->vars.player.groundState != -2 || gCurrentArea != 0xC)) {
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

/* Per-frame function of a chest (mojo kinds 0x4F/0x52, ")CHEST"): plays animation 7 or 8 once
 * when gDialogVars.chestOpen / chestClose name this chest (number). */
void Chest_Update(Object *obj) {
    if (obj->anim == 7 || obj->anim == 8) {
        ModelActor_AnimOnce(obj);
    }
    if (gDialogVars.chestOpen == obj->vars.chest.number) {
        ModelActor_SetAnim(obj, 7, 0x100);
        gDialogVars.chestOpen = -1;
    } else if (gDialogVars.chestClose == obj->vars.chest.number) {
        ModelActor_SetAnim(obj, 8, 0x100);
        gDialogVars.chestClose = -1;
    }
}

/* Builds the dialog names of an area: D_800C7FA8[i] "DLROOM_<room>_<i>" in the inside areas
 * (rooms numbered from area 0x18), else "DLV<first 4 letters of the area name>_<i>", and
 * gChestDialogNames[i] "DLCHEST_<area name>_<i>", for i 0..15. */
/* NON_MATCHING: the ROM keeps area * 20 and the name table in separate registers */
#ifdef NON_MATCHING
void Area_MakeDialogNames(s32 area) {
    char prefix[16];
    s32 i;
    s32 n;

    for (i = 0; i < 16; i++) {
        if ((area >= 0x18 && area < 0x2C) || (area >= 0x37 && area < 0x3C)) {
            sprintf(D_800C7FA8[i], "DLROOM_%d_%d", area - 0x17, i);
        } else {
            n = 4;
            if ((u32)strlen(gLevelTable[area].name) < 5) {
                n = strlen(gLevelTable[area].name);
            }
            strncpy(prefix, strupr(gLevelTable[area].name), n);
            sprintf(D_800C7FA8[i], "DLV%s_%d", prefix, i);
        }
    }
    for (i = 0; i < 16; i++) {
        sprintf(gChestDialogNames[i], "DLCHEST_%s_%d", strupr(gLevelTable[area].name), i);
    }
}
#else
INCLUDE_ASM("src/game/world/game", Area_MakeDialogNames);
#endif

/* Crushes the player (sound 0x2A-0x2C at most every 8 frames, a hurt animation). */
#define CRUSH_PLAYER()                                                                         \
    if (gPlayer->cooldown == 0) {                                                             \
        Audio_PlaySfxAt(guRandom() % 3 + 0x2A, 1, 4000.0f, gPlayer->worldPos, 0);             \
        gPlayer->cooldown = 8;                                                                \
    }                                                                                          \
    if (guRandom() & 1) {                                                                      \
        ModelActor_SetAnim(gPlayer, 0x14A, 0x100);                                          \
    } else {                                                                                   \
        ModelActor_SetAnim(gPlayer, 0x14B, 0x100);                                          \
    }                                                                                          \
    gPlayerInvulnTimer = 50;                                                                           \
    gPlayerInvulnBlink = 1;                                                                            \
    gPlayer->vars.player.actionState = 7

/* Per-frame function of a moving trap (mojo kind 0x50: "LBBLADE", "LBSLAB", "LBSPIK") along `axis`,
 * `distance` units from its start (startX..startZ) at speed `speedOut` out and `speedBack` back,
 * waiting `waitStart` / `waitFar` ticks at the ends (by `state`; first start after `startDelay`;
 * moves only in the player's `sector`). It carries the player standing on it, pushes the player out
 * of its box, and with damage > 0 crushes the player on its leading side (`crushSides`) for
 * `damage`. sound is its sound emitter. */
/* NON_MATCHING: the moved distance is made absolute before moved/distance are loaded */
#ifdef NON_MATCHING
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
    s32 moved;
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
            moved = prev - *pos;
            if (moved < 0) {
                moved = -moved;
            }
            obj->vars.movingTrap.moved += moved;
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
            moved = prev - *pos;
            if (moved < 0) {
                moved = -moved;
            }
            obj->vars.movingTrap.moved += moved;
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
    if (D_800BCC74 == (s32)obj && crushes && gPlayerInvulnTimer == 0 && !Obj_TakeDamage(NULL, gPlayer, obj->vars.movingTrap.damage)) {
        CRUSH_PLAYER();
    }
    if (gPlayer->health <= 0) {
        obj->update = Obj_NoOp;
    }
}
#else
INCLUDE_ASM("src/game/world/game", MovingTrap_Update);
#endif

/* Leaves the current area: frees its resources and those of the players and effects. */
void Area_Leave(void) {
    D_800A8684 = 1;
    gIconTable[SLOT_HUD_ITEM] = 0;
    func_8001B010();
    Level_DestroyObjects(gCurrentArea);
    DelayLoop();
    Resource_FreeTag(gCurrentArea + 0x11);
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
    D_800BDD50 = 1;
    gThrownObject = 0;
    gDialogVars.unk_70 = -1;
    gCameraFov = 45.0f;
    memset((char *)gDialogVars.areaVars, 0, sizeof(gDialogVars.areaVars));
    gDialogVars.chestOpen = -1;
    gDialogVars.chestClose = -1;
    gDialogVars.rocksThrown = 0;
    gDialogVars.cameraCut = -1;
    gDialogVars.cameraRestore = 0;
    gIconTable[SLOT_GAME_OVER] = 0;
    gIconTable[SLOT_GAME_OVER + 1] = 0;
    gWadeRipple = 0;
    gHitEffect = 0;
    gDeltaTicks = 0;
    D_80145EEC = 0;
    D_801460E8 = 0;
    gTriggerCount = 0;
    gShadowCount = 0;
    gSwitchObjectCount = 0;
    D_800BD364 = 0;
    D_800BCCAC = 0;
    D_800BD2EC = 0;
    D_800BCCB4 = 0;
    gWarriorAnimSet1Loaded = 0;
    gWarriorAnimSet2Loaded = 0;
    memset((char *)gTriggers, 0, sizeof(gTriggers));
    memset((char *)D_800BDA98, 0, 0x28);
    gSectorMax = 0;
    memset((char *)gSectors, 0, 32 * sizeof(Sector));
    Story_ClearObjects();
    for (i = 7; i >= 0; i--) {
        gSpawnGroupKills[i] = 0;
    }
    D_800B5410 = -1500;
}

/* Per-frame function of a target in the Mnemosyne fight (mojo kind 0x4A, "MNTARGT1-6"; `number`:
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

/* Per-frame function of a spout in the Mnemosyne fight (mojo kind 0x49, "MNSPOUT1-4"; `number`:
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
            Audio_PlaySfxAt(0xE, 2, 7000.0f, obj->worldPos, 0);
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

/* Per-frame function of a door of the Mnemosyne arena (mojo kind 0x48, "MNDOOR1-4"; `number`: 1-4,
 * sound: its sound emitter): once gDialogVars.mnemStep reaches 3 it waits 30 frames, then (door 1
 * starting the particle generator `effect`) slides outwards 2300 units, advancing the fight; once
 * mnemStep reaches 20 it snaps back to its end position with sound 0x5C. */
void MnemDoor_Update(Object *obj) {
    f32 offset[3] = { -14.0f, -1263.0f, -23.0f };
    s32 state = obj->vars.mnemDoor.state;

    switch (state) {
        case 0:
            if (gDialogVars.mnemStep >= 3) {
                Audio_PlaySfxAt(0x1A, 1, 7000.0f, gBoss->worldPos, 0);
                state = 1;
                obj->vars.mnemDoor.counter = gFrameCount;
            }
            break;
        case 1:
            if (gDialogVars.mnemStep >= 20) {
                if (obj->vars.mnemDoor.number == 1) {
                    obj->vars.mnemDoor.effect = ParticleGen_Create(0x4E, offset, 0, 150, 10, 2, (Object *)0x47E, NULL,
                                                     300, 200, 1000, (void *)8, 4);
                }
                state = 3;
            } else if (gFrameCount - obj->vars.mnemDoor.counter > 30) {
                if (obj->vars.mnemDoor.number == 1) {
                    obj->vars.mnemDoor.effect = ParticleGen_Create(0x4E, offset, 0, 150, 10, 2, NULL, NULL, 300, 200,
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
            Audio_PlaySfxAt(0x5C, 2, 7000.0f, obj->worldPos, 0);
            break;
    }
    obj->vars.mnemDoor.state = state;
}

/* Per-frame function of a water column in the Mnemosyne fight (mojo kind 0x47, "MNGWATR1-6";
 * `number`: 1-14): at fight steps 8, 9, 11, 12, 14, 15 and 17 the next two columns start in turn
 * (gDialogVars.mnemPillars counts the started ones), each growing to 26880 in x scale over 26 frames
 * with sound 0x15. */
/* NON_MATCHING: cross-jumping of the sound calls differs (step 8 keeps its own call) */
#ifdef NON_MATCHING
void MnemWater_Update(Object *obj) {
    switch (gDialogVars.mnemStep) {
        case 8:
            if ((obj->vars.mnemWater.number == 1 && gDialogVars.mnemPillars == 0) || (obj->vars.mnemWater.number == 2 && gDialogVars.mnemPillars == 1)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 9:
            if ((obj->vars.mnemWater.number == 3 && gDialogVars.mnemPillars == 2) || (obj->vars.mnemWater.number == 4 && gDialogVars.mnemPillars == 3)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 11:
            if ((obj->vars.mnemWater.number == 5 && gDialogVars.mnemPillars == 4) || (obj->vars.mnemWater.number == 6 && gDialogVars.mnemPillars == 5)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 12:
            if ((obj->vars.mnemWater.number == 7 && gDialogVars.mnemPillars == 6) || (obj->vars.mnemWater.number == 8 && gDialogVars.mnemPillars == 7)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 14:
            if ((obj->vars.mnemWater.number == 9 && gDialogVars.mnemPillars == 8) || (obj->vars.mnemWater.number == 10 && gDialogVars.mnemPillars == 9)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 15:
            if ((obj->vars.mnemWater.number == 11 && gDialogVars.mnemPillars == 10) ||
                (obj->vars.mnemWater.number == 12 && gDialogVars.mnemPillars == 11)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
        case 17:
            if ((obj->vars.mnemWater.number == 13 && gDialogVars.mnemPillars == 12) ||
                (obj->vars.mnemWater.number == 14 && gDialogVars.mnemPillars == 13)) {
                Audio_PlaySfxAt(0x15, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnemWater.growing = 1;
            }
            break;
    }
    if (obj->vars.mnemWater.growing == 1) {
        switch (obj->vars.mnemWater.number) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
                break;
        }
        obj->scale[0] += 1024.0f;
        if (obj->scale[0] > 26880.0f) {
            obj->vars.mnemWater.fullFrames++;
            if (obj->vars.mnemWater.fullFrames > 25) {
                obj->scale[0] = 26880.0f;
                gDialogVars.mnemPillars++;
                obj->update = Obj_NoOp;
            }
        }
    }
}
#else
INCLUDE_ASM("src/game/world/game", MnemWater_Update);
#endif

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
/* NON_MATCHING: velocity and position loads and stores are scheduled differently */
#ifdef NON_MATCHING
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
        sSlideStickAngle = iatan2(gContStickX[0], gContStickY[0]);
        sSlideStickMoved = 0;
        sSlideOnFlat = 0;
        sSlideStickStrength = obj->vars.player.stickSpeed;
        STICK_QUADRANT(sSlideStickQuadrant, sSlideStickAngle);
        return;
    }
    if (sSlideStickMoved == 0) {
        obj->vars.player.stickSpeed = isqrt(gContStickX[0] * gContStickX[0] + gContStickY[0] * gContStickY[0]);
        if (obj->vars.player.stickSpeed > 20) {
            angle = iatan2(gContStickX[0], gContStickY[0]);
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
                        ModelActor_SwitchAnim(obj, 0x159, speed * 4);
                    } else if (speed > 30) {
                        if (obj->lastAnim == 0x157 || obj->lastAnim == 0x176) {
                            ModelActor_SwitchAnimBlend(obj, 0x158, speed * 8, 2, 1.0f);
                        } else {
                            ModelActor_SwitchAnim(obj, 0x158, speed * 8);
                        }
                    } else if (obj->lastAnim == 0x156) {
                        if (obj->vars.player.groundState == -4) {
                            ModelActor_RestartAnim(obj, 0x176, speed * 13);
                        } else {
                            ModelActor_RestartAnim(obj, 0x157, speed * 13);
                        }
                    } else if (obj->vars.player.groundState == -4) {
                        ModelActor_SwitchAnim(obj, 0x176, speed * 13);
                    } else {
                        ModelActor_SwitchAnim(obj, 0x157, speed * 13);
                    }
                } else {
                    ModelActor_SwitchAnim(obj, 0x156, 0x100);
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
                        ModelActor_SwitchAnim(obj, 0x7C, speed * 4);
                    } else if (speed > 25) {
                        if (obj->lastAnim == 0x7D) {
                            ModelActor_SwitchAnimBlend(obj, 0x79, speed * 8, 2, 1.0f);
                        } else {
                            ModelActor_SwitchAnim(obj, 0x79, speed * 8);
                        }
                    } else if (obj->lastAnim == 0x73) {
                        ModelActor_RestartAnim(obj, 0x7D, speed * 19);
                    } else {
                        ModelActor_SwitchAnim(obj, 0x7D, speed * 19);
                    }
                } else {
                    ModelActor_SwitchAnim(obj, 0x73, 0x100);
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
                        ModelActor_SwitchAnim(obj, 0x61, speed * 8);
                    } else if (speed > 20) {
                        if (obj->lastAnim == 0x60) {
                            ModelActor_SwitchAnimBlend(obj, 0x61, speed * 12, 2, 1.0f);
                        } else {
                            ModelActor_SwitchAnim(obj, 0x61, speed * 12);
                        }
                    } else if (obj->lastAnim == 0x62) {
                        ModelActor_RestartAnim(obj, 0x60, speed * 26);
                    } else {
                        ModelActor_SwitchAnim(obj, 0x60, speed * 26);
                    }
                } else {
                    ModelActor_SwitchAnim(obj, 0x62, 0x100);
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
        obj->worldPos[1] += obj->vel[1];
        obj->worldPos[0] += obj->vel[0];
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
        if (!landed && gFloorObject == NULL) {
            obj->floorNormal[0] = 0.0f;
            obj->floorNormal[1] = 0.0f;
            obj->floorNormal[2] = 0.0f;
        } else {
            obj->worldPos[1] = gFloorY;
            if (gFloorObject == NULL || obj->floorNormal[1] >= 0.8) {
                sSlideOnFlat = 1;
            }
        }
    }
}
#else
INCLUDE_ASM("src/game/world/game", Player_Slide);
#endif

/* Hits `target` (a player) from `obj` when it is alive and within 450: 360 damage through
 * Obj_TakeDamage, else the hit reaction of its player type; plays sound 0x1A on a hit at most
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
            Audio_PlaySfxAt(0x1A, 1, 0.0f, NULL, 0);
            obj->cooldown = 5;
        }
    }
}

/* Game over (per-frame function of the dead player): stops rumble and sound, frees the HUD
 * pictures and loads the game-over picture; the screen fades to black (Hud_Update) and
 * after 120 frames the game restarts in area 0x2C. */
void GameOver_Update(Object *obj) {
    if (gIconTable[SLOT_GAME_OVER] == 0) {
        Rumble_SendCmd(5, 0);
        gCameraFov = 45.0f;
        Audio_SendCmd(4, 0);
        gGameOver = 1;
        sGameOverTimer = 0;
        obj->update = GameOver_Update;
        Resource_FreeTag(3);
        DelayLoop();
        free(gPauseHeapReserve);
        SetAllocTag(3);
        gIconTable[SLOT_GAME_OVER] = Resource_Load(RES(0x42D, 0x40F));
        gIconTable[SLOT_GAME_OVER + 1] = Resource_Load(RES(0x42C, 0x40E));
        Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_GAME_OVER + 1]), 0);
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
        Area_Enter(0x2C, 1);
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
        D_800BDDB0 = 0;
        gCamera->unk_28 = -1;
        Camera_SetMode(gCamera, 2, 1);
    } else {
        D_800BDD50 = 0;
    }
}

/* Loads the icon of `item` (an image and its TLUT) into gIconTable[slot] and [slot + 1] and
 * makes the TLUT opaque; items without an icon of their own share one. */
void Item_LoadIcon(s32 slot, s32 item) {
    s32 unused[2];
    s32 opaque = TRUE;

    switch (item) {
        case 0x0:
            gIconTable[slot] = Resource_Load(RES(0x55E, 0x53F));
            gIconTable[slot + 1] = Resource_Load(RES(0x55D, 0x53E));
            break;
        case 0x4:
            gIconTable[slot] = Resource_Load(RES(0x523, 0x505));
            gIconTable[slot + 1] = Resource_Load(RES(0x522, 0x504));
            break;
        case 0x5:
            gIconTable[slot] = Resource_Load(RES(0x571, 0x552));
            gIconTable[slot + 1] = Resource_Load(RES(0x570, 0x551));
            break;
        case 0x6:
            gIconTable[slot] = Resource_Load(RES(0x55C, 0x53D));
            gIconTable[slot + 1] = Resource_Load(RES(0x55B, 0x53C));
            break;
        case 0x7:
            gIconTable[slot] = Resource_Load(RES(0x5A0, 0x581));
            gIconTable[slot + 1] = Resource_Load(RES(0x59F, 0x580));
            break;
        case 0x8:
            gIconTable[slot] = Resource_Load(RES(0x594, 0x575));
            gIconTable[slot + 1] = Resource_Load(RES(0x593, 0x574));
            break;
        case 0x1C:
            gIconTable[slot] = Resource_Load(RES(0x520, 0x502));
            gIconTable[slot + 1] = Resource_Load(RES(0x51F, 0x501));
            break;
        case 0x44:
            gIconTable[slot] = Resource_Load(RES(0x54F, 0x530));
            gIconTable[slot + 1] = Resource_Load(RES(0x54E, 0x52F));
            break;
        case 0x1E:
            gIconTable[slot] = Resource_Load(RES(0x551, 0x532));
            gIconTable[slot + 1] = Resource_Load(RES(0x550, 0x531));
            break;
        case 0x3F:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x40:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x46:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x13:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x23:
            gIconTable[slot] = Resource_Load(RES(0x559, 0x53A));
            gIconTable[slot + 1] = Resource_Load(RES(0x558, 0x539));
            break;
        case 0x15:
        case 0x16:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x17:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x18:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x19:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x1A:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x1B:
        case 0x35:
        case 0x36:
        case 0x3A:
        case 0x41:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x42:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x43:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x45:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x47:
            gIconTable[slot] = Resource_Load(RES(0x53D, 0x51E));
            gIconTable[slot + 1] = Resource_Load(RES(0x53C, 0x51D));
            break;
        case 0x48:
            gIconTable[slot] = Resource_Load(RES(0x534, 0x515));
            gIconTable[slot + 1] = Resource_Load(RES(0x533, 0x514));
            break;
        case 0x49:
            gIconTable[slot] = Resource_Load(RES(0x537, 0x518));
            gIconTable[slot + 1] = Resource_Load(RES(0x536, 0x517));
            break;
        case 0x4A:
            gIconTable[slot] = Resource_Load(RES(0x53A, 0x51B));
            gIconTable[slot + 1] = Resource_Load(RES(0x539, 0x51A));
            break;
        case 0x1F:
        case 0x39:
        case 0x4B:
        case 0x4C:
        case 0x4D:
        case 0x4E:
        case 0x4F:
        case 0x50:
        case 0x51:
        case 0x52:
        case 0x53:
        case 0x54:
        case 0x55:
        case 0x56:
        case 0x57:
        case 0x58:
        case 0x59:
        case 0x5A:
            gIconTable[slot] = Resource_Load(RES(0x553, 0x534));
            gIconTable[slot + 1] = Resource_Load(RES(0x552, 0x533));
            break;
        case 0x20:
            gIconTable[slot] = Resource_Load(RES(0x59D, 0x57E));
            gIconTable[slot + 1] = Resource_Load(RES(0x59C, 0x57D));
            break;
        case 0x21:
            gIconTable[slot] = Resource_Load(RES(0x540, 0x521));
            gIconTable[slot + 1] = Resource_Load(RES(0x53F, 0x520));
            break;
        case 0x22:
            gIconTable[slot] = Resource_Load(RES(0x527, 0x509));
            gIconTable[slot + 1] = Resource_Load(RES(0x526, 0x508));
            break;
        case 0x2F:
            gIconTable[slot] = Resource_Load(RES(0x58F, 0x570));
            gIconTable[slot + 1] = Resource_Load(RES(0x58E, 0x56F));
            break;
        case 0x2E:
            gIconTable[slot] = Resource_Load(RES(0x58F, 0x570));
            gIconTable[slot + 1] = Resource_Load(RES(0x58E, 0x56F));
            break;
        case 0x30:
            gIconTable[slot] = Resource_Load(RES(0x574, 0x555));
            gIconTable[slot + 1] = Resource_Load(RES(0x573, 0x554));
            break;
        case 0x38:
            gIconTable[slot] = Resource_Load(RES(0x58C, 0x56D));
            gIconTable[slot + 1] = Resource_Load(RES(0x58B, 0x56C));
            break;
        case 0x14:
            gIconTable[slot] = Resource_Load(RES(0x556, 0x537));
            gIconTable[slot + 1] = Resource_Load(RES(0x555, 0x536));
            break;
        case 0x31:
            gIconTable[slot] = Resource_Load(RES(0x59A, 0x57B));
            gIconTable[slot + 1] = Resource_Load(RES(0x599, 0x57A));
            break;
        case 0x32:
            gIconTable[slot] = Resource_Load(RES(0x597, 0x578));
            gIconTable[slot + 1] = Resource_Load(RES(0x596, 0x577));
            break;
        case 0x33:
            gIconTable[slot] = Resource_Load(RES(0x5A6, 0x587));
            gIconTable[slot + 1] = Resource_Load(RES(0x5A5, 0x586));
            break;
        case 0x34:
            gIconTable[slot] = Resource_Load(RES(0x5A3, 0x584));
            gIconTable[slot + 1] = Resource_Load(RES(0x5A2, 0x583));
            break;
        case 0x2A:
            gIconTable[slot] = Resource_Load(RES(0x51A, 0x4FC));
            gIconTable[slot + 1] = Resource_Load(RES(0x519, 0x4FB));
            break;
        case 0x2B:
            gIconTable[slot] = Resource_Load(RES(0x566, 0x547));
            gIconTable[slot + 1] = Resource_Load(RES(0x565, 0x546));
            break;
        case 0x2C:
            gIconTable[slot] = Resource_Load(RES(0x56E, 0x54F));
            gIconTable[slot + 1] = Resource_Load(RES(0x56D, 0x54E));
            break;
        case 0x2D:
            gIconTable[slot] = Resource_Load(RES(0x56B, 0x54C));
            gIconTable[slot + 1] = Resource_Load(RES(0x56A, 0x54B));
            break;
        case 0x12:
            gIconTable[slot] = Resource_Load(RES(0x54B, 0x52C));
            gIconTable[slot + 1] = Resource_Load(RES(0x54A, 0x52B));
            break;
        case 0x1:
        case 0x2:
        case 0x3:
        case 0xC:
        case 0xD:
        case 0xE:
        case 0xF:
        case 0x10:
        case 0x11:
        case 0x1D:
        case 0x3B:
        case 0x3C:
        case 0x3D:
        case 0x3E:
            gIconTable[slot] = Resource_Load(RES(0x51D, 0x4FF));
            gIconTable[slot + 1] = Resource_Load(RES(0x51C, 0x4FE));
            break;
    }
    if (opaque) {
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[slot + 1]));
    }
}
