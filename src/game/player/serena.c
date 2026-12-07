#include "common.h"
#include "ultra64.h"
#include "types/actor.h"

static WalkPath gSerenaPath[1]; /* scripted walk path; area 0x3D's 11 points run past its end */

#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/actors/braxis.h"
#include "src/game/gfx/camera.h"
#include "src/game/core/cont.h"
#include "src/game/actors/cyclops.h"
#include "src/game/ui/dialog.h"
#include "src/game/actors/harpy.h"
#include "src/game/world/level.h"
#include "src/game/core/main.h"
#include "src/game/actors/minotaur.h"
#include "src/game/math/mtxf.h"
#include "src/game/actors/npc.h"
#include "src/game/world/object.h"
#include "src/game/ui/pause.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/core/rsc.h"
#include "src/game/core/rumble.h"
#include "src/game/core/string.h"
#include "src/game/actors/thief.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/actors/wolf.h"
#include "src/game/actors/satyr.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"
#include "src/game/player/serena.h"
#include "src/game/math/vecmath.h"
#include "src/game/actors/witch.h"
#include "types/actor.h"
#include "types/geometry.h"
#include "types/math.h"
#include "types/ska.h"

/* Serena, the Golden Hind (model slot 5): the player character of player type 5 (object type
 * 0xD, a bow fighter) and her idle form when another character is played (object type 0x31). */

/* Owned by other objects */
extern s32 gSectorWeather;
extern s32 gDemoEnded;
extern s32 gLockTargetPitch;              /* pitch to the locked target, -1 for none */
extern u16 gZPressFrame;
extern u16 gZPrevPressFrame;
extern s32 gStickIdleFrames;
extern Object *gSerenaWallObject;
extern Object *gScrollWallObject;
extern Object *gLastFloorObject;
extern s32 gAimPitch;
extern char gDialogNameBuf[];           /* dialog name buffer */
extern s32 gZLatch;
extern s32 gClimbAnimSpeed;
extern s32 gStickAngle;              /* stick angle */
extern s32 gStickWorldAngle;              /* stick angle in the world */
extern Object *gReadableObject;          /* readable object in front of the player */
extern s32 gZHeldFrames;              /* frames Z has been held */
extern s32 gLiftAnim;
extern s32 gJumpRequest;              /* jump requested (p2000: 2 = high jump) */
extern s32 gZPressed;              /* Z pressed this frame */
extern s32 gBHeldFrames;              /* frames B has been held */
extern s32 gLastShotFrame;              /* frame of the last shot */
extern s32 gLiftAnimTimer;

static s32 sSerenaStickLock = 0; /* stick locked to vertical until moved sideways */

/* Loads the model and the two animations shared by both forms. */
void Serena_LoadModel(void) {
    SetAllocTag(1);
    Model_SetRgba16Repeat(0);
    Resource_LoadModel(MSLOT_SERENA, MODEL_SERENA);
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(ANIM_UNK_95, SKA_UNK_1168, 0);
    Resource_LoadSka(ANIM_SERENA_IDLE, SKA_UNK_1155, 0);
}

/* Loads the player form's animations and HUD images, then the model. */
void Serena_LoadPlayer(void) {
    SetAllocTag(9);
    Resource_LoadSka(ANIM_SERENA_WALK, SKA_UNK_1171, 0);
    Resource_LoadSka(ANIM_SERENA_RUN, SKA_UNK_1160, 0);
    Resource_LoadSka(ANIM_SERENA_STRAFE_FORWARD, SKA_UNK_1173, 0);
    Resource_LoadSka(ANIM_SERENA_STRAFE_BACK, SKA_UNK_1172, 0);
    Resource_LoadSka(ANIM_SERENA_STRAFE_SIDE_1, SKA_UNK_1166, 0);
    Resource_LoadSka(ANIM_SERENA_STRAFE_SIDE_2, SKA_UNK_1167, 0);
    Resource_LoadSka(ANIM_SERENA_DRAW_BOW, SKA_UNK_1153, 0);
    Resource_LoadSka(ANIM_SERENA_AIM, SKA_UNK_1164, 0);
    Resource_LoadSka(ANIM_UNK_105, SKA_UNK_1165, 0);
    Resource_LoadSka(ANIM_SERENA_DEATH, SKA_UNK_1154, 0);
    Resource_LoadSka(ANIM_SERENA_STAGGER, SKA_UNK_1156, 0);
    Resource_LoadSka(ANIM_SERENA_KNOCKDOWN_FRONT, SKA_UNK_1162, 0);
    Resource_LoadSka(ANIM_SERENA_KNOCKDOWN_BACK, SKA_UNK_1163, 0);
    Resource_LoadSka(ANIM_SERENA_GETUP_FRONT, SKA_UNK_1157, 0);
    Resource_LoadSka(ANIM_SERENA_GETUP_BACK, SKA_UNK_1158, 0);
    Resource_LoadSka(ANIM_SERENA_SWIM, SKA_UNK_1169, 0);
    Resource_LoadSka(ANIM_SERENA_SWIM_IDLE, SKA_UNK_1170, 0);
    Resource_LoadSka(ANIM_SERENA_JUMP, SKA_UNK_1161, 0);
    gIconTable[ICON_UNK_229] = Resource_Load(CI8_UNK_537);
    gIconTable[ICON_UNK_230] = Resource_Load(CI8_UNK_539);
    gIconTable[ICON_UNK_228] = Resource_Load(IMAGE_UNK_462);
    gIconTable[ICON_UNK_227] = Resource_Load(IMAGE_UNK_461);
    gIconTable[ICON_UNK_231] = Resource_Load(TLUT_UNK_536);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_231]), 0);
    gIconTable[ICON_UNK_232] = Resource_Load(TLUT_UNK_538);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_232]), 0);
    SetAllocTag(1);
    Model_SetRgba16Repeat(0);
    Resource_LoadModel(MSLOT_SERENA, MODEL_SERENA);
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(ANIM_UNK_95, SKA_UNK_1168, 0);
    Resource_LoadSka(ANIM_SERENA_IDLE, SKA_UNK_1155, 0);
}

