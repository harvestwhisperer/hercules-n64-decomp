#include "common.h"
#include "src/game/audio.h"
#include "src/game/camera.h"
#include "src/game/cont.h"
#include "src/game/dialog.h"
#include "src/game/draw2d.h"
#include "src/game/fade.h"
#include "src/game/level.h"
#include "src/game/main.h"
#include "src/game/model.h"
#include "src/game/mojo.h"
#include "src/game/object.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/save.h"
#include "src/game/serena.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_27150.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/tu_63160.h"
#include "src/game/tu_66480.h"
#include "src/game/iolaus.h"
#include "src/game/hercules.h"
#include "src/game/tu_7A8B0.h"

/* Per-area code: environment (Level_SetupEnvironment) and scripted objects (Level_InitScripts and
 * the object functions after it), the front end (FrontEnd_Init and its objects), the attract
 * demo, the story pictures and credits (Story_Command), and the area's switch objects. */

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

/* Dialog variables: the words of gDialogVars. */
#define DIALOG_VARS ((s32 *)&gDialogVars)
/* Level objects that the atlas still declares as s32. */
#define OBJ(sym) ((Object *)(sym))
#define SLOTS(sym) ((Object **)&(sym))
/* Sound emitter attached to an object. */
#define SOUND(obj) ((Object *)(obj)->unk_190)
/* Position of a trigger of kind 4 or 5 (floats). */

/* Environment */
extern s32 gFogNear;             /* fog start (the fog ends at 1000) */
extern s32 gFogR;                /* fog color */
extern s32 gFogG;
extern s32 gFogB;
extern s32 gSceneLights[15];     /* ambient rgb, light 1 direction, rgb, light 2 direction, rgb */
extern s32 D_800C8178;           /* far plane */
extern s32 D_800BDB30;           /* default draw range */
extern Object *gSkyObject;       /* sky object of the area */
extern s32 D_800BDE9C;
extern f32 D_800BCCC0[3];        /* reflection look-at point */
extern f32 D_800BCCD8[3];        /* reflection up vector */
extern f32 D_800BD470[3];        /* reflection eye */

/* Level objects and trigger indices (set by the MOJO loader and the scripts) */
extern s32 D_80151870;
extern s32 D_80151874;
extern s32 D_80151E68;
extern s32 D_80151E70;
extern s32 D_80151F00;
extern s32 D_801517C4;
extern s32 D_801517D4;
extern s32 D_80151808;
extern s32 D_8015180C;
extern s32 D_80151810;
extern s32 D_80151814;
extern s32 D_80151818;
extern s32 D_8015181C;
extern s32 D_80151820;
extern s32 D_80151824;
extern s32 D_80151868;
extern s32 D_8015186C;
extern s32 D_80151EB8;
extern s32 D_80151EBC;
extern s32 D_80151EC0;
extern s32 D_80151EC4;
extern s32 D_80151EC8;
extern s32 D_80151ECC;
extern s32 D_80151EE4;
extern s32 D_80151EE8;
extern s32 D_80151F2C;
extern s32 D_80151F34;
extern Object *D_80151804;
extern Object *D_8015182C;
extern Object *D_80151840;
extern Object *D_80151844;
extern Object *D_80151848;
extern Object *D_8015184C;
extern Object *D_80151850;
extern Object *D_80151854;
extern Object *D_80151864;
extern Object *D_80151E54;
extern Object *D_80151E64;
extern Object *D_80151E74;
extern Object *D_80151E78;
extern Object *D_80151EA4;
extern Object *D_80151EE0;
extern Object *D_80151F38;

/* Shrines, statues and switches */
extern s32 D_800BDA08;           /* objects spawned by func_80038BC8, at most 4 */
extern Object *D_800BDE60[15];   /* objects spawned by func_80038BC8 */
extern u8 D_800B599C[][4];       /* glow colors of the gos shrines */
extern u8 D_800B59B4[][4];       /* glow colors of the olympus pedestals and statues */
extern s32 D_800A8684;           /* restarts the chasm sequence of func_8003A194 when > 0 */
extern s32 D_800B59CC;           /* step of func_8003A194 */
extern s32 D_800BDA9C;
extern s32 D_800BCC8C;           /* entries in D_800BDCF0 */
extern Object *D_800BDCF0[];     /* switch objects (func_8003D4CC) */

/* Front end */
extern s32 gLanguage;
extern s32 D_800A8680;           /* back at the front end: skip its intro */
extern Unk_80150860 gSaveFile[3];
extern s32 D_800C8190;           /* save slot to start from */
extern s32 D_800AE028;
extern s32 D_800BDD5C;           /* effects volume */
extern s16 D_800B59D0;           /* effects volume changed (with a test sound) */
extern s16 D_800B59D2;           /* effects volume changed */
extern s16 D_800B59D4;           /* music volume changed */
extern s32 gMenuResIds[40];      /* resource IDs of the front end and the menus */

/* Data of a front-end resource */
#define MENU_RSC(slot) rsc_get_data(gMenuResIds[slot])

/* Slots of gMenuResIds used by the front end */
#define RSLOT_MENU_BG 0
#define RSLOT_MENU_TLUT 1
#define RSLOT_PROMPT 2           /* pulsing "press start" */
#define RSLOT_PRESS_START 3
#define RSLOT_MAIN_BG 4
#define RSLOT_MAIN_TLUT 5
#define RSLOT_BOX 6              /* confirmation box */
#define RSLOT_BOX_TLUT 7
#define RSLOT_SLOT_PIC 8         /* [3]: picture of each save slot */
#define RSLOT_SLOT_TLUT 11       /* [3] */
#define RSLOT_DOT 14             /* volume bar dot */
#define RSLOT_SLOT1 15           /* highlighted save slot entries */
#define RSLOT_SLOT2 16
#define RSLOT_SLOT3 17
#define RSLOT_PANORAMA 18
#define RSLOT_PANORAMA_TLUT 19
#define RSLOT_LEGAL_PIC 20
#define RSLOT_DEV_PIC 22
#define RSLOT_LANG_BG 24
#define RSLOT_LANG_TLUT 25
#define RSLOT_LANG_NAME 26       /* [6] */
#define RSLOT_LANG_NAME_TLUT 32  /* [6] */
#define RSLOT_TITLE 38
#define RSLOT_TITLE_TLUT 39

/* Demo */
extern s16 sDemoState;           /* demo step (Demo_Update) */
extern s16 sDemoTimer;           /* demo: frames to wait */
extern s16 sDemoIndex;           /* demo: current demo */
extern s32 D_800BDB24;           /* demo interrupted */

/* Story pictures and credits */
extern s32 gCreditsStringsId;           /* credits strings resource */
extern char *gCreditsStrings;         /* credits strings */
extern s32 gCreditsLineCount;           /* lines of the current credits group */
extern s32 D_800B59DC;           /* story sequence being shown */
extern char *gStoryDialogs[];       /* dialog of each story sequence ("DLSTR00_START"...) */
extern s32 gStoryPictureIds[41];
extern s32 D_800BCC78;
extern Object *gStoryPictureObj;       /* story-picture actor */
extern s32 gDialogBoxShown;
extern s32 gCreditsNext;           /* next credits string */
extern char *gCreditsLines[];       /* lines of the current credits group */

/* Sets up the area's environment: sky object, fog, draw range, far plane, scene lights, clear
 * color and default footstep sound; also resets the objects of func_8000BD38/func_8000BDE8/
 * EnemyHealthBar_Create when arg1 is 0. */
/* NON_MATCHING: the base register of gSceneLights is used for different elements in the first
 * block. */
