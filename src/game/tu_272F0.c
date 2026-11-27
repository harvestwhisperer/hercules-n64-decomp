#include "common.h"
#include "src/game/dialog.h"
#include "src/game/memory.h"
#include "src/game/object.h"
#include "src/game/resource.h"
#include "src/game/save.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/renderstate.h"
#include "src/game/main.h"
#include "src/game/tu_1FCA0.h"
#include "src/game/tu_23C40.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_7A8B0.h"

extern s32 gFogNear; /* fog start (the fog ends at 1000) */
extern s32 gFogR; /* fog color: red */
extern s32 gFogG; /* fog color: green */
extern s32 gFogB; /* fog color: blue */
extern s32 D_800C8178;
extern s32 D_800BCCB0;
extern s32 D_800BCA30;
extern s32 D_800BDD58;
extern s32 D_800BCC88;
extern s32 D_800BDDC4;
extern s32 D_800BD9D8;
extern s32 D_800BDA20;
extern s32 D_800BDE9C;
extern s32 D_800C8190;
extern f32 D_800C81A0;
extern f32 D_800C81A4;
extern f32 D_800C81A8;
extern f32 D_800BCCF0;
extern s32 gLanguage;
extern s32 D_800BDB24;
extern s32 D_800BDA2C; /* music volume change per frame */
extern s32 D_800BCC78;
extern s32 D_800BD2D4;
extern s32 D_800BDB20;
extern s32 gDialogBoxShown;
extern s32 D_800BDA0C;
#if defined(VERSION_PAL)
extern s32 D_pal_800BE008;
#endif

void func_800266F0(void) {
    func_80011120();
    func_80026718();
}

/* Creates the objects of types 5, 6 and 7. */
void func_80026718(void) {
    SaveMenu_Create();
    func_8000BE98();
    func_8000BEC4();
}

/* Creates a type-1 object that draws the model in slot `slot`. */
Object *func_80026748(s32 slot) {
    Object *obj = Obj_Create(1, 0, 0, 0);

    obj->update = (void (*)(Object *))func_80012AB8;
    obj->unk_8 = 0;
    obj->unk_A4 = -1;
    obj->unk_17C = ModelSlot_GetDL(slot);
    obj->unk_10 = slot;
    obj->unk_14 = RenderState_Pack(0, 1, 0, 2, gFogEnabled, 0, 1, 0);
    return obj;
}

Object *func_800267EC(void) {
    return Obj_Create(0x47, 0, 0, 0);
}

/* Selects font 0 and, when fog is on, sets the fog color and range. */
void func_80026818(void) {
    Text_SetFont(0);
    if (gFogEnabled == 1) {
        gDPSetFogColor(gDisplayListHead++, gFogR, gFogG, gFogB, 255);
        gSPFogPosition(gDisplayListHead++, gFogNear, 1000);
    }
    TexState_Reset();
}

/* Clears the 0x170-byte block gDialogVars. */
void func_80026940(void) {
    D_800BD450[0] = 2000;
    D_800BD450[1] = 1500;
    D_800BD450[2] = 1500;
    memset((char *)&gDialogVars, 0, sizeof(gDialogVars));
    gDialogVars.unk_B8 = -1;
    gDialogVars.unk_C0 = -1;
    gDialogVars.unk_BC = -1;
    gDialogVars.unk_6C = 0;
    gDialogVars.unk_D8 = 0;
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
    D_800C8178 = 25000;
    D_800BCCB0 = 50;
    D_800BCC58 = 44;
    D_800BDE08 = 0;
    D_800BCA30 = 0;
    gFogR = 0;
    gFogG = 0;
    D_800BCCD0 = 0;
    D_800BDD58 = 0;
    D_800BCC88 = 1;
    D_800BDDC4 = -1;
    D_800BD9D8 = 0;
    D_800BDA20 = -1;
    D_8017A8A0 = 0;
    D_800BDEA0 = 0;
    D_800BDE9C = 0;
    D_800C8190 = 0;
    D_800C81A0 = D_800C81A4 = D_800C81A8 = 0.0f;
    D_800BCCF0 = 1.0f;
    memset((char *)gDialogFaceRsc, -1, sizeof(gDialogFaceRsc));
    D_800BDDD0 = 0;
    D_800BDB24 = 0;
    D_800BDA2C = 0;
    D_800BDDB0 = 0;
    D_800BCC78 = 0;
    D_800BD2D4 = 0;
    if (gLanguage == 0) {
        gLanguage = 0;
    }
    D_800C8174 = 0;
    D_800BDB20 = 0;
    gDialogBoxShown = 0;
    D_800BDDC8 = 0;
    D_800BDA0C = 0;
#if defined(VERSION_PAL)
    D_pal_800BE008 = 0;
#endif
    func_80026940();
}
#else
INCLUDE_ASM("src/game/tu_272F0", func_800269B8);
#endif