static char *gSerenaDialogs[59] = {
    NULL, NULL, NULL, NULL, NULL, "DLHIND_SAVE", NULL, NULL, NULL, NULL, NULL, "DLHIND_SEAPATH",
    NULL, NULL, NULL, NULL, NULL, NULL, "DLHIND_OLYMPUS", NULL, NULL, "DLHIND_FORGE", NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, "DLHIND_ROOM24",
}; /* dialog of the idle form's trigger, per area */
static u32 D_800B6BF0[5] = { 0 };
static f32 gAimBoxes[16][2][8][3] = {
    {
        {
            { -27.65f, 207.45f, 169.7f },
            { 29.55f, 207.45f, 169.7f },
            { 29.55f, 207.45f, 105.0f },
            { -27.65f, 207.45f, 105.0f },
            { -27.65f, 146.45f, 169.7f },
            { 29.55f, 146.45f, 169.7f },
            { 29.55f, 146.45f, 105.0f },
            { -27.65f, 146.45f, 105.0f },
        },
        {
            { -30.1f, 179.85f, 83.65f },
            { 30.7f, 179.85f, 83.65f },
            { 30.7f, 179.85f, -109.85f },
            { -30.1f, 179.85f, -109.85f },
            { -30.1f, 97.9f, 83.65f },
            { 30.7f, 97.9f, 83.65f },
            { 30.7f, 97.9f, -109.85f },
            { -30.1f, 97.9f, -109.85f },
        },
    },
    {
        {
            { -20.1f, 205.7f, 84.65f },
            { 20.15f, 205.7f, 84.65f },
            { 20.15f, 205.7f, 49.547f },
            { -20.1f, 205.7f, 49.547f },
            { -20.1f, 135.2f, 84.65f },
            { 20.15f, 135.2f, 84.65f },
            { 20.15f, 135.2f, 49.547f },
            { -20.1f, 135.2f, 49.547f },
        },
        {
            { -51.85f, 134.9f, 44.35f },
            { 55.95f, 134.9f, 44.35f },
            { 55.95f, 134.9f, -46.1f },
            { -51.85f, 134.9f, -46.1f },
            { -51.85f, -1.65f, 44.35f },
            { 55.95f, -1.65f, 44.35f },
            { 55.95f, -1.65f, -46.1f },
            { -51.85f, -1.65f, -46.1f },
        },
    },
    {
        {
            { -34.6f, 69.7f, -5.9f },
            { -34.6f, 69.7f, 45.55f },
            { 34.75f, 69.7f, 45.55f },
            { 34.75f, 69.7f, -5.9f },
            { -34.6f, 3.45f, -5.9f },
            { -34.6f, 3.45f, 45.55f },
            { 34.75f, 3.45f, 45.55f },
            { 34.75f, 3.45f, -5.9f },
        },
        {
            { -42.4f, -5.05f, -56.95f },
            { -42.4f, -5.05f, 15.6f },
            { 41.4f, -5.05f, 15.6f },
            { 41.4f, -5.05f, -56.95f },
            { -42.4f, -93.55f, -56.95f },
            { -42.4f, -93.55f, 15.6f },
            { 41.4f, -93.55f, 15.6f },
            { 41.4f, -93.55f, -56.95f },
        },
    },
    {
        {
            { -5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 5e+01f, -5e+01f },
            { -5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, -5e+01f },
        },
        {
            { -5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, -1.0f, -5e+01f },
            { -5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, -5e+01f },
        },
    },
    {
        {
            { -72.65f, 537.15f, 1043.05f },
            { -72.65f, 537.15f, 523.85f },
            { 72.65f, 537.15f, 523.85f },
            { 72.65f, 537.15f, 1043.05f },
            { -72.65f, 354.95f, 1043.05f },
            { -72.65f, 354.95f, 523.85f },
            { 72.65f, 354.95f, 523.85f },
            { 72.65f, 354.95f, 1043.05f },
        },
        {
            { -179.05f, 497.7f, 420.15f },
            { -179.05f, 497.7f, -171.35f },
            { 179.05f, 497.7f, -171.35f },
            { 179.05f, 497.7f, 420.15f },
            { -179.05f, 116.65f, 420.15f },
            { -179.05f, 116.65f, -171.35f },
            { 179.05f, 116.65f, -171.35f },
            { 179.05f, 116.65f, 420.15f },
        },
    },
    {
        {
            { -5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 5e+01f, -5e+01f },
            { -5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, -5e+01f },
        },
        {
            { -5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, -1.0f, -5e+01f },
            { -5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, -5e+01f },
        },
    },
    {
        {
            { -5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 5e+01f, -5e+01f },
            { -5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, -5e+01f },
        },
        {
            { -5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, -1.0f, -5e+01f },
            { -5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, -5e+01f },
        },
    },
    {
        {
            { -5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 5e+01f, -5e+01f },
            { -5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, -5e+01f },
        },
        {
            { -5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, -1.0f, -5e+01f },
            { -5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, -5e+01f },
        },
    },
    {
        {
            { -5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 5e+01f, -5e+01f },
            { -5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, -5e+01f },
        },
        {
            { -5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, -1.0f, -5e+01f },
            { -5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, -5e+01f },
        },
    },
    {
        {
            { -14.35f, 311.0f, 21.75f },
            { 13.95f, 311.0f, 21.75f },
            { 13.95f, 311.0f, -8.5f },
            { -14.35f, 311.0f, -8.5f },
            { -14.35f, 265.85f, 21.75f },
            { 13.95f, 265.85f, 21.75f },
            { 13.95f, 265.85f, -8.5f },
            { -14.35f, 265.85f, -8.5f },
        },
        {
            { -36.65f, 258.15f, 38.95f },
            { 36.45f, 258.15f, 38.95f },
            { 36.45f, 258.15f, -17.0f },
            { -36.65f, 258.15f, -17.0f },
            { -36.65f, 110.8f, 38.95f },
            { 36.45f, 110.8f, 38.95f },
            { 36.45f, 110.8f, -17.0f },
            { -36.65f, 110.8f, -17.0f },
        },
    },
    {
        {
            { -24.2f, 325.45f, -38.45f },
            { -24.2f, 325.45f, 25.05f },
            { 22.5f, 325.45f, 25.05f },
            { 22.5f, 325.45f, -38.45f },
            { -24.2f, 254.6f, -38.45f },
            { -24.2f, 254.6f, 25.05f },
            { 22.5f, 254.6f, 25.05f },
            { 22.5f, 254.6f, -38.45f },
        },
        {
            { -25.4f, 251.85f, -39.25f },
            { -25.4f, 251.85f, 24.5f },
            { 23.6f, 251.85f, 24.5f },
            { 23.6f, 251.85f, -39.25f },
            { -25.4f, -1.15f, -39.25f },
            { -25.4f, -1.15f, 24.5f },
            { 23.6f, -1.15f, 24.5f },
            { 23.6f, -1.15f, -39.25f },
        },
    },
    {
        {
            { -5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 5e+01f, -5e+01f },
            { -5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, -5e+01f },
        },
        {
            { -5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, -1.0f, -5e+01f },
            { -5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, -5e+01f },
        },
    },
    {
        {
            { -16.5f, 299.0f, 18.6f },
            { 15.7f, 299.0f, 18.6f },
            { 15.7f, 299.0f, -18.7f },
            { -16.5f, 299.0f, -18.7f },
            { -16.5f, 251.9f, 18.6f },
            { 15.7f, 251.9f, 18.6f },
            { 15.7f, 251.9f, -18.7f },
            { -16.5f, 251.9f, -18.7f },
        },
        {
            { -23.8f, 255.7f, 40.5f },
            { 33.4f, 255.7f, 40.5f },
            { 33.4f, 255.7f, -28.75f },
            { -23.8f, 255.7f, -28.75f },
            { -23.8f, 115.1f, 40.5f },
            { 33.4f, 115.1f, 40.5f },
            { 33.4f, 115.1f, -28.75f },
            { -23.8f, 115.1f, -28.75f },
        },
    },
    {
        {
            { -5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 5e+01f, -5e+01f },
            { -5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, -5e+01f },
        },
        {
            { -5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, -1.0f, -5e+01f },
            { -5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, -5e+01f },
        },
    },
    {
        {
            { -5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, 5e+01f },
            { 5e+01f, 1e+02f, -5e+01f },
            { -5e+01f, 5e+01f, -5e+01f },
            { -5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, 5e+01f },
            { 5e+01f, 5e+01f, -5e+01f },
        },
        {
            { -5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, 5e+01f },
            { 5e+01f, 4e+01f, -5e+01f },
            { -5e+01f, -1.0f, -5e+01f },
            { -5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, 5e+01f },
            { 5e+01f, -1.0f, -5e+01f },
        },
    },
    {
        {
            { -19.8f, 334.3f, 25.85f },
            { 18.75f, 334.3f, 25.85f },
            { 18.75f, 334.3f, -19.4f },
            { -19.8f, 334.3f, -19.4f },
            { -19.8f, 277.0f, 25.85f },
            { 18.75f, 277.0f, 25.85f },
            { 18.75f, 277.0f, -19.4f },
            { -19.8f, 277.0f, -19.4f },
        },
        {
            { -37.45f, 275.85f, 27.75f },
            { 28.45f, 275.85f, 27.75f },
            { 28.45f, 275.85f, -20.3f },
            { -37.45f, 275.85f, -20.3f },
            { -37.45f, 127.8f, 27.75f },
            { 28.45f, 127.8f, 27.75f },
            { 28.45f, 127.8f, -20.3f },
            { -37.45f, 127.8f, -20.3f },
        },
    },
}; /* aim boxes (head, body) of object types 0xF.., 8 corners */
static u32 D_800B7804 = 0;
static s32 sSerenaStepAPlayed = 0; /* footsteps: first step played */
static s32 sSerenaStepBPlayed = 0; /* footsteps: second step played */

/* Creates the idle form at (x, y, z), with the area's dialog trigger. */
Object *Serena_CreateNpc(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(MSLOT_SERENA, 0, 1551, 0);

    gModelSlotObj[5] = obj;
    gDialogCamTargets[11] = obj;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->anim = -1;
    obj->update = Serena_NpcUpdate;
    obj->type = OBJ_TYPE_SERENA_NPC;
    obj->alpha = 0xFF;
    obj->vars.serenaNpc.busy = 0;
    obj->priority = 1;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.serenaNpc.trigger = Trigger_Add(obj, 6, 1, 400, 0, gSerenaDialogs[gCurrentArea], NULL);
    gAimPitch = -0x2000;
    gAimGaugePitch = 0.0f;
    obj->vars.serenaNpc.range = 300;
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    return obj;
}

/* Turns `obj` (created elsewhere in model slot obj->vid) into the idle form at (x, y, z). */
Object *Serena_InitNpc(Object *obj, s32 x, s32 y, s32 z) {
    gModelSlotObj[obj->vid] = obj;
    gDialogCamTargets[11] = obj;
    obj->draw = ModelActor_Draw;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->update = Serena_NpcUpdate;
    obj->type = OBJ_TYPE_SERENA_NPC;
    obj->alpha = 0xFF;
    obj->vars.serenaNpc.busy = 0;
    obj->priority = 1;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.serenaNpc.trigger = Trigger_Add(obj, 6, 1, 400, 0, gSerenaDialogs[gCurrentArea], NULL);
    gAimPitch = -0x2000;
    gAimGaugePitch = 0.0f;
    obj->vars.serenaNpc.range = 300;
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    return obj;
}

/* Idle form, per frame, unless culled by distance (Actor_OutOfRange, range 3000): lands once on the
 * floor, faces the player and plays animation 0x62 unless a dialog animates it. */
void Serena_NpcUpdate(Object *obj) {
    f32 vy;

    if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 3000) == 0) {
        Obj_SavePos(obj);
        if (obj->vars.serenaNpc.landed == 0) {
            vy = obj->vel[1] - gDeltaTime * 11500.0f;
            gFloorY = obj->floorY;
            obj->vel[1] = vy;
            obj->worldPos[1] += vy * gDeltaTime;
            Obj_MoveAndLand(obj, 1);
            obj->vars.serenaNpc.landed = 1;
            obj->floorY = gFloorY;
            obj->worldPos[1] = gFloorY;
        }
        Obj_TurnToward(obj, gPlayer, 6);
        if (obj->dialogAnim == 1) {
            obj->dialogAnim = 0;
        } else {
            ModelActor_AnimLoop(obj);
            ModelActor_SetAnim(obj, ANIM_SERENA_IDLE, 256);
        }
    }
}

/* Creates the player form (object type 0xD, update Serena_Update). */
Object *Serena_Create(void) {
    Object *obj = ModelActor_Create(MSLOT_SERENA, 0, 1551, 0);

    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    gModelSlotObj[5] = obj;
    gDialogCamTargets[11] = obj;
    obj->priority = 1;
    obj->anim = -1;
    obj->update = Serena_Update;
    obj->type = OBJ_TYPE_PLAYER;
    obj->alpha = 0xFF;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->vars.serena.magicMode = 0;
    obj->vars.serena.groundState = 0;
    obj->vars.serena.busy = 0;
    obj->vars.serena.lockTarget = NULL;
    obj->vars.serena.unk_58 = -1;
    obj->vars.serena.interactIcon = -1;
    obj->floorY = 0.0f;
    obj->vars.serena.sector = -1;
    obj->vars.serena.knockedDown = 0;
    obj->vars.serena.attackerSlots = 1;
    gClimbAnimSpeed = 305;
    gLiftAnim = -1;
    gLiftAnimTimer = 0;
    gZPressed = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    Serena_InitPath(obj);
    gAimGaugePitch = 0.0f;
    gAimPitch = -0x2000;
    return obj;
}