#ifdef NON_MATCHING
void Level_SetupEnvironment(s32 area, s32 arg1) {
    Object *sky;
    Object *clouds;

    D_800BDE9C = 0;
    Items_LoadNames();
    if (arg1 == 0) {
        func_8000BD38();
        func_8000BDE8();
        EnemyHealthBar_Create();
    }
    gSkyObject = NULL;
    D_800C8178 = 25000;
    gSceneLights[0] = 196;
    gSceneLights[1] = 170;
    gSceneLights[2] = 196;
    gSceneLights[3] = 0;
    gSceneLights[4] = 600;
    gSceneLights[5] = 0;
    gSceneLights[6] = 196;
    gSceneLights[7] = 196;
    gSceneLights[8] = 156;
    gSceneLights[9] = 0;
    gSceneLights[10] = 600;
    gSceneLights[11] = 0;
    gSceneLights[12] = 196;
    gSceneLights[13] = 196;
    gSceneLights[14] = 156;

    switch (area) {
        case 0x00: /* farm */
            func_8001B018(0x77, RES(0x60B, 0x5EC), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->unk_8C = 4;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 16000;
            sky->priority = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 196;
            gSceneLights[1] = 170;
            gSceneLights[8] = 156;
            gSceneLights[2] = 196;
            gSceneLights[6] = 196;
            gSceneLights[7] = 196;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_80151F00 = 400;
            D_80151870 = 0;
            D_80151874 = 0;
            D_80151E68 = 0;
            D_80151E70 = 0;
            D_800BCCCC = 0x41;
            SetClearColor(57, 123, 198);
            break;
        case 0x03: /* ruins */
        case 0x3C: /* demo2 */
            func_8001B018(0x77, RES(0x321, 0x303), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 992;
            gFogR = 167;
            gFogG = 140;
            gFogB = 87;
            D_800BDB30 = 14000;
            sky->priority = 0;
            sky->unk_8C = 1;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 190;
            gSceneLights[2] = 190;
            gSceneLights[1] = 190;
            gSceneLights[6] = 166;
            gSceneLights[7] = 166;
            gSceneLights[8] = 166;
            gSceneLights[3] = 0;
            gSceneLights[4] = 100;
            gSceneLights[5] = 100;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x4B;
            SetClearColor(229, 187, 140);
            D_800BD2D0->unk_90 = 2;
            break;
        case 0x04: /* nespa */
            func_8001B018(0x77, RES(0x653, 0x634), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 992;
            gFogR = 48;
            gFogG = 53;
            gFogB = 60;
            D_800BDB30 = -1;
            sky->priority = 0;
            sky->unk_8C = 1;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 170;
            gSceneLights[1] = 170;
            gSceneLights[2] = 170;
            gSceneLights[6] = 164;
            gSceneLights[7] = 164;
            gSceneLights[8] = 164;
            gSceneLights[3] = 0;
            gSceneLights[4] = 100;
            gSceneLights[5] = 100;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x4B;
            SetClearColor(19, 34, 96);
            break;
        case 0x01: /* forest */
        case 0x2E: /* cave */
            func_8001B018(0x77, RES(0x60B, 0x5EC), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 22000;
            sky->priority = 0;
            sky->unk_8C = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 156;
            gSceneLights[1] = 130;
            gSceneLights[8] = 116;
            gSceneLights[2] = 156;
            gSceneLights[6] = 156;
            gSceneLights[7] = 156;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x41;
            SetClearColor(57, 123, 198);
            D_800BD2D0->unk_90 = 1;
            break;
        case 0x02: /* traycus */
        case 0x2F: /* cykelair */
            func_8001B018(0x77, RES(0x60B, 0x5EC), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->unk_8C = 3;
            gFogNear = 996;
            gFogR = 112;
            gFogG = 137;
            gFogB = 123;
            D_800BDB30 = -1;
            sky->priority = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 190;
            gSceneLights[2] = 190;
            gSceneLights[1] = 190;
            gSceneLights[6] = 166;
            gSceneLights[7] = 166;
            gSceneLights[8] = 166;
            gSceneLights[3] = 0;
            gSceneLights[4] = 100;
            gSceneLights[5] = 100;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x41;
            SetClearColor(57, 123, 198);
            break;
        case 0x05: /* chasm */
            func_8001B018(0x77, RES(0x60B, 0x5EC), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->unk_8C = 3;
            gFogNear = 993;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = -1;
            sky->priority = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 196;
            gSceneLights[1] = 170;
            gSceneLights[8] = 156;
            gSceneLights[2] = 196;
            gSceneLights[6] = 196;
            gSceneLights[7] = 196;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800C8178 = 32000;
            D_800BCCCC = 0x8B;
            SetClearColor(57, 123, 198);
            break;
        case 0x06: /* rdthrace */
            func_8001B018(0x77, RES(0x640, 0x621), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->unk_8C = 2;
            gFogNear = 986;
            gFogR = 145;
            gFogG = 145;
            gFogB = 98;
            D_800BDB30 = 26000;
            D_800C8178 = 26000;
            sky->priority = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 166;
            gSceneLights[1] = 140;
            gSceneLights[8] = 126;
            gSceneLights[2] = 166;
            gSceneLights[6] = 166;
            gSceneLights[7] = 166;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x41;
            SetClearColor(198, 173, 99);
            D_800BD2D0->unk_90 = 1;
            break;
        case 0x07: /* thrace */
            func_8001B018(0x77, RES(0x60B, 0x5EC), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->unk_8C = 2;
            gFogNear = 992;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 28000;
            D_800C8178 = 28000;
            sky->priority = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 196;
            gSceneLights[1] = 170;
            gSceneLights[8] = 156;
            gSceneLights[2] = 196;
            gSceneLights[6] = 196;
            gSceneLights[7] = 196;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x4B;
            SetClearColor(57, 123, 198);
            break;
        case 0x08: /* smpass */
            func_8001B018(0x77, RES(0x803, 0x7E3), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->unk_8C = 4;
            gFogNear = 977;
            D_800BDB30 = 32000;
            D_800C8178 = 32000;
            sky->priority = 0;
            gFogR = 180;
            gFogG = 199;
            gFogB = 200;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 180;
            gSceneLights[2] = 199;
            gSceneLights[1] = 200;
            gSceneLights[6] = 180;
            gSceneLights[7] = 199;
            gSceneLights[8] = 200;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x47;
            SetClearColor(99, 99, 132);
            D_800BD2D0->unk_90 = 2;
            break;
        case 0x09: /* alpsius */
            func_8001B018(0x77, RES(0x803, 0x7E3), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->unk_8C = 4;
            gFogNear = 985;
            gFogR = 180;
            gFogG = 199;
            D_800BDB30 = 20000;
            sky->priority = 0;
            gFogB = 200;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 200;
            gSceneLights[1] = 220;
            gSceneLights[8] = 220;
            gSceneLights[2] = 219;
            gSceneLights[6] = 200;
            gSceneLights[7] = 219;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x47;
            SetClearColor(99, 99, 132);
            break;
        case 0x0A: /* graves */
            func_8001B018(0x77, RES(0x653, 0x634), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 986;
            gFogR = 30;
            gFogG = 32;
            gFogB = 45;
            D_800BDB30 = -1;
            sky->priority = 0;
            sky->unk_8C = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 64;
            gSceneLights[1] = 64;
            gSceneLights[2] = 64;
            gSceneLights[6] = 64;
            gSceneLights[7] = 64;
            gSceneLights[8] = 64;
            gSceneLights[3] = 100;
            gSceneLights[4] = 100;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800C8178 = 32000;
            D_800BCCCC = 0x3D;
            SetClearColor(19, 34, 96);
            break;
        case 0x14: /* mnemlair */
            func_8001B018(0x77, RES(0x31E, 0x300), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 12000;
            D_800C8178 = 20000;
            sky->priority = 0;
            sky->unk_8C = 1;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 136;
            gSceneLights[1] = 110;
            gSceneLights[8] = 96;
            gSceneLights[2] = 136;
            gSceneLights[6] = 136;
            gSceneLights[7] = 136;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x3D;
            SetClearColor(41, 16, 16);
            break;
        case 0x15: /* forge */
            func_8001B018(0x77, RES(0x803, 0x7E3), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 12000;
            D_800C8178 = 20000;
            sky->priority = 0;
            sky->unk_8C = 1;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 136;
            gSceneLights[1] = 110;
            gSceneLights[8] = 96;
            gSceneLights[2] = 136;
            gSceneLights[6] = 136;
            gSceneLights[7] = 136;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x3D;
            SetClearColor(99, 99, 132);
            break;
        case 0x0B: /* seapath */
            func_8001B018(0x77, RES(0x640, 0x621), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 32000;
            sky->priority = 0;
            sky->unk_8C = 1;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 196;
            gSceneLights[1] = 170;
            gSceneLights[8] = 156;
            gSceneLights[2] = 196;
            gSceneLights[6] = 196;
            gSceneLights[7] = 196;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x3D;
            SetClearColor(198, 173, 99);
            D_800BD2D0->unk_90 = 3;
            break;
        case 0x0C: /* porticus */
            func_8001B018(0x77, RES(0x60B, 0x5EC), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 20000;
            D_800C8178 = 20000;
            sky->priority = 0;
            sky->unk_8C = 1;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 196;
            gSceneLights[1] = 170;
            gSceneLights[8] = 156;
            gSceneLights[2] = 196;
            gSceneLights[6] = 196;
            gSceneLights[7] = 196;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x3D;
            SetClearColor(57, 123, 198);
            break;
        case 0x0D: /* tantalus */
            func_8001B018(0x77, RES(0x653, 0x634), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 990;
            gFogR = 39;
            gFogG = 23;
            gFogB = 30;
            D_800BDB30 = 32000;
            D_800C8178 = 32000;
            sky->priority = 0;
            sky->unk_8C = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 64;
            gSceneLights[1] = 64;
            gSceneLights[2] = 64;
            gSceneLights[6] = 64;
            gSceneLights[7] = 64;
            gSceneLights[8] = 64;
            gSceneLights[3] = 100;
            gSceneLights[4] = 100;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x3D;
            SetClearColor(19, 34, 96);
            break;
        case 0x0E: /* tavern1..4 */
        case 0x0F:
        case 0x10:
        case 0x11:
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gSceneLights[0] = 126;
            gSceneLights[2] = 100;
            gSceneLights[8] = 86;
            gSceneLights[4] = 600;
            gSceneLights[1] = 126;
            gSceneLights[6] = 126;
            gSceneLights[7] = 126;
            gSceneLights[3] = 0;
            gSceneLights[5] = 0;
            D_800BDB30 = 12000;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x8B;
            SetClearColor(0, 0, 0);
            break;
        case 0x12: /* olympus */
            func_8001B018(0x81, RES(0x416, 0x3F8), 0, 0);
            func_8001B018(0x82, RES(0x413, 0x3F5), 0, 0);
            func_8001B018(0x83, RES(0x414, 0x3F6), 0, 0);
            func_8001B018(0x84, RES(0x415, 0x3F7), 0, 0);
            D_800BD2D0->unk_90 = 3;
            /* fallthrough */
        case 0x33: /* braxlair */
            func_8001B018(0x77, RES(0x640, 0x621), 0, 0);
            func_8001B018(0x78, RES(0x683, 0x664), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->priority = 0;
            sky->unk_8C = 2;
            sky->pos[1] = 0.0f;
            clouds = func_80026748(0x78);
            clouds->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            clouds->unk_90 = 4;
            gFogNear = 995;
            gFogR = 100;
            gFogG = 100;
            gFogB = 65;
            clouds->type = 0x49;
            clouds->update = (void *)func_800145A8;
            clouds->priority = 0;
            clouds->unk_8C = 2;
            clouds->unk_94 = 0;
            clouds->pos[1] = 0.0f;
            sky->unk_98 = (s32)clouds;
            gSceneLights[0] = 196;
            gSceneLights[1] = 170;
            gSceneLights[8] = 156;
            gSceneLights[4] = 600;
            D_800BDB30 = -1;
            gSceneLights[2] = 196;
            gSceneLights[6] = 196;
            gSceneLights[7] = 196;
            gSceneLights[3] = 0;
            gSceneLights[5] = 0;
            D_800C8178 = 30000;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x3D;
            SetClearColor(198, 173, 99);
            break;
        case 0x13: /* labrinth */
        case 0x36: /* gryplair */
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gSceneLights[0] = 136;
            gSceneLights[1] = 110;
            gSceneLights[8] = 96;
            gSceneLights[4] = 600;
            gSceneLights[2] = 136;
            gSceneLights[6] = 136;
            gSceneLights[7] = 136;
            gSceneLights[3] = 0;
            gSceneLights[5] = 0;
            D_800BDB30 = 12000;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x4B;
            SetClearColor(0, 0, 0);
            D_800BD2D0->unk_90 = 2;
            break;
        case 0x16: /* gigalair */
        case 0x17: /* astrlair */
        case 0x34: /* astrmaze */
        case 0x35: /* gigamaze */
            func_8001B018(0x77, RES(0x653, 0x634), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 992;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 20000;
            D_800C8178 = 24000;
            sky->priority = 0;
            sky->unk_8C = 2;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 136;
            gSceneLights[1] = 110;
            gSceneLights[8] = 96;
            gSceneLights[2] = 136;
            gSceneLights[6] = 136;
            gSceneLights[7] = 136;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x4B;
            SetClearColor(19, 34, 96);
            D_800BD2D0->unk_90 = 2;
            break;
        case 0x2C: /* titlelev: front end */
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gSceneLights[0] = 126;
            gSceneLights[2] = 100;
            gSceneLights[8] = 86;
            gSceneLights[3] = -202;
            gSceneLights[4] = 922;
            gSceneLights[5] = -40;
            gSceneLights[1] = 126;
            gSceneLights[6] = 126;
            gSceneLights[7] = 126;
            D_800BDB30 = 24000;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x8B;
            FrontEnd_Init();
            SetClearColor(0, 0, 0);
            break;
        case 0x31: /* titlelev */
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gSceneLights[0] = 126;
            gSceneLights[2] = 100;
            gSceneLights[8] = 86;
            gSceneLights[3] = -202;
            gSceneLights[4] = 922;
            gSceneLights[5] = -40;
            gSceneLights[1] = 126;
            gSceneLights[6] = 126;
            gSceneLights[7] = 126;
            D_800BDB30 = 24000;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x8B;
            actor_type_load(10);
            SetClearColor(0, 0, 0);
            break;
        case 0x2D: /* areslair */
            gFogNear = 994;
            gFogR = 28;
            gFogG = 27;
            gSceneLights[0] = 136;
            gSceneLights[1] = 110;
            gSceneLights[8] = 96;
            gSceneLights[4] = 600;
            D_800BDB30 = 16000;
            gFogB = 0;
            gSceneLights[2] = 136;
            gSceneLights[6] = 136;
            gSceneLights[7] = 136;
            gSceneLights[3] = 0;
            gSceneLights[5] = 0;
            D_800C8178 = 20000;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x4B;
            D_800BD2D0->unk_90 = 3;
            break;
        case 0x30: /* demo1 */
        case 0x3D: /* demo3 */
        case 0x3E: /* demo4 */
        case 0x3F: /* demo5 */
            func_8001B018(0x77, RES(0x60B, 0x5EC), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = 22000;
            sky->priority = 0;
            sky->unk_8C = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 156;
            gSceneLights[1] = 130;
            gSceneLights[8] = 116;
            gSceneLights[2] = 156;
            gSceneLights[6] = 156;
            gSceneLights[7] = 156;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x41;
            SetClearColor(57, 123, 198);
            break;
        case 0x32: /* gos */
            func_8001B018(0x77, RES(0x60B, 0x5EC), 0, 0);
            sky = func_80026748(0x77);
            gSkyObject = sky;
            sky->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = 0x49;
            sky->update = (void *)func_800145A8;
            sky->unk_8C = 4;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            D_800BDB30 = -1;
            D_800C8178 = 32000;
            sky->priority = 0;
            sky->pos[1] = -3000.0f;
            gSceneLights[0] = 196;
            gSceneLights[1] = 170;
            gSceneLights[8] = 156;
            gSceneLights[2] = 196;
            gSceneLights[6] = 196;
            gSceneLights[7] = 196;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x41;
            SetClearColor(57, 123, 198);
            func_8001B018(0x7B, RES(0x55F, 0x540), 0, 0);
            func_8001B018(0x7C, RES(0x563, 0x544), 0, 0);
            func_8001B018(0x7D, RES(0x561, 0x542), 0, 0);
            func_8001B018(0x7E, RES(0x562, 0x543), 0, 0);
            func_8001B018(0x7F, RES(0x560, 0x541), 0, 0);
            func_8001B018(0x80, RES(0x564, 0x545), 0, 0);
            break;
        case 0x18 ... 0x2B: /* room1..room20 */
        case 0x37 ... 0x3B: /* room21..room25 */
            gSceneLights[0] = 126;
            gSceneLights[1] = 126;
            gSceneLights[6] = 126;
            gSceneLights[7] = 126;
            gSceneLights[2] = 100;
            gSceneLights[8] = 86;
            gSceneLights[3] = 0;
            gSceneLights[4] = 0;
            gSceneLights[5] = 0;
            break;
        default:
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gSceneLights[2] = 100;
            gSceneLights[8] = 86;
            D_800BDB30 = 8000;
            gSceneLights[0] = 126;
            gSceneLights[1] = 126;
            gSceneLights[6] = 126;
            gSceneLights[7] = 126;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            D_800C8178 = 10000;
            Lights_Set(gSceneLights);
            D_800BCCCC = 0x4B;
            SetClearColor(0, 0, 0);
            break;
    }
    if (gSkyObject != NULL) {
        SceneLights_Save(gSkyObject);
    }
}
#else
INCLUDE_ASM("src/game/level", Level_SetupEnvironment);
#endif

/* Sets up the area's scripted objects and dialog triggers after the level is loaded. */
void Level_InitScripts(s32 area) {
    func_8003D4CC();
    switch (area) {
        case 0x00: /* farm */
            Farm_InitScripts();
            break;
        case 0x01: /* forest */
            Forest_InitScripts();
            break;
        case 0x02: /* traycus */
            Traycus_InitScripts();
            break;
        case 0x05: /* chasm */
            Chasm_InitScripts();
            break;
        case 0x07: /* thrace */
            Thrace_InitScripts();
            break;
        case 0x0B: /* seapath */
            func_80038A48();
            break;
        case 0x0C: /* porticus */
            func_80038A50();
            break;
        case 0x12: /* olympus */
            Olympus_InitScripts();
            break;
        case 0x14: /* mnemlair */
            MnemLair_InitScripts();
            break;
        case 0x15: /* forge */
            func_80038A58();
            break;
        case 0x2E: /* cave */
            Cave_InitScripts();
            break;
        case 0x1A: /* room3 */
        case 0x3A: /* room24 */
            func_8003843C(area);
            break;
        case 0x17: /* astrlair */
            AstrLair_InitScripts();
            break;
        case 0x2D: /* areslair */
            AresLair_InitScripts();
            break;
        case 0x36: /* gryplair */
            GrypLair_InitScripts();
            break;
        case 0x32: /* gos */
            Gos_InitScripts();
            break;
    }
}

/* Leaving the area: destroys the objects whose type is outside 4..12. */
void func_800376F0(s32 area) {
    Obj_DestroyOutsideRange(4, 12);
}

/* farm: the DLCHER_* dialog triggers (Chiron's lessons). */
void Farm_InitScripts(void) {
    gDialogVars.unk_7C = 0;
    if (gDialogVars.unk_D0 == 0) {
        gTriggers[Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_START", NULL)].unk_C = 1;
        gDialogVars.unk_D0 = 1;
    }
    D_80151EB8 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_GRAB", NULL);
    D_80151F2C = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_METER", NULL);
    D_80151ECC = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DROP_ROCK", NULL);
    D_80151EC0 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_SMALL_ROCK", NULL);
    D_80151EC8 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_LIFT", NULL);
    D_801517C4 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_THROW", NULL);
    D_80151EC4 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_ROCKS_DONE", NULL);
    D_80151F34 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_KICK", NULL);
    D_80151820 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_LADDER", NULL);
    D_80151810 = Trigger_Add(NULL, 5, 0, 150, 0, "DLCHER_POINT5", NULL);
    gTriggers[D_80151810].x = -878.0f;
    gTriggers[D_80151810].y = 2169.0f;
    gTriggers[D_80151810].z = 8181.0f;
    D_80151814 = Trigger_Add(NULL, 5, 0, 150, 0, "DLCHER_POINT6", NULL);
    gTriggers[D_80151814].x = 1505.0f;
    gTriggers[D_80151814].y = 2268.0f;
    gTriggers[D_80151814].z = 8064.0f;
    D_80151808 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY1", NULL);
    D_8015180C = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY2", NULL);
    D_80151EBC = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY_GRAB", NULL);
    D_801517D4 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY_THROW", NULL);
    D_80151EE8 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY_THROW_DONE", NULL);
    D_80151818 = Trigger_Add(NULL, 4, 0, 500, 0, "DLCHER_POINT8", NULL);
    gTriggers[D_80151818].x = 2607.0f;
    gTriggers[D_80151818].z = 557.0f;
    D_8015186C = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_SUCCEED", NULL);
    D_8015181C = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_FAIL", NULL);
}

/* areslair: stops the four objects of D_80151F08 and loads the actor types of the fight. */
void AresLair_InitScripts(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        SLOTS(D_80151F08)[i]->update = Obj_NoOp;
        SLOTS(D_80151F08)[i]->unk_170 = Obj_NoOp;
        SLOTS(D_80151F08)[i]->unk_C0 = 0;
    }
    actor_type_load(8);
    actor_type_load(2);
    actor_type_load(0x20);
    actor_type_load(0x21);
    actor_type_load(0x22);
    actor_type_load(0x32);
}

/* astrlair: the two lifts D_80151EA0 and D_80151F18 remember their lower y; the first gets
 * a sound and func_80037CFC. */
void AstrLair_InitScripts(void) {
    Object *sound = SoundEmitter_Create(14, 0, 0);

    OBJ(D_80151EA0)->unk_190 = (s32)sound;
    sound->unk_FC[0] = OBJ(D_80151EA0)->unk_FC[0];
    SOUND(OBJ(D_80151EA0))->unk_FC[1] = OBJ(D_80151EA0)->unk_FC[1];
    SOUND(OBJ(D_80151EA0))->unk_FC[2] = OBJ(D_80151EA0)->unk_FC[2];
    SOUND(OBJ(D_80151EA0))->unk_90 = 0;
    OBJ(D_80151EA0)->unk_170 = func_80037CFC;
    OBJ(D_80151EA0)->unk_88 = 0;
    OBJ(D_80151EA0)->unk_C0 = 0;
    OBJ(D_80151EA0)->unk_7C = OBJ(D_80151EA0)->unk_FC[1];
    OBJ(D_80151F18)->unk_C0 = 1;
    OBJ(D_80151F18)->unk_7C = OBJ(D_80151F18)->unk_FC[1];
}

/* Lift pair: while unk_88 counts down both rise to 200 above their lower y, then sink back; the
 * sound plays while the first one moves. */
/* NON_MATCHING: the decrement of unk_88 is scheduled after the first compare. */
#ifdef NON_MATCHING
void func_80037CFC(Object *obj) {
    if (obj->unk_88 != 0) {
        obj->unk_88--;
        if (obj->unk_FC[1] < obj->unk_7C + 200) {
            obj->unk_FC[1] += 1.0f;
            if (obj->unk_FC[1] > obj->unk_7C + 200) {
                obj->unk_FC[1] = obj->unk_7C + 200;
            } else {
                SOUND(OBJ(D_80151EA0))->unk_90 = 1;
            }
        } else {
            SOUND(OBJ(D_80151EA0))->unk_90 = 0;
        }
        obj = OBJ(D_80151F18);
        if (obj->unk_FC[1] < obj->unk_7C + 200) {
            obj->unk_FC[1] += 1.0f;
            if (obj->unk_FC[1] > obj->unk_7C + 200) {
                obj->unk_FC[1] = obj->unk_7C + 200;
            }
        }
    } else {
        if (obj->unk_FC[1] > obj->unk_7C) {
            obj->unk_FC[1] -= 1.0f;
            if (obj->unk_FC[1] < obj->unk_7C) {
                obj->unk_FC[1] = obj->unk_7C;
            } else {
                SOUND(OBJ(D_80151EA0))->unk_90 = 1;
            }
        } else {
            SOUND(OBJ(D_80151EA0))->unk_90 = 0;
        }
        obj = OBJ(D_80151F18);
        if (obj->unk_FC[1] > obj->unk_7C) {
            obj->unk_FC[1] -= 1.0f;
            if (obj->unk_FC[1] < obj->unk_7C) {
                obj->unk_FC[1] = obj->unk_7C;
            }
        }
    }
}
#else
INCLUDE_ASM("src/game/level", func_80037CFC);
#endif

/* gryplair: loads model 0x3E and ska 0xB, links the four objects D_80151828..D_80151838 to
 * the four sliding objects D_80151E7C..D_80151E88 (each with a sound, moving diagonally by 6 from
 * its start x/z), and sets up the objects of func_800382BC and func_80038308. */
void GrypLair_InitScripts(void) {
    Object *sound1;
    Object *sound2;
    Object *sound3;
    Object *sound4;
    Object *sound5;
    Object *sound6;

    func_8003F874(0);
    Resource_LoadModel(0x3E, RES(0x7F5, 0x7D5));
    func_8003F874(1);
    Resource_LoadSka(0xB, RES(0x7F6, 0x7D6), 0);

    OBJ(D_80151828)->unk_B8 = 2000;
    OBJ(D_80151828)->unk_B4 = 2000;
    OBJ(D_80151828)->unk_74 = D_80151E7C;
    OBJ(D_80151828)->unk_44 = 3;
    OBJ(D_80151828)->unk_84 = -1;
    OBJ(D_80151830)->unk_B8 = 2000;
    OBJ(D_80151830)->unk_B4 = 2000;
    OBJ(D_80151830)->unk_74 = D_80151E80;
    OBJ(D_80151830)->unk_44 = 3;
    OBJ(D_80151830)->unk_84 = -1;
    OBJ(D_80151834)->unk_B8 = 2000;
    OBJ(D_80151834)->unk_B4 = 2000;
    OBJ(D_80151834)->unk_74 = D_80151E84;
    OBJ(D_80151834)->unk_44 = 3;
    OBJ(D_80151834)->unk_84 = -1;
    OBJ(D_80151838)->unk_B8 = 2000;
    OBJ(D_80151838)->unk_B4 = 2000;
    OBJ(D_80151838)->unk_74 = D_80151E88;
    OBJ(D_80151838)->unk_44 = 3;
    OBJ(D_80151838)->unk_84 = -1;

    sound1 = SoundEmitter_Create(15, 0, 3000);
    OBJ(D_80151E7C)->unk_190 = (s32)sound1;
    OBJ(D_80151E7C)->unk_74 = D_80151E8C;
    OBJ(D_80151E7C)->unk_64 = sound1->unk_FC[0] = OBJ(D_80151E7C)->unk_FC[0];
    sound1->unk_FC[1] = OBJ(D_80151E7C)->unk_FC[1];
    OBJ(D_80151E7C)->unk_68 = sound1->unk_FC[2] = OBJ(D_80151E7C)->unk_FC[2];
    sound1->unk_90 = 0;
    OBJ(D_80151E7C)->vel[0] = -6.0f;
    OBJ(D_80151E7C)->vel[2] = -6.0f;
    OBJ(D_80151E7C)->unk_C0 = 0;

    sound2 = SoundEmitter_Create(15, 0, 3000);
    OBJ(D_80151E80)->unk_190 = (s32)sound2;
    OBJ(D_80151E80)->unk_74 = D_80151E90;
    OBJ(D_80151E80)->unk_64 = sound2->unk_FC[0] = OBJ(D_80151E80)->unk_FC[0];
    sound2->unk_FC[1] = OBJ(D_80151E80)->unk_FC[1];
    OBJ(D_80151E80)->unk_68 = sound2->unk_FC[2] = OBJ(D_80151E80)->unk_FC[2];
    sound2->unk_90 = 0;
    OBJ(D_80151E80)->vel[0] = -6.0f;
    OBJ(D_80151E80)->vel[2] = 6.0f;
    OBJ(D_80151E80)->unk_C0 = 0;

    sound3 = SoundEmitter_Create(15, 0, 3000);
    OBJ(D_80151E84)->unk_190 = (s32)sound3;
    OBJ(D_80151E84)->unk_74 = D_80151E94;
    OBJ(D_80151E84)->unk_64 = sound3->unk_FC[0] = OBJ(D_80151E84)->unk_FC[0];
    sound3->unk_FC[1] = OBJ(D_80151E84)->unk_FC[1];
    OBJ(D_80151E84)->unk_68 = sound3->unk_FC[2] = OBJ(D_80151E84)->unk_FC[2];
    sound3->unk_90 = 0;
    OBJ(D_80151E84)->vel[0] = 6.0f;
    OBJ(D_80151E84)->vel[2] = 6.0f;
    OBJ(D_80151E84)->unk_C0 = 0;

    sound4 = SoundEmitter_Create(15, 0, 3000);
    OBJ(D_80151E88)->unk_190 = (s32)sound4;
    OBJ(D_80151E88)->unk_74 = D_80151E98;
    OBJ(D_80151E88)->unk_64 = sound4->unk_FC[0] = OBJ(D_80151E88)->unk_FC[0];
    sound4->unk_FC[1] = OBJ(D_80151E88)->unk_FC[1];
    OBJ(D_80151E88)->unk_68 = sound4->unk_FC[2] = OBJ(D_80151E88)->unk_FC[2];
    sound4->unk_90 = 0;
    OBJ(D_80151E88)->vel[0] = 6.0f;
    OBJ(D_80151E88)->vel[2] = -6.0f;
    OBJ(D_80151E88)->unk_C0 = 0;

    OBJ(D_80151EA8)->unk_170 = func_800382BC;
    sound5 = SoundEmitter_Create(14, 0, 0);
    OBJ(D_80151EA8)->unk_190 = (s32)sound5;
    sound5->unk_FC[0] = OBJ(D_80151EA8)->unk_FC[0];
    sound5->unk_FC[1] = OBJ(D_80151EA8)->unk_FC[1];
    sound5->unk_FC[2] = OBJ(D_80151EA8)->unk_FC[2];
    sound5->unk_90 = 0;
    OBJ(D_80151EA8)->unk_54 = 0;
    OBJ(D_80151EA8)->unk_C0 = 0;
    OBJ(D_80151F1C)->unk_170 = func_800382BC;
    OBJ(D_80151F1C)->unk_190 = 0;
    OBJ(D_80151F1C)->unk_54 = 0;

    OBJ(D_80151E6C)->unk_170 = func_80038308;
    sound6 = SoundEmitter_Create(0x1D, 2, 0);
    OBJ(D_80151E6C)->unk_190 = (s32)sound6;
    sound6->unk_FC[0] = OBJ(D_80151E6C)->unk_FC[0];
    sound6->unk_FC[1] = OBJ(D_80151E6C)->unk_FC[1];
    sound6->unk_FC[2] = OBJ(D_80151E6C)->unk_FC[2];
    sound6->unk_90 = 0;
    OBJ(D_80151E6C)->unk_54 = 0;
    OBJ(D_80151E6C)->unk_5C = 0;
    OBJ(D_80151E6C)->unk_60 = 0;
}

/* gryplair sliding object (unk_170): on its first call starts its sound and raises the
 * unk_54 of the three objects of func_800382BC/func_80038308 by 600; slides by its velocity
 * (moving its linked object unk_74 along) until it is 1000 from its start x. */
void func_800381EC(Object *obj) {
    s32 dist;

    if (obj->unk_170 != func_800381EC) {
        obj->unk_170 = func_800381EC;
        SOUND(obj)->unk_90 = 1;
        OBJ(D_80151EA8)->unk_54 += 600;
        OBJ(D_80151F1C)->unk_54 += 600;
        OBJ(D_80151E6C)->unk_54 += 600;
    }
    dist = (s32)obj->unk_FC[0] - obj->unk_64;
    if (dist < 0) {
        dist = -dist;
    }
    if (dist < 1000) {
        Object *link = (Object *)obj->unk_74;

        obj->unk_FC[0] += obj->vel[0];
        obj->unk_FC[2] += obj->vel[2];
        link->unk_FC[0] += obj->vel[0];
        link->unk_FC[2] += obj->vel[2];
    }
}

/* Rises by 3 per frame while unk_54 counts down by 3, with its sound on. */
void func_800382BC(Object *obj) {
    if (obj->unk_54 != 0) {
        obj->unk_54 -= 3;
        obj->unk_FC[1] += 3.0f;
        if (obj->unk_190 != 0) {
            SOUND(obj)->unk_90 = 1;
        }
    } else if (obj->unk_190 != 0) {
        SOUND(obj)->unk_90 = 0;
    }
}

/* Once unk_54 reaches 2400: sinks 600 (5 per frame), waits 130 frames, rises 600 again, with
 * its sound while moving; stops when the boss is gone or beaten. */
void func_80038308(Object *obj) {
    if (obj->unk_54 >= 2400) {
        switch (obj->unk_5C) {
            case 0:
                obj->unk_60 += 5;
                obj->unk_FC[1] -= 5.0f;
                if (obj->unk_60 >= 600) {
                    SOUND(obj)->unk_90 = 0;
                    obj->unk_5C = 1;
                    obj->unk_60 = 130;
                }
                SOUND(obj)->unk_90 = 1;
                break;
            case 1:
                if (obj->unk_60 != 0) {
                    obj->unk_60--;
                } else {
                    SOUND(obj)->unk_90 = 1;
                    obj->unk_5C = 2;
                    obj->unk_60 = 0;
                }
                break;
            case 2:
                obj->unk_60 += 5;
                obj->unk_FC[1] += 5.0f;
                if (obj->unk_60 >= 600) {
                    SOUND(obj)->unk_90 = 0;
                    obj->unk_170 = Obj_NoOp;
                }
                break;
        }
        if (gBoss == NULL || gBoss->unk_B4 <= 0) {
            SOUND(obj)->unk_90 = 0;
            obj->unk_170 = Obj_NoOp;
        }
    }
}

/* room3: starts func_8003A2D8 on D_801517CC/D_801517D0. room24: places an NPC by player
 * type. */
void func_8003843C(s32 area) {
    switch (area) {
        case 0x1A:
            OBJ(D_801517CC)->unk_170 = func_8003A2D8;
            OBJ(D_801517CC)->unk_34 = 2;
            OBJ(D_801517D0)->unk_170 = func_8003A2D8;
            OBJ(D_801517D0)->unk_34 = 1;
            break;
        case 0x3A:
            if (D_800BD2D0->unk_10 == 1) {
                Serena_LoadModel();
                Serena_CreateNpc(30, -595, -1345)->unk_8 = 0;
            } else if (D_800BD2D0->unk_10 == 5) {
                Hercules_LoadModel(1);
                Hercules_CreateNpc(1, 30, -595, -1345)->unk_8 = 0;
            }
            break;
    }
}

/* traycus: starts func_8003A2D8 on D_80151EDC. */
void Traycus_InitScripts(void) {
    OBJ(D_80151EDC)->unk_170 = func_8003A2D8;
    OBJ(D_80151EDC)->unk_34 = 0;
}

/* forest: model slot 0x66, the two switch triggers, and the two gates D_80151EAC/D_80151EB0
 * (func_8003A34C) or, once opened (dialog variables 0x21/0x22), their open state. */
void Forest_InitScripts(void) {
    func_8001B018(0x66, RES(0x6CE, 0x6AF), 0, 0);
    Trigger_Add(OBJ(D_801517EC), 6, 1, OBJ(D_801517EC)->unk_54, 0, "DLFORES_SWITCH1", NULL);
    Trigger_Add(OBJ(D_801517F0), 6, 1, OBJ(D_801517F0)->unk_54, 0, "DLFORES_SWITCH2", NULL);
    if (gDialogVars.unk_84 == 0) {
        OBJ(D_80151F28)->unk_8 += 0x8000;
        OBJ(D_80151EAC)->unk_170 = func_8003A34C;
        OBJ(D_80151EAC)->unk_3C = 0x21;
        OBJ(D_80151EAC)->unk_40 = 0x24;
        OBJ(D_80151EAC)->unk_30 = D_80151F24;
        OBJ(D_80151EAC)->unk_34 = D_80151858;
        OBJ(D_80151EAC)->unk_38 = D_80151E5C;
        OBJ(D_80151EAC)->unk_6C = 0;
        OBJ(D_80151EAC)->unk_74 = 0;
        OBJ(D_80151858)->update = Obj_NoOp;
        OBJ(D_80151858)->unk_C0 = 0;
        OBJ(D_80151E5C)->update = Obj_NoOp;
        OBJ(D_80151E5C)->unk_C0 = 0;
    } else {
        OBJ(D_80151EAC)->update = Obj_NoOp;
        OBJ(D_80151F24)->update = Obj_NoOp;
        OBJ(D_80151EAC)->unk_C0 = 0;
        OBJ(D_80151F24)->unk_C0 = 0;
        OBJ(D_80151858)->unk_C0 = 1;
        OBJ(D_80151858)->update = (void *)func_80014044;
        OBJ(D_80151E5C)->unk_C0 = 1;
        OBJ(D_80151E5C)->update = (void *)func_80014044;
    }
    if (gDialogVars.unk_88 == 0) {
        OBJ(D_80151EB0)->unk_170 = func_8003A34C;
        OBJ(D_80151EB0)->unk_3C = 0x22;
        OBJ(D_80151EB0)->unk_40 = 0x24;
        OBJ(D_80151EB0)->unk_30 = D_80151F28;
        OBJ(D_80151EB0)->unk_34 = D_8015185C;
        OBJ(D_80151EB0)->unk_38 = D_80151E60;
        OBJ(D_80151EB0)->unk_6C = 0;
        OBJ(D_80151EAC)->unk_74 = 1;
        OBJ(D_8015185C)->update = Obj_NoOp;
        OBJ(D_8015185C)->unk_C0 = 0;
        OBJ(D_80151E60)->update = Obj_NoOp;
        OBJ(D_80151E60)->unk_C0 = 0;
    } else {
        func_8003D5F8(OBJ(D_801517F0), 0x66);
        OBJ(D_80151EB0)->update = Obj_NoOp;
        OBJ(D_80151F28)->update = Obj_NoOp;
        OBJ(D_80151EB0)->unk_C0 = 0;
        OBJ(D_80151F28)->unk_C0 = 0;
        OBJ(D_8015185C)->unk_C0 = 1;
        OBJ(D_8015185C)->update = (void *)func_80014044;
        OBJ(D_80151E60)->unk_C0 = 1;
        OBJ(D_80151E60)->update = (void *)func_80014044;
    }
}

/* cave: an NPC for player types 1 and 3. */
void Cave_InitScripts(void) {
    if (D_800BD2D0->unk_10 == 1) {
        Iolaus_LoadModel(3);
        Iolaus_CreateNpc(3, -1885, -361, -1160)->unk_8 = -0x4EEE;
    } else if (D_800BD2D0->unk_10 == 3) {
        Hercules_LoadModel(1);
        Hercules_CreateNpc(1, -1885, -361, -1160)->unk_8 = -0xCB5F;
    }
}

/* thrace: an NPC for player types 1 and 3. */
void Thrace_InitScripts(void) {
    if (D_800BD2D0->unk_10 == 1) {
        Iolaus_LoadModel(3);
        Iolaus_CreateNpc(3, -1055, -33, 356)->unk_8 = -0xE4F9;
    } else if (D_800BD2D0->unk_10 == 3) {
        Hercules_LoadModel(1);
        Hercules_CreateNpc(1, -1055, -33, 356)->unk_8 = -0xA93D;
    }
}

/* chasm: D_80151E9C links D_80151E58 and gets an active trigger calling func_8003A194. */
void Chasm_InitScripts(void) {
    OBJ(D_80151E9C)->unk_30 = D_80151E58;
    D_80151868 = Trigger_Add(OBJ(D_80151E9C), 1, 1, 0, 0, NULL, func_8003A194);
    gTriggers[D_80151868].unk_C = 1;
}

/* mnemlair: an active trigger calling func_800389E8, the "DLHIND_MNEMLAIR_READ" trigger
 * at (2841, 34), and reset of dialog variables 0x25/0x26 unless 0x25 is 20. */
void MnemLair_InitScripts(void) {
    D_80151824 = Trigger_Add(func_800267EC(), 1, 1, 0, 0, NULL, func_800389E8);
    gTriggers[D_80151824].unk_C = 1;
    D_80151EE4 = Trigger_Add(NULL, 4, 0, 200, 0, "DLHIND_MNEMLAIR_READ", NULL);
    gTriggers[D_80151EE4].x = 2841.0f;
    gTriggers[D_80151EE4].z = 34.0f;
    if (gDialogVars.unk_94 != 20) {
        gDialogVars.unk_94 = 0;
        gDialogVars.unk_98 = 0;
    }
}

/* mnemlair trigger: dialog variable 0x25 goes 0 -> 1, and 2 -> 3 with camera mode 0x13. */
void func_800389E8(Object *obj) {
    switch (gDialogVars.unk_94) {
        case 0:
            gDialogVars.unk_94 = 1;
            break;
        case 2:
            gDialogVars.unk_94 = 3;
            Camera_SetMode(gCamera, 0x13, 0);
            break;
    }
}

void func_80038A48(void) {
}

void func_80038A50(void) {
}

void func_80038A58(void) {
}

/* gos: func_80038BC8 on six objects; D_80151E74 waits for D_80151EB4 (func_80038AE0). */
void Gos_InitScripts(void) {
    OBJ(D_801517C8)->unk_170 = func_80038BC8;
    OBJ(D_801517FC)->unk_170 = func_80038BC8;
    OBJ(D_80151860)->unk_170 = func_80038BC8;
    OBJ(D_8015183C)->unk_170 = func_80038BC8;
    OBJ(D_80151F30)->unk_170 = func_80038BC8;
    OBJ(D_80151EB4)->unk_170 = func_80038BC8;
    D_80151E74->unk_170 = func_80038AE0;
    D_80151E74->unk_8C = 0;
    D_80151E74->unk_90 = 0;
    D_80151E74->unk_94 = 0;
    D_80151E74->unk_98 = 0;
    D_80151E74->unk_5C = D_80151EB4;
    D_80151E74->unk_58 = 0;
}

/* Once the object unk_5C reaches state 1: plays sfx 0x5E once at volume 225 and creates four
 * effect objects 0x73..0x76 at its position; then Warp_Update each frame. */
void func_80038AE0(Object *obj) {
    s32 volume;

    if (obj->unk_5C != 0 && ((Object *)obj->unk_5C)->unk_6C == 1) {
        if (obj->unk_58 == 0) {
            obj->unk_58 = 1;
            volume = Audio_GetSfxVolume(0, 0x5E);
            Audio_SetSfxVolume(0, 0x5E, 225);
            Audio_PlaySfxAt(0x5E, 0, 0.0f, NULL, 0);
            Audio_SetSfxVolume(0, 0x5E, volume);
            obj->unk_8C = (s32)func_8007CE1C(obj->unk_FC, 0x73);
            obj->unk_90 = (s32)func_8007CE1C(obj->unk_FC, 0x74);
            obj->unk_94 = (s32)func_8007CE1C(obj->unk_FC, 0x75);
            obj->unk_98 = (s32)func_8007CE1C(obj->unk_FC, 0x76);
        }
        Warp_Update(obj);
    }
}

/* gos shrine (unk_170), by state unk_54: 0 creates its model (slot 0x7B + unk_30) below it, or,
 * when bit unk_30 of dialog variable 0x35 is already set, raised with its glow (state 10);
 * 1 waits for that bit, then raises the model, adds the glow, spawns up to four objects
 * (func_8007A19C) and an attack (ParticleGen_Create) and plays two sounds; 2 grows the glow to 6x,
 * then puts the spawned objects of types 0x50/0x56 into their next state; 10 spins the model. */
void func_80038BC8(Object *obj) {
    s32 state = obj->unk_54;
    Object *model = (Object *)obj->unk_58;
    Object *glow = (Object *)obj->unk_5C;
    s32 count = obj->unk_64;
    s32 index = obj->unk_30;
    s32 i;
    f32 scale;

    switch (state) {
        case 0:
            model = func_80026748(index + 0x7B);
            obj->unk_58 = (s32)model;
            model->unk_170 = Obj_NoOp;
            model->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            model->type = 0x45;
            model->update = Obj_NoOp;
            model->unk_FC[0] = obj->unk_FC[0];
            model->unk_FC[1] = obj->unk_FC[1] - 1000.0f;
            model->unk_FC[2] = obj->unk_FC[2];
            model->unk_8 = 0;
            model->unk_4 = 0;
            model->unk_C = 0;
            model->unk_18 = 255;
            model->vel[0] = 0.0f;
            model->vel[1] = 0.0f;
            model->vel[2] = 0.0f;
            model->unk_C0 = 0;
            model->scale[0] = 512.0f;
            model->scale[1] = 512.0f;
            model->scale[2] = 512.0f;
            obj->unk_64 = 0;
            if ((gDialogVars.unk_D4 >> index) & 1) {
                obj->unk_C0 = 0;
                model->unk_FC[1] = obj->unk_FC[1] + 200.0f;
                model->update = (void *)func_80012E64;
                glow = func_80081F48(model->unk_FC, D_800B599C[index], 16, 6.0f);
                glow->unk_FC[1] += 30.0f;
                obj->unk_5C = (s32)glow;
                if (index == 5) {
                    obj->unk_6C = 1;
                }
                state = 10;
            } else {
                state = 1;
            }
            break;
        case 1:
            if ((gDialogVars.unk_D4 >> index) & 1) {
                Player_TakeControl(D_800BD2D0);
                model->unk_FC[1] = obj->unk_FC[1] + 200.0f;
                model->update = (void *)func_80012E64;
                glow = func_80081F48(model->unk_FC, D_800B599C[index], 16, 0.1f);
                glow->unk_FC[1] += 30.0f;
                obj->unk_5C = (s32)glow;
                obj->unk_60 = obj->unk_FC[1];
                D_800BDA08 = func_8007A8AC(model, 1000, 0xFFF0, 1, 0);
                if (D_800BDA08 >= 5) {
                    D_800BDA08 = 4;
                }
                count = 0;
                for (i = 0; i < D_800BDA08; i++) {
                    if (count < 15) {
                        D_800BDE60[count++] = func_8007A19C(glow, D_800BCC60[i]);
                    }
                }
                D_800BDE60[count++] = ParticleGen_Create(2, 0, 0, 70, 5, 0, model, NULL, 700, 300, -1100,
                                                    (void *)11, 12);
                obj->unk_64 = count;
                Audio_PlaySfxAt(0x65, 0, 4000.0f, model->unk_FC, 0);
                Audio_PlaySfxAt(0x19, 2, 7000.0f, model->unk_FC, 0);
                state = 2;
            }
            break;
        case 2:
            scale = glow->scale[0] + D_800A9528 * 2.8f / 100.0f;
            glow->scale[0] = scale;
            glow->scale[2] = scale;
            glow->scale[1] = scale;
            if (glow->scale[0] / 6.0f >= 1.0f) {
                Player_GiveControl(D_800BD2D0);
                for (i = 0; i < count; i++) {
                    switch (D_800BDE60[i]->type) {
                        case 0x50:
                            D_800BDE60[i]->unk_44 = 2;
                            break;
                        case 0x56:
                            D_800BDE60[i]->unk_68 = 3;
                            break;
                    }
                }
                state = 10;
                if (index == 5) {
                    obj->unk_6C = 1;
                }
            }
            model->unk_8 += 800;
            break;
        case 10:
            model->unk_8 += 800;
            break;
    }
    obj->unk_54 = state;
}

/* olympus: an NPC for player types 5 and 1, the three push blocks (func_80039F28), and the
 * objects of the statue puzzle: four pedestals (func_80039528) and four statues (func_800397A4)
 * sharing a model each (slots 0x81..0x84), their four watchers (func_80039E30), and the objects
 * of func_80039FD4, func_80039BCC and func_80039D50. */
void Olympus_InitScripts(void) {
    Object *model;
    s32 i;

    if (D_800BD2D0->unk_10 == 5) {
        Hercules_LoadModel(1);
        Hercules_CreateNpc(1, 1350, 1725, -3100)->unk_8 = 0;
    } else if (D_800BD2D0->unk_10 == 1) {
        Serena_LoadModel();
        Serena_CreateNpc(1350, 1725, -3100)->unk_8 = 0;
    }
    PushBlock_Init(D_80151EF0);
    D_80151EF0->unk_170 = func_80039F28;
    D_80151EF0->unk_94 = 1;
    D_80151EF0->unk_98 = D_80151EF0->unk_FC[1];
    PushBlock_Init(D_80151EF8);
    D_80151EF8->unk_170 = func_80039F28;
    D_80151EF8->unk_94 = 1;
    D_80151EF8->unk_98 = D_80151EF8->unk_FC[1];
    PushBlock_Init(D_80151EFC);
    D_80151EFC->unk_170 = func_80039F28;
    D_80151EFC->unk_94 = 1;
    D_80151EFC->unk_98 = D_80151EFC->unk_FC[1];
    OBJ(D_80151F20)->unk_170 = func_80039FD4;
    OBJ(D_80151F20)->unk_8C = 0;
    OBJ(D_80151F20)->unk_90 = 0;
    OBJ(D_80151F20)->unk_94 = 0;
    OBJ(D_80151F20)->unk_98 = 0;
    D_80151F38->unk_170 = func_80039528;
    D_80151E54->unk_170 = func_80039528;
    D_80151EA4->unk_170 = func_80039528;
    D_8015182C->unk_170 = func_80039528;
    D_80151EE0->unk_170 = func_800397A4;
    D_80151864->unk_170 = func_800397A4;
    D_80151E64->unk_170 = func_800397A4;
    D_80151804->unk_170 = func_800397A4;

    for (i = 0; i < 4; i++) {
        model = func_80026748(i + 0x81);
        switch (i) {
            case 0:
                D_80151EE0->unk_58 = (s32)model;
                D_80151F38->unk_58 = (s32)model;
                break;
            case 1:
                D_80151864->unk_58 = (s32)model;
                D_80151E54->unk_58 = (s32)model;
                break;
            case 2:
                D_80151E64->unk_58 = (s32)model;
                D_80151EA4->unk_58 = (s32)model;
                break;
            case 3:
                D_80151804->unk_58 = (s32)model;
                D_8015182C->unk_58 = (s32)model;
                break;
        }
        model->unk_170 = Obj_NoOp;
        model->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
        model->type = 0x45;
        model->update = (void *)func_80012E64;
        model->unk_8 = 0;
        model->unk_4 = 0;
        model->unk_C = 0;
        model->scale[0] = 768.0f;
        model->scale[1] = 768.0f;
        model->scale[2] = 768.0f;
        model->unk_18 = 255;
        model->vel[0] = 0.0f;
        model->vel[1] = 0.0f;
        model->vel[2] = 0.0f;
        model->unk_C0 = 0;
    }

    D_80151840->unk_170 = func_80039E30;
    D_80151840->unk_8C = 0;
    D_80151840->unk_90 = 0;
    D_80151840->unk_94 = 0;
    D_80151840->unk_98 = 0;
    D_80151840->unk_58 = 0;
    D_80151840->unk_5C = (s32)D_80151F38;
    D_80151840->unk_60 = (s32)D_80151EE0;
    if ((gDialogVars.unk_D8 >> (D_80151F38->unk_30 - 5)) & 1) {
        D_80151F38->unk_6C = 1;
    }
    D_80151844->unk_170 = func_80039E30;
    D_80151844->unk_8C = 0;
    D_80151844->unk_90 = 0;
    D_80151844->unk_94 = 0;
    D_80151844->unk_98 = 0;
    D_80151844->unk_58 = 0;
    D_80151844->unk_5C = (s32)D_80151E54;
    D_80151844->unk_60 = (s32)D_80151864;
    if ((gDialogVars.unk_D8 >> (D_80151E54->unk_30 - 5)) & 1) {
        D_80151E54->unk_6C = 1;
    }
    D_80151848->unk_170 = func_80039E30;
    D_80151848->unk_8C = 0;
    D_80151848->unk_90 = 0;
    D_80151848->unk_94 = 0;
    D_80151848->unk_98 = 0;
    D_80151848->unk_58 = 0;
    D_80151848->unk_5C = (s32)D_80151EA4;
    D_80151848->unk_60 = (s32)D_80151E64;
    if ((gDialogVars.unk_D8 >> (D_80151EA4->unk_30 - 5)) & 1) {
        D_80151EA4->unk_6C = 1;
    }
    D_8015184C->unk_170 = func_80039E30;
    D_8015184C->unk_8C = 0;
    D_8015184C->unk_90 = 0;
    D_8015184C->unk_94 = 0;
    D_8015184C->unk_98 = 0;
    D_8015184C->unk_58 = 0;
    D_8015184C->unk_5C = (s32)D_8015182C;
    D_8015184C->unk_60 = (s32)D_80151804;
    if ((gDialogVars.unk_D8 >> (D_8015182C->unk_30 - 5)) & 1) {
        D_8015182C->unk_6C = 1;
    }
    D_80151850->unk_170 = func_80039BCC;
    D_80151850->unk_8C = 0;
    D_80151850->unk_90 = 0;
    D_80151850->unk_94 = 0;
    D_80151850->unk_98 = 0;
    D_80151850->unk_58 = 0;
    D_80151850->unk_5C = (s32)D_80151E78;
    if (gDialogVars.unk_D8 == 0xFF) {
        D_80151E78->unk_60 = D_80151E78->unk_FC[1];
    }
    D_80151854->unk_170 = func_80039D50;
    D_80151854->unk_8C = 0;
    D_80151854->unk_90 = 0;
    D_80151854->unk_94 = 0;
    D_80151854->unk_98 = 0;
    D_80151854->unk_58 = 0;
}

/* olympus pedestal (unk_170), by state unk_54: 0 sinks it by 200 if its bit (unk_30 - 5) of
 * dialog variable 0x36 is set, else puts its model above it with a glow (state 1); 1 spins the
 * model until the bit is set, then removes the glow and starts sinking (state 2); 2 sinks by
 * 200 with rumbling sounds (state 10 when down). */
void func_80039528(Object *obj) {
    s32 bit = obj->unk_30 - 5;
    s32 state = obj->unk_54;
    Object *glow = (Object *)obj->unk_5C;
    Object *model = (Object *)obj->unk_58;

    switch (state) {
        case 0:
            state = 10;
            if ((gDialogVars.unk_D8 >> bit) & 1) {
                model->update = Obj_NoOp;
                obj->unk_FC[1] -= 200.0f;
            } else {
                model->unk_FC[0] = obj->unk_FC[0];
                model->unk_FC[1] = obj->unk_FC[1] + 200.0f;
                model->unk_FC[2] = obj->unk_FC[2];
                glow = func_80081F48(model->unk_FC, D_800B59B4[bit], 16, 6.0f);
                state = 1;
                glow->unk_FC[1] += 30.0f;
                obj->unk_5C = (s32)glow;
            }
            break;
        case 1:
            model->unk_8 += 600;
            if ((gDialogVars.unk_D8 >> bit) & 1) {
                state = 2;
                Player_TakeControl(D_800BD2D0);
                model->update = Obj_NoOp;
                glow->destroy(glow);
                obj->unk_60 = obj->unk_FC[1];
                obj->vel[1] = -73.0f;
                Audio_PlaySfxAt(0x5E, 0, 4000.0f, model->unk_FC, 0);
            }
            break;
        case 2:
            Obj_ApplyVelocity(obj);
            if ((Rand() & 7) == 3) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x34, 0, 5000.0f, obj->unk_FC, 0);
            }
            if ((obj->unk_60 - obj->unk_FC[1]) / 200.0f >= 1.0f) {
                state = 10;
                Player_GiveControl(D_800BD2D0);
                obj->unk_6C = 1;
                obj->unk_FC[1] = obj->unk_60 - 200.0f;
                Audio_PlaySfxAt(0x3B, 0, 0.0f, NULL, 0);
            }
            break;
    }
    obj->unk_54 = state;
}

/* olympus statue (unk_170), by state unk_54, like func_80038BC8 with bit 4 + (unk_30 - 9) of
 * dialog variable 0x36 and raised by 200 while dialog variable 0x37 is 1: 0 places its model and
 * glow when the bit is set (state 10), else state 1; 1 waits for the bit, then raises the model
 * with a glow, spawns up to four objects and an attack, plays two sounds (state 2); 2 grows the
 * glow to 6x, then puts the spawned objects into their next state; 10 spins the model. */
void func_800397A4(Object *obj) {
    s32 state = obj->unk_54;
    s32 index = obj->unk_30 - 9;
    Object *glow = (Object *)obj->unk_5C;
    s32 count = obj->unk_64;
    Object *model = (Object *)obj->unk_58;
    s32 i;
    f32 scale;

    switch (state) {
        case 0:
            obj->unk_64 = 0;
            if (gDialogVars.unk_DC == 1) {
                obj->unk_FC[1] += 200.0f;
            }
            if (gDialogVars.unk_D8 & (0x10 << index)) {
                model->unk_FC[0] = obj->unk_FC[0];
                model->unk_FC[1] = obj->unk_FC[1] + 200.0f;
                model->unk_FC[2] = obj->unk_FC[2];
                model->update = (void *)func_80012E64;
                glow = func_80081F48(model->unk_FC, D_800B59B4[index], 16, 6.0f);
                state = 10;
                glow->unk_FC[1] += 30.0f;
                obj->unk_5C = (s32)glow;
                obj->unk_6C = 1;
            } else {
                state = 1;
            }
            break;
        case 1:
            if (gDialogVars.unk_DC == 1 && (gDialogVars.unk_D8 & (0x10 << index))) {
                Player_TakeControl(D_800BD2D0);
                model->unk_FC[0] = obj->unk_FC[0];
                model->unk_FC[1] = obj->unk_FC[1] + 200.0f;
                model->unk_FC[2] = obj->unk_FC[2];
                model->update = (void *)func_80012E64;
                glow = func_80081F48(model->unk_FC, D_800B59B4[index], 16, 0.1f);
                glow->unk_FC[1] += 30.0f;
                obj->unk_5C = (s32)glow;
                obj->unk_60 = obj->unk_FC[1];
                D_800BDA08 = func_8007A8AC(model, 2000, 0xFFF0, 1, 0);
                if (D_800BDA08 >= 5) {
                    D_800BDA08 = 4;
                }
                count = 0;
                for (i = 0; i < D_800BDA08; i++) {
                    if (count < 15) {
                        D_800BDE60[count++] = func_8007A19C(glow, D_800BCC60[i]);
                    }
                }
                D_800BDE60[count++] = ParticleGen_Create(2, 0, 0, 70, 5, 0, model, NULL, 700, 300, -1100,
                                                    (void *)11, 12);
                obj->unk_64 = count;
                Audio_PlaySfxAt(0x65, 0, 4000.0f, model->unk_FC, 0);
                Audio_PlaySfxAt(0x19, 2, 7000.0f, model->unk_FC, 0);
                state = 2;
            }
            break;
        case 2:
            scale = glow->scale[0] + D_800A9528 * 2.8f / 100.0f;
            glow->scale[0] = scale;
            glow->scale[2] = scale;
            glow->scale[1] = scale;
            if (glow->scale[0] / 6.0f >= 1.0f) {
                Player_GiveControl(D_800BD2D0);
                for (i = 0; i < count; i++) {
                    switch (D_800BDE60[i]->type) {
                        case 0x50:
                            D_800BDE60[i]->unk_44 = 2;
                            break;
                        case 0x56:
                            D_800BDE60[i]->unk_68 = 3;
                            break;
                    }
                }
                obj->unk_6C = 1;
                state = 10;
            }
            model->unk_8 += 600;
            break;
        case 10:
            model->unk_8 += 600;
            break;
    }
    obj->unk_54 = state;
}

/* olympus lift watcher (unk_170): once dialog variable 0x36 is 0xFF the platform unk_5C rises at
 * 80 with rumbling until 700 above its start, then a sound and four effect objects (once). */
void func_80039BCC(Object *obj) {
    Object *platform = (Object *)obj->unk_5C;
    s32 volume;

    if (gDialogVars.unk_D8 == 0xFF) {
        platform->vel[1] = 80.0f;
        Obj_ApplyVelocity(platform);
        if (platform->unk_FC[1] - platform->unk_60 > 700.0f) {
            platform->unk_FC[1] = platform->unk_60 + 700.0f;
            if (obj->unk_58 == 0) {
                obj->unk_58 = 1;
                volume = Audio_GetSfxVolume(0, 0x5E);
                Audio_SetSfxVolume(0, 0x5E, 225);
                Audio_PlaySfxAt(0x5E, 0, 0.0f, NULL, 0);
                Audio_SetSfxVolume(0, 0x5E, volume);
                obj->unk_8C = (s32)func_8007CE1C(obj->unk_FC, 0x73);
                obj->unk_90 = (s32)func_8007CE1C(obj->unk_FC, 0x74);
                obj->unk_94 = (s32)func_8007CE1C(obj->unk_FC, 0x75);
                obj->unk_98 = (s32)func_8007CE1C(obj->unk_FC, 0x76);
                Audio_PlaySfxAt(0x3B, 0, 0.0f, NULL, 0);
            }
        } else if ((Rand() & 7) == 3) {
            Audio_PlaySfxAt(0x80, 0, 6000.0f, platform->unk_FC, 0);
        }
    } else {
        platform->unk_60 = platform->unk_FC[1];
    }
}

/* Once dialog variable 0x37 is 0x5C: a sound and four effect objects (once), then
 * Warp_Update each frame. */
void func_80039D50(Object *obj) {
    s32 volume;

    if (gDialogVars.unk_DC == 0x5C) {
        if (obj->unk_58 == 0) {
            obj->unk_58 = 1;
            volume = Audio_GetSfxVolume(0, 0x5E);
            Audio_SetSfxVolume(0, 0x5E, 225);
            Audio_PlaySfxAt(0x5E, 0, 0.0f, NULL, 0);
            Audio_SetSfxVolume(0, 0x5E, volume);
            obj->unk_8C = (s32)func_8007CE1C(obj->unk_FC, 0x73);
            obj->unk_90 = (s32)func_8007CE1C(obj->unk_FC, 0x74);
            obj->unk_94 = (s32)func_8007CE1C(obj->unk_FC, 0x75);
            obj->unk_98 = (s32)func_8007CE1C(obj->unk_FC, 0x76);
        }
        Warp_Update(obj);
    }
}

/* Pedestal watcher: once its pedestal unk_5C is down (unk_6C 1), a sound and four effect
 * objects (once; the statue unk_60 takes the pedestal's model), then Warp_Update each frame. */
void func_80039E30(Object *obj) {
    Object *pedestal = (Object *)obj->unk_5C;
    s32 volume;

    if (pedestal != NULL && pedestal->unk_6C == 1) {
        if (obj->unk_58 == 0) {
            obj->unk_58 = 1;
            volume = Audio_GetSfxVolume(0, 0x5E);
            Audio_SetSfxVolume(0, 0x5E, 225);
            Audio_PlaySfxAt(0x5E, 0, 0.0f, NULL, 0);
            Audio_SetSfxVolume(0, 0x5E, volume);
            obj->unk_8C = (s32)func_8007CE1C(obj->unk_FC, 0x73);
            obj->unk_90 = (s32)func_8007CE1C(obj->unk_FC, 0x74);
            obj->unk_94 = (s32)func_8007CE1C(obj->unk_FC, 0x75);
            obj->unk_98 = (s32)func_8007CE1C(obj->unk_FC, 0x76);
            ((Object *)obj->unk_60)->unk_58 = pedestal->unk_58;
        }
        Warp_Update(obj);
    }
}

/* olympus push block (unk_170): unk_94 is 2 past z 3950, 0 before z 3410, else 1; a sound when
 * it reaches either end. */
void func_80039F28(Object *obj) {
    PushBlock_Update(obj);
    if (obj->unk_FC[2] >= 3950.0f) {
        if (obj->unk_94 != 2) {
            obj->unk_94 = 2;
            Audio_PlaySfxAt(0x3B, 0, 0.0f, NULL, 0);
        }
    } else if (obj->unk_FC[2] <= 3410.0f) {
        if (obj->unk_94 != 0) {
            obj->unk_94 = 0;
            Audio_PlaySfxAt(0x3B, 0, 0.0f, NULL, 0);
        }
    } else {
        obj->unk_94 = 1;
    }
}

/* While the three push blocks are at 2, 0, 2: a sound and four effect objects (once), then
 * Warp_Update each frame; otherwise removes the effects with another sound. */
/* NON_MATCHING: the ROM evaluates the three tests without branches, as
 * (a == 2) & -(b == 0) & -(c == 2). */
#ifdef NON_MATCHING
void func_80039FD4(Object *obj) {
    s32 volume;
    Object *effect;

    if (D_80151EF0->unk_94 == 2 && D_80151EF8->unk_94 == 0 && D_80151EFC->unk_94 == 2) {
        if (obj->unk_8C == 0) {
            volume = Audio_GetSfxVolume(0, 0x5E);
            Audio_SetSfxVolume(0, 0x5E, 225);
            Audio_PlaySfxAt(0x5E, 0, 0.0f, NULL, 0);
            Audio_SetSfxVolume(0, 0x5E, volume);
            obj->unk_8C = (s32)func_8007CE1C(obj->unk_FC, 0x73);
            obj->unk_90 = (s32)func_8007CE1C(obj->unk_FC, 0x74);
            obj->unk_94 = (s32)func_8007CE1C(obj->unk_FC, 0x75);
            obj->unk_98 = (s32)func_8007CE1C(obj->unk_FC, 0x76);
        }
        Warp_Update(obj);
    } else if (obj->unk_8C != 0) {
        volume = Audio_GetSfxVolume(1, 0x86);
        Audio_SetSfxVolume(1, 0x86, 225);
        Audio_PlaySfxAt(0x86, 1, 0.0f, NULL, 0);
        Audio_SetSfxVolume(1, 0x86, volume);
        effect = (Object *)obj->unk_8C;
        obj->unk_8C = 0;
        effect->destroy(effect);
        effect = (Object *)obj->unk_90;
        obj->unk_90 = 0;
        effect->destroy(effect);
        effect = (Object *)obj->unk_94;
        obj->unk_94 = 0;
        effect->destroy(effect);
        effect = (Object *)obj->unk_98;
        obj->unk_98 = 0;
        effect->destroy(effect);
    }
}
#else
INCLUDE_ASM("src/game/level", func_80039FD4);
#endif

/* chasm trigger callback, by step D_800B59CC (restarted when D_800A8684 > 0): 0 swaps in the
 * object and hides its link unk_30; 1 waits for D_800BDA98 and D_800BDA9C; 2 tilts it (unk_4) at
 * a growing speed to 0x3FFF; 3 swaps back to the link and records the frame in unk_6C. */
void func_8003A194(Object *obj) {
    Object *link;

    if (D_800A8684 > 0) {
        D_800A8684 = 0;
        D_800B59CC = 0;
    }
    switch (D_800B59CC) {
        case 0:
            link = (Object *)obj->unk_30;
            obj->update = (void *)func_80014044;
            obj->unk_C0 = 1;
            D_800B59CC = 1;
            link->update = Obj_NoOp;
            link->unk_C0 = 0;
            obj->unk_68 = 0;
            break;
        case 1:
            if (D_800BDA98[0] > 0 && D_800BDA9C > 0) {
                D_800B59CC = 2;
            }
            break;
        case 2:
            if (D_800BCCD0 == 0) {
                obj->unk_68 += 40;
                obj->unk_4 += obj->unk_68;
                if (obj->unk_4 >= 0x4000) {
                    obj->unk_4 = 0x3FFF;
                    D_800B59CC = 3;
                }
            }
            break;
        case 3:
            link = (Object *)obj->unk_30;
            obj->update = Obj_NoOp;
            D_800B59CC = 4;
            obj->unk_C0 = 0;
            link->update = (void *)func_80014044;
            link->unk_C0 = 1;
            obj->unk_6C = D_800BDE08;
            break;
        case 4:
            break;
    }
}

/* Spins unk_C while dialog variable 0x1B is set: by -0x100, -0x280 or +0x280 for unk_34 0..2. */
void func_8003A2D8(Object *obj) {
    if (gDialogVars.unk_6C != 0) {
        switch (obj->unk_34) {
            case 0:
                obj->unk_C -= 0x100;
                break;
            case 1:
                obj->unk_C -= 0x280;
                break;
            case 2:
                obj->unk_C += 0x280;
                break;
        }
    }
}

/* forest gate (unk_170), by step unk_6C: 0 waits for dialog variable unk_3C, then opens with a
 * sound; 1 swings it and its other half unk_30 by 0x200 per frame to 90 degrees (direction by
 * unk_74), then swaps the open models unk_34/unk_38 in; 2 after 30 frames sets dialog
 * variable unk_40 (unless -1). */
void func_8003A34C(Object *obj) {
    Object *other;
    Object *open1;
    Object *open2;

    switch (obj->unk_6C) {
        case 0:
            if (DIALOG_VARS[obj->unk_3C] != 0) {
                func_8003D5F8(OBJ(D_801517F0), 0x66);
                Player_TakeControl(D_800BD2D0);
                other = (Object *)obj->unk_30;
                obj->unk_C0 = 0;
                other->unk_C0 = 0;
                obj->unk_6C = 1;
                obj->unk_70 = obj->unk_8;
                Audio_PlaySfxAt(3, 2, 10000.0f, obj->unk_FC, 0);
            }
            break;
        case 1:
            other = (Object *)obj->unk_30;
            if (obj->unk_74 != 0) {
                obj->unk_8 = WrapAngleS16(obj->unk_8 + 0x200);
                other->unk_8 = WrapAngleS16(other->unk_8 - 0x200);
                if (obj->unk_8 >= WrapAngleS16(obj->unk_70 + 0x4000)) {
                    obj->unk_8 = WrapAngleS16(obj->unk_70 + 0x4000);
                    other->unk_8 = WrapAngleS16(other->unk_70 - 0x4000);
                    obj->unk_6C = 2;
                    obj->unk_44 = 30;
                    obj->update = Obj_NoOp;
                    other->update = Obj_NoOp;
                    open1 = (Object *)obj->unk_34;
                    open1->unk_C0 = 1;
                    open1->update = (void *)func_80014044;
                    open2 = (Object *)obj->unk_38;
                    open2->unk_C0 = 1;
                    open2->update = (void *)func_80014044;
                }
            } else {
                obj->unk_8 = WrapAngleS16(obj->unk_8 - 0x200);
                other->unk_8 = WrapAngleS16(other->unk_8 + 0x200);
                if (obj->unk_8 == WrapAngleS16(obj->unk_70 - 0x4000)) {
                    obj->unk_8 = WrapAngleS16(obj->unk_70 - 0x4000);
                    other->unk_8 = WrapAngleS16(other->unk_70 + 0x4000);
                    obj->unk_6C = 2;
                    obj->unk_44 = 30;
                    obj->update = Obj_NoOp;
                    other->update = Obj_NoOp;
                    open1 = (Object *)obj->unk_34;
                    open1->unk_C0 = 1;
                    open1->update = (void *)func_80014044;
                    open2 = (Object *)obj->unk_38;
                    open2->unk_C0 = 1;
                    open2->update = (void *)func_80014044;
                }
            }
            break;
        case 2:
            if (--obj->unk_44 <= 0) {
                obj->unk_170 = Obj_NoOp;
                if (obj->unk_40 != -1) {
                    DIALOG_VARS[obj->unk_40] = 1;
                }
                Player_GiveControl(D_800BD2D0);
            }
            break;
    }
}

/* Front-end controller (unk_170 of the object made by FrontEnd_Init), by state unk_2C:
 * 0 sets the fixed title camera and parks the player; 2 starts the object unk_34; 3 lowers the
 * logo (unk_30), sets bit 1 of unk_6C (PAL: bit 2), starts the main menu unk_38 (PAL: the
 * language menu unk_3C) and fades the music out; 4 sets bit 1 and starts the main menu. */
void FrontEnd_Update(Object *obj) {
    s32 state = obj->unk_2C;
    Object *logo = (Object *)obj->unk_30;
    Object *intro = (Object *)obj->unk_34;
    Object *menu = (Object *)obj->unk_38;
#if defined(VERSION_PAL)
    Object *languageMenu = (Object *)obj->unk_3C;
#endif

    switch (state) {
        case 0:
            state = 999;
            gCamera->unk_170 = func_8002D0CC;
            gCamera->unk_8 = -0x7FFF;
            gCamera->unk_FC[0] = 0.0f;
            gCamera->unk_FC[1] = 200.0f;
            gCamera->unk_FC[2] = -2245.0f;
            gCamera->unk_4 = 0;
            gCamera->unk_C = 0;
            D_800BD2D0->unk_170 = Obj_NoOp;
            D_800BD2D0->update = Obj_NoOp;
            D_800BD2D0->unk_FC[0] = 0.0f;
            D_800BD2D0->unk_FC[1] = 0.0f;
            D_800BD2D0->unk_FC[2] = 0.0f;
            break;
        case 2:
            intro->unk_2C = 1;
            state = 999;
            break;
        case 3:
            logo->unk_2C = 2;
            state = 999;
#if defined(VERSION_PAL)
            obj->unk_6C |= 4;
            languageMenu->unk_2C = 0;
#else
            obj->unk_6C |= 2;
            menu->unk_2C = 0;
#endif
            Audio_SetMusicFade(-(D_800BD464 / 55));
            break;
        case 4:
            state = 999;
            obj->unk_6C |= 2;
            menu->unk_2C = 0;
            break;
        case 999:
            break;
        default:
            fatal_error("Unknown FE state:%d\n", state);
            break;
    }
    obj->unk_2C = state;
}

/* Front-end drawing (update of the FrontEnd_Init object): the scrolling panorama (unk_6C bit 0),
 * the press-start picture of unk_34 with its pulsing prompt, the main menu of unk_38 (bit 1:
 * background, title, the highlighted save slot 0..2 with its picture, the effects and music
 * volume bars of unk_60/unk_64 dots, the confirmation box in its states 4 and 8) and the language
 * menu of unk_3C (bit 2). */
void FrontEnd_Draw(Object *obj) {
    u8 color[4] = { 255, 255, 255, 0 };
    Object *intro = (Object *)obj->unk_34;
    Object *menu = (Object *)obj->unk_38;
    Object *languageMenu = (Object *)obj->unk_3C;
    s32 sfxLevel = menu->unk_60;
    s32 musicLevel = menu->unk_64;
    s32 sel;
    s32 i;

    if (obj->unk_6C & 1) {
        DrawScrollingPanorama(MENU_RSC(RSLOT_PANORAMA), MENU_RSC(RSLOT_PANORAMA_TLUT), 28);
    }
    if (intro->unk_34 > 0) {
        color[3] = intro->unk_34;
        DrawImage(MENU_RSC(RSLOT_PRESS_START), 46, 150, 0, 0, 0, 0, color);
        if (intro->unk_34 == 255) {
            color[0] = color[1] = color[2] = color[3] = sinf(obj->unk_7C * 0.025f) * 79.0f + 175.0f;
            DrawImage(MENU_RSC(RSLOT_PROMPT), 109, 197, 0, 0, 0, 0, color);
            obj->unk_7C += D_800A9528;
        }
    }
    if (obj->unk_6C & 2) {
        color[0] = color[1] = color[2] = color[3] = menu->unk_34;
        DrawImageCI8(MENU_RSC(RSLOT_MAIN_BG), MENU_RSC(RSLOT_MAIN_TLUT), 0, 0, 1, 0, 0, 328, 240,
                     color);
        if (menu->unk_34 == 255) {
            DrawImageCI8(MENU_RSC(RSLOT_TITLE), MENU_RSC(RSLOT_TITLE_TLUT), 54, 25, 1, 0, 0, 144,
                         18, color);
            sel = menu->unk_54;
            if (sel == 0 || sel == 1 || sel == 2) {
                color[0] = color[1] = color[2] = color[3] =
                    sinf(D_800A952C * 0.09f) * 79.0f + 175.0f;
                if (sel == 0) {
                    DrawImage(MENU_RSC(RSLOT_SLOT1), 51, 62, 0, 0, 0, 0, color);
                } else if (sel == 1) {
                    DrawImage(MENU_RSC(RSLOT_SLOT2), 51, 94, 0, 0, 0, 0, color);
                } else if (sel == 2) {
                    DrawImage(MENU_RSC(RSLOT_SLOT3), 52, 126, 0, 0, 0, 0, color);
                }
                color[0] = color[1] = color[2] = color[3] = 255;
                DrawImageCI8(MENU_RSC(RSLOT_SLOT_PIC + sel), MENU_RSC(RSLOT_SLOT_TLUT + sel),
                             158, 71, 1, 0, 0, 96, 90, color);
                for (i = 0; i <= sfxLevel; i++) {
                    DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 176, 0, 0, 0, 0, color);
                }
                for (i = 0; i <= musicLevel; i++) {
                    DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 200, 0, 0, 0, 0, color);
                }
                if (menu->unk_2C == 4) {
                    color[0] = color[1] = color[2] = color[3] = 255;
                    DrawImageCI8(MENU_RSC(RSLOT_BOX), MENU_RSC(RSLOT_BOX_TLUT), 84, 82, 1, 0, 0,
                                 152, 73, color);
                    SetPrimColor(255, 255, 255, 255);
                    Text_SetFont(0);
                    Text_SetPos(116, 101);
                    Text_Puts(Strings_Get(gSystemStrings, 0x34));
                    Text_SetPos(116, 125);
                    Text_Puts(Strings_Get(gSystemStrings, 0x36));
                } else if (menu->unk_2C == 8) {
                    color[0] = color[1] = color[2] = color[3] = 255;
                    DrawImageCI8(MENU_RSC(RSLOT_BOX), MENU_RSC(RSLOT_BOX_TLUT), 84, 82, 1, 0, 0,
                                 152, 73, color);
                    SetPrimColor(255, 255, 255, 255);
                    Text_SetFont(0);
                    Text_SetPos(116, 101);
                    Text_Puts(Strings_Get(gSystemStrings, 0x35));
                    Text_SetPos(116, 125);
                    Text_Puts(Strings_Get(gSystemStrings, 0x36));
                }
            } else if (sel == 3) {
                color[0] = color[1] = color[2] = color[3] = 255;
                for (i = 0; i <= sfxLevel - 1; i++) {
                    DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 176, 0, 0, 0, 0, color);
                }
                color[0] = color[1] = color[2] = color[3] =
                    sinf(D_800A952C * 0.18f) * 79.0f + 175.0f;
                DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 176, 0, 0, 0, 0, color);
                color[0] = color[1] = color[2] = color[3] = 255;
                for (i = 0; i <= musicLevel; i++) {
                    DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 200, 0, 0, 0, 0, color);
                }
            } else if (sel == 4) {
                color[0] = color[1] = color[2] = color[3] = 255;
                for (i = 0; i <= sfxLevel; i++) {
                    DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 176, 0, 0, 0, 0, color);
                }
                color[0] = color[1] = color[2] = color[3] = 255;
                for (i = 0; i <= musicLevel - 1; i++) {
                    DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 200, 0, 0, 0, 0, color);
                }
                color[0] = color[1] = color[2] = color[3] =
                    sinf(D_800A952C * 0.18f) * 79.0f + 175.0f;
                DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 200, 0, 0, 0, 0, color);
            }
        }
    }
    if (obj->unk_6C & 4) {
        color[0] = color[1] = color[2] = color[3] = languageMenu->unk_34;
        DrawImageCI8(MENU_RSC(RSLOT_LANG_BG), MENU_RSC(RSLOT_LANG_TLUT), 0, 0, 1, 0, 0, 328, 240,
                     color);
        if (languageMenu->unk_34 == 255) {
            sel = languageMenu->unk_54;
            color[0] = color[1] = color[2] = color[3] = sinf(D_800A952C * 0.09f) * 79.0f + 175.0f;
#if defined(VERSION_PAL)
            if (sel == 4) {
                DrawImageCI8(MENU_RSC(RSLOT_LANG_NAME + 4), MENU_RSC(RSLOT_LANG_NAME_TLUT + 4), 103,
                             149, 0, 0, 0, 128, 30, color);
            } else {
                DrawImageCI8(MENU_RSC(RSLOT_LANG_NAME + sel), MENU_RSC(RSLOT_LANG_NAME_TLUT + sel),
                             120, sel * 30 + 30, 0, 0, 0, 96, 30, color);
            }
#else
            DrawImageCI8(MENU_RSC(RSLOT_LANG_NAME + sel), MENU_RSC(RSLOT_LANG_NAME_TLUT + sel), 120,
                         sel * 30 + 30, 0, 0, 0, 96, 30, color);
#endif
        }
    }
}

/* Front-end logo model (unk_170), by state unk_2C: 0 sets its spin and flight and fades the
 * music and effects in; 100 waits 31 frames; 1 flies it in to z 8704 and tilts it upright, then
 * resets it above the menu and tells the controller unk_30 (state 2); 2 lowers it to z -3456.
 * Each frame also sets the reflection eye, look-at point and a slowly turning up vector. */
void FrontEnd_LogoUpdate(Object *obj) {
    s32 state = obj->unk_2C;
    Object *controller = (Object *)obj->unk_30;
    f32 len;
    f32 len2;

    D_800BDE9C = 1;
    switch (state) {
        case 0:
            obj->vel[0] = 0.0f;
            obj->unk_4 = 0x4000;
            obj->vel[1] = 170.66667f;
            obj->vel[2] = 2026.6666f;
            Fade_ResetDissolve();
            state = 100;
            Audio_SetMusicFade(D_800BDA1C);
            Audio_SetSfxFade(D_800C7FA0);
            Audio_SendCmd(3, 10);
            break;
        case 100:
            if (D_800BDE08 - obj->unk_34 >= 31) {
                state = 1;
            }
            break;
        case 1:
            obj->unk_4 -= 0x60;
            if (obj->unk_4 < 0) {
                obj->unk_4 = 0;
            }
            Obj_ApplyVelocity(obj);
            if (obj->unk_FC[2] > 8704.0f) {
                state = 999;
                obj->unk_4 = 0;
                obj->unk_FC[0] = 0.0f;
                obj->unk_FC[2] = 8704.0f;
                obj->vel[0] = 0.0f;
                obj->unk_FC[1] = 640.0f;
                obj->vel[1] = -512.0f;
                obj->vel[2] = -6080.0f;
                controller->unk_2C = 2;
            }
            break;
        case 2:
            obj->accel[2] = -2000.0f;
            Obj_ApplyAccel(obj);
            Obj_ApplyVelocity(obj);
            if (obj->unk_FC[2] < -3456.0f) {
                obj->unk_FC[2] = -3456.0f;
                state = 999;
            }
            break;
        case 999:
            break;
    }
    D_800BD470[0] = 0.0f;
    D_800BD470[1] = 0.0f;
    D_800BD470[2] = 0.0f;
    D_800BCCC0[0] = 0.0f;
    D_800BCCC0[1] = 0.0f;
    D_800BCCC0[2] = 1.0f;
    len = sqrtf(D_800BCCC0[0] * D_800BCCC0[0] + D_800BCCC0[1] * D_800BCCC0[1] +
                D_800BCCC0[2] * D_800BCCC0[2]);
    D_800BCCC0[0] /= len;
    D_800BCCC0[1] /= len;
    D_800BCCC0[2] /= len;
    D_800BCCD8[0] = sinf(D_800A952C * 0.012f) * 500.0f;
    D_800BCCD8[1] = cosf(D_800A952C * 0.012f) * 500.0f;
    D_800BCCD8[2] = 0.0f;
    len2 = sqrtf(D_800BCCD8[0] * D_800BCCD8[0] + D_800BCCD8[1] * D_800BCCD8[1] +
                D_800BCCD8[2] * D_800BCCD8[2]);
    D_800BCCD8[0] /= len2;
    D_800BCCD8[1] /= len2;
    D_800BCCD8[2] /= len2;
    obj->unk_2C = state;
}

/* Front-end "press start" picture (unk_170), by state unk_2C: 1 fades it in (A or START skips);
 * 2 waits for A or START (tells the controller unk_30, state 3, with a sound) or, after 1571
 * frames, starts the demo; 3 fades it out. */
void FrontEnd_PressStartUpdate(Object *obj) {
    s32 state = obj->unk_2C;
    Object *controller = (Object *)obj->unk_30;

    switch (state) {
        case 0:
            break;
        case 1:
            obj->unk_34 += 2;
            if (obj->unk_34 >= 256 || (gContPressed[0] & (A_BUTTON | START_BUTTON))) {
                obj->unk_34 = 255;
                state = 2;
            }
            break;
        case 2:
            if (gContPressed[0] & (A_BUTTON | START_BUTTON)) {
                controller->unk_2C = 3;
                state = 3;
                Audio_PlaySfxAt(0x85, 1, 0.0f, NULL, 0);
            } else if (D_800BDE08 - obj->unk_54 >= 1571) {
                obj->unk_54 = D_800BDE08;
                D_800BDDD0 = 1;
                state = 999;
            }
            break;
        case 3:
            obj->unk_34 -= 16;
            if (obj->unk_34 < 0) {
                obj->unk_34 = 0;
                state = 999;
            }
            break;
        case 999:
            break;
    }
    obj->unk_2C = state;
}

INCLUDE_RODATA("src/game/level", D_800025FC);

/* Front-end main menu (unk_170 of unk_38), by state unk_2C: 0 fades it in; 100 frees the title
 * resources (PAL: also the language menu's), loads the menu's and each save slot's picture
 * (by its area; empty slots get the "new game" picture) and fades the music in; 1 reads the
 * stick and d-pad (repeat delay unk_20): left/right (state 2) change the volume of the selected
 * bar, up/down (state 3) move the selection unk_54 over three save slots and two volume bars;
 * A/START on a slot asks to start (state 4), B on a used slot asks to erase it (state 8);
 * 4/8 confirm with A/START (erasing writes an empty slot to the Controller Pak) or cancel with
 * B; 5 fades out and 6/7 start the game from the slot (new game or checkpoint). The music and
 * effects volumes are applied when changed. */
/* NON_MATCHING: register allocation differs (the ROM keeps the state in $s0 and needs one
 * saved register less). */
#ifdef NON_MATCHING
void FrontEnd_MenuUpdate(Object *obj) {
    u8 color[4] = { 255, 255, 255, 255 };
    s32 state = obj->unk_2C;
    s32 sel = obj->unk_54;
    s32 dx = obj->unk_58;
    s32 dy = obj->unk_5C;
    s32 sfxLevel = obj->unk_60;
    s32 musicLevel = obj->unk_64;
    Object *controller = (Object *)obj->unk_30;
    s32 i;
    s32 volume;

    if (D_800B59D4 != 0) {
        D_800B59D4 = 0;
        if (musicLevel == 22) {
            volume = 0x7FFF;
        } else {
            volume = musicLevel * 1424;
        }
        D_800BD464 = volume;
        D_800BDA1C = volume;
        Audio_SendCmd(0, D_800BD464);
    }
    if (D_800B59D0 != 0 || D_800B59D2 != 0) {
        if (sfxLevel == 22) {
            volume = 0x7FFF;
        } else {
            volume = sfxLevel * 1424;
        }
        D_800BDD5C = volume;
        D_800C7FA0 = volume;
        Audio_SendCmd(1, D_800C7FA0);
        if (D_800B59D0 != 0) {
            Audio_PlaySfxAt(0x72, 0, 0.0f, NULL, 0);
        }
        D_800B59D0 = 0;
        D_800B59D2 = 0;
    }
    switch (state) {
        case 0:
            obj->unk_34 += 4;
            if (obj->unk_34 >= 255) {
                state = 100;
                controller->unk_6C &= 0xFFFA;
                obj->unk_34 = 254;
                obj->unk_68 = 6;
            }
            break;
        case 100:
            if (--obj->unk_68 <= 0) {
                obj->unk_68 = 6;
                obj->unk_34 = 255;
#if !defined(VERSION_PAL)
                Audio_SetMusicFade(D_800BDA1C);
                Audio_SetSfxFade(D_800C7FA0);
                Audio_SendCmd(3, 12);
#endif
                Resource_Free(gMenuResIds[RSLOT_PANORAMA]);
                Resource_Free(gMenuResIds[RSLOT_PANORAMA_TLUT]);
                Resource_Free(gMenuResIds[RSLOT_PRESS_START]);
                Resource_Free(gMenuResIds[RSLOT_PROMPT]);
                Resource_Free(gMenuResIds[RSLOT_MENU_BG]);
                Resource_Free(gMenuResIds[RSLOT_MENU_TLUT]);
                Resource_Free(gMenuResIds[RSLOT_LEGAL_PIC]);
                Resource_Free(gMenuResIds[RSLOT_DEV_PIC]);
#if defined(VERSION_PAL)
                Resource_Free(gMenuResIds[RSLOT_LANG_BG]);
                Resource_Free(gMenuResIds[RSLOT_LANG_TLUT]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME + 0]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME + 1]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME + 2]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME + 3]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME + 4]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME + 5]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME_TLUT + 0]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME_TLUT + 1]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME_TLUT + 2]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME_TLUT + 3]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME_TLUT + 4]);
                Resource_Free(gMenuResIds[RSLOT_LANG_NAME_TLUT + 5]);
#endif
                gSystemStringsId = Resource_Load(RES(0x7A2, 0x783) + gLanguage);
                gSystemStrings = rsc_get_data(gSystemStringsId);
                SetAllocTag(14);
                gMenuResIds[RSLOT_BOX] = Resource_Load(RES(0x20A, 0x20C));
                gMenuResIds[RSLOT_BOX_TLUT] = Resource_Load(RES(0x209, 0x20B));
                Tlut_SetAlphaAll(MENU_RSC(RSLOT_BOX_TLUT));
                gMenuResIds[RSLOT_DOT] = Resource_Load(RES(0x7C1, 0x7A1));
                gMenuResIds[RSLOT_SLOT1] = Resource_Load(RES(0x386, 0x368));
                gMenuResIds[RSLOT_SLOT2] = Resource_Load(RES(0x387, 0x369));
                gMenuResIds[RSLOT_SLOT3] = Resource_Load(RES(0x388, 0x36A));
                gMenuResIds[RSLOT_TITLE] = Resource_Load(RES(0x799, 0x77A) + gLanguage);
                gMenuResIds[RSLOT_TITLE_TLUT] = Resource_Load(RES(0x798, 0x779));
                Tlut_SetAlphaAll(MENU_RSC(RSLOT_TITLE_TLUT));
                for (i = 0; i < 3; i++) {
                    if (gSaveFile[i].unk_10 > 0) {
                        switch (gSaveFile[i].unk_10) {
                            case 0x3B: /* room25 */
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(RES(0x75E, 0x73F));
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(RES(0x75D, 0x73E));
                                break;
                            case 0x1E: /* room7 */
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(RES(0x768, 0x749));
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(RES(0x767, 0x748));
                                break;
                            case 0x25: /* room14 */
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(RES(0x760, 0x741));
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(RES(0x75F, 0x740));
                                break;
                            case 0x29: /* room18 */
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(RES(0x766, 0x747));
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(RES(0x765, 0x746));
                                break;
                            case 0x2B: /* room20 */
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(RES(0x75C, 0x73D));
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(RES(0x75B, 0x73C));
                                break;
                            case 0x2A: /* room19 */
                            case 0x37: /* room21 */
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(RES(0x764, 0x745));
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(RES(0x763, 0x744));
                                break;
                            case 0x38: /* room22 */
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(RES(0x762, 0x743));
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(RES(0x761, 0x742));
                                break;
                            default:
                                fatal_error("unknown level (%d) in gamefile[%d]\n",
                                            gSaveFile[i].unk_10, i);
                                break;
                        }
                    } else {
                        gMenuResIds[RSLOT_SLOT_PIC + i] =
                            Resource_Load(RES(0x7EE, 0x7CE) + gLanguage);
                        gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(RES(0x7ED, 0x7CD));
                    }
                    Tlut_SetAlphaAll(MENU_RSC(RSLOT_SLOT_TLUT + i));
                }
                sfxLevel = gSaveFile[0].unk_3C;
                musicLevel = gSaveFile[0].unk_40;
                state = 1;
            }
            break;
        case 1:
            if (Obj_TickTimer(obj)) {
                obj->unk_20 = 0;
                if (gContStickX[0] < -30) {
                    dx = -1;
                    obj->unk_20 = 9;
                } else if (gContHeld & L_JPAD) {
                    dx = -1;
                    obj->unk_20 = 9;
                } else if (gContStickX[0] > 30 || (gContHeld & R_JPAD)) {
                    dx = 1;
                    obj->unk_20 = 9;
                } else if (gContStickY[0] > 30 || (gContHeld & U_JPAD)) {
                    dy = -1;
                    obj->unk_20 = 9;
                } else if (gContStickY[0] < -30 || (gContHeld & D_JPAD)) {
                    dy = 1;
                    obj->unk_20 = 9;
                }
            }
            if (dx != 0) {
                state = 2;
            } else if (dy != 0) {
                state = 3;
            } else if (sel == 0 || sel == 1 || sel == 2) {
                if (gContPressed[0] & (A_BUTTON | START_BUTTON)) {
                    Audio_PlaySfxAt(0x88, 0, 0.0f, NULL, 0);
                    state = 4;
                } else if ((gContPressed[0] & B_BUTTON) && gSaveFile[sel].unk_10 > 0) {
                    Audio_PlaySfxAt(0x88, 0, 0.0f, NULL, 0);
                    state = 8;
                }
            }
            break;
        case 2:
            if (sel == 3) {
                sfxLevel += dx;
                if (sfxLevel < 0) {
                    sfxLevel = 0;
                } else if (sfxLevel >= 23) {
                    sfxLevel = 22;
                }
                D_800B59D0 = 1;
                gSaveFile[0].unk_3C = gSaveFile[1].unk_3C = gSaveFile[2].unk_3C = sfxLevel;
            } else if (sel == 4) {
                musicLevel += dx;
                if (musicLevel < 0) {
                    musicLevel = 0;
                } else if (musicLevel >= 23) {
                    musicLevel = 22;
                }
                D_800B59D4 = 1;
                gSaveFile[0].unk_40 = gSaveFile[1].unk_40 = gSaveFile[2].unk_40 = musicLevel;
            }
            dx = 0;
            state = 1;
            break;
        case 3:
            if (IN_RANGE(sel + dy, 0, 5)) {
                Audio_PlaySfxAt(0x2B, 0, 0.0f, NULL, 0);
            }
            sel += dy;
            if (sel < 0) {
                sel = 0;
            } else if (sel >= 5) {
                sel = 4;
            }
            if (sel == 0 || sel == 1 || sel == 2) {
                sfxLevel = gSaveFile[sel].unk_3C;
                musicLevel = gSaveFile[sel].unk_40;
                D_800B59D2 = 1;
                D_800B59D4 = 1;
            } else if (sel == 3) {
                gSaveFile[0].unk_3C = gSaveFile[1].unk_3C = gSaveFile[2].unk_3C = sfxLevel;
            } else if (sel == 4) {
                gSaveFile[0].unk_40 = gSaveFile[1].unk_40 = gSaveFile[2].unk_40 = musicLevel;
            }
            dy = 0;
            state = 1;
            break;
        case 4:
            if (gContPressed[0] & (A_BUTTON | START_BUTTON)) {
                Audio_PlaySfxAt(0x86, 0, 0.0f, NULL, 0);
                state = 5;
            } else if (gContPressed[0] & B_BUTTON) {
                Audio_PlaySfxAt(0x89, 0, 0.0f, NULL, 0);
                state = 1;
            }
            break;
        case 5:
            if (--obj->unk_68 < 0) {
                obj->unk_68 = 6;
                D_800C8190 = sel;
                if (gSaveFile[sel].unk_10 == 0) {
                    Fade_Start(1, 2);
                } else {
                    Fade_Start(1, 0);
                }
                state = 6;
            }
            break;
        case 6:
            if (gFadeState == 2 || gFadeState == 7) {
                state = 7;
            }
            break;
        case 7:
            if (gSaveFile[D_800C8190].unk_10 == 0) {
                Items_Reset();
                func_80026940();
                gDialogVars.unk_68 = 1;
                D_800BCCB8 = 1;
                gDialogVars.unk_AC = state;
                gDialogVars.unk_B4 = 1;
                state = 999;
            } else {
                gDialogVars.unk_9C = 100;
                state = 999;
            }
            break;
        case 8:
            if (gContPressed[0] & (A_BUTTON | START_BUTTON)) {
                Audio_PlaySfxAt(0x86, 0, 0.0f, NULL, 0);
                func_8001E6A4();
                Pak_PollPlugged(0);
                D_800AE028 = 0;
                state = 1;
                if (Pak_Identify() == 1) {
                    memset((char *)&gSaveFile[sel], 0, sizeof(Unk_80150860));
                    gSaveFile[sel].unk_3C = 13;
                    gSaveFile[sel].unk_40 = 7;
                    Save_WriteSlot(sel);
                    SetAllocTag(14);
                    gMenuResIds[RSLOT_SLOT_PIC + sel] =
                        Resource_Load(RES(0x7EE, 0x7CE) + gLanguage);
                    gMenuResIds[RSLOT_SLOT_TLUT + sel] = Resource_Load(RES(0x7ED, 0x7CD));
                    state = 1;
                }
            } else if (gContPressed[0] & B_BUTTON) {
                Audio_PlaySfxAt(0x89, 0, 0.0f, NULL, 0);
                state = 1;
            }
            break;
    }
    obj->unk_2C = state;
    obj->unk_54 = sel;
    obj->unk_58 = dx;
    obj->unk_5C = dy;
    obj->unk_60 = sfxLevel;
    obj->unk_64 = musicLevel;
}
#else
INCLUDE_ASM("src/game/level", FrontEnd_MenuUpdate);
#endif

