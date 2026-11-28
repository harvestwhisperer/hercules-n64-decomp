#include "common.h"
#include "src/game/ui/dialog.h"
#include "src/game/core/memory.h"
#include "src/game/world/object.h"
#include "src/game/core/resource.h"
#include "src/game/ui/save.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/main.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/gfx/texstate.h"
#include "src/game/world/setup.h"
#include "src/game/gfx/effects.h"

extern s32 gFogNear; /* fog start (the fog ends at 1000) */
extern s32 gFogR; /* fog color: red */
extern s32 gFogG; /* fog color: green */
extern s32 gFogB; /* fog color: blue */
extern s32 gFarPlane;
extern s32 gNearPlane;
extern s32 gSystemStringsLoaded;
extern s32 gSpawnAsDialogTarget;
extern s32 D_800BCC88;
extern s32 gDialogBoxLoaded;
extern s32 gWeatherState;
extern s32 gUseReflectLookAt;
extern s32 gSaveSlot;
extern s32 gLanguage;
extern s32 gDemoEnded;
extern s32 gMusicFadeStep; /* music volume change per frame */
extern s32 gDialogPaused;
extern s32 gSectorWeather;
extern s32 gRestorePlayerAlpha;
extern s32 gDialogBoxShown;
extern s32 gCameraPreset;
#if defined(VERSION_PAL)
#endif

void Game_Init(void) {
    Memory_Init();
    Game_CreateBaseObjects();
}

/* Creates the objects of types 5, 6 and 7. */
void Game_CreateBaseObjects(void) {
    SaveMenu_Create();
    func_8000BE98();
    Camera_Create();
}

/* Creates an OBJ_TYPE_UNK_1 object that draws the model in slot `slot`. */
Object *Obj_CreateModel(s32 slot) {
    Object *obj = Obj_Create(OBJ_TYPE_UNK_1, 0, 0, 0);

    obj->draw = (void (*)(Object *))Obj_DrawModel;
    obj->rotY = 0;
    obj->anim = -1;
    obj->dl = ModelSlot_GetDL(slot);
    obj->vid = slot;
    obj->renderState = RenderState_Pack(0, 1, 0, 2, gFogEnabled, 0, 1, 0);
    return obj;
}

Object *Obj_CreateGeneric(void) {
    return Obj_Create(OBJ_TYPE_GENERIC, 0, 0, 0);
}

/* Selects font 0 and, when fog is on, sets the fog color and range. */
void Fog_Apply(void) {
    Text_SetFont(0);
    if (gFogEnabled == 1) {
        gDPSetFogColor(gDisplayListHead++, gFogR, gFogG, gFogB, 255);
        gSPFogPosition(gDisplayListHead++, gFogNear, 1000);
    }
    TexState_Reset();
}

/* Clears the 0x170-byte block gDialogVars. */
void Game_ResetProgress(void) {
    gPlayerHealthByType[0] = 2000;
    gPlayerHealthByType[1] = 1500;
    gPlayerHealthByType[2] = 1500;
    memset((char *)&gDialogVars, 0, sizeof(gDialogVars));
    gDialogVars.storyWarp = -1;
    gDialogVars.warpArea = -1;
    gDialogVars.warpPoint = -1;
    gDialogVars.cyclopsState = 0;
    gDialogVars.olympusGems = 0;
}

/* Resets the fog (on, color (0, 0, 0x40), from 992) and other level state, then clears
 * gDialogVars. */
void Game_InitGlobals(void) {
    gFrameCount = 0;
    gSystemStringsLoaded = 0;
    gFogNear = 992;
    gFogR = 0;
    gFogG = 0;
    gFogB = 0x40;
    gFogEnabled = 1;
    gFarPlane = 25000;
    gNearPlane = 50;
    gCurrentArea = AREA_TITLELEV;
    gDialogActive = 0;
    gSpawnAsDialogTarget = 0;
    D_800BCC88 = 1;
    gDialogBoxLoaded = -1;
    gWeatherState = 0;
    gFontId = -1;
    gSpellEffectCount = 0;
    gMnemAimTarget = NULL;
    gUseReflectLookAt = 0;
    gSaveSlot = 0;
    gWeatherDrift[0] = gWeatherDrift[1] = gWeatherDrift[2] = 0.0f;
    gProjScale = 1.0f;
    memset((char *)gDialogFaceRsc, -1, sizeof(gDialogFaceRsc));
    gDemoPlaying = 0;
    gDemoEnded = 0;
    gMusicFadeStep = 0;
    gCameraRestorePending = 0;
    gDialogPaused = 0;
    gSectorWeather = 0;
    if (gLanguage == 0) {
        gLanguage = 0;
    }
    gWarpActive = 0;
    gRestorePlayerAlpha = 0;
    gDialogBoxShown = 0;
    gPlayerSwitchState = 0;
    gCameraPreset = 0;
#if defined(VERSION_PAL)
    gInteractIconReady = 0;
#endif
    Game_ResetProgress();
}
