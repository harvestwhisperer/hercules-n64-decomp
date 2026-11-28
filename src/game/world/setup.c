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
extern s32 D_800BCCB0;
extern s32 D_800BCA30;
extern s32 D_800BDD58;
extern s32 D_800BCC88;
extern s32 gDialogBoxLoaded;
extern s32 gWeatherState;
extern s32 D_800BDE9C;
extern s32 gSaveSlot;
extern f32 gWeatherDrift;
extern f32 D_800C81A4;
extern f32 D_800C81A8;
extern s32 gLanguage;
extern s32 gDemoEnded;
extern s32 gMusicFadeStep; /* music volume change per frame */
extern s32 D_800BCC78;
extern s32 gSectorWeather;
extern s32 D_800BDB20;
extern s32 gDialogBoxShown;
extern s32 D_800BDA0C;
#if defined(VERSION_PAL)
#endif

void func_800266F0(void) {
    Memory_Init();
    func_80026718();
}

/* Creates the objects of types 5, 6 and 7. */
void func_80026718(void) {
    SaveMenu_Create();
    func_8000BE98();
    Camera_Create();
}

/* Creates a type-1 object that draws the model in slot `slot`. */
Object *Obj_CreateModel(s32 slot) {
    Object *obj = Obj_Create(1, 0, 0, 0);

    obj->draw = (void (*)(Object *))Obj_DrawModel;
    obj->rotY = 0;
    obj->anim = -1;
    obj->dl = ModelSlot_GetDL(slot);
    obj->vid = slot;
    obj->renderState = RenderState_Pack(0, 1, 0, 2, gFogEnabled, 0, 1, 0);
    return obj;
}

Object *func_800267EC(void) {
    return Obj_Create(0x47, 0, 0, 0);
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
void func_80026940(void) {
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
#ifdef NON_MATCHING
/* The store to gFogEnabled is scheduled before the four zero stores; memset's `c` needs to
 * be an s32 (the ROM passes -1, not 0xFF). */
void func_800269B8(void) {
    gFogNear = 992;
    gFogB = 0x40;
    gFogEnabled = 1;
    gFarPlane = 25000;
    D_800BCCB0 = 50;
    gCurrentArea = 44;
    gFrameCount = 0;
    D_800BCA30 = 0;
    gFogR = 0;
    gFogG = 0;
    gDialogActive = 0;
    D_800BDD58 = 0;
    D_800BCC88 = 1;
    gDialogBoxLoaded = -1;
    gWeatherState = 0;
    gFontId = -1;
    gSpellEffectCount = 0;
    gMnemAimTarget = NULL;
    D_800BDE9C = 0;
    gSaveSlot = 0;
    gWeatherDrift = D_800C81A4 = D_800C81A8 = 0.0f;
    D_800BCCF0 = 1.0f;
    memset((char *)gDialogFaceRsc, -1, sizeof(gDialogFaceRsc));
    gDemoPlaying = 0;
    gDemoEnded = 0;
    gMusicFadeStep = 0;
    D_800BDDB0 = 0;
    D_800BCC78 = 0;
    gSectorWeather = 0;
    if (gLanguage == 0) {
        gLanguage = 0;
    }
    D_800C8174 = 0;
    D_800BDB20 = 0;
    gDialogBoxShown = 0;
    gPlayerSwitchState = 0;
    D_800BDA0C = 0;
#if defined(VERSION_PAL)
    D_pal_800BE008 = 0;
#endif
    func_80026940();
}
#else
INCLUDE_ASM("src/game/world/setup", func_800269B8);
#endif