/* Front-end language menu (unk_170 of unk_3C), by state unk_2C: 0 fades it in; 100 loads the
 * six language names and their TLUTs and fades the music in; 1 moves the selection unk_54 with
 * the stick or d-pad (state 3) or takes it with A/START (state 4, starts the main menu); 4 fades
 * out and sets gLanguage. */
/* NON_MATCHING: matches, but its initializer {255, 255, 255, 255} is shared with FrontEnd_MenuUpdate
 * (D_800025FC), so it can only be C together with that function. */
#ifdef NON_MATCHING
void FrontEnd_LanguageMenuUpdate(Object *obj) {
    u8 color[4] = { 255, 255, 255, 255 };
    s32 state = obj->unk_2C;
    s32 sel = obj->unk_54;
    s32 dy = obj->unk_5C;
    Object *controller = (Object *)obj->unk_30;

    switch (state) {
        case 0:
            obj->unk_34 += 4;
            if (obj->unk_34 >= 255) {
                state = 100;
                controller->unk_6C &= 0xFFFE;
                obj->unk_34 = 254;
                obj->unk_68 = 6;
            }
            break;
        case 100:
            if (--obj->unk_68 <= 0) {
                obj->unk_68 = 6;
                obj->unk_34 = 255;
                Audio_SetMusicFade(D_800BDA1C);
                Audio_SetSfxFade(D_800C7FA0);
                Audio_SendCmd(3, 12);
                SetAllocTag(14);
                gMenuResIds[RSLOT_LANG_NAME + 0] = Resource_Load(RES(0x1B2, 0x1B4));
                gMenuResIds[RSLOT_LANG_NAME + 1] = Resource_Load(RES(0x1B7, 0x1B9));
                gMenuResIds[RSLOT_LANG_NAME + 2] = Resource_Load(RES(0x1B9, 0x1BB));
                gMenuResIds[RSLOT_LANG_NAME + 3] = Resource_Load(RES(0x1C2, 0x1C4));
                gMenuResIds[RSLOT_LANG_NAME + 4] = Resource_Load(RES(0x1B0, 0x1B2));
                gMenuResIds[RSLOT_LANG_NAME + 5] = Resource_Load(RES(0x1D9, 0x1DB));
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 0] = Resource_Load(RES(0x1B1, 0x1B3));
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 0), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 1] = Resource_Load(RES(0x1B6, 0x1B8));
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 1), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 2] = Resource_Load(RES(0x1B8, 0x1BA));
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 2), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 3] = Resource_Load(RES(0x1C1, 0x1C3));
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 3), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 4] = Resource_Load(RES(0x1AF, 0x1B1));
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 4), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 5] = Resource_Load(RES(0x1D8, 0x1DA));
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 5), 0);
                state = 1;
            }
            break;
        case 1:
            if (Obj_TickTimer(obj)) {
                obj->unk_20 = 0;
                if (gContStickY[0] > 30 || (gContHeld & U_JPAD)) {
                    dy = -1;
                    obj->unk_20 = 9;
                } else if (gContStickY[0] < -30 || (gContHeld & D_JPAD)) {
                    dy = 1;
                    obj->unk_20 = 9;
                }
            }
            if (dy != 0) {
                state = 3;
            } else if (gContPressed[0] & (A_BUTTON | START_BUTTON)) {
                Audio_PlaySfxAt(0x88, 0, 0.0f, NULL, 0);
                controller->unk_2C = 4;
                state = 4;
            }
            break;
        case 3:
            if (IN_RANGE(sel + dy, 0, 6)) {
                Audio_PlaySfxAt(0x2B, 0, 0.0f, NULL, 0);
            }
            sel += dy;
            if (sel < 0) {
                sel = 0;
            } else if (sel >= 6) {
                sel = 5;
            }
            dy = 0;
            state = 1;
            break;
        case 4:
            obj->unk_34 -= 4;
            if (obj->unk_34 <= 0) {
                state = 999;
                obj->unk_34 = 1;
                obj->unk_68 = 6;
                gLanguage = sel;
            }
            break;
        case 999:
            break;
    }
    obj->unk_2C = state;
    obj->unk_54 = sel;
    obj->unk_5C = dy;
}
#else
INCLUDE_ASM("src/game/level", FrontEnd_LanguageMenuUpdate);
#endif