/* Turns `obj` (created elsewhere in model slot obj->vid) into the player form. */
Object *Serena_Init(Object *obj) {
    obj->draw = ModelActor_Draw;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    gClimbAnimSpeed = 305;
    gLiftAnim = -1;
    gLiftAnimTimer = 0;
    gZPressed = 0;
    gModelSlotObj[obj->vid] = obj;
    gDialogCamTargets[11] = obj;
    obj->update = Serena_Update;
    obj->type = OBJ_TYPE_PLAYER;
    obj->alpha = 0xFF;
    obj->priority = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.serena.magicMode = 0;
    obj->vars.serena.groundState = 0;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->vars.serena.busy = 0;
    obj->vars.serena.lockTarget = NULL;
    obj->vars.serena.unk_58 = -1;
    obj->vars.serena.interactIcon = -1;
    obj->floorY = 0.0f;
    obj->vars.serena.sector = -1;
    obj->vars.serena.knockedDown = 0;
    obj->vars.serena.attackerSlots = 1;
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    Serena_InitPath(obj);
    gAimGaugePitch = 0.0f;
    gAimPitch = -0x2000;
    return obj;
}

/* Player death (update after health reaches 0): falls to the floor, then fades out sound,
 * music and the model; at the end frees the character's resources and calls GameOver_Update. */
void Serena_Die(Object *obj) {
    f32 vy;
    f32 y;
    f32 floor;

    ModelActor_AnimOnce(obj);
    ModelActor_SetAnim(obj, ANIM_SERENA_DEATH, 128);
    obj->vars.serena.actionState = 7;
    Camera_SetMode(gCamera, 12, 0);
    vy = obj->vel[1] - gDeltaTime * 5750.0f;
    y = obj->worldPos[1] + vy * gDeltaTime;
    floor = obj->floorY;
    obj->vel[1] = vy;
    obj->worldPos[1] = y;
    if (y < floor) {
        obj->worldPos[1] = floor;
        obj->vel[1] = 0.0f;
    }
    if (obj->animTime > 25.0f) {
        Audio_SetSfxFade(-(gSfxVolumeMax / 23));
        Audio_SetMusicFade(-(gMusicVolumeMax / 23));
        obj->priority = 8;
        obj->alpha -= 6;
    }
    Obj_SavePos(obj);
    if (obj->alpha < 2) {
        obj->alpha = 0;
        Resource_FreeTag(9);
        DelayLoop();
        obj->draw = Obj_NoOp;
        GameOver_Update(obj);
    }
}

/* Pitch angle (+0x2000) from the eye of `obj` to the head of `target` (Mnem targets and spouts:
 * their origin). */
s32 Serena_AimPitch(Object *obj, Object *target) {
    f32 d[3];
    s32 eye = 200;
    s32 head;

    if (obj->vid == MSLOT_SERENA) {
        eye = 275;
    }
    switch (target->vid) {
        case 1:
        case 2:
        case 3:
        case 4:
            head = 225;
            break;
        case 5:
            head = 165;
            break;
        default:
            switch (target->type) {
                default:
                    head = 230;
                    break;
                case OBJ_TYPE_MNEM_TARGET:
                case OBJ_TYPE_MNEM_SPOUT:
                    head = 0;
                    break;
            }
            break;
    }
    d[0] = target->worldPos[0] - obj->worldPos[0];
    d[1] = (target->worldPos[1] + head) - (obj->worldPos[1] + eye);
    d[2] = target->worldPos[2] - obj->worldPos[2];
    return WrapAngleS16(atan2s(d[1], sqrtf(d[0] * d[0] + d[2] * d[2]))) + 0x2000;
}

/* Jump: R (outside areas 0x18-0x2B and 0x37-0x3B) starts a jump from the ground (groundState 0 or
 * -3) with animation 0x72; then applies gravity, weaker while the jump (groundState 1) lasts. */
void Serena_Jump(Object *obj) {
    gJumpRequest = 0;
    if (!IN_RANGE(gCurrentArea, AREA_ROOM1, AREA_ROOM20 + 1) && !IN_RANGE(gCurrentArea, AREA_ROOM21, AREA_ROOM25 + 1) &&
        (gContPressed[CONTROLLER_1] & R_TRIG)) {
        gJumpRequest = 1;
    }
#if defined(VERSION_P2000)
    /* L: high jump */
    if (gContPressed[CONTROLLER_1] & L_TRIG) {
        gContPressed[CONTROLLER_1] &= ~L_TRIG;
        gJumpRequest = 2;
    }
#endif
    if (obj->vars.serena.actionState != 0) {
        gJumpRequest = 0;
    }
    if (gJumpRequest != 0 && (obj->vars.serena.groundState == 0 || obj->vars.serena.groundState == -3)) {
#if defined(VERSION_P2000)
        if (gJumpRequest == 2) {
            gJumpRequest = 1;
            obj->vel[1] = 7600.0f;
        } else {
            obj->vel[1] = 2700.0f;
        }
        obj->vars.serena.groundState = 1;
        obj->worldPos[1] += 1.0f;
#else
        obj->vars.serena.groundState = 1;
        obj->vel[1] = 2700.0f;
        obj->worldPos[1] += 1.0f;
#endif
        ModelActor_StartAnim(obj, ANIM_SERENA_JUMP, 256);
        obj->vars.serena.actionState = 0;
    }
    if (obj->vars.serena.groundState == 1) {
        obj->vel[1] = obj->vel[1] + gDeltaTime * 475.0f - gDeltaTime * 11500.0f;
    } else {
        obj->vel[1] -= gDeltaTime * 5750.0f;
    }
}

/* Player update (update) while in control: target pitch (gLockTargetPitch/gAimGaugeTargetPitch), buttons (A:
 * gInteractPressed, B and Z held counters), stickSpeed (0-82) and angle, the jump, movement
 * (strafing around the locked target, else turning towards the stick), the boss-arena limit,
 * the animation step and the actions (Serena_Actions), then floor handling: deadly floors,
 * water (groundState -2), coloured ground (-3, gSurfaceObject) with footprints and dust, steep slopes,
 * landing and falls (scream from 4000), the collision scan, death, triggers, sectors and the
 * A-button dialog of a readable object ("DLOBJ_<area>_<n>"). */