/* Creates the front end: loads its pictures and the logo model (slot 0x85), and creates the
 * controller (FrontEnd_Update, drawn by FrontEnd_Draw) with its logo (FrontEnd_LogoUpdate), "press
 * start" (FrontEnd_PressStartUpdate), main menu (FrontEnd_MenuUpdate) and language menu (FrontEnd_LanguageMenuUpdate) objects.
 * When D_800A8680 is set (returning to the front end) the intro is skipped. */
/* NON_MATCHING: the ROM reloads D_800A8680 for each test (6 instructions more) and orders
 * the stores differently. */
#ifdef NON_MATCHING
void FrontEnd_Init(void) {
    Object *controller;
    Object *logo;
    Object *intro;
    Object *menu;
    Object *languageMenu;

    SetAllocTag(14);
    func_8001B018(0x85, RES(0x83E, 0x81E), 0, 0);
    gMenuResIds[RSLOT_PANORAMA] = Resource_Load(RES(0x842, 0x822));
    gMenuResIds[RSLOT_PANORAMA_TLUT] = Resource_Load(RES(0x841, 0x821));
    Tlut_SetAlphaAll(MENU_RSC(RSLOT_PANORAMA_TLUT));
    gMenuResIds[RSLOT_PRESS_START] = Resource_Load(RES(0x5D0, 0x5B1));
    gMenuResIds[RSLOT_PROMPT] = Resource_Load(RES(0x7EC, 0x7CC));
    gMenuResIds[RSLOT_MAIN_BG] = Resource_Load(RES(0x687, 0x668));
    gMenuResIds[RSLOT_MAIN_TLUT] = Resource_Load(RES(0x686, 0x667));
    Tlut_SetAlphaAll(MENU_RSC(RSLOT_MAIN_TLUT));
    gMenuResIds[RSLOT_LANG_BG] = Resource_Load(RES(0x5B8, 0x599));
    gMenuResIds[RSLOT_LANG_TLUT] = Resource_Load(RES(0x5B7, 0x598));
    Tlut_SetAlphaAll(MENU_RSC(RSLOT_LANG_TLUT));

    controller = func_800267EC();
    logo = func_80026748(0x85);
    intro = func_800267EC();
    menu = func_800267EC();
    languageMenu = func_800267EC();

    controller->unk_170 = FrontEnd_Update;
    controller->update = FrontEnd_Draw;
    controller->priority = 0;
    controller->type = 0x47;
    controller->unk_2C = 0;
    controller->unk_30 = (s32)logo;
    controller->unk_34 = (s32)intro;
    controller->unk_38 = (s32)menu;
    controller->unk_3C = (s32)languageMenu;
    controller->unk_68 = 6;
    if (D_800A8680 == 0) {
        controller->unk_6C = 1;
    } else {
        controller->unk_6C = 2;
    }
    controller->unk_7C = 31;

    logo->unk_170 = FrontEnd_LogoUpdate;
    logo->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 1, 1, 0);
    logo->type = 0x45;
    logo->priority = 2;
    if (D_800A8680 == 0) {
        logo->unk_2C = 0;
    } else {
        logo->unk_2C = 999;
    }
    logo->unk_30 = (s32)controller;
    logo->unk_18 = 255;
    logo->unk_34 = D_800BDE08;
    logo->unk_FC[0] = 0.0f;
    logo->unk_FC[1] = D_800A8680 == 0 ? -384.0f : 640.0f;
    logo->unk_FC[2] = -3456.0f;
    logo->scale[0] = 170.0f;
    logo->scale[1] = 170.0f;
    logo->scale[2] = 170.0f;

    intro->unk_170 = FrontEnd_PressStartUpdate;
    intro->priority = 2;
    intro->type = 0x47;
    intro->unk_2C = 0;
    intro->unk_30 = (s32)controller;
    intro->unk_34 = 0;
    intro->unk_54 = D_800BDE08;

    menu->unk_170 = FrontEnd_MenuUpdate;
    menu->priority = 2;
    menu->type = 0x47;
    menu->unk_20 = 9;
    if (D_800A8680 == 0) {
        menu->unk_2C = 999;
    } else {
        menu->unk_2C = 0;
    }
    menu->unk_60 = 13;
    menu->unk_64 = 7;
    menu->unk_30 = (s32)controller;
    menu->unk_34 = 0;
    menu->unk_54 = 0;
    menu->unk_58 = 0;
    menu->unk_5C = 0;
    menu->unk_68 = 6;

    languageMenu->unk_170 = FrontEnd_LanguageMenuUpdate;
    languageMenu->priority = 2;
    languageMenu->type = 0x47;
    languageMenu->unk_20 = 9;
    languageMenu->unk_2C = 999;
    languageMenu->unk_30 = (s32)controller;
    languageMenu->unk_34 = 0;
    languageMenu->unk_5C = 0;
    languageMenu->unk_68 = 6;
    languageMenu->unk_54 = gLanguage;
}
#else
INCLUDE_ASM("src/game/level", FrontEnd_Init);
#endif

/* Attract-mode demo, by step sDemoState: 0 waits 6 frames and fades out; 1 waits for black;
 * 2 loads the next of the three demo areas (demo1, demo2, demo3 with player types 2, 3, 5) and
 * fades in; 3 waits for a button (or D_800BDB24), then fades out; 4 returns to the front end. */
void Demo_Update(void) {
    switch (sDemoState) {
        case 0:
            if (--sDemoTimer < 0) {
                sDemoTimer = 6;
                Fade_Start(1, 0);
                sDemoState = 1;
            }
            break;
        case 1:
            if (gFadeState == 2) {
                sDemoState = 2;
            }
            break;
        case 2:
            if (++sDemoIndex >= 3) {
                sDemoIndex = 0;
            }
            switch (sDemoIndex) {
                case 0:
                    D_800BCCB8 = gDialogVars.unk_68 = 2;
                    D_800BD2D0 = NULL;
                    Area_Enter(0x30, 1);
                    break;
                case 1:
                    D_800BCCB8 = gDialogVars.unk_68 = 3;
                    D_800BD2D0 = NULL;
                    Area_Enter(0x3C, 1);
                    break;
                case 2:
                    D_800BCCB8 = gDialogVars.unk_68 = 5;
                    D_800BD2D0 = NULL;
                    Area_Enter(0x3D, 1);
                    break;
            }
            Fade_Start(0, 0);
            sDemoState = 3;
            break;
        case 3:
            if (D_800BDB24 != 0 || (gContHeld & (A_BUTTON | B_BUTTON | START_BUTTON))) {
                D_800BDB24 = 1;
                Fade_Start(1, 1);
                SetClearColor(0, 0, 0);
                sDemoState = 4;
            }
            break;
        case 4:
            if (gFadeState == 5) {
                DelayLoop();
                DelayLoop();
                DelayLoop();
                DelayLoop();
                DelayLoop();
                DelayLoop();
                sDemoState = 0;
                D_800BDDD0 = 0;
                D_800BDB24 = 0;
                D_800BD2D0 = NULL;
                Area_Enter(0x2C, 1);
            }
            break;
        default:
            fatal_error("unknown demo state:%d\n", sDemoState);
            break;
    }
}