void Serena_Update(Object *obj) {
    Object *target;
    s32 busy;
    s32 animDone;
    s32 landed;
    s32 angle;
    s32 aim;
    s32 turn;
    s32 speed;
    s32 side;
    s32 every;
    f32 mag;
    f32 x;
    f32 height;
    f32 pitch;
    u8 color[3];
    s32 unused[4];

    if (gPauseScreen != 0) {
        return;
    }
    Obj_SavePos(obj);
    if (obj->vars.serena.attackerSlots == 1) {
        gNoAttackerFrames++;
    } else {
        if (gNoAttackerFrames > 300) {
            Audio_PlaySfxAt(SFX0_UNK_144, 0, 0.0f, NULL, 0);
        }
        gNoAttackerFrames = 0;
    }
    if (gCamera->unk_28 == 19) {
        if (gMnemAimTarget != 0 && Obj_InView(gCamera, gMnemAimTarget, 0x800, 0)) {
            obj->vars.serena.lockTarget = gMnemAimTarget;
        } else {
            obj->vars.serena.lockTarget = NULL;
        }
    }
    if (gCamera->unk_28 == 3 || gCamera->unk_28 == 4) {
        if (obj->vars.serena.lockTarget != NULL) {
            Player_DropLockOn(obj);
        }
        obj->alpha = 0;
    } else {
        obj->alpha = 0xFF;
    }
    if (obj->vars.serena.lockTarget != NULL) {
        aim = Serena_AimPitch(obj, obj->vars.serena.lockTarget);
        gLockTargetPitch = aim;
        pitch = aim;
        gAimGaugeTargetPitch = ABS((s32)pitch) / 16384.0f;
        if (gAimGaugeTargetPitch > 1.0f) {
            gAimGaugeTargetPitch = 1.0f;
        } else if (gAimGaugeTargetPitch < 0.0f) {
            gAimGaugeTargetPitch = 0.0f;
        }
    } else {
        gLockTargetPitch = -1;
        gAimGaugeTargetPitch = 0.0f;
    }
    if (gContPressed[CONTROLLER_1] & A_BUTTON) {
        gAPressed = 1;
        gInteractPressed = 1;
    } else {
        gAPressed = 0;
        gInteractPressed = 0;
    }
    if (gContHeld[CONTROLLER_1] & B_BUTTON) {
        gBHeldFrames++;
    } else {
        gBHeldFrames = 0;
    }
    if (gCamera->unk_28 != 19) {
        if (gZLatch != 0) {
            gZPressed = 1;
            gZLatch = 0;
            gZPrevPressFrame = gZPressFrame;
            gZPressFrame = gFrameCount;
        } else {
            gZPressed = 0;
        }
        if (gContHeld[CONTROLLER_1] & Z_TRIG) {
            gZHeldFrames++;
        } else {
            gZHeldFrames = 0;
        }
    } else {
        gZPressed = 0;
        gZHeldFrames = 0;
    }

    mag = sqrtf(gContStickX[CONTROLLER_1] * gContStickX[CONTROLLER_1] + gContStickY[CONTROLLER_1] * gContStickY[CONTROLLER_1]) * 0.925f;
    if (mag > 82.0f) {
        mag = 82.0f;
    }
    if (mag < 5.0f) {
        obj->vars.serena.stickSpeed = 0;
    } else {
        if (mag > 5.0f && obj->vars.serena.stickSpeed < 6) {
            obj->vars.serena.stickSpeed = 5;
        }
        x = obj->vars.serena.stickSpeed;
        x += (mag - x) * gDeltaTime / 0.34f;
        obj->vars.serena.stickSpeed = x;
        if (obj->vars.serena.stickSpeed > 82) {
            obj->vars.serena.stickSpeed = 82;
        }
        if (obj->vars.serena.stickSpeed < 0) {
            obj->vars.serena.stickSpeed = 0;
        }
    }
    if (sSerenaStickLock != 0) {
        if (ABS(gContStickY[CONTROLLER_1]) > ABS(gContStickX[CONTROLLER_1])) {
            obj->vars.serena.stickSpeed = 0;
        } else {
            sSerenaStickLock = 0;
        }
    }
    if (obj->vars.serena.stickSpeed >= 6) {
        gStickIdleFrames = 0;
    } else {
        if (gStickIdleFrames >= 0) {
            gStickIdleFrames++;
        }
        obj->vars.serena.stickSpeed = 0;
    }
    if (obj->vars.serena.groundState == -2) {
        if (obj->vars.serena.stickSpeed > 30) {
            obj->vars.serena.stickSpeed = 30;
        }
    } else if (obj->vars.serena.groundState == -3 && obj->vars.serena.stickSpeed > 30) {
        obj->vars.serena.stickSpeed = 45;
    }
    gStickAngle = iatan2(gContStickX[CONTROLLER_1], gContStickY[CONTROLLER_1]);
    gStickWorldAngle = gCamera->rotY + gStickAngle;
    if (obj->vars.serena.knockdownDamage > 0) {
        obj->vars.serena.knockdownDamage -= 2;
        if (obj->vars.serena.knockdownDamage < 0) {
            obj->vars.serena.knockdownDamage = 0;
        }
    }
    switch (obj->vars.serena.actionState) {
        case 7:
            busy = TRUE;
            obj->vel[0] = 0.0f;
            obj->vel[2] = 0.0f;
            gInteractPressed = 0;
            break;
        case 0:
        default:
            if (obj->anim <= ANIM_SERENA_AIM ? obj->anim >= ANIM_SERENA_DRAW_BOW : FALSE) {
                gInteractPressed = 0;
                busy = TRUE;
            } else {
                busy = FALSE;
            }
            break;
    }
    Serena_Jump(obj);
    if (obj->vars.serena.lockTarget != NULL && obj->vars.serena.lockTarget->health <= 0) {
        Player_DropLockOn(obj);
    }

    target = obj->vars.serena.lockTarget;
    if (target != NULL && !busy && gCamera->unk_28 != 19) {
        if (target->dist < 5000) {
            if (obj->vars.serena.stickSpeed >= 6) {
                obj->worldPos[0] += MulSin(obj->vars.serena.stickSpeed >> 1, gStickWorldAngle);
                obj->worldPos[2] += MulCos(obj->vars.serena.stickSpeed >> 1, gStickWorldAngle);
            }
            obj->rotY = AngleApproach(atan2s(obj->vars.serena.lockTarget->worldPos[0] - obj->worldPos[0],
                                             obj->vars.serena.lockTarget->worldPos[2] - obj->worldPos[2]),
                                      obj->rotY, 2);
            obj->vel[0] = MulSin(obj->vars.serena.stickSpeed, gStickAngle);
            obj->vel[2] = MulCos(obj->vars.serena.stickSpeed, gStickAngle);
        } else {
            obj->vars.serena.lockTarget = NULL;
            gTargetMarker->vars.targetMarker.target = 0;
        }
    } else if (!busy) {
        if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
            if (obj->vars.serena.stickSpeed >= 6) {
                if (obj->vars.serena.groundState == 0 || obj->vars.serena.groundState == -2 || obj->vars.serena.groundState == -3) {
                    if (obj->vars.serena.stickSpeed >= 21) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 3);
                    } else if (obj->vars.serena.stickSpeed >= 16) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 6);
                    } else {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 2);
                    }
                } else {
                    turn = WrapAngleS16(gStickWorldAngle - obj->rotY);
                    if (ABS(turn) < 0x4000) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 12);
                    } else {
                        obj->vars.serena.stickSpeed = 0;
                    }
                }
            }
        } else {
            obj->vars.serena.stickSpeed = 0;
        }
        Obj_SetForwardSpeed(obj, obj->vars.serena.stickSpeed * 16 + obj->vars.serena.stickSpeed * 3);
    }
    Obj_ApplyVelocityDt(obj);
    if (gCamera->unk_28 == 19) {
        /* x, mag: distance to the boss on x and z */
        x = obj->worldPos[0] - gBoss->worldPos[0];
        mag = obj->worldPos[2] - gBoss->worldPos[2];
        if (sqrtf(x * x + mag * mag) > 4000.0f) {
            Obj_RestorePosKeepRot(obj);
            side = MulSin(obj->vars.serena.stickSpeed * 16 + obj->vars.serena.stickSpeed * 3, gStickAngle);
            speed = ABS(side);
            angle = gCamera->rotY + sign(gContStickX[CONTROLLER_1]) * 0x3E00;
            obj->vel[0] = MulSin(speed, angle);
            obj->vel[2] = MulCos(speed, angle);
            Obj_ApplyVelocityDt(obj);
        }
        if (obj->vars.serena.stickSpeed < 6) {
            obj->rotY = gCamera->rotY;
        }
    }

    switch (obj->vars.serena.actionState) {
        case 7:
        case 10:
            animDone = ModelActor_AnimOnce(obj);
            break;
        case 0:
        default:
            if (obj->anim == ANIM_SERENA_AIM) {
                animDone = ModelActor_AnimSetRange(obj, -gContStickY[CONTROLLER_1], -50, 50);
            } else if (obj->anim == ANIM_SERENA_JUMP) {
                animDone = ModelActor_AnimOnce(obj);
            } else {
                animDone = ModelActor_AnimLoop(obj);
            }
            break;
    }
    if (!animDone) {
        switch (obj->vars.serena.actionState) {
            case 7:
                break;
            case 10:
                if (obj->vars.serena.groundState == 0) {
                    if (obj->vars.serena.stickSpeed >= 6) {
                        Serena_Actions(obj, animDone);
                    } else {
                        /* hold the pose at frame 32 */
                        if (obj->animTime < 32.0f) {
                            ModelActor_SetAnimAt(obj, obj->anim, 384, 32.0f, 1.0f);
                        }
                        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
                        obj->worldPos[0] = obj->prevPos[0];
                        obj->worldPos[1] = obj->prevPos[1];
                        obj->worldPos[2] = obj->prevPos[2];
                    }
                }
                break;
            case 0:
            default:
                Serena_Actions(obj, animDone);
                break;
        }
    } else {
        switch (obj->anim) {
            case ANIM_SERENA_KNOCKDOWN_FRONT:
                ModelActor_SetAnim(obj, ANIM_SERENA_GETUP_FRONT, 256);
                return;
            case ANIM_SERENA_KNOCKDOWN_BACK:
                ModelActor_SetAnim(obj, ANIM_SERENA_GETUP_BACK, 256);
                return;
            case ANIM_SERENA_DRAW_BOW:
                if (gBHeldFrames != 0) {
                    /* B still held: aim */
                    ModelActor_StartAnim(obj, ANIM_SERENA_AIM, 128);
                    obj->vars.serena.actionState = 0;
                    gFloorY = obj->floorY;
                    Obj_MoveAndLand(obj, 0);
                    obj->floorY = gFloorY;
                    if (gWallObject != NULL && gWallObject->vars.actor.floorKind == -999) {
                        Obj_TakeDamage(NULL, obj, 99999);
                    }
                    if (gFloorObject != NULL && gFloorObject->vars.actor.floorKind == -999) {
                        Obj_TakeDamage(NULL, obj, 99999);
                    }
                    sSerenaStickLock = 1;
                    return;
                }
                if (obj->vars.serena.lockTarget != NULL) {
                    Arrow_CreatePlayer(obj, obj->vars.serena.lockTarget, -2);
                } else {
                    Arrow_CreatePlayer(obj, NULL, -2);
                }
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 5);
                Rumble_SendCmd(4, 0);
                ModelActor_SetAnim(obj, ANIM_SERENA_IDLE, 256);
                obj->vars.serena.actionState = 0;
                break;
            case ANIM_SERENA_AIM:
                if (obj->vars.serena.lockTarget != NULL) {
                    Arrow_CreatePlayer(obj, obj->vars.serena.lockTarget, 0);
                } else {
                    Arrow_CreatePlayer(obj, NULL, 0);
                }
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 5);
                Rumble_SendCmd(4, 0);
                ModelActor_SetAnim(obj, ANIM_SERENA_IDLE, 256);
                gAimPitch = -0x2000;
                obj->vars.serena.actionState = 0;
                gAimGaugePitch = 0.0f;
                sSerenaStickLock = 1;
                break;
            case ANIM_SERENA_GETUP_FRONT:
            case ANIM_SERENA_GETUP_BACK:
                gPlayerInvulnTimer = 30;
                gPlayerInvulnBlink = 1;
                obj->vars.serena.knockedDown = 0;
                Serena_Actions(obj, animDone);
                break;
            default:
                Serena_Actions(obj, animDone);
                break;
        }
    }

    gFloorY = obj->floorY;
    landed = Obj_MoveAndLand(obj, 0);
    obj->floorY = gFloorY;
    gSerenaWallObject = gWallObject;
    if (gWallObject != NULL && gWallObject->vars.actor.floorKind == -999) {
        Obj_TakeDamage(NULL, obj, 99999);
    }
    if (gScrollWallObject != NULL) {
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 3);
        Rumble_SendCmd(4, 0);
    }
    if (landed && obj->vars.serena.groundState == 1) {
        if (gFallTimer != -50) {
            if (gSurfaceObject != NULL) {
                Actor_PlayFootstep(obj, SFX0_UNK_77);
            } else if (gFloorObject != NULL) {
                Actor_PlayFootstep(obj, gFloorObject->unk_D8);
            } else {
                Actor_PlayFootstep(obj, gFootstepSfx);
            }
        }
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 4);
        Rumble_SendCmd(4, 0);
    }
    obj->shadowSize = 200.0f;
    color[2] = 0;
    color[1] = 0;
    color[0] = 0;
    if (gSurfaceObject != NULL) {
        color[0] = gSurfaceObject->vars.surface.color[0];
        color[1] = gSurfaceObject->vars.surface.color[1];
        color[2] = gSurfaceObject->vars.surface.color[2];
    }
    if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
        color[0] = 0xFF;
        color[1] = 0xFF;
        color[2] = 0xFF;
    } else {
        obj->shadowSize = 0.0f;
    }
    if (gFloorObject != NULL) {
        if (gFloorObject->vars.actor.floorKind == -999) {
            obj->vars.serena.groundState = 0;
            Obj_TakeDamage(NULL, obj, 99999);
        } else if (gFloorObject->vars.actor.floorKind == -998) {
            if (obj->vars.serena.groundState != -2 && obj->vars.serena.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Audio_PlaySfxAt(SFX0_UNK_128, 0, 6000.0f, obj->worldPos, 0);
                Splash_Create(obj, color, 1);
                Ripple_Create(obj, color);
            }
            obj->vars.serena.actionState = 0;
            obj->vars.serena.groundState = -2;
        } else if (gSurfaceObject != NULL) {
            if (obj->vars.serena.groundState != -4 && obj->vars.serena.groundState != -3 && obj->vars.serena.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Splash_Create(obj, color, 1);
                Ripple_Create(obj, color);
            }
            obj->vars.serena.groundState = -3;
        } else if (obj->vars.serena.groundState == -3 || obj->vars.serena.groundState == -2) {
            obj->vars.serena.groundState = 0;
        }
        if (obj->floorNormal[1] < 0.8) {
            /* too steep: slide */
            obj->vars.serena.groundState = 1;
            Player_Slide(obj);
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
        }
        if (gFloorObject != NULL) {
            obj->vars.serena.fell = 0;
            if (obj->health > 0) {
                gFallTimer = 0;
            }
        }
    }
    if (obj->vars.serena.groundState == -2) {
        obj->shadowSize = 0.0f;
        if (obj->vars.serena.stickSpeed >= 6) {
            ModelActor_SwitchAnim(obj, ANIM_SERENA_SWIM, obj->vars.serena.stickSpeed * 14);
        } else {
            ModelActor_SwitchAnim(obj, ANIM_SERENA_SWIM_IDLE, 256);
        }
    }
    if (obj->vars.serena.groundState == -3 || obj->vars.serena.groundState == -2) {
        if (obj->vars.serena.stickSpeed >= 6) {
            WadeRipple_Hide();
            if (obj->vars.serena.stickSpeed >= 26) {
                if (!(gFrameCount & 1)) {
                    Ripple_Create(obj, color);
                }
                every = gFrameCount & 3;
            } else if (obj->vars.serena.stickSpeed >= 11) {
                if (!(gFrameCount & 3)) {
                    Ripple_Create(obj, color);
                }
                every = gFrameCount & 7;
            } else {
                if (!(gFrameCount & 7)) {
                    Ripple_Create(obj, color);
                }
                every = gFrameCount & 0xF;
            }
            if (every == 0) {
                Splash_Create(obj, color, 0);
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 2);
            Rumble_SendCmd(4, 0);
        } else {
            WadeRipple_Show(obj, color);
            if (!(gFrameCount & 0x1F)) {
                Ripple_Create(obj, color);
            }
        }
        Serena_Footsteps(obj, SFX0_UNK_77, 0);
    } else {
        WadeRipple_Hide();
        if (gFloorObject != NULL) {
            Serena_Footsteps(obj, gFloorObject->unk_D8, 0);
        }
    }
    if (obj->vars.serena.groundState >= 0 || obj->vars.serena.groundState == -3) {
        if (landed) {
            if (obj->vars.serena.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                ModelActor_StartAnim(obj, ANIM_SERENA_IDLE, 256);
            }
            Player_Land(obj, obj->floorY);
        } else if (obj->vars.serena.actionState == 0 && obj->worldPos[1] - obj->floorY > 500.0f) {
            if (obj->vars.serena.groundState == 0) {
                obj->vars.serena.groundState = 1;
                ModelActor_StartAnim(obj, ANIM_SERENA_IDLE, 256);
            }
            height = obj->worldPos[1] - obj->floorY;
            if (height > 4000.0f) {
                obj->vars.serena.fell = 1;
                if (gFallTimer > 50) {
                    if (gLastFloorObject != NULL && gLastFloorObject->vars.actor.floorKind == -999) {
                        Camera_SetMode(gCamera, 12, 0);
                    }
                    Audio_PlaySfxAt(SFX1_SERENA_FALL, 1, 7000.0f, obj->worldPos, 0);
                    gFallTimer = -50;
                }
                if (gFallTimer != -50) {
                    gFallTimer += gDeltaTicks;
                }
            } else if (height > 700.0f) {
                obj->vars.serena.fell = 1;
            }
        }
        Serena_ScanContacts(obj);
    }
    if (obj->health <= 0) {
        obj->health = 0;
        Obj_SavePos(obj);
        obj->priority = 8;
        if (gCamera->unk_28 != 12) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_SERENA_DEATH, 1, 4000.0f, obj->worldPos, 0);
        }
        gLiftGauge = 0;
        obj->update = Serena_Die;
        Audio_SetMusicFade(-(gMusicVolume / 23));
        if (gCurrentArea == AREA_MNEMLAIR) {
            Audio_PlaySfxAt(SFX1_UNK_26, 1, 0.0f, NULL, 0);
        }
    } else {
        Trigger_Update(0);
        Serena_UpdateSector(obj);
        if (gInteractPressed != 0 && gReadableObject != NULL && obj->health != 0) {
            obj->vel[0] = obj->vel[2] = 0.0f;
            sprintf(gDialogNameBuf, "DLOBJ_%s_%d", strupr(gLevelTable[gCurrentArea].name), gReadableObject->vars.readable.dialog);
            Dialog_LoadByName(gDialogNameBuf);
            gReadableObject = NULL;
        }
    }
}