INCLUDE_RODATA("src/game/level", D_800026DC);

/* Starts story sequence `story` (its dialog is gStoryDialogs[story]): loads the titlelev area, and
 * creates the story-picture actor (StoryPicture_Update) with the frame picture 875 and TLUTs
 * 874 and 528; fixed title camera, player parked. */
void StoryPicture_Init(s32 story) {
    Object *obj;

    Area_Enter(0x31, 1);
    D_800BCC78 = 1;
    obj = func_800267EC();
    obj->unk_170 = StoryPicture_Update;
    gStoryPictureObj = obj;
    obj->update = Obj_NoOp;
    obj->type = 0x47;
    obj->priority = 0;
    obj->unk_2C = 0;
    obj->unk_30 = story;
    obj->unk_34 = -1;
    obj->unk_38 = -1;
    obj->unk_3C = -1;
    obj->unk_40 = -1;
    obj->unk_44 = 0;
    obj->unk_48 = Resource_Load(RES(0x36B, 0x34D));
    obj->unk_4C.w = Resource_Load(RES(0x36A, 0x34C));
    Tlut_SetAlphaAll(rsc_get_data(obj->unk_4C.w));
    obj->unk_50 = Resource_Load(RES(0x210, 0x212));
    Tlut_SetAlphaAll(rsc_get_data(obj->unk_50));
    obj->unk_54 = 4;
    obj->unk_58 = 0;
    obj->unk_5C = 1;
    gCamera->unk_170 = func_8002D0CC;
    gCamera->unk_FC[0] = 0.0f;
    gCamera->unk_FC[1] = 200.0f;
    gCamera->unk_FC[2] = -2245.0f;
    gCamera->unk_8 = -0x7FFF;
    gCamera->unk_4 = 0;
    gCamera->unk_C = 0;
    D_800BD2D0->unk_170 = Obj_NoOp;
    D_800BD2D0->update = Obj_NoOp;
    D_800BD2D0->unk_FC[0] = 0.0f;
    D_800BD2D0->unk_FC[1] = 0.0f;
    D_800BD2D0->unk_FC[2] = 0.0f;
}

/* Story-picture actor, by state unk_2C: 0 starts the story's dialog; 200 spawns the narrator
 * (actor type 10, unk_58, faded in), loads picture 0 and fades in; 100 waits for the fade, then
 * draws with StoryPicture_Draw; 1 waits for the dialog to pick a picture (dialog variable 0x2C)
 * and loads it; 2 cross-fades to it (unk_44 by unk_54 per frame); 10 fades out; 11 waits for the
 * fade and asks for story command 4; 12 idles. */
void StoryPicture_Update(Object *obj) {
    s32 state = obj->unk_2C;
    Object *narrator = (Object *)obj->unk_58;
    s32 picture;

    switch (state) {
        case 0:
            gDialogVars.unk_B0 = -1;
            if (Dialog_LoadByName(gStoryDialogs[obj->unk_30])) {
                state = 200;
            }
            break;
        case 200:
            if (D_800B59DC == 6) {
                obj->unk_58 = (s32)actor_spawn(10, 300, 0, -1800);
            } else {
                obj->unk_58 = (s32)actor_spawn(10, 160, 0, -1800);
            }
            narrator = (Object *)obj->unk_58;
            narrator->unk_8 = -0x6300;
            narrator->unk_18 = 0;
            obj->unk_3C = 0;
            state = 100;
            obj->unk_40 = Resource_Load(gStoryPictureIds[0]);
            Fade_Start(1, 2);
            Audio_SetMusicFade(D_800BDA1C);
            Audio_SetSfxFade(D_800C7FA0);
            Audio_SendCmd(3, 12);
            break;
        case 1:
            picture = gDialogVars.unk_B0;
            if (picture >= 0) {
                obj->unk_34 = picture;
                D_800BCC78 = state;
                state = 2;
                obj->unk_38 = Resource_Load(gStoryPictureIds[picture]);
                gDialogVars.unk_B0 = -1;
            }
            break;
        case 2:
            if (obj->unk_5C != 0) {
                narrator->unk_18 += obj->unk_54;
                if (narrator->unk_18 >= 255) {
                    obj->unk_5C = 0;
                    narrator->unk_18 = 255;
                }
            }
            obj->unk_44 += obj->unk_54;
            if (obj->unk_44 >= 255) {
                D_800BCC78 = 0;
                obj->unk_44 = 0;
                Resource_Free(obj->unk_40);
                state = 1;
                obj->unk_3C = obj->unk_34;
                obj->unk_40 = obj->unk_38;
            }
            break;
        case 10:
            Fade_Start(1, 2);
            state = 11;
            break;
        case 11:
            if (gFadeState == 7) {
                D_800BCC78 = 1;
                narrator->unk_18 = 0;
                gDialogVars.unk_B4 = 4;
                state = 12;
            }
            break;
        case 100:
            if (gFadeState == 7) {
                state = 1;
                D_800BCC78 = 0;
                gFadeState = 0;
                obj->update = StoryPicture_Draw;
            }
            break;
        case 12:
            break;
    }
    obj->unk_2C = state;
}