/* Sector change: finds the sector the character stands in (sector); entering a camera sector
 * (kind 1) starts its camera path (kind 0: walk the path `path` under Serena_WalkPath) or fixed
 * camera (kind 1); kind 3 sets gSectorWeather; leaving all sectors restores the follow camera. */
void Serena_UpdateSector(Object *obj) {
    s32 prev = obj->vars.serena.sector;
    s32 i;
    Object *cam;

    Obj_UpdateSector(obj, obj->worldPos[0], obj->worldPos[2]);
    if (prev == obj->vars.serena.sector) {
        return;
    }
    if (obj->vars.serena.sector >= 0) {
        if (gSectors[obj->vars.serena.sector].kind == 1) {
            for (i = 0; i < gGenObjCameraCount; i++) {
                cam = gGenObjCameras[i];
                if (cam->vars.genObjCamera.id == gSectors[obj->vars.serena.sector].id) {
                    switch (cam->vars.genObjCamera.kind) {
                        case 0:
                            Camera_SetMode(gCamera, 12, 0);
                            obj->vars.serena.pathPoint = 0;
                            obj->vars.serena.path = gSectors[obj->vars.serena.sector].id - 1;
                            if (obj->vars.serena.path < 0) {
                                fatal_error("Camera index: %d referes to invalid path.\n",
                                            gSectors[obj->vars.serena.sector].id);
                            }
                            obj->update = Serena_WalkPath;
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
        if (gSectors[obj->vars.serena.sector].kind == 3) {
            gSectorWeather = gSectors[obj->vars.serena.sector].weather;
        }
        Camera_SetSectorPreset(gSectors[obj->vars.serena.sector].id);
    } else {
        gSectorCamera = NULL;
        if (gCamera->unk_28 != 9) {
            gCamera->unk_28 = -1;
            ModifyCamera(5);
            Camera_SetMode(gCamera, 2, 0);
        }
    }
}

/* Actions, after the animation step (`animDone`: it ended). While aiming (animation 0x68),
 * releasing B shoots an arrow (Arrow_CreatePlayer) at the locked target; B draws the bow (0x67), or in
 * the first-person view (camera mode 4) shoots the aim target directly: head 99999 or body 50
 * damage (Braxis 100/5) with a hit effect. Z locks on to the nearest enemy, again cycles the
 * target, held for a second releases it. Then picks the movement animation: walk 0x60, run
 * 0x61, idle 0x62, or 0x63-0x66 by direction while locked on. Declared s32 but returns no value
 * (as in the ROM). */
s32 Serena_Actions(Object *obj, s32 animDone) {
    SkaAnim *anim = obj->skaAnim;
    s32 damage = 0;
    s32 force = 0;
    Object *target;
    Object *found;
    s32 i;
    s32 quadrant;
    s32 turn;
    s32 arg11;

    if (obj->vars.serena.lockTarget != NULL) {
        Player_ChooseAttack(obj, obj->vars.serena.lockTarget);
    } else {
        Player_ChooseAttack(obj, NULL);
    }
    if (obj->vars.serena.groundState == 1) {
        if (animDone) {
            ModelActor_StartAnim(obj, ANIM_SERENA_IDLE, 256);
        }
        return;
    }
    if (obj->vars.serena.groundState == -2) {
        return;
    }
    if (obj->anim == ANIM_SERENA_AIM) {
        if (gBHeldFrames == 0) {
            if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
                gAimGaugePitch = (anim->time + 1.0f) / anim->data->keyCount;
                gAimPitch = (s32)(gAimGaugePitch * 16384.0f) - 0x2000;
            }
            if (obj->vars.serena.lockTarget != NULL) {
                Arrow_CreatePlayer(obj, obj->vars.serena.lockTarget, 0);
            } else {
                Arrow_CreatePlayer(obj, NULL, 0);
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 5);
            Rumble_SendCmd(4, 0);
            ModelActor_SetAnim(obj, ANIM_SERENA_IDLE, 256);
            gAimPitch = -0x2000;
            obj->vars.serena.actionState = 0;
            gAimGaugePitch = 0.0f;
            sSerenaStickLock = 1;
            return;
        }
        if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
            gAimGaugePitch = (anim->time + 1.0f) / anim->data->keyCount;
            gAimPitch = (s32)(gAimGaugePitch * 16384.0f) - 0x2000;
        }
        return;
    }
    if ((gContPressed[CONTROLLER_1] & B_BUTTON) && gFrameCount - gLastShotFrame >= 13) {
        gLastShotFrame = gFrameCount;
        if (gCamera->unk_28 == 4) {
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 5);
            Rumble_SendCmd(4, 0);
            target = gAimTarget.obj;
            if (target != NULL) {
                Audio_PlaySfxAt(SFX0_UNK_43, 0, 5000.0f, obj->worldPos, 0);
                target->alerted = 1;
                if (gAimTarget.box == 0) {
                    damage = 99999;
                    switch (target->type) {
                        case OBJ_TYPE_HARPY:
                            force = 40;
                            break;
                        case OBJ_TYPE_BRAXIS:
                            damage = 100;
                            break;
                        default:
                            force = target->height - 40.0f;
                            force = force < 0 ? 0 : force;
                            break;
                    }
                } else if (gAimTarget.box == 1) {
                    damage = 50;
                    switch (target->type) {
                        case OBJ_TYPE_HARPY:
                            force = 0;
                            break;
                        case OBJ_TYPE_BRAXIS:
                            damage = 5;
                            break;
                        default:
                            force = target->height - 100.0f;
                            force = force < 0 ? 0 : force;
                            break;
                    }
                }
                if (damage == 0) {
                    return;
                }
                if (target->type < 30 ? target->type < 28 : TRUE) {
                    arg11 = 0xF;
                    ParticleGen_Create(6, target->worldPos, 0, 30, 30, 0, (Object *)0xC, (Object *)force,
                                  700, 300, -1300, (void *)arg11, 2);
                } else {
                    arg11 = 0xC;
                    ParticleGen_Create(5, target->worldPos, 0, 30, 30, 0, (Object *)0x23, (Object *)force,
                                  700, 300, -1300, (void *)arg11, 2);
                }
                switch (target->type) {
                    case OBJ_TYPE_MINOTAUR:
                        Minotaur_Collide(target, NULL, NULL, 0, damage, 20, 0, 1);
                        break;
                    case OBJ_TYPE_CYCLOPS:
                        Cyclops_Collide(target, NULL, NULL, 0, damage, 20, 0, 0, 1);
                        break;
                    case OBJ_TYPE_WARRIOR:
                        Warrior_Collide(target, NULL, NULL, 0, damage, 20, 0, 0, 1, 1);
                        break;
                    case OBJ_TYPE_THIEF:
                        Thief_Contact(target, NULL, NULL, 0, damage, 20, 0, 0, 1);
                        break;
                    case OBJ_TYPE_WOLF:
                        Wolf_Contact(target, NULL, NULL, 0, damage, 20, 0, 1);
                        break;
                    case OBJ_TYPE_DUMMY:
                        Dummy_Hit(target, NULL, NULL, 0, damage, 20, 0, 1);
                        break;
                    case OBJ_TYPE_SATYR:
                        Satyr_Collide(target, NULL, NULL, 0, damage, 20, 0, 0, 1);
                        break;
                    case OBJ_TYPE_WITCH:
                        Witch_Contact(target, NULL, NULL, 0, damage, 20, 0, 1);
                        break;
                    case OBJ_TYPE_HARPY:
                        Harpy_Contact(target, NULL, NULL, 0, damage, 20, 0, 1);
                        break;
                    case OBJ_TYPE_MNEM_TARGET:
                    case OBJ_TYPE_MNEM_SPOUT:
                        Obj_SubtractHealth(target, 50);
                        gEnemyHealthBar->vars.enemyHealthBar.target = target;
                        gEnemyHealthBar->vars.enemyHealthBar.health = target->health;
                        gEnemyHealthBar->vars.enemyHealthBar.maxHealth = target->maxHealth;
                        gEnemyHealthBar->vars.enemyHealthBar.timer = 160;
                        break;
                    case OBJ_TYPE_BRAXIS:
                        Obj_TakeDamage(NULL, target, damage);
                        Braxis_Hurt(target);
                        target->unk_28 = 170;
                        target->vars.actor.flashStep = 40;
                        break;
                }
            } else {
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_40, 0, 5000.0f, obj->worldPos, 0);
            }
        } else {
            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_45, 0, 5000.0f, obj->worldPos, 0);
            ModelActor_StartAnim(obj, ANIM_SERENA_DRAW_BOW, 512);
            obj->vars.serena.actionState = 7;
        }
        return;
    }

    found = NULL;
    if (obj->vars.serena.lockTarget == NULL && !(gFrameCount & 7)) {
        found = Obj_FindNearest(obj, 14, 31, 5000, 1, 0);
        if (found != NULL) {
            gCandidateMarker->vars.targetMarker.target = found;
        }
    }
    if (60 / gDeltaFrames < gZHeldFrames) {
        obj->vars.serena.lockTarget = NULL;
        gTargetMarker->vars.targetMarker.target = 0;
        obj->vars.serena.actionState = 0;
        if (Camera_CanLockOn(gCamera->unk_28)) {
            Camera_SetMode(gCamera, 2, 0);
        }
    } else if (gZPressed != 0) {
        if (Camera_CanLockOn(gCamera->unk_28)) {
            if (obj->vars.serena.lockTarget == NULL) {
                if (found == NULL) {
                    found = Obj_FindNearest(obj, 14, 31, 5000, 1, 0);
                }
                if (found != NULL) {
                    Camera_SetMode(gCamera, 1, 0);
                    gLockOnList[0].obj = found;
                    gLockOnList[0].dist = Obj_Distance(found, obj, 0, 0);
                    for (i = 1; i < 10; i++) {
                        gLockOnList[i].obj = NULL;
                        gLockOnList[i].dist = 5001;
                    }
                    obj->vars.serena.lockTarget = found;
                    gTargetMarker->vars.targetMarker.target = found;
                    gCandidateMarker->vars.targetMarker.target = 0;
                    ModelActor_SetAnim(obj, ANIM_SERENA_IDLE, 256);
                    obj->vars.serena.actionState = 0;
                    return;
                }
                obj->vars.serena.lockTarget = NULL;
                gTargetMarker->vars.targetMarker.target = 0;
                gCandidateMarker->vars.targetMarker.target = 0;
                obj->vars.serena.actionState = 0;
            } else {
                found = LockOn_Next(obj, obj->vars.serena.lockTarget, 14, 56, 5000, 1);
                if (found != NULL) {
                    obj->vars.serena.lockTarget = found;
                    gTargetMarker->vars.targetMarker.target = found;
                    gCandidateMarker->vars.targetMarker.target = 0;
                } else {
                    obj->vars.serena.lockTarget = NULL;
                    gTargetMarker->vars.targetMarker.target = 0;
                    obj->vars.serena.actionState = 0;
                    Camera_SetMode(gCamera, 2, 0);
                }
            }
        }
    } else if (obj->vars.serena.lockTarget == NULL && (gCamera->unk_28 == 1 || gCamera->unk_28 == 6)) {
        Camera_SetMode(gCamera, 2, 0);
    }

    if (obj->vars.serena.stickSpeed >= 6) {
        if (obj->vars.serena.lockTarget != NULL) {
            quadrant = (gStickAngle >> 14) & 3;
            turn = WrapAngleS16(gCamera->rotY + gStickAngle - obj->rotY);
            if (IN_RANGE(turn, -0x2000, 0x2000)) {
                ModelActor_SwitchAnim(obj, ANIM_SERENA_STRAFE_FORWARD, obj->vars.serena.stickSpeed * 8);
            } else if (!IN_RANGE(turn, -0x6000, 0x6000)) {
                ModelActor_SwitchAnim(obj, ANIM_SERENA_STRAFE_BACK, obj->vars.serena.stickSpeed * 8);
            } else {
                if (quadrant & 2) {
                    ModelActor_SetAnim(obj, ANIM_SERENA_STRAFE_SIDE_1, obj->vars.serena.stickSpeed * 8);
                } else {
                    ModelActor_SetAnim(obj, ANIM_SERENA_STRAFE_SIDE_2, obj->vars.serena.stickSpeed * 8);
                }
            }
            obj->vars.serena.actionState = 0;
            return;
        } else if (obj->vars.serena.stickSpeed >= 51) {
            ModelActor_SwitchAnim(obj, ANIM_SERENA_RUN, obj->vars.serena.stickSpeed * 8);
        } else if (obj->vars.serena.stickSpeed >= 21) {
            if (obj->lastAnim == ANIM_SERENA_WALK) {
                ModelActor_SwitchAnimBlend(obj, ANIM_SERENA_RUN, obj->vars.serena.stickSpeed * 12, 2, 1.0f);
                obj->vars.serena.actionState = 0;
                return;
            }
            ModelActor_SwitchAnim(obj, ANIM_SERENA_RUN, obj->vars.serena.stickSpeed * 12);
        } else {
            if (obj->lastAnim == ANIM_SERENA_IDLE) {
                ModelActor_RestartAnim(obj, ANIM_SERENA_WALK, obj->vars.serena.stickSpeed * 26);
                obj->vars.serena.actionState = 0;
                return;
            }
            ModelActor_SwitchAnim(obj, ANIM_SERENA_WALK, obj->vars.serena.stickSpeed * 26);
        }
        obj->vars.serena.actionState = 0;
        return;
    } else {
        ModelActor_SwitchAnim(obj, ANIM_SERENA_IDLE, 256);
    }
    obj->vars.serena.actionState = 0;
}