/* Draws the story picture unk_40 (number unk_3C) under the frame picture, cross-fading to the
 * next one (unk_38, number unk_34) while unk_44 > 0, then the credits lines over it. Pictures
 * past the table (>= 41) are drawn full screen with TLUT unk_50. */
void StoryPicture_Draw(Object *obj) {
    u8 color[4] = { 0, 0, 0, 0 };
    s32 height;

    color[0] = color[1] = color[2] = color[3] = 255;
    height = 120;
    if (obj->unk_3C < 41) {
        DrawImageCI8(rsc_get_data(obj->unk_48), rsc_get_data(obj->unk_4C.w), 0, 120, 1, 121, 120,
                     328, 240, color);
        if (obj->unk_3C == 0) {
            height = 240;
        }
        DrawImageCI8(rsc_get_data(obj->unk_40), rsc_get_data(obj->unk_4C.w), 0, 0, 1, 0, 0, 328,
                     height, color);
    } else {
        DrawImageCI8(rsc_get_data(obj->unk_40), rsc_get_data(obj->unk_50), 0, 0, 1, 0, 0, 328, 240,
                     color);
    }
    if (obj->unk_44 > 0) {
        color[0] = color[1] = color[2] = color[3] = obj->unk_44;
        if (obj->unk_34 < 41) {
            if (obj->unk_3C == 0) {
                DrawImageCI8(rsc_get_data(obj->unk_48), rsc_get_data(obj->unk_4C.w), 0, 120, 1, 121,
                             120, 328, 240, color);
            }
            DrawImageCI8(rsc_get_data(obj->unk_38), rsc_get_data(obj->unk_4C.w), 0, 0, 1, 0, 0, 328,
                         120, color);
        } else {
            DrawImageCI8(rsc_get_data(obj->unk_38), rsc_get_data(obj->unk_50), 0, 0, 1, 0, 0, 328,
                         240, color);
        }
    }
    if (gCreditsStrings != NULL && color[3] > 50) {
        Credits_Draw(gCreditsLineCount, color);
    }
}

/* Draws the `count` credits lines of gCreditsLines centered, 10 pixels apart around y = 168, first
 * as a dark shadow one pixel down-right, then in white; alpha from color[3]. */
/* NON_MATCHING: the ROM keeps 168 in the register later used for the line counter. */
#ifdef NON_MATCHING
void Credits_Draw(s32 count, u8 *color) {
    s32 y = 168 - count * 5;
    s32 i;
    s32 x;

    SetPrimColor(74, 35, 15, color[3]);
    for (i = 0; i < count; i++) {
        x = 160 - (Text_GetWidth(gCreditsLines[i]) >> 1);
        Text_SetPos(x + 1, y + i * 10 + 1);
        Text_Puts(gCreditsLines[i]);
    }
    SetPrimColor(255, 255, 255, color[3]);
    for (i = 0; i < count; i++) {
        Text_SetPos(160 - (Text_GetWidth(gCreditsLines[i]) >> 1), y + i * 10);
        Text_Puts(gCreditsLines[i]);
    }
}
#else
INCLUDE_ASM("src/game/level", Credits_Draw);
#endif

/* Runs story command `cmd` (from dialog variable 0x2D, which it clears): 1 fades out; 2 starts
 * story sequence dialog variable 0x2B once black; 3 ends the story pictures; 4 changes to the
 * area in dialog variable 0x2B; 5 loads the credits strings (529 + language); 6 takes the next
 * credits group (its first string starts with the line count); 7 clears the credits. */
void Story_Command(s32 cmd) {
    char *s;
    s32 i;

    gDialogVars.unk_B4 = 0;
    switch (cmd) {
        case 1:
            gFadeState = 0;
            Fade_Start(1, 2);
            Player_TakeControl(D_800BD2D0);
            gDialogVars.unk_B4 = 2;
            break;
        case 2:
            if (gFadeState == 7) {
                StoryPicture_Init(gDialogVars.unk_AC);
                D_800B59DC = gDialogVars.unk_AC;
                gDialogVars.unk_AC = -1;
            } else {
                gDialogVars.unk_B4 = 2;
            }
            break;
        case 3:
            gStoryPictureObj->unk_2C = 10;
            break;
        case 4:
            func_80019598(gDialogVars.unk_AC);
            break;
        case 5:
            gCreditsStringsId = Resource_Load(RES(0x211, 0x213) + gLanguage);
            gCreditsStrings = rsc_get_data(gCreditsStringsId);
            gDialogVars.unk_B4 = 6;
            gCreditsNext = 0;
            gDialogBoxShown = 0;
            break;
        case 6:
            s = Strings_Get(gCreditsStrings, gCreditsNext);
            gCreditsLineCount = *s++ - '0';
            gCreditsLines[0] = s;
            for (i = 1; i < gCreditsLineCount; i++) {
                gCreditsLines[i] = Strings_Get(gCreditsStrings, gCreditsNext + i);
            }
            gCreditsNext += gCreditsLineCount;
            break;
        case 7:
            memset((char *)gCreditsLines, 0, 4);
            gCreditsNext = 0;
            gCreditsStrings = NULL;
            gCreditsLineCount = 0;
            break;
        default:
            fatal_error("Bad story command:%d\n", cmd);
            break;
    }
}

/* Removes the switch objects of D_800BDCF0 whose bit (unk_30) is set in the area's dialog
 * variable (0x38 in labrinth, 0x3E in rdthrace, 0x51 in gigamaze), leaving their
 * pressed model (slot 0x66 or 0x67 by unk_2C) in place. */
void func_8003D4CC(void) {
    s32 var;
    s32 i;
    Object *obj;

    if (D_800BCC8C != 0) {
        switch (D_800BCC58) {
            case 0x13:
                var = 0x38;
                break;
            case 0x06:
                var = 0x3E;
                break;
            case 0x35:
                var = 0x51;
                break;
            default:
                return;
        }
    }
    for (i = 0; i < D_800BCC8C; i++) {
        obj = D_800BDCF0[i];
        if (obj != NULL && (DIALOG_VARS[var] & obj->unk_30)) {
            D_800BDCF0[i] = NULL;
            switch (obj->unk_2C) {
                case 0:
                    func_8003D5F8(obj, 0x66);
                    break;
                case 1:
                    func_8003D5F8(obj, 0x67);
                    break;
            }
            obj->destroy(obj);
        }
    }
}

/* Replaces `obj` by a copy drawing model slot `slot` (same properties and rotation); `obj`
 * stops updating. */
void func_8003D5F8(Object *obj, s32 slot) {
    Object *copy = func_80026748(slot);

    Obj_CopyProps(copy, obj);
    copy->unk_4 = obj->unk_4;
    copy->unk_C = obj->unk_C;
    copy->unk_8 = obj->unk_8;
    obj->update = Obj_NoOp;
}