/* Collision scan of the player against every object: contact handlers of the enemies and
 * townspeople (hit taken: hurt sound, Serena_TakeHit), then the nearest object to interact with
 * in front: townspeople (icon 0x10), 0x39 (0x12, with a larger range for every object after it)
 * or a readable object of type 3/0x48 (0x15, gReadableObject). Sets the icon in interactIcon. */
s32 Serena_ScanContacts(Object *obj) {
    Object *end;
    s32 best = 9999;
    s32 health;
    Object *sel;
    Object *first;
    s32 range[3];
    Object *o;
    s32 reach;
    s32 damage;
    s32 arg5;
    s32 flag;
    s32 hit;
    s32 bonus = 0;
    s32 dist;

    gReadableObject = NULL;
    first = Obj_First(0);
    end = Obj_End(0);
    flag = 0;
    damage = 0;
    range[0] = 0;
    range[1] = 0;
    range[2] = 0;
    arg5 = 0;
    reach = 50;
    if (!(obj->anim < ANIM_SERENA_SWIM ? obj->anim >= ANIM_SERENA_KNOCKDOWN_FRONT : FALSE)) {
        obj->scanReach = reach;
        sel = NULL;
        for (o = first; o <= end; o++) {
            hit = 0;
            health = obj->health;
            switch (o->type) {
                case OBJ_TYPE_MINOTAUR:
                    hit = Minotaur_Collide(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case OBJ_TYPE_CYCLOPS:
                    hit = Cyclops_Collide(o, obj, range, reach, damage, arg5, 0, 0, flag);
                    break;
                case OBJ_TYPE_WARRIOR:
                    hit = Warrior_Collide(o, obj, range, reach, damage, arg5, 0, 0, flag, 1);
                    break;
                case OBJ_TYPE_THIEF:
                    hit = Thief_Contact(o, obj, range, reach, damage, arg5, 0, 0, flag);
                    break;
                case OBJ_TYPE_WOLF:
                    hit = Wolf_Contact(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case OBJ_TYPE_DUMMY:
                    hit = Dummy_Hit(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case OBJ_TYPE_SATYR:
                    hit = Satyr_Collide(o, obj, range, reach, damage, arg5, 0, 0, flag);
                    break;
                case OBJ_TYPE_BREAKABLE:
                    hit = Spawner_Contact(o, obj, damage, arg5, flag);
                    break;
                case OBJ_TYPE_UNK_65:
                    hit = ScriptObj_Contact(o, obj, damage, arg5, flag);
                    break;
                case OBJ_TYPE_PICKUP:
                    hit = Pickup_Contact(o, obj);
                    break;
                case OBJ_TYPE_CHEST:
                    hit = Chest_Contact(o, obj);
                    break;
                case OBJ_TYPE_FIRE:
                    hit = Fire_Contact(o, obj);
                    break;
                case OBJ_TYPE_WITCH:
                    hit = Witch_Contact(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case OBJ_TYPE_HARPY:
                    hit = Harpy_Contact(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case OBJ_TYPE_THROWABLE:
                    hit = Solid_Contact(o, obj, range, reach, 0);
                    break;
                default:
                    if (IN_RANGE(o->type, 38, 61)) {
                        Npc_PushOut(o, obj);
                    }
                    break;
            }
            if ((hit & 1) && obj->vars.serena.actionState == 9) {
                obj->vars.serena.actionState = 7;
            }
            if (hit & 2) {
                if (obj->cooldown == 0) {
                    Audio_PlaySfxAt(guRandom() % 4 + SFX1_SERENA_HURT, 1, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = 6;
                }
                Serena_TakeHit(o, obj, health);
            }
            if (obj->vars.serena.busy != 0) {
                continue;
            }
            if (IN_RANGE(o->type, 20, 58)) {
                if (o->type == OBJ_TYPE_CHEST) {
                    bonus = 100;
                    dist = Obj_Distance(obj, o, 1, 0);
                    if ((dist < o->vars.actor.range + 100) & (dist < best)) {
                        if (Obj_FacingEachOther(obj, o, 0x5000)) {
                            best = dist;
                            sel = o;
                        }
                    }
                } else if (o->type != OBJ_TYPE_CLIMBABLE) {
                    dist = Obj_Distance(obj, o, 1, 0);
                    if ((dist < o->vars.actor.range + bonus) & (dist < best)) {
                        if (Obj_InView(obj, o, 0x5000, 0)) {
                            best = dist;
                            sel = o;
                        }
                    }
                }
            } else if ((o->type == OBJ_TYPE_SCENERY || o->type == OBJ_TYPE_UNK_3) && o->vars.readable.dialog > 0 && o->vars.readable.range > 0) {
                dist = Vec3_Distance(obj->worldPos, o->worldPos);
                if ((dist <= o->vars.readable.range) & (dist <= best)) {
                    if (o->vars.readable.anyAngle != 0 || Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            }
        }
        obj->vars.serena.interactIcon = -1;
        if (sel != NULL) {
            switch (sel->type) {
                case OBJ_TYPE_HERCULES_NPC:
                case OBJ_TYPE_CHIRON:
                case OBJ_TYPE_SALMONEUS:
                case OBJ_TYPE_IOLAUS_NPC:
                case OBJ_TYPE_APHRODITE:
                case OBJ_TYPE_SCRIBE:
                case OBJ_TYPE_UNK_45:
                case OBJ_TYPE_UNK_47:
                case OBJ_TYPE_LITTLE_GIRL:
                case OBJ_TYPE_SERENA_NPC:
                case OBJ_TYPE_MAYOR:
                case OBJ_TYPE_HEPHAESTUS:
                case OBJ_TYPE_BAKER:
                case OBJ_TYPE_ZEUS:
                case OBJ_TYPE_FARMER:
                case OBJ_TYPE_TAILOR:
                    obj->vars.serena.interactIcon = 16;
                    break;
                case OBJ_TYPE_CHEST:
                    obj->vars.serena.interactIcon = 18;
                    break;
                case OBJ_TYPE_UNK_3:
                case OBJ_TYPE_SCENERY:
                    obj->vars.serena.interactIcon = 21;
                    gReadableObject = sel;
                    break;
            }
        }
    }
    return 0;
}

/* Hit taken from `attacker` (health before the hit `health`): stagger (animation 0x6B), adding
 * the damage to knockdownDamage; from 300 accumulated, knocked down (0x6C from the front, else 0x6D).
 * Returns 1 when knocked down or already down; with no health left it has no return value. */
s32 Serena_TakeHit(Object *attacker, Object *obj, s32 health) {
    s32 ret;

    if (obj->health > 0) {
        if (obj->vars.serena.knockedDown != 0) {
            return 1;
        }
        if (obj->vars.serena.knockdownDamage >= 300) {
            gAimGaugePitch = 0.0f;
            gAimPitch = -0x2000;
            if (Obj_SideOf(obj, attacker)) {
                ModelActor_SetAnim(obj, ANIM_SERENA_KNOCKDOWN_FRONT, 256);
            } else {
                ModelActor_SetAnim(obj, ANIM_SERENA_KNOCKDOWN_BACK, 256);
            }
            gPlayerInvulnTimer = 60;
            gPlayerInvulnBlink = 1;
            obj->vars.serena.knockdownDamage = 0;
            obj->vars.serena.knockedDown = 1;
            ret = 1;
        } else {
            gAimGaugePitch = 0.0f;
            gAimPitch = -0x2000;
            obj->vars.serena.knockdownDamage += health - obj->health;
            ModelActor_SetAnim(obj, ANIM_SERENA_STAGGER, 256);
            ret = 0;
        }
        obj->vars.serena.actionState = 7;
        return ret;
    }
}

/* Update while the controls are locked: plays animation 0x62 and stays on the floor. */
void Serena_LockedUpdate(Object *obj) {
    ModelActor_AnimLoop(obj);
    ModelActor_SetAnim(obj, ANIM_SERENA_IDLE, 256);
    gFloorY = obj->floorY;
    Obj_MoveAndLand(obj, 1);
    obj->floorY = gFloorY;
    obj->worldPos[1] = gFloorY;
}

/* Walks the scripted path `path` (gSerenaPath), point pathPoint, with the controls locked; after its
 * last point (one earlier during a demo, which then sets gDemoEnded) gives control back. */
void Serena_WalkPath(Object *obj) {
    f32 dx;
    f32 dz;
    s32 demo;
    s32 skip;
    f32 px, pz;

    Obj_SavePos(obj);
    px = gSerenaPath[obj->vars.serena.path].pts[obj->vars.serena.pathPoint].x;
    pz = gSerenaPath[obj->vars.serena.path].pts[obj->vars.serena.pathPoint].z;
    dx = obj->worldPos[0] - px;
    dz = obj->worldPos[2] - pz;
    if (sqrtf(dx * dx + dz * dz) < 100.0f) {
        obj->vars.serena.pathPoint++;
        demo = gDemoPlaying;
        skip = demo != 0;
        if (obj->vars.serena.pathPoint >= gSerenaPath[obj->vars.serena.path].count - skip) {
            if (demo != 0) {
                gDemoEnded = 1;
            } else {
                gSectorCamera = NULL;
                obj->update = Serena_Update;
                obj->vars.serena.pathPoint = 0;
                gCamera->unk_28 = -1;
                Camera_SetMode(gCamera, 2, 0);
            }
            return;
        }
    }
    obj->rotY = AngleApproach(((atan2s(dx, dz) & 0xFFFF) + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 4);
    ModelActor_SwitchAnim(obj, ANIM_SERENA_RUN, 656);
    ModelActor_AnimLoop(obj);
    Obj_SetForwardSpeed(obj, 1558);
    Obj_ApplyVelocityDt(obj);
    gFloorY = obj->floorY;
    Obj_MoveAndLand(obj, 1);
    obj->floorY = gFloorY;
    obj->worldPos[1] = gFloorY;
    if (gFloorObject != NULL) {
        Serena_Footsteps(obj, gFloorObject->unk_D8, 0);
    } else {
        Serena_Footsteps(obj, gFootstepSfx, 0);
    }
}

/* Scripted walk paths of areas 0x14 and 0x3D. */
static const Vec3f sSerenaMnemlairPath[1] = {
    { 2841.0f, 0.0f, 34.0f },
};
static const Vec3f sSerenaDemo3Path[11] = {
    { -11895.0f, 0.0f, 41431.0f },
    { -9945.0f, 0.0f, 42026.0f },
    { -7665.0f, 0.0f, 43946.0f },
    { -6590.0f, 0.0f, 46236.0f },
    { -5550.0f, 0.0f, 50116.0f },
    { -3250.0f, 0.0f, 54101.0f },
    { -200.0f, 0.0f, 57096.0f },
    { 2515.0f, 0.0f, 58976.0f },
    { 2775.0f, 0.0f, 60891.0f },
    { 2790.0f, 0.0f, 63236.0f },
    { 1975.0f, 0.0f, 67196.0f },
};

/* Sets up the area's scripted walk path; in area 0x3D the character starts walking it. */
void Serena_InitPath(Object *obj) {
    switch (gCurrentArea) {
        case AREA_MNEMLAIR:
            gSerenaPath[0].count = 1;
            gSerenaPath[0].pts[0] = sSerenaMnemlairPath[0];
            break;
        case AREA_DEMO3:
            gSerenaPath[0].count = 11;
            gSerenaPath[0].pts[0] = sSerenaDemo3Path[0];
            gSerenaPath[0].pts[1] = sSerenaDemo3Path[1];
            gSerenaPath[0].pts[2] = sSerenaDemo3Path[2];
            gSerenaPath[0].pts[3] = sSerenaDemo3Path[3];
            gSerenaPath[0].pts[4] = sSerenaDemo3Path[4];
            gSerenaPath[0].pts[5] = sSerenaDemo3Path[5];
            gSerenaPath[0].pts[6] = sSerenaDemo3Path[6];
            gSerenaPath[0].pts[7] = sSerenaDemo3Path[7];
            gSerenaPath[0].pts[8] = sSerenaDemo3Path[8];
            gSerenaPath[0].pts[9] = sSerenaDemo3Path[9];
            gSerenaPath[0].pts[10] = sSerenaDemo3Path[10];
            obj->vars.serena.path = 0;
            obj->vars.serena.pathPoint = 0;
            obj->update = Serena_WalkPath;
            break;
    }
}

/* First-person aim: among objects of types lo..hi-1 in view of `viewer`, projects the corners
 * of each one's two aim boxes (gAimBoxes: head, body) to the screen and picks the nearest box
 * that covers the screen centre into gAimTarget; returns its object or NULL. The depth sum is
 * not reset per box. */
Object *Player_FindAimTarget(Object *viewer, s32 lo, s32 hi) {
    AimTarget *aim;
    Object *obj = NULL;
    f32 bestDepth = 32000.0f;
    s32 bestDist = 0xFFFF;
    f32 unused[6];
    f32 v[3];
    f32 p[3];
    f32 m[4][4];
    f32 depth;
    f32 scale;
    s32 box;
    s32 corner;
    s32 x;
    s32 y;
    s32 minX;
    s32 minY;
    s32 maxX;
    s32 maxY;
    s32 dist;

    gAimTarget.obj = NULL;
    aim = &gAimTarget;
    while ((obj = Obj_FindTypeRange(lo, hi, obj, 0)) != NULL) {
        if (!Obj_InView(viewer, obj, 0x100, 1)) {
            continue;
        }
        mtxf_rotate_y(m, (obj->rotY & 0xFFFF) * 3.1415927f / 32768.0f);
        for (box = 0; box < 2; box++) {
            minX = minY = 10000;
            maxX = maxY = -10000;
            for (corner = 0; corner < 8; corner++) {
                v[0] = gAimBoxes[obj->type - 15][box][corner][0] * m[0][0] +
                       gAimBoxes[obj->type - 15][box][corner][1] * m[1][0] +
                       gAimBoxes[obj->type - 15][box][corner][2] * m[2][0];
                v[1] = gAimBoxes[obj->type - 15][box][corner][0] * m[0][1] +
                       gAimBoxes[obj->type - 15][box][corner][1] * m[1][1] +
                       gAimBoxes[obj->type - 15][box][corner][2] * m[2][1];
                v[2] = gAimBoxes[obj->type - 15][box][corner][0] * m[0][2] +
                       gAimBoxes[obj->type - 15][box][corner][1] * m[1][2] +
                       gAimBoxes[obj->type - 15][box][corner][2] * m[2][2];
                v[0] += obj->worldPos[0] - gCamera->worldPos[0];
                v[1] += obj->worldPos[1] - gCamera->worldPos[1];
                v[2] += obj->worldPos[2] - gCamera->worldPos[2];
                Mtx3_MulVec(p, gViewRot, v);
                scale = gProjScale / p[2];
                x = p[0] * scale + 160.0f;
                y = 120.0f - p[1] * scale;
                if (x < minX) {
                    minX = x;
                }
                if (maxX < x) {
                    maxX = x;
                }
                if (y < minY) {
                    minY = y;
                }
                if (maxY < y) {
                    maxY = y;
                }
                depth += p[2];
            }
            depth = fabsf(depth / 8.0f);
            if (minX < 160 && maxX > 160 && minY < 120 && maxY > 120) {
                dist = Obj_Distance(obj, viewer, 0, 1);
                if (dist < bestDist) {
                    if (depth <= bestDepth) {
                        bestDist = dist;
                        aim->obj = obj;
                        aim->dist = bestDist;
                        bestDepth = depth;
                        aim->box = box;
                        aim->unk_0C = 0;
                        aim->x0 = minX;
                        aim->y0 = minY;
                        aim->x1 = maxX;
                        aim->y1 = maxY;
                    }
                }
            }
        }
    }
    return gAimTarget.obj;
}

/* Footsteps: `surface` is the floor's sound (-1: gFootstepSfx); five surfaces have their own
 * step sounds (others for the run, animation 0x61). Plays the step at the first step frame of
 * the walk/run animations and the next sound at the second; the swim animations 0x70/0x71 play
 * a random splash of bank 2. sSerenaStepAPlayed/sSerenaStepBPlayed: first/second step played. */
void Serena_Footsteps(Object *obj, s32 surface, s32 bank) {
    s32 sfx = surface;
    f32 step1;
    f32 step2;

    if (sfx == -1) {
        sfx = gFootstepSfx;
    }
    switch (sfx) {
        case SFX0_UNK_61:
            if (obj->anim == ANIM_SERENA_RUN) {
                sfx = 82;
            } else {
                sfx = 103;
            }
            break;
        case SFX0_UNK_65:
            if (obj->anim == ANIM_SERENA_RUN) {
                sfx = 84;
            } else {
                sfx = 105;
            }
            break;
        case SFX0_UNK_71:
            if (obj->anim == ANIM_SERENA_RUN) {
                sfx = 86;
            } else {
                sfx = 107;
            }
            break;
        case SFX0_UNK_75:
            if (obj->anim == ANIM_SERENA_RUN) {
                sfx = 88;
            } else {
                sfx = 109;
            }
            break;
        case SFX0_UNK_139:
            if (obj->anim == ANIM_SERENA_RUN) {
                sfx = 89;
            } else {
                sfx = 111;
            }
            break;
    }
    step1 = 0.0f;
    switch (obj->anim) {
        case ANIM_SERENA_WALK:
            step1 = 26.0f;
            step2 = 56.0f;
            break;
        case ANIM_SERENA_RUN:
            step1 = 8.0f;
            step2 = 28.0f;
            break;
        case ANIM_SERENA_STRAFE_FORWARD:
        case ANIM_SERENA_STRAFE_BACK:
        case ANIM_SERENA_STRAFE_SIDE_1:
        case ANIM_SERENA_STRAFE_SIDE_2:
            step1 = 2.0f;
            step2 = 32.0f;
            break;
        case ANIM_SERENA_SWIM_IDLE:
            bank = 2;
            sfx = guRandom() % 2 + SFX2_SWIM_IDLE;
            step2 = 21.0f;
            break;
        case ANIM_SERENA_SWIM:
            bank = 2;
            sfx = guRandom() % 2 + SFX2_SWIM;
            step1 = 3.0f;
            step2 = 24.0f;
            break;
    }
    if (step1 > 0.0f) {
        if (obj->animTime >= step1 && obj->animTime < step2 && sSerenaStepAPlayed == 0) {
            sSerenaStepAPlayed = 1;
            sSerenaStepBPlayed = 0;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->worldPos, 0);
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && sSerenaStepBPlayed == 0) {
            sSerenaStepBPlayed = 1;
            sSerenaStepAPlayed = 0;
            if (sfx == 88) {
                Audio_PlaySfxAt(88, bank, 5000.0f, obj->worldPos, 0);
            } else {
                Audio_PlaySfxAt(sfx + 1, bank, 5000.0f, obj->worldPos, 0);
            }
        }
    } else {
        if (obj->animTime >= step1 && obj->animTime < step2 && sSerenaStepAPlayed == 0) {
            sSerenaStepAPlayed = 1;
            sSerenaStepBPlayed = 0;
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && sSerenaStepBPlayed == 0) {
            sSerenaStepAPlayed = 0;
            sSerenaStepBPlayed = 1;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->worldPos, 0);
        }
    }
}
