#include "common.h"
#include "ultra64.h"

static s32 gCreditsNext; /* next credits string */
static char *gCreditsLines[26]; /* lines of the current credits group */

#include "src/game/core/audio.h"
#include "src/game/gfx/camera.h"
#include "src/game/core/cont.h"
#include "src/game/ui/dialog.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/gfx/fade.h"
#include "src/game/world/level.h"
#include "src/game/core/main.h"
#include "src/game/gfx/model.h"
#include "src/game/world/mojo.h"
#include "src/game/world/object.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/ui/save.h"
#include "src/game/player/serena.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/gfx/lights.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/world/pushblock.h"
#include "src/game/world/trigger.h"
#include "src/game/player/iolaus.h"
#include "src/game/player/hercules.h"
#include "src/game/gfx/effects.h"
#include "types/save.h"

/* Per-area code: environment (Level_SetupEnvironment) and scripted objects (Level_InitScripts and
 * the object functions after it), the front end (FrontEnd_Init and its objects), the attract
 * demo, the story pictures and credits (Story_Command), and the area's switch objects. */

/* Dialog variables: the words of gDialogVars. */
#define DIALOG_VARS ((s32 *)&gDialogVars)
/* Level objects that the atlas still declares as s32. */
#define OBJ(sym) ((Object *)(sym))
#define SLOTS(sym) ((Object **)&(sym))
/* Sound emitter attached to an object. */
#define SOUND(obj) ((obj)->sound)
/* Position of a trigger of kind 4 or 5 (floats). */

/* Environment */
extern s32 gFogNear;             /* fog start (the fog ends at 1000) */
extern s32 gFogR;                /* fog color */
extern s32 gFogG;
extern s32 gFogB;
extern s32 gFarPlane;           /* far plane */
extern Object *gSkyObject;       /* sky object of the area */
extern s32 gUseReflectLookAt;
extern f32 gReflectAt[3];        /* reflection look-at point */
extern f32 gReflectUp[3];        /* reflection up vector */
extern f32 gReflectEye[3];        /* reflection eye */

/* Level objects and trigger indices (set by the MOJO loader and the scripts) */

/* Shrines, statues and switches */
extern s32 gSpellTargetCount;           /* objects spawned by GosPedestal_Update, at most 4 */
extern Object *gSpellEffects[15];   /* objects spawned by GosPedestal_Update */
extern Object *gSwitchObjects[];     /* switch objects (SwitchObj_RemovePressed) */

/* Front end */
extern s32 gLanguage;
extern SaveSlot gSaveFile[3];
extern s32 gSaveSlot;           /* save slot to start from */
extern s32 gPakReady;
extern s32 gSfxVolume;           /* effects volume */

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
extern s32 gDemoEnded;           /* demo interrupted */

/* Story pictures and credits */
extern s32 gDialogPaused;
extern Object *gStoryPictureObj;       /* story-picture actor */
extern s32 gDialogBoxShown;

static s32 gCreditsStringsId = -1; /* credits strings resource */
static char *gCreditsStrings = NULL; /* credits strings */
static s32 gCreditsLineCount = 0; /* lines of the current credits group */
#if defined(VERSION_US)
LevelInfo gLevelTable[64] = {
    { 865, 866, "farm\000\000\000\000\000\000\000" },
    { 953, 954, "forest\000\000\000\000\000" },
    { 2117, 2118, "traycus\000\000\000\000" },
    { 1848, 1849, "ruins\000\000\000\000\000\000" },
    { 1614, 1615, "nespa\000\000\000\000\000\000" },
    { -1, -1, "chasm\000\000\000\000\000\000" },
    { 1754, 1755, "rdthrace\000\000\000" },
    { 2083, 2084, "thrace\000\000\000\000\000" },
    { 1965, 1966, "smpass\000\000\000\000\000" },
    { 385, 386, "alpsius\000\000\000\000" },
    { -1, -1, "graves\000\000\000\000\000" },
    { 1942, 1943, "seapath\000\000\000\000" },
    { 1677, 1678, "porticus\000\000\000" },
    { -1, -1, "tantalus\000\000\000" },
    { -1, -1, "tavern1\000\000\000\000" },
    { -1, -1, "tavern2\000\000\000\000" },
    { -1, -1, "tavern3\000\000\000\000" },
    { -1, -1, "tavern4\000\000\000\000" },
    { 1668, 1669, "olympus\000\000\000\000" },
    { 1461, 1462, "labrinth\000\000\000" },
    { 1560, 1562, "mnemlair\000\000\000" },
    { 965, 966, "forge\000\000\000\000\000\000" },
    { 1061, 1062, "gigalair\000\000\000" },
    { 415, 416, "astrlair\000\000\000" },
    { 1774, 1775, "room1\000\000\000\000\000\000" },
    { 1796, 1797, "room2\000\000\000\000\000\000" },
    { 1811, 1813, "room3\000\000\000\000\000\000" },
    { 1814, 1815, "room4\000\000\000\000\000\000" },
    { 1816, 1817, "room5\000\000\000\000\000\000" },
    { 1818, 1819, "room6\000\000\000\000\000\000" },
    { 1820, 1821, "room7\000\000\000\000\000\000" },
    { 1822, 1823, "room8\000\000\000\000\000\000" },
    { 1824, 1825, "room9\000\000\000\000\000\000" },
    { 1776, 1777, "room10\000\000\000\000\000" },
    { 1778, 1779, "room11\000\000\000\000\000" },
    { 1780, 1781, "room12\000\000\000\000\000" },
    { 1782, 1783, "room13\000\000\000\000\000" },
    { 1784, 1785, "room14\000\000\000\000\000" },
    { 1786, 1787, "room15\000\000\000\000\000" },
    { 1788, 1789, "room16\000\000\000\000\000" },
    { 1790, 1791, "room17\000\000\000\000\000" },
    { 1792, 1793, "room18\000\000\000\000\000" },
    { 1794, 1795, "room19\000\000\000\000\000" },
    { 1798, 1799, "room20\000\000\000\000\000" },
    { 2111, 2112, "titlelev\000\000\000" },
    { 410, 411, "areslair\000\000\000" },
    { 499, 500, "cave\000\000\000\000\000\000\000" },
    { 553, 2118, "cykelair\000\000\000" },
    { 554, 954, "demo1\000\000\000\000\000\000" },
    { 2111, 2112, "titlelev\000\000\000" },
    { 1076, 1077, "gos\000\000\000\000\000\000\000\000" },
    { 465, 466, "braxlair\000\000\000" },
    { 418, 419, "astrmaze\000\000\000" },
    { 1063, 1064, "gigamaze\000\000\000" },
    { 1087, 1088, "gryplair\000\000\000" },
    { 1800, 1801, "room21\000\000\000\000\000" },
    { 1802, 1803, "room22\000\000\000\000\000" },
    { 1804, 1805, "room23\000\000\000\000\000" },
    { 1806, 1808, "room24\000\000\000\000\000" },
    { 1809, 1810, "room25\000\000\000\000\000" },
    { 555, 1849, "demo2\000\000\000\000\000\000" },
    { 556, 1943, "demo3\000\000\000\000\000\000" },
    { 554, 954, "demo4\000\000\000\000\000\000" },
    { 554, 954, "demo5\000\000\000\000\000\000" },
}; /* by area */
#elif defined(VERSION_P1999) || defined(VERSION_P2000)
LevelInfo gLevelTable[64] = {
    { 865, 866, "farm\000\000\000\000\000\000\000" },
    { 953, 954, "forest\000\000\000\000\000" },
    { 2115, 2116, "traycus\000\000\000\000" },
    { 1848, 1849, "ruins\000\000\000\000\000\000" },
    { 1614, 1615, "nespa\000\000\000\000\000\000" },
    { -1, -1, "chasm\000\000\000\000\000\000" },
    { 1754, 1755, "rdthrace\000\000\000" },
    { 2081, 2082, "thrace\000\000\000\000\000" },
    { 1965, 1966, "smpass\000\000\000\000\000" },
    { 385, 386, "alpsius\000\000\000\000" },
    { -1, -1, "graves\000\000\000\000\000" },
    { 1942, 1943, "seapath\000\000\000\000" },
    { 1677, 1678, "porticus\000\000\000" },
    { -1, -1, "tantalus\000\000\000" },
    { -1, -1, "tavern1\000\000\000\000" },
    { -1, -1, "tavern2\000\000\000\000" },
    { -1, -1, "tavern3\000\000\000\000" },
    { -1, -1, "tavern4\000\000\000\000" },
    { 1668, 1669, "olympus\000\000\000\000" },
    { 1461, 1462, "labrinth\000\000\000" },
    { 1560, 1562, "mnemlair\000\000\000" },
    { 965, 966, "forge\000\000\000\000\000\000" },
    { 1061, 1062, "gigalair\000\000\000" },
    { 415, 416, "astrlair\000\000\000" },
    { 1774, 1775, "room1\000\000\000\000\000\000" },
    { 1796, 1797, "room2\000\000\000\000\000\000" },
    { 1811, 1813, "room3\000\000\000\000\000\000" },
    { 1814, 1815, "room4\000\000\000\000\000\000" },
    { 1816, 1817, "room5\000\000\000\000\000\000" },
    { 1818, 1819, "room6\000\000\000\000\000\000" },
    { 1820, 1821, "room7\000\000\000\000\000\000" },
    { 1822, 1823, "room8\000\000\000\000\000\000" },
    { 1824, 1825, "room9\000\000\000\000\000\000" },
    { 1776, 1777, "room10\000\000\000\000\000" },
    { 1778, 1779, "room11\000\000\000\000\000" },
    { 1780, 1781, "room12\000\000\000\000\000" },
    { 1782, 1783, "room13\000\000\000\000\000" },
    { 1784, 1785, "room14\000\000\000\000\000" },
    { 1786, 1787, "room15\000\000\000\000\000" },
    { 1788, 1789, "room16\000\000\000\000\000" },
    { 1790, 1791, "room17\000\000\000\000\000" },
    { 1792, 1793, "room18\000\000\000\000\000" },
    { 1794, 1795, "room19\000\000\000\000\000" },
    { 1798, 1799, "room20\000\000\000\000\000" },
    { 2109, 2110, "titlelev\000\000\000" },
    { 410, 411, "areslair\000\000\000" },
    { 499, 500, "cave\000\000\000\000\000\000\000" },
    { 553, 2116, "cykelair\000\000\000" },
    { 554, 954, "demo1\000\000\000\000\000\000" },
    { 2109, 2110, "titlelev\000\000\000" },
    { 1076, 1077, "gos\000\000\000\000\000\000\000\000" },
    { 465, 466, "braxlair\000\000\000" },
    { 418, 419, "astrmaze\000\000\000" },
    { 1063, 1064, "gigamaze\000\000\000" },
    { 1087, 1088, "gryplair\000\000\000" },
    { 1800, 1801, "room21\000\000\000\000\000" },
    { 1802, 1803, "room22\000\000\000\000\000" },
    { 1804, 1805, "room23\000\000\000\000\000" },
    { 1806, 1808, "room24\000\000\000\000\000" },
    { 1809, 1810, "room25\000\000\000\000\000" },
    { 555, 1849, "demo2\000\000\000\000\000\000" },
    { 556, 1943, "demo3\000\000\000\000\000\000" },
    { 554, 954, "demo4\000\000\000\000\000\000" },
    { 554, 954, "demo5\000\000\000\000\000\000" },
}; /* by area */
#elif defined(VERSION_PAL)
LevelInfo gLevelTable[64] = {
    { 835, 836, "farm\000\000\000\000\000\000\000" },
    { 923, 924, "forest\000\000\000\000\000" },
    { 2085, 2086, "traycus\000\000\000\000" },
    { 1817, 1818, "ruins\000\000\000\000\000\000" },
    { 1583, 1584, "nespa\000\000\000\000\000\000" },
    { -1, -1, "chasm\000\000\000\000\000\000" },
    { 1723, 1724, "rdthrace\000\000\000" },
    { 2051, 2052, "thrace\000\000\000\000\000" },
    { 1933, 1934, "smpass\000\000\000\000\000" },
    { 387, 388, "alpsius\000\000\000\000" },
    { -1, -1, "graves\000\000\000\000\000" },
    { 1911, 1912, "seapath\000\000\000\000" },
    { 1646, 1647, "porticus\000\000\000" },
    { -1, -1, "tantalus\000\000\000" },
    { -1, -1, "tavern1\000\000\000\000" },
    { -1, -1, "tavern2\000\000\000\000" },
    { -1, -1, "tavern3\000\000\000\000" },
    { -1, -1, "tavern4\000\000\000\000" },
    { 1637, 1638, "olympus\000\000\000\000" },
    { 1430, 1431, "labrinth\000\000\000" },
    { 1529, 1531, "mnemlair\000\000\000" },
    { 935, 936, "forge\000\000\000\000\000\000" },
    { 1031, 1032, "gigalair\000\000\000" },
    { 417, 418, "astrlair\000\000\000" },
    { 1743, 1744, "room1\000\000\000\000\000\000" },
    { 1765, 1766, "room2\000\000\000\000\000\000" },
    { 1780, 1782, "room3\000\000\000\000\000\000" },
    { 1783, 1784, "room4\000\000\000\000\000\000" },
    { 1785, 1786, "room5\000\000\000\000\000\000" },
    { 1787, 1788, "room6\000\000\000\000\000\000" },
    { 1789, 1790, "room7\000\000\000\000\000\000" },
    { 1791, 1792, "room8\000\000\000\000\000\000" },
    { 1793, 1794, "room9\000\000\000\000\000\000" },
    { 1745, 1746, "room10\000\000\000\000\000" },
    { 1747, 1748, "room11\000\000\000\000\000" },
    { 1749, 1750, "room12\000\000\000\000\000" },
    { 1751, 1752, "room13\000\000\000\000\000" },
    { 1753, 1754, "room14\000\000\000\000\000" },
    { 1755, 1756, "room15\000\000\000\000\000" },
    { 1757, 1758, "room16\000\000\000\000\000" },
    { 1759, 1760, "room17\000\000\000\000\000" },
    { 1761, 1762, "room18\000\000\000\000\000" },
    { 1763, 1764, "room19\000\000\000\000\000" },
    { 1767, 1768, "room20\000\000\000\000\000" },
    { 2079, 2080, "titlelev\000\000\000" },
    { 412, 413, "areslair\000\000\000" },
    { 501, 502, "cave\000\000\000\000\000\000\000" },
    { 554, 2086, "cykelair\000\000\000" },
    { 555, 924, "demo1\000\000\000\000\000\000" },
    { 2079, 2080, "titlelev\000\000\000" },
    { 1046, 1047, "gos\000\000\000\000\000\000\000\000" },
    { 467, 468, "braxlair\000\000\000" },
    { 420, 421, "astrmaze\000\000\000" },
    { 1033, 1034, "gigamaze\000\000\000" },
    { 1057, 1058, "gryplair\000\000\000" },
    { 1769, 1770, "room21\000\000\000\000\000" },
    { 1771, 1772, "room22\000\000\000\000\000" },
    { 1773, 1774, "room23\000\000\000\000\000" },
    { 1775, 1777, "room24\000\000\000\000\000" },
    { 1778, 1779, "room25\000\000\000\000\000" },
    { 556, 1818, "demo2\000\000\000\000\000\000" },
    { 557, 1912, "demo3\000\000\000\000\000\000" },
    { 555, 924, "demo4\000\000\000\000\000\000" },
    { 555, 924, "demo5\000\000\000\000\000\000" },
}; /* by area */
#endif
static u8 sGosPedestalGlowColors[6][4] = {
    { 0, 0, 0, 0xDC },
    { 0, 0xC8, 0, 0x96 },
    { 0xC8, 0, 0, 0x96 },
    { 0, 0, 0xC8, 0x96 },
    { 0xB4, 0xB4, 0xB4, 0x96 },
    { 0xC8, 0xC8, 0, 0x96 },
}; /* glow colors of the gos shrines */
static u8 sOlympusGlowColors[4][4] = {
    { 0xDC, 0xDC, 0, 0x78 },
    { 0, 0, 0xC8, 0x78 },
    { 0, 0xC8, 0, 0x78 },
    { 0xC8, 0, 0xC8, 0x78 },
}; /* glow colors of the olympus pedestals and statues */
static u32 D_800B59C4[2] = { 0 };
static s32 sChasmStep = 0; /* step of Chasm_TriggerUpdate */
static s16 sSfxLevelChanged = 0; /* effects volume changed (with a test sound) */
static s16 sSfxLevelLoaded = 0; /* effects volume changed */
static s16 sMusicLevelChanged = 0; /* music volume changed */
static s16 sDemoState = 0; /* demo step (Demo_Update) */
static s16 sDemoTimer = 6; /* demo: frames to wait */
static s16 sDemoIndex = 2; /* demo: current demo */
static s32 sCurrentStory = -1; /* story sequence being shown */

/* Sets up the area's environment: sky object, fog, draw range, far plane, scene lights, clear
 * color and default footstep sound; also resets the objects of TargetMarker_Create/CandidateMarker_Create/
 * EnemyHealthBar_Create when arg1 is 0. */
void Level_SetupEnvironment(s32 area, s32 arg1) {
    Object *sky;
    Object *clouds;

    gUseReflectLookAt = 0;
    Items_LoadNames();
    if (arg1 == 0) {
        TargetMarker_Create();
        CandidateMarker_Create();
        EnemyHealthBar_Create();
    }
    gSkyObject = NULL;
    gFarPlane = 25000;
    gSceneLights[0] = 196;
    gSceneLights[1] = 170;
    gSceneLights[2] = 196;
    gSceneLights[6] = 196;
    gSceneLights[7] = 196;
    gSceneLights[8] = 156;
    gSceneLights[12] = 196;
    gSceneLights[13] = 196;
    gSceneLights[14] = 156;
    gSceneLights[3] = 0;
    gSceneLights[4] = 600;
    gSceneLights[5] = 0;
    gSceneLights[9] = 0;
    gSceneLights[10] = 600;
    gSceneLights[11] = 0;

    switch (area) {
        case AREA_FARM:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1547, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->vars.sky.spin = 4;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 16000;
            sky->priority = 0;
            sky->viewPos[1] = -3000.0f;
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
            gDummyRunTimer = 400;
            gDummyThrowCount = 0;
            gDummyRunCount = 0;
            gDummyThrowDown = 0;
            gDummyRunDown = 0;
            gFootstepSfx = SFX0_UNK_65;
            SetClearColor(57, 123, 198);
            break;
        case AREA_RUINS:
        case AREA_DEMO2:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_801, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 992;
            gFogR = 167;
            gFogG = 140;
            gFogB = 87;
            gDefaultDrawRange = 14000;
            sky->priority = 0;
            sky->vars.sky.spin = 1;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_75;
            SetClearColor(229, 187, 140);
            gPlayer->vars.player.attackerSlots = 2;
            break;
        case AREA_NESPA:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1619, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 992;
            gFogR = 48;
            gFogG = 53;
            gFogB = 60;
            gDefaultDrawRange = -1;
            sky->priority = 0;
            sky->vars.sky.spin = 1;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_75;
            SetClearColor(19, 34, 96);
            break;
        case AREA_FOREST:
        case AREA_CAVE:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1547, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 22000;
            sky->priority = 0;
            sky->vars.sky.spin = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_65;
            SetClearColor(57, 123, 198);
            gPlayer->vars.player.attackerSlots = 1;
            break;
        case AREA_TRAYCUS:
        case AREA_CYKELAIR:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1547, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->vars.sky.spin = 3;
            gFogNear = 996;
            gFogR = 112;
            gFogG = 137;
            gFogB = 123;
            gDefaultDrawRange = -1;
            sky->priority = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_65;
            SetClearColor(57, 123, 198);
            break;
        case AREA_CHASM:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1547, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->vars.sky.spin = 3;
            gFogNear = 993;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = -1;
            sky->priority = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFarPlane = 32000;
            gFootstepSfx = SFX0_UNK_139;
            SetClearColor(57, 123, 198);
            break;
        case AREA_RDTHRACE:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1600, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->vars.sky.spin = 2;
            gFogNear = 986;
            gFogR = 145;
            gFogG = 145;
            gFogB = 98;
            gDefaultDrawRange = 26000;
            gFarPlane = 26000;
            sky->priority = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_65;
            SetClearColor(198, 173, 99);
            gPlayer->vars.player.attackerSlots = 1;
            break;
        case AREA_THRACE:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1547, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->vars.sky.spin = 2;
            gFogNear = 992;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 28000;
            gFarPlane = 28000;
            sky->priority = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_75;
            SetClearColor(57, 123, 198);
            break;
        case AREA_SMPASS:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_2051, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->vars.sky.spin = 4;
            gFogNear = 977;
            sky->priority = 0;
            gFogR = 180;
            gFogG = 199;
            gFogB = 200;
            gDefaultDrawRange = 32000;
            gFarPlane = 32000;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_71;
            SetClearColor(99, 99, 132);
            gPlayer->vars.player.attackerSlots = 2;
            break;
        case AREA_ALPSIUS:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_2051, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->vars.sky.spin = 4;
            gFogNear = 985;
            sky->priority = 0;
            gFogR = 180;
            gFogG = 199;
            gFogB = 200;
            gDefaultDrawRange = 20000;
            sky->viewPos[1] = -3000.0f;
            gSceneLights[0] = 200;
            gSceneLights[2] = 219;
            gSceneLights[1] = 220;
            gSceneLights[6] = 200;
            gSceneLights[7] = 219;
            gSceneLights[8] = 220;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            Lights_Set(gSceneLights);
            gFootstepSfx = SFX0_UNK_71;
            SetClearColor(99, 99, 132);
            break;
        case AREA_GRAVES:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1619, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 986;
            gFogR = 30;
            gFogG = 32;
            gFogB = 45;
            gDefaultDrawRange = -1;
            sky->priority = 0;
            sky->vars.sky.spin = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFarPlane = 32000;
            gFootstepSfx = SFX0_UNK_61;
            SetClearColor(19, 34, 96);
            break;
        case AREA_MNEMLAIR:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_798, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 12000;
            gFarPlane = 20000;
            sky->priority = 0;
            sky->vars.sky.spin = 1;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_61;
            SetClearColor(41, 16, 16);
            break;
        case AREA_FORGE:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_2051, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 12000;
            gFarPlane = 20000;
            sky->priority = 0;
            sky->vars.sky.spin = 1;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_61;
            SetClearColor(99, 99, 132);
            break;
        case AREA_SEAPATH:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1600, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 32000;
            sky->priority = 0;
            sky->vars.sky.spin = 1;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_61;
            SetClearColor(198, 173, 99);
            gPlayer->vars.player.attackerSlots = 3;
            break;
        case AREA_PORTICUS:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1547, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 996;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 20000;
            gFarPlane = 20000;
            sky->priority = 0;
            sky->vars.sky.spin = 1;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_61;
            SetClearColor(57, 123, 198);
            break;
        case AREA_TANTALUS:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1619, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 990;
            gFogR = 39;
            gFogG = 23;
            gFogB = 30;
            gDefaultDrawRange = 32000;
            gFarPlane = 32000;
            sky->priority = 0;
            sky->vars.sky.spin = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_61;
            SetClearColor(19, 34, 96);
            break;
        case AREA_TAVERN1:
        case AREA_TAVERN2:
        case AREA_TAVERN3:
        case AREA_TAVERN4:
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
            gDefaultDrawRange = 12000;
            Lights_Set(gSceneLights);
            gFootstepSfx = SFX0_UNK_139;
            SetClearColor(0, 0, 0);
            break;
        case AREA_OLYMPUS:
            Resource_LoadModelMode0(MSLOT_GEM_AMBER, MODEL_GEM_AMBER, 0, 0);
            Resource_LoadModelMode0(MSLOT_GEM_SAPPHIRE, MODEL_GEM_SAPPHIRE, 0, 0);
            Resource_LoadModelMode0(MSLOT_GEM_EMERALD, MODEL_GEM_EMERALD, 0, 0);
            Resource_LoadModelMode0(MSLOT_GEM_RUBY, MODEL_GEM_RUBY, 0, 0);
            gPlayer->vars.player.attackerSlots = 3;
            /* fallthrough */
        case AREA_BRAXLAIR:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1600, 0, 0);
            Resource_LoadModelMode0(MSLOT_CLOUDS, MODEL_UNK_1667, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->priority = 0;
            sky->vars.sky.spin = 2;
            sky->viewPos[1] = 0.0f;
            clouds = Obj_CreateModel(MSLOT_CLOUDS);
            clouds->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            clouds->vars.sky.lightMode = 4;
            gFogNear = 995;
            gFogR = 100;
            gFogG = 100;
            gFogB = 65;
            clouds->type = OBJ_TYPE_SKY;
            clouds->draw = (void *)Sky_Draw;
            clouds->priority = 0;
            clouds->vars.sky.spin = 2;
            clouds->vars.sky.tinted = 0;
            clouds->viewPos[1] = 0.0f;
            sky->vars.sky.tintTarget = clouds;
            gSceneLights[0] = 196;
            gSceneLights[1] = 170;
            gSceneLights[8] = 156;
            gSceneLights[4] = 600;
            gDefaultDrawRange = -1;
            gSceneLights[2] = 196;
            gSceneLights[6] = 196;
            gSceneLights[7] = 196;
            gSceneLights[3] = 0;
            gSceneLights[5] = 0;
            gFarPlane = 30000;
            Lights_Set(gSceneLights);
            gFootstepSfx = SFX0_UNK_61;
            SetClearColor(198, 173, 99);
            break;
        case AREA_LABRINTH:
        case AREA_GRYPLAIR:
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
            gDefaultDrawRange = 12000;
            Lights_Set(gSceneLights);
            gFootstepSfx = SFX0_UNK_75;
            SetClearColor(0, 0, 0);
            gPlayer->vars.player.attackerSlots = 2;
            break;
        case AREA_GIGALAIR:
        case AREA_ASTRLAIR:
        case AREA_ASTRMAZE:
        case AREA_GIGAMAZE:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1619, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->priority = 0;
            sky->vars.sky.spin = 2;
            gFogNear = 992;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 20000;
            gFarPlane = 24000;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_75;
            SetClearColor(19, 34, 96);
            gPlayer->vars.player.attackerSlots = 2;
            break;
        case AREA_TITLELEV: /* front end */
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
            gDefaultDrawRange = 24000;
            Lights_Set(gSceneLights);
            gFootstepSfx = SFX0_UNK_139;
            FrontEnd_Init();
            SetClearColor(0, 0, 0);
            break;
        case AREA_TITLELEV_2:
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
            gDefaultDrawRange = 24000;
            Lights_Set(gSceneLights);
            gFootstepSfx = SFX0_UNK_139;
            actor_type_load(ACTOR_SCRIBE);
            SetClearColor(0, 0, 0);
            break;
        case AREA_ARESLAIR:
            gFogNear = 994;
            gFogR = 28;
            gFogG = 27;
            gSceneLights[0] = 136;
            gSceneLights[1] = 110;
            gSceneLights[8] = 96;
            gSceneLights[4] = 600;
            gDefaultDrawRange = 16000;
            gFogB = 0;
            gSceneLights[2] = 136;
            gSceneLights[6] = 136;
            gSceneLights[7] = 136;
            gSceneLights[3] = 0;
            gSceneLights[5] = 0;
            gFarPlane = 20000;
            Lights_Set(gSceneLights);
            gFootstepSfx = SFX0_UNK_75;
            gPlayer->vars.player.attackerSlots = 3;
            break;
        case AREA_DEMO1:
        case AREA_DEMO3:
        case AREA_DEMO4:
        case AREA_DEMO5:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1547, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = 22000;
            sky->priority = 0;
            sky->vars.sky.spin = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_65;
            SetClearColor(57, 123, 198);
            break;
        case AREA_GOS:
            Resource_LoadModelMode0(MSLOT_SKY, MODEL_UNK_1547, 0, 0);
            sky = Obj_CreateModel(MSLOT_SKY);
            gSkyObject = sky;
            sky->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            sky->type = OBJ_TYPE_SKY;
            sky->draw = (void *)Sky_Draw;
            sky->vars.sky.spin = 4;
            gFogNear = 995;
            gFogR = 88;
            gFogG = 88;
            gFogB = 98;
            gDefaultDrawRange = -1;
            gFarPlane = 32000;
            sky->priority = 0;
            sky->viewPos[1] = -3000.0f;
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
            gFootstepSfx = SFX0_UNK_65;
            SetClearColor(57, 123, 198);
            Resource_LoadModelMode0(MSLOT_MEDALLION_ATHENA, MODEL_MEDALLION_ATHENA, 0, 0);
            Resource_LoadModelMode0(MSLOT_MEDALLION_APOLLO, MODEL_MEDALLION_APOLLO, 0, 0);
            Resource_LoadModelMode0(MSLOT_MEDALLION_ARTEMIS, MODEL_MEDALLION_ARTEMIS, 0, 0);
            Resource_LoadModelMode0(MSLOT_MEDALLION_DEMETER, MODEL_MEDALLION_DEMETER, 0, 0);
            Resource_LoadModelMode0(MSLOT_MEDALLION_PERSEPHONE, MODEL_MEDALLION_PERSEPHONE, 0, 0);
            Resource_LoadModelMode0(MSLOT_MEDALLION_ZEUS, MODEL_MEDALLION_ZEUS, 0, 0);
            break;
        case AREA_ROOM1 ... AREA_ROOM20:
        case AREA_ROOM21 ... AREA_ROOM25:
            gSceneLights[0] = 126;
            gSceneLights[1] = 126;
            gSceneLights[2] = 100;
            gSceneLights[6] = 126;
            gSceneLights[7] = 126;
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
            gSceneLights[0] = 126;
            gSceneLights[2] = 100;
            gSceneLights[8] = 86;
            gDefaultDrawRange = 8000;
            gSceneLights[1] = 126;
            gSceneLights[6] = 126;
            gSceneLights[7] = 126;
            gSceneLights[3] = 0;
            gSceneLights[4] = 600;
            gSceneLights[5] = 0;
            gFarPlane = 10000;
            Lights_Set(gSceneLights);
            gFootstepSfx = SFX0_UNK_75;
            SetClearColor(0, 0, 0);
            break;
    }
    if (gSkyObject != NULL) {
        SceneLights_Save(gSkyObject);
    }
}

/* Sets up the area's scripted objects and dialog triggers after the level is loaded. */
void Level_InitScripts(s32 area) {
    SwitchObj_RemovePressed();
    switch (area) {
        case AREA_FARM:
            Farm_InitScripts();
            break;
        case AREA_FOREST:
            Forest_InitScripts();
            break;
        case AREA_TRAYCUS:
            Traycus_InitScripts();
            break;
        case AREA_CHASM:
            Chasm_InitScripts();
            break;
        case AREA_THRACE:
            Thrace_InitScripts();
            break;
        case AREA_SEAPATH:
            Seapath_InitScripts();
            break;
        case AREA_PORTICUS:
            Porticus_InitScripts();
            break;
        case AREA_OLYMPUS:
            Olympus_InitScripts();
            break;
        case AREA_MNEMLAIR:
            MnemLair_InitScripts();
            break;
        case AREA_FORGE:
            Forge_InitScripts();
            break;
        case AREA_CAVE:
            Cave_InitScripts();
            break;
        case AREA_ROOM3:
        case AREA_ROOM24:
            Rooms_InitScripts(area);
            break;
        case AREA_ASTRLAIR:
            AstrLair_InitScripts();
            break;
        case AREA_ARESLAIR:
            AresLair_InitScripts();
            break;
        case AREA_GRYPLAIR:
            GrypLair_InitScripts();
            break;
        case AREA_GOS:
            Gos_InitScripts();
            break;
    }
}

/* Leaving the area: destroys the objects whose type is outside 4..12. */
void Level_DestroyObjects(s32 area) {
    Obj_DestroyOutsideRange(4, 12);
}

/* farm: the DLCHER_* dialog triggers (Chiron's lessons). */
void Farm_InitScripts(void) {
    gDialogVars.rocksThrown = 0;
    if (gDialogVars.chironStarted == 0) {
        gTriggers[Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_START", NULL)].activated = 1;
        gDialogVars.chironStarted = 1;
    }
    gTrigChironGrab = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_GRAB", NULL);
    gTrigChironMeter = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_METER", NULL);
    gTrigChironDropRock = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DROP_ROCK", NULL);
    gTrigChironSmallRock = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_SMALL_ROCK", NULL);
    gTrigChironLift = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_LIFT", NULL);
    gTrigChironThrow = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_THROW", NULL);
    gTrigChironRocksDone = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_ROCKS_DONE", NULL);
    gTrigChironKick = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_KICK", NULL);
    gTrigChironLadder = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_LADDER", NULL);
    gTrigChironPoint5 = Trigger_Add(NULL, 5, 0, 150, 0, "DLCHER_POINT5", NULL);
    gTriggers[gTrigChironPoint5].x = -878.0f;
    gTriggers[gTrigChironPoint5].y = 2169.0f;
    gTriggers[gTrigChironPoint5].z = 8181.0f;
    gTrigChironPoint6 = Trigger_Add(NULL, 5, 0, 150, 0, "DLCHER_POINT6", NULL);
    gTriggers[gTrigChironPoint6].x = 1505.0f;
    gTriggers[gTrigChironPoint6].y = 2268.0f;
    gTriggers[gTrigChironPoint6].z = 8064.0f;
    gTrigChironDummy1 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY1", NULL);
    gTrigChironDummy2 = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY2", NULL);
    gTrigChironDummyGrab = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY_GRAB", NULL);
    gTrigChironDummyThrow = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY_THROW", NULL);
    gTrigChironDummyThrowDone = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_DUMMY_THROW_DONE", NULL);
    gTrigChironPoint8 = Trigger_Add(NULL, 4, 0, 500, 0, "DLCHER_POINT8", NULL);
    gTriggers[gTrigChironPoint8].x = 2607.0f;
    gTriggers[gTrigChironPoint8].z = 557.0f;
    gTrigChironSucceed = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_SUCCEED", NULL);
    gTrigChironFail = Trigger_Add(NULL, 1, 0, 0, 0, "DLCHER_FAIL", NULL);
}

/* areslair: stops the four objects of gAresLairObjects and loads the actor types of the fight. */
void AresLair_InitScripts(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        SLOTS(gAresLairObjects)[i]->draw = Obj_NoOp;
        SLOTS(gAresLairObjects)[i]->update = Obj_NoOp;
        SLOTS(gAresLairObjects)[i]->collision = 0;
    }
    actor_type_load(ACTOR_THIEF);
    actor_type_load(ACTOR_UNK_2);
    actor_type_load(ACTOR_UNK_32);
    actor_type_load(ACTOR_UNK_33);
    actor_type_load(ACTOR_UNK_34);
    actor_type_load(ACTOR_UNK_50);
}

/* astrlair: the two lifts gAstrFire and gAstrDeath remember their lower y; the first gets
 * a sound and AstrFire_Update. */
void AstrLair_InitScripts(void) {
    Object *sound = SoundEmitter_Create(SFX0_UNK_14, 0, 0);

    OBJ(gAstrFire)->sound = sound;
    sound->worldPos[0] = OBJ(gAstrFire)->worldPos[0];
    SOUND(OBJ(gAstrFire))->worldPos[1] = OBJ(gAstrFire)->worldPos[1];
    SOUND(OBJ(gAstrFire))->worldPos[2] = OBJ(gAstrFire)->worldPos[2];
    SOUND(OBJ(gAstrFire))->vars.soundEmitter.enabled = 0;
    OBJ(gAstrFire)->update = AstrFire_Update;
    OBJ(gAstrFire)->vars.astrLift.riseTimer = 0;
    OBJ(gAstrFire)->collision = 0;
    OBJ(gAstrFire)->vars.astrLift.baseY = OBJ(gAstrFire)->worldPos[1];
    OBJ(gAstrDeath)->collision = 1;
    OBJ(gAstrDeath)->vars.astrLift.baseY = OBJ(gAstrDeath)->worldPos[1];
}

/* Lift pair: while riseTimer counts down both rise to 200 above their lower y, then sink back; the
 * sound plays while the first one moves. */
void AstrFire_Update(Object *obj) {
    if (obj->vars.astrLift.riseTimer != 0) {
        do {
            obj->vars.astrLift.riseTimer--;
        } while (0);
        if (obj->worldPos[1] < obj->vars.astrLift.baseY + 200) {
            obj->worldPos[1] += 1.0f;
            if (obj->worldPos[1] > obj->vars.astrLift.baseY + 200) {
                obj->worldPos[1] = obj->vars.astrLift.baseY + 200;
            } else {
                SOUND(OBJ(gAstrFire))->vars.soundEmitter.enabled = 1;
            }
        } else {
            SOUND(OBJ(gAstrFire))->vars.soundEmitter.enabled = 0;
        }
        obj = OBJ(gAstrDeath);
        if (obj->worldPos[1] < obj->vars.astrLift.baseY + 200) {
            obj->worldPos[1] += 1.0f;
            if (obj->worldPos[1] > obj->vars.astrLift.baseY + 200) {
                obj->worldPos[1] = obj->vars.astrLift.baseY + 200;
            }
        }
    } else {
        if (obj->worldPos[1] > obj->vars.astrLift.baseY) {
            obj->worldPos[1] -= 1.0f;
            if (obj->worldPos[1] < obj->vars.astrLift.baseY) {
                obj->worldPos[1] = obj->vars.astrLift.baseY;
            } else {
                SOUND(OBJ(gAstrFire))->vars.soundEmitter.enabled = 1;
            }
        } else {
            SOUND(OBJ(gAstrFire))->vars.soundEmitter.enabled = 0;
        }
        obj = OBJ(gAstrDeath);
        if (obj->worldPos[1] > obj->vars.astrLift.baseY) {
            obj->worldPos[1] -= 1.0f;
            if (obj->worldPos[1] < obj->vars.astrLift.baseY) {
                obj->worldPos[1] = obj->vars.astrLift.baseY;
            }
        }
    }
}

/* gryplair: loads model slot MSLOT_UNK_62 and animation ANIM_UNK_11, links the four objects gGrypStatue0..gGrypStatue3 to
 * the four sliding objects gGrypLava1..gGrypLava4 (each with a sound, moving diagonally by 6 from
 * its start x/z), and sets up the objects of GrypRiser_Update and GrypPlatform_Update. */
void GrypLair_InitScripts(void) {
    Object *sound1;
    Object *sound2;
    Object *sound3;
    Object *sound4;
    Object *sound5;
    Object *sound6;

    Model_SetRgba16Repeat(0);
    Resource_LoadModel(MSLOT_UNK_62, MODEL_UNK_2037);
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(ANIM_UNK_11, SKA_UNK_2038, 0);

    OBJ(gGrypStatue0)->maxHealth = 2000;
    OBJ(gGrypStatue0)->health = 2000;
    OBJ(gGrypStatue0)->vars.breakable.slider = gGrypLava1;
    OBJ(gGrypStatue0)->vars.breakable.debrisKind = 3;
    OBJ(gGrypStatue0)->vars.actor.dropItem = -1;
    OBJ(gGrypStatue1)->maxHealth = 2000;
    OBJ(gGrypStatue1)->health = 2000;
    OBJ(gGrypStatue1)->vars.breakable.slider = gGrypLava2;
    OBJ(gGrypStatue1)->vars.breakable.debrisKind = 3;
    OBJ(gGrypStatue1)->vars.actor.dropItem = -1;
    OBJ(gGrypStatue2)->maxHealth = 2000;
    OBJ(gGrypStatue2)->health = 2000;
    OBJ(gGrypStatue2)->vars.breakable.slider = gGrypLava3;
    OBJ(gGrypStatue2)->vars.breakable.debrisKind = 3;
    OBJ(gGrypStatue2)->vars.actor.dropItem = -1;
    OBJ(gGrypStatue3)->maxHealth = 2000;
    OBJ(gGrypStatue3)->health = 2000;
    OBJ(gGrypStatue3)->vars.breakable.slider = gGrypLava4;
    OBJ(gGrypStatue3)->vars.breakable.debrisKind = 3;
    OBJ(gGrypStatue3)->vars.actor.dropItem = -1;

    sound1 = SoundEmitter_Create(SFX0_UNK_15, 0, 3000);
    OBJ(gGrypLava1)->sound = sound1;
    OBJ(gGrypLava1)->vars.grypSlider.hurt = gGrypHurt1;
    OBJ(gGrypLava1)->vars.grypSlider.startX = sound1->worldPos[0] = OBJ(gGrypLava1)->worldPos[0];
    sound1->worldPos[1] = OBJ(gGrypLava1)->worldPos[1];
    OBJ(gGrypLava1)->vars.grypSlider.startZ = sound1->worldPos[2] = OBJ(gGrypLava1)->worldPos[2];
    sound1->vars.soundEmitter.enabled = 0;
    OBJ(gGrypLava1)->vel[0] = -6.0f;
    OBJ(gGrypLava1)->vel[2] = -6.0f;
    OBJ(gGrypLava1)->collision = 0;

    sound2 = SoundEmitter_Create(SFX0_UNK_15, 0, 3000);
    OBJ(gGrypLava2)->sound = sound2;
    OBJ(gGrypLava2)->vars.grypSlider.hurt = gGrypHurt2;
    OBJ(gGrypLava2)->vars.grypSlider.startX = sound2->worldPos[0] = OBJ(gGrypLava2)->worldPos[0];
    sound2->worldPos[1] = OBJ(gGrypLava2)->worldPos[1];
    OBJ(gGrypLava2)->vars.grypSlider.startZ = sound2->worldPos[2] = OBJ(gGrypLava2)->worldPos[2];
    sound2->vars.soundEmitter.enabled = 0;
    OBJ(gGrypLava2)->vel[0] = -6.0f;
    OBJ(gGrypLava2)->vel[2] = 6.0f;
    OBJ(gGrypLava2)->collision = 0;

    sound3 = SoundEmitter_Create(SFX0_UNK_15, 0, 3000);
    OBJ(gGrypLava3)->sound = sound3;
    OBJ(gGrypLava3)->vars.grypSlider.hurt = gGrypHurt3;
    OBJ(gGrypLava3)->vars.grypSlider.startX = sound3->worldPos[0] = OBJ(gGrypLava3)->worldPos[0];
    sound3->worldPos[1] = OBJ(gGrypLava3)->worldPos[1];
    OBJ(gGrypLava3)->vars.grypSlider.startZ = sound3->worldPos[2] = OBJ(gGrypLava3)->worldPos[2];
    sound3->vars.soundEmitter.enabled = 0;
    OBJ(gGrypLava3)->vel[0] = 6.0f;
    OBJ(gGrypLava3)->vel[2] = 6.0f;
    OBJ(gGrypLava3)->collision = 0;

    sound4 = SoundEmitter_Create(SFX0_UNK_15, 0, 3000);
    OBJ(gGrypLava4)->sound = sound4;
    OBJ(gGrypLava4)->vars.grypSlider.hurt = gGrypHurt4;
    OBJ(gGrypLava4)->vars.grypSlider.startX = sound4->worldPos[0] = OBJ(gGrypLava4)->worldPos[0];
    sound4->worldPos[1] = OBJ(gGrypLava4)->worldPos[1];
    OBJ(gGrypLava4)->vars.grypSlider.startZ = sound4->worldPos[2] = OBJ(gGrypLava4)->worldPos[2];
    sound4->vars.soundEmitter.enabled = 0;
    OBJ(gGrypLava4)->vel[0] = 6.0f;
    OBJ(gGrypLava4)->vel[2] = -6.0f;
    OBJ(gGrypLava4)->collision = 0;

    OBJ(gGrypLava)->update = GrypRiser_Update;
    sound5 = SoundEmitter_Create(SFX0_UNK_14, 0, 0);
    OBJ(gGrypLava)->sound = sound5;
    sound5->worldPos[0] = OBJ(gGrypLava)->worldPos[0];
    sound5->worldPos[1] = OBJ(gGrypLava)->worldPos[1];
    sound5->worldPos[2] = OBJ(gGrypLava)->worldPos[2];
    sound5->vars.soundEmitter.enabled = 0;
    OBJ(gGrypLava)->vars.grypRiser.riseLeft = 0;
    OBJ(gGrypLava)->collision = 0;
    OBJ(gGrypDeath)->update = GrypRiser_Update;
    OBJ(gGrypDeath)->sound = NULL;
    OBJ(gGrypDeath)->vars.grypRiser.riseLeft = 0;

    OBJ(gGrypPlatform)->update = GrypPlatform_Update;
    sound6 = SoundEmitter_Create(SFX2_UNK_29, 2, 0);
    OBJ(gGrypPlatform)->sound = sound6;
    sound6->worldPos[0] = OBJ(gGrypPlatform)->worldPos[0];
    sound6->worldPos[1] = OBJ(gGrypPlatform)->worldPos[1];
    sound6->worldPos[2] = OBJ(gGrypPlatform)->worldPos[2];
    sound6->vars.soundEmitter.enabled = 0;
    OBJ(gGrypPlatform)->vars.grypRiser.riseLeft = 0;
    OBJ(gGrypPlatform)->vars.grypRiser.state = 0;
    OBJ(gGrypPlatform)->vars.grypRiser.counter = 0;
}

/* gryplair sliding object (update): on its first call starts its sound and raises the
 * riseLeft of the three objects of GrypRiser_Update/GrypPlatform_Update by 600; slides by its velocity
 * (moving its `hurt` object along) until it is 1000 from its start x. */
void GrypSlider_Update(Object *obj) {
    s32 dist;

    if (obj->update != GrypSlider_Update) {
        obj->update = GrypSlider_Update;
        SOUND(obj)->vars.soundEmitter.enabled = 1;
        OBJ(gGrypLava)->vars.grypRiser.riseLeft += 600;
        OBJ(gGrypDeath)->vars.grypRiser.riseLeft += 600;
        OBJ(gGrypPlatform)->vars.grypRiser.riseLeft += 600;
    }
    dist = (s32)obj->worldPos[0] - obj->vars.grypSlider.startX;
    if (dist < 0) {
        dist = -dist;
    }
    if (dist < 1000) {
        Object *link = obj->vars.grypSlider.hurt;

        obj->worldPos[0] += obj->vel[0];
        obj->worldPos[2] += obj->vel[2];
        link->worldPos[0] += obj->vel[0];
        link->worldPos[2] += obj->vel[2];
    }
}

/* Rises by 3 per frame while riseLeft counts down by 3, with its sound on. */
void GrypRiser_Update(Object *obj) {
    if (obj->vars.grypRiser.riseLeft != 0) {
        obj->vars.grypRiser.riseLeft -= 3;
        obj->worldPos[1] += 3.0f;
        if (obj->sound != NULL) {
            SOUND(obj)->vars.soundEmitter.enabled = 1;
        }
    } else if (obj->sound != NULL) {
        SOUND(obj)->vars.soundEmitter.enabled = 0;
    }
}

/* Once riseLeft reaches 2400: sinks 600 (5 per frame), waits 130 frames, rises 600 again, with
 * its sound while moving; stops when the boss is gone or beaten. */
void GrypPlatform_Update(Object *obj) {
    if (obj->vars.grypRiser.riseLeft >= 2400) {
        switch (obj->vars.grypRiser.state) {
            case 0:
                obj->vars.grypRiser.counter += 5;
                obj->worldPos[1] -= 5.0f;
                if (obj->vars.grypRiser.counter >= 600) {
                    SOUND(obj)->vars.soundEmitter.enabled = 0;
                    obj->vars.grypRiser.state = 1;
                    obj->vars.grypRiser.counter = 130;
                }
                SOUND(obj)->vars.soundEmitter.enabled = 1;
                break;
            case 1:
                if (obj->vars.grypRiser.counter != 0) {
                    obj->vars.grypRiser.counter--;
                } else {
                    SOUND(obj)->vars.soundEmitter.enabled = 1;
                    obj->vars.grypRiser.state = 2;
                    obj->vars.grypRiser.counter = 0;
                }
                break;
            case 2:
                obj->vars.grypRiser.counter += 5;
                obj->worldPos[1] += 5.0f;
                if (obj->vars.grypRiser.counter >= 600) {
                    SOUND(obj)->vars.soundEmitter.enabled = 0;
                    obj->update = Obj_NoOp;
                }
                break;
        }
        if (gBoss == NULL || gBoss->health <= 0) {
            SOUND(obj)->vars.soundEmitter.enabled = 0;
            obj->update = Obj_NoOp;
        }
    }
}

/* room3: starts Mill_Update on gMill1/gMill2. room24: places an NPC by player
 * type. */
void Rooms_InitScripts(s32 area) {
    switch (area) {
        case AREA_ROOM3:
            OBJ(gMill1)->update = Mill_Update;
            OBJ(gMill1)->vars.mill.spinMode = 2;
            OBJ(gMill2)->update = Mill_Update;
            OBJ(gMill2)->vars.mill.spinMode = 1;
            break;
        case AREA_ROOM24:
            if (gPlayer->vid == MSLOT_HERCULES_1) {
                Serena_LoadModel();
                Serena_CreateNpc(30, -595, -1345)->rotY = 0;
            } else if (gPlayer->vid == MSLOT_SERENA) {
                Hercules_LoadModel(MSLOT_HERCULES_1);
                Hercules_CreateNpc(MSLOT_HERCULES_1, 30, -595, -1345)->rotY = 0;
            }
            break;
    }
}

/* traycus: starts Mill_Update on gTraycusWheel. */
void Traycus_InitScripts(void) {
    OBJ(gTraycusWheel)->update = Mill_Update;
    OBJ(gTraycusWheel)->vars.mill.spinMode = 0;
}

/* forest: model slot MSLOT_SWITCH_PRESSED0, the two switch triggers, and the two gates gForestDoor1L/gForestDoor2L
 * (ForestGate_Update) or, once opened (dialog variables 33/34), their open state. */
void Forest_InitScripts(void) {
    Resource_LoadModelMode0(MSLOT_SWITCH_PRESSED0, MODEL_UNK_1742, 0, 0);
    Trigger_Add(OBJ(gForestKeyhole), 6, 1, OBJ(gForestKeyhole)->vars.actor.range, 0, "DLFORES_SWITCH1", NULL);
    Trigger_Add(OBJ(gForestLever), 6, 1, OBJ(gForestLever)->vars.actor.range, 0, "DLFORES_SWITCH2", NULL);
    if (gDialogVars.forestGate1 == 0) {
        OBJ(gForestDoor2R)->rotY += 0x8000;
        OBJ(gForestDoor1L)->update = ForestGate_Update;
        OBJ(gForestDoor1L)->vars.forestGate.openVar = 33;
        OBJ(gForestDoor1L)->vars.forestGate.doneVar = 36;
        OBJ(gForestDoor1L)->vars.forestGate.otherHalf = gForestDoor1R;
        OBJ(gForestDoor1L)->vars.forestGate.openLeft = gForestDoor1LOpen;
        OBJ(gForestDoor1L)->vars.forestGate.openRight = gForestDoor1ROpen;
        OBJ(gForestDoor1L)->vars.forestGate.step = 0;
        OBJ(gForestDoor1L)->vars.forestGate.swingDir = 0;
        OBJ(gForestDoor1LOpen)->draw = Obj_NoOp;
        OBJ(gForestDoor1LOpen)->collision = 0;
        OBJ(gForestDoor1ROpen)->draw = Obj_NoOp;
        OBJ(gForestDoor1ROpen)->collision = 0;
    } else {
        OBJ(gForestDoor1L)->draw = Obj_NoOp;
        OBJ(gForestDoor1R)->draw = Obj_NoOp;
        OBJ(gForestDoor1L)->collision = 0;
        OBJ(gForestDoor1R)->collision = 0;
        OBJ(gForestDoor1LOpen)->collision = 1;
        OBJ(gForestDoor1LOpen)->draw = (void *)Obj_DrawModelProp;
        OBJ(gForestDoor1ROpen)->collision = 1;
        OBJ(gForestDoor1ROpen)->draw = (void *)Obj_DrawModelProp;
    }
    if (gDialogVars.forestGate2 == 0) {
        OBJ(gForestDoor2L)->update = ForestGate_Update;
        OBJ(gForestDoor2L)->vars.forestGate.openVar = 34;
        OBJ(gForestDoor2L)->vars.forestGate.doneVar = 36;
        OBJ(gForestDoor2L)->vars.forestGate.otherHalf = gForestDoor2R;
        OBJ(gForestDoor2L)->vars.forestGate.openLeft = gForestDoor2LOpen;
        OBJ(gForestDoor2L)->vars.forestGate.openRight = gForestDoor2ROpen;
        OBJ(gForestDoor2L)->vars.forestGate.step = 0;
        OBJ(gForestDoor1L)->vars.forestGate.swingDir = 1;
        OBJ(gForestDoor2LOpen)->draw = Obj_NoOp;
        OBJ(gForestDoor2LOpen)->collision = 0;
        OBJ(gForestDoor2ROpen)->draw = Obj_NoOp;
        OBJ(gForestDoor2ROpen)->collision = 0;
    } else {
        Obj_ReplaceModel(OBJ(gForestLever), MSLOT_SWITCH_PRESSED0);
        OBJ(gForestDoor2L)->draw = Obj_NoOp;
        OBJ(gForestDoor2R)->draw = Obj_NoOp;
        OBJ(gForestDoor2L)->collision = 0;
        OBJ(gForestDoor2R)->collision = 0;
        OBJ(gForestDoor2LOpen)->collision = 1;
        OBJ(gForestDoor2LOpen)->draw = (void *)Obj_DrawModelProp;
        OBJ(gForestDoor2ROpen)->collision = 1;
        OBJ(gForestDoor2ROpen)->draw = (void *)Obj_DrawModelProp;
    }
}

/* cave: an NPC for player types 1 and 3. */
void Cave_InitScripts(void) {
    if (gPlayer->vid == MSLOT_HERCULES_1) {
        Iolaus_LoadModel(MSLOT_IOLAUS_1);
        Iolaus_CreateNpc(MSLOT_IOLAUS_1, -1885, -361, -1160)->rotY = -0x4EEE;
    } else if (gPlayer->vid == MSLOT_IOLAUS_1) {
        Hercules_LoadModel(MSLOT_HERCULES_1);
        Hercules_CreateNpc(MSLOT_HERCULES_1, -1885, -361, -1160)->rotY = -0xCB5F;
    }
}

/* thrace: an NPC for player types 1 and 3. */
void Thrace_InitScripts(void) {
    if (gPlayer->vid == MSLOT_HERCULES_1) {
        Iolaus_LoadModel(MSLOT_IOLAUS_1);
        Iolaus_CreateNpc(MSLOT_IOLAUS_1, -1055, -33, 356)->rotY = -0xE4F9;
    } else if (gPlayer->vid == MSLOT_IOLAUS_1) {
        Hercules_LoadModel(MSLOT_HERCULES_1);
        Hercules_CreateNpc(MSLOT_HERCULES_1, -1055, -33, 356)->rotY = -0xA93D;
    }
}

/* chasm: gChasmTiltObject links gChasmEndObject and gets an active trigger calling Chasm_TriggerUpdate. */
void Chasm_InitScripts(void) {
    OBJ(gChasmTiltObject)->vars.chasm.link = gChasmEndObject;
    gTrigChasm = Trigger_Add(OBJ(gChasmTiltObject), 1, 1, 0, 0, NULL, Chasm_TriggerUpdate);
    gTriggers[gTrigChasm].activated = 1;
}

/* mnemlair: an active trigger calling MnemLair_TriggerUpdate, the "DLHIND_MNEMLAIR_READ" trigger
 * at (2841, 34), and reset of dialog variables 37/38 unless 37 is 20. */
void MnemLair_InitScripts(void) {
    gTrigMnemLair = Trigger_Add(Obj_CreateGeneric(), 1, 1, 0, 0, NULL, MnemLair_TriggerUpdate);
    gTriggers[gTrigMnemLair].activated = 1;
    gTrigMnemLairRead = Trigger_Add(NULL, 4, 0, 200, 0, "DLHIND_MNEMLAIR_READ", NULL);
    gTriggers[gTrigMnemLairRead].x = 2841.0f;
    gTriggers[gTrigMnemLairRead].z = 34.0f;
    if (gDialogVars.mnemStep != 20) {
        gDialogVars.mnemStep = 0;
        gDialogVars.mnemPillars = 0;
    }
}

/* mnemlair trigger: dialog variable 37 goes 0 -> 1, and 2 -> 3 with camera mode 19. */
void MnemLair_TriggerUpdate(Object *obj) {
    switch (gDialogVars.mnemStep) {
        case 0:
            gDialogVars.mnemStep = 1;
            break;
        case 2:
            gDialogVars.mnemStep = 3;
            Camera_SetMode(gCamera, 19, 0);
            break;
    }
}

void Seapath_InitScripts(void) {
}

void Porticus_InitScripts(void) {
}

void Forge_InitScripts(void) {
}

/* gos: GosPedestal_Update on six objects; gGosWarp waits for gGosPedestal5 (GosWarp_Update). */
void Gos_InitScripts(void) {
    OBJ(gGosPedestal0)->update = GosPedestal_Update;
    OBJ(gGosPedestal1)->update = GosPedestal_Update;
    OBJ(gGosPedestal2)->update = GosPedestal_Update;
    OBJ(gGosPedestal3)->update = GosPedestal_Update;
    OBJ(gGosPedestal4)->update = GosPedestal_Update;
    OBJ(gGosPedestal5)->update = GosPedestal_Update;
    gGosWarp->update = GosWarp_Update;
    gGosWarp->vars.warp.effects[0] = NULL;
    gGosWarp->vars.warp.effects[1] = NULL;
    gGosWarp->vars.warp.effects[2] = NULL;
    gGosWarp->vars.warp.effects[3] = NULL;
    gGosWarp->vars.warp.watched = gGosPedestal5;
    gGosWarp->vars.warp.fxStarted = 0;
}

/* Once the shrine `watched` is done: plays SFX0_UNK_94 once at volume 225 and creates the four
 * warp layers (WarpFx_CreateLayer) at its position; then Warp_Update each frame. */
void GosWarp_Update(Object *obj) {
    s32 volume;

    if (obj->vars.warp.watched != NULL && obj->vars.warp.watched->vars.shrine.done == 1) {
        if (obj->vars.warp.fxStarted == 0) {
            obj->vars.warp.fxStarted = 1;
            volume = Audio_GetSfxVolume(0, SFX0_UNK_94);
            Audio_SetSfxVolume(0, SFX0_UNK_94, 225);
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
            Audio_SetSfxVolume(0, SFX0_UNK_94, volume);
            obj->vars.warp.effects[0] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER0);
            obj->vars.warp.effects[1] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER1);
            obj->vars.warp.effects[2] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER2);
            obj->vars.warp.effects[3] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER3);
        }
        Warp_Update(obj);
    }
}

/* gos shrine (update), by `state`: 0 creates its model (slot MSLOT_MEDALLION_ATHENA + `index`) below it, or,
 * when bit `index` of dialog variable 53 is already set, raised with its glow (state 10);
 * 1 waits for that bit, then raises the model, adds the glow, spawns up to four objects
 * (LightningBolt_Create) and an attack (ParticleGen_Create) and plays two sounds; 2 grows the glow to 6x,
 * then puts the spawned bolts and particle generators into their next state; 10 spins the model. */
void GosPedestal_Update(Object *obj) {
    s32 state = obj->vars.shrine.state;
    Object *model = obj->vars.shrine.model;
    Object *glow = obj->vars.shrine.glow;
    s32 count = obj->vars.shrine.effectCount;
    s32 index = obj->vars.shrine.index;
    s32 i;
    f32 scale;

    switch (state) {
        case 0:
            model = Obj_CreateModel(index + MSLOT_MEDALLION_ATHENA);
            obj->vars.shrine.model = model;
            model->update = Obj_NoOp;
            model->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            model->type = OBJ_TYPE_UNK_69;
            model->draw = Obj_NoOp;
            model->worldPos[0] = obj->worldPos[0];
            model->worldPos[1] = obj->worldPos[1] - 1000.0f;
            model->worldPos[2] = obj->worldPos[2];
            model->rotY = 0;
            model->rotX = 0;
            model->rotZ = 0;
            model->alpha = 255;
            model->vel[0] = 0.0f;
            model->vel[1] = 0.0f;
            model->vel[2] = 0.0f;
            model->collision = 0;
            model->scale[0] = 512.0f;
            model->scale[1] = 512.0f;
            model->scale[2] = 512.0f;
            obj->vars.shrine.effectCount = 0;
            if ((gDialogVars.gosPedestals >> index) & 1) {
                obj->collision = 0;
                model->worldPos[1] = obj->worldPos[1] + 200.0f;
                model->draw = (void *)Obj_DrawModelF;
                glow = GlowDisc_Create(model->worldPos, sGosPedestalGlowColors[index], 16, 6.0f);
                glow->worldPos[1] += 30.0f;
                obj->vars.shrine.glow = glow;
                if (index == 5) {
                    obj->vars.shrine.done = 1;
                }
                state = 10;
            } else {
                state = 1;
            }
            break;
        case 1:
            if ((gDialogVars.gosPedestals >> index) & 1) {
                Player_TakeControl(gPlayer);
                model->worldPos[1] = obj->worldPos[1] + 200.0f;
                model->draw = (void *)Obj_DrawModelF;
                glow = GlowDisc_Create(model->worldPos, sGosPedestalGlowColors[index], 16, 0.1f);
                glow->worldPos[1] += 30.0f;
                obj->vars.shrine.glow = glow;
                obj->vars.shrine.baseY = obj->worldPos[1];
                gSpellTargetCount = Spell_AddObjects(model, 1000, 0xFFF0, 1, 0);
                if (gSpellTargetCount >= 5) {
                    gSpellTargetCount = 4;
                }
                count = 0;
                for (i = 0; i < gSpellTargetCount; i++) {
                    if (count < 15) {
                        gSpellEffects[count++] = LightningBolt_Create(glow, gSpellTargets[i]);
                    }
                }
                gSpellEffects[count++] = ParticleGen_Create(2, 0, 0, 70, 5, 0, model, NULL, 700, 300, -1100,
                                                    (void *)11, 12);
                obj->vars.shrine.effectCount = count;
                Audio_PlaySfxAt(SFX0_UNK_101, 0, 4000.0f, model->worldPos, 0);
                Audio_PlaySfxAt(SFX2_UNK_25, 2, 7000.0f, model->worldPos, 0);
                state = 2;
            }
            break;
        case 2:
            scale = glow->scale[0] + gDeltaTicks * 2.8f / 100.0f;
            glow->scale[0] = scale;
            glow->scale[2] = scale;
            glow->scale[1] = scale;
            if (glow->scale[0] / 6.0f >= 1.0f) {
                Player_GiveControl(gPlayer);
                for (i = 0; i < count; i++) {
                    switch (gSpellEffects[i]->type) {
                        case OBJ_TYPE_LIGHTNING_BOLT:
                            gSpellEffects[i]->vars.beam.state = 2;
                            break;
                        case OBJ_TYPE_PARTICLE_GEN:
                            gSpellEffects[i]->vars.pgen.state = 3;
                            break;
                    }
                }
                state = 10;
                if (index == 5) {
                    obj->vars.shrine.done = 1;
                }
            }
            model->rotY += 800;
            break;
        case 10:
            model->rotY += 800;
            break;
    }
    obj->vars.shrine.state = state;
}

/* olympus: an NPC for player types 5 and 1, the three push blocks (OlympusBlock_Update), and the
 * objects of the statue puzzle: four pedestals (OlympusPedestal_Update) and four statues (OlympusKey_Update)
 * sharing a model each (slots MSLOT_GEM_AMBER..3), their four watchers (OlympusPedWarp_Update), and the objects
 * of OlympusBlockWarp_Update, OlympusKeyWarp_Update and OlympusBraxWarp_Update. */
void Olympus_InitScripts(void) {
    Object *model;
    s32 i;

    if (gPlayer->vid == MSLOT_SERENA) {
        Hercules_LoadModel(MSLOT_HERCULES_1);
        Hercules_CreateNpc(MSLOT_HERCULES_1, 1350, 1725, -3100)->rotY = 0;
    } else if (gPlayer->vid == MSLOT_HERCULES_1) {
        Serena_LoadModel();
        Serena_CreateNpc(1350, 1725, -3100)->rotY = 0;
    }
    PushBlock_Init(gOlympusBlock1);
    gOlympusBlock1->update = OlympusBlock_Update;
    gOlympusBlock1->vars.pushBlock.olympus.zone = 1;
    gOlympusBlock1->vars.pushBlock.maxY = gOlympusBlock1->worldPos[1];
    PushBlock_Init(gOlympusBlock2);
    gOlympusBlock2->update = OlympusBlock_Update;
    gOlympusBlock2->vars.pushBlock.olympus.zone = 1;
    gOlympusBlock2->vars.pushBlock.maxY = gOlympusBlock2->worldPos[1];
    PushBlock_Init(gOlympusBlock3);
    gOlympusBlock3->update = OlympusBlock_Update;
    gOlympusBlock3->vars.pushBlock.olympus.zone = 1;
    gOlympusBlock3->vars.pushBlock.maxY = gOlympusBlock3->worldPos[1];
    OBJ(gOlympusBlockWarp)->update = OlympusBlockWarp_Update;
    OBJ(gOlympusBlockWarp)->vars.warp.effects[0] = NULL;
    OBJ(gOlympusBlockWarp)->vars.warp.effects[1] = NULL;
    OBJ(gOlympusBlockWarp)->vars.warp.effects[2] = NULL;
    OBJ(gOlympusBlockWarp)->vars.warp.effects[3] = NULL;
    gOlympusPedestal0->update = OlympusPedestal_Update;
    gOlympusPedestal1->update = OlympusPedestal_Update;
    gOlympusPedestal2->update = OlympusPedestal_Update;
    gOlympusPedestal3->update = OlympusPedestal_Update;
    gOlympusKey0->update = OlympusKey_Update;
    gOlympusKey1->update = OlympusKey_Update;
    gOlympusKey2->update = OlympusKey_Update;
    gOlympusKey3->update = OlympusKey_Update;

    for (i = 0; i < 4; i++) {
        model = Obj_CreateModel(i + MSLOT_GEM_AMBER);
        switch (i) {
            case 0:
                gOlympusKey0->vars.shrine.model = model;
                gOlympusPedestal0->vars.shrine.model = model;
                break;
            case 1:
                gOlympusKey1->vars.shrine.model = model;
                gOlympusPedestal1->vars.shrine.model = model;
                break;
            case 2:
                gOlympusKey2->vars.shrine.model = model;
                gOlympusPedestal2->vars.shrine.model = model;
                break;
            case 3:
                gOlympusKey3->vars.shrine.model = model;
                gOlympusPedestal3->vars.shrine.model = model;
                break;
        }
        model->update = Obj_NoOp;
        model->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
        model->type = OBJ_TYPE_UNK_69;
        model->draw = (void *)Obj_DrawModelF;
        model->rotY = 0;
        model->rotX = 0;
        model->rotZ = 0;
        model->scale[0] = 768.0f;
        model->scale[1] = 768.0f;
        model->scale[2] = 768.0f;
        model->alpha = 255;
        model->vel[0] = 0.0f;
        model->vel[1] = 0.0f;
        model->vel[2] = 0.0f;
        model->collision = 0;
    }

    gOlympusPedWarp0->update = OlympusPedWarp_Update;
    gOlympusPedWarp0->vars.warp.effects[0] = NULL;
    gOlympusPedWarp0->vars.warp.effects[1] = NULL;
    gOlympusPedWarp0->vars.warp.effects[2] = NULL;
    gOlympusPedWarp0->vars.warp.effects[3] = NULL;
    gOlympusPedWarp0->vars.warp.fxStarted = 0;
    gOlympusPedWarp0->vars.warp.watched = gOlympusPedestal0;
    gOlympusPedWarp0->vars.warp.statue = gOlympusKey0;
    if ((gDialogVars.olympusGems >> (gOlympusPedestal0->vars.shrine.index - 5)) & 1) {
        gOlympusPedestal0->vars.shrine.done = 1;
    }
    gOlympusPedWarp1->update = OlympusPedWarp_Update;
    gOlympusPedWarp1->vars.warp.effects[0] = NULL;
    gOlympusPedWarp1->vars.warp.effects[1] = NULL;
    gOlympusPedWarp1->vars.warp.effects[2] = NULL;
    gOlympusPedWarp1->vars.warp.effects[3] = NULL;
    gOlympusPedWarp1->vars.warp.fxStarted = 0;
    gOlympusPedWarp1->vars.warp.watched = gOlympusPedestal1;
    gOlympusPedWarp1->vars.warp.statue = gOlympusKey1;
    if ((gDialogVars.olympusGems >> (gOlympusPedestal1->vars.shrine.index - 5)) & 1) {
        gOlympusPedestal1->vars.shrine.done = 1;
    }
    gOlympusPedWarp2->update = OlympusPedWarp_Update;
    gOlympusPedWarp2->vars.warp.effects[0] = NULL;
    gOlympusPedWarp2->vars.warp.effects[1] = NULL;
    gOlympusPedWarp2->vars.warp.effects[2] = NULL;
    gOlympusPedWarp2->vars.warp.effects[3] = NULL;
    gOlympusPedWarp2->vars.warp.fxStarted = 0;
    gOlympusPedWarp2->vars.warp.watched = gOlympusPedestal2;
    gOlympusPedWarp2->vars.warp.statue = gOlympusKey2;
    if ((gDialogVars.olympusGems >> (gOlympusPedestal2->vars.shrine.index - 5)) & 1) {
        gOlympusPedestal2->vars.shrine.done = 1;
    }
    gOlympusPedWarp3->update = OlympusPedWarp_Update;
    gOlympusPedWarp3->vars.warp.effects[0] = NULL;
    gOlympusPedWarp3->vars.warp.effects[1] = NULL;
    gOlympusPedWarp3->vars.warp.effects[2] = NULL;
    gOlympusPedWarp3->vars.warp.effects[3] = NULL;
    gOlympusPedWarp3->vars.warp.fxStarted = 0;
    gOlympusPedWarp3->vars.warp.watched = gOlympusPedestal3;
    gOlympusPedWarp3->vars.warp.statue = gOlympusKey3;
    if ((gDialogVars.olympusGems >> (gOlympusPedestal3->vars.shrine.index - 5)) & 1) {
        gOlympusPedestal3->vars.shrine.done = 1;
    }
    gOlympusKeyWarp->update = OlympusKeyWarp_Update;
    gOlympusKeyWarp->vars.warp.effects[0] = NULL;
    gOlympusKeyWarp->vars.warp.effects[1] = NULL;
    gOlympusKeyWarp->vars.warp.effects[2] = NULL;
    gOlympusKeyWarp->vars.warp.effects[3] = NULL;
    gOlympusKeyWarp->vars.warp.fxStarted = 0;
    gOlympusKeyWarp->vars.warp.watched = gOlympusWarp1;
    if (gDialogVars.olympusGems == 0xFF) {
        gOlympusWarp1->vars.olympusLift.baseY = gOlympusWarp1->worldPos[1];
    }
    gOlympusBraxWarp->update = OlympusBraxWarp_Update;
    gOlympusBraxWarp->vars.warp.effects[0] = NULL;
    gOlympusBraxWarp->vars.warp.effects[1] = NULL;
    gOlympusBraxWarp->vars.warp.effects[2] = NULL;
    gOlympusBraxWarp->vars.warp.effects[3] = NULL;
    gOlympusBraxWarp->vars.warp.fxStarted = 0;
}

/* olympus pedestal (update), by `state`: 0 sinks it by 200 if its bit (index - 5) of
 * dialog variable 54 is set, else puts its model above it with a glow (state 1); 1 spins the
 * model until the bit is set, then removes the glow and starts sinking (state 2); 2 sinks by
 * 200 with rumbling sounds (state 10 when down). */
void OlympusPedestal_Update(Object *obj) {
    s32 bit = obj->vars.shrine.index - 5;
    s32 state = obj->vars.shrine.state;
    Object *glow = obj->vars.shrine.glow;
    Object *model = obj->vars.shrine.model;

    switch (state) {
        case 0:
            state = 10;
            if ((gDialogVars.olympusGems >> bit) & 1) {
                model->draw = Obj_NoOp;
                obj->worldPos[1] -= 200.0f;
            } else {
                model->worldPos[0] = obj->worldPos[0];
                model->worldPos[1] = obj->worldPos[1] + 200.0f;
                model->worldPos[2] = obj->worldPos[2];
                glow = GlowDisc_Create(model->worldPos, sOlympusGlowColors[bit], 16, 6.0f);
                state = 1;
                glow->worldPos[1] += 30.0f;
                obj->vars.shrine.glow = glow;
            }
            break;
        case 1:
            model->rotY += 600;
            if ((gDialogVars.olympusGems >> bit) & 1) {
                state = 2;
                Player_TakeControl(gPlayer);
                model->draw = Obj_NoOp;
                glow->destroy(glow);
                obj->vars.shrine.baseY = obj->worldPos[1];
                obj->vel[1] = -73.0f;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 4000.0f, model->worldPos, 0);
            }
            break;
        case 2:
            Obj_ApplyVelocity(obj);
            if ((Rand() & 7) == 3) {
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_52, 0, 5000.0f, obj->worldPos, 0);
            }
            if ((obj->vars.shrine.baseY - obj->worldPos[1]) / 200.0f >= 1.0f) {
                state = 10;
                Player_GiveControl(gPlayer);
                obj->vars.shrine.done = 1;
                obj->worldPos[1] = obj->vars.shrine.baseY - 200.0f;
                Audio_PlaySfxAt(SFX0_UNK_59, 0, 0.0f, NULL, 0);
            }
            break;
    }
    obj->vars.shrine.state = state;
}

/* olympus statue (update), by `state`, like GosPedestal_Update with bit 4 + (index - 9) of
 * dialog variable 54 and raised by 200 while dialog variable 55 is 1: 0 places its model and
 * glow when the bit is set (state 10), else state 1; 1 waits for the bit, then raises the model
 * with a glow, spawns up to four objects and an attack, plays two sounds (state 2); 2 grows the
 * glow to 6x, then puts the spawned objects into their next state; 10 spins the model. */
void OlympusKey_Update(Object *obj) {
    s32 state = obj->vars.shrine.state;
    s32 index = obj->vars.shrine.index - 9;
    Object *glow = obj->vars.shrine.glow;
    s32 count = obj->vars.shrine.effectCount;
    Object *model = obj->vars.shrine.model;
    s32 i;
    f32 scale;

    switch (state) {
        case 0:
            obj->vars.shrine.effectCount = 0;
            if (gDialogVars.olympusSwitch == 1) {
                obj->worldPos[1] += 200.0f;
            }
            if (gDialogVars.olympusGems & (0x10 << index)) {
                model->worldPos[0] = obj->worldPos[0];
                model->worldPos[1] = obj->worldPos[1] + 200.0f;
                model->worldPos[2] = obj->worldPos[2];
                model->draw = (void *)Obj_DrawModelF;
                glow = GlowDisc_Create(model->worldPos, sOlympusGlowColors[index], 16, 6.0f);
                state = 10;
                glow->worldPos[1] += 30.0f;
                obj->vars.shrine.glow = glow;
                obj->vars.shrine.done = 1;
            } else {
                state = 1;
            }
            break;
        case 1:
            if (gDialogVars.olympusSwitch == 1 && (gDialogVars.olympusGems & (0x10 << index))) {
                Player_TakeControl(gPlayer);
                model->worldPos[0] = obj->worldPos[0];
                model->worldPos[1] = obj->worldPos[1] + 200.0f;
                model->worldPos[2] = obj->worldPos[2];
                model->draw = (void *)Obj_DrawModelF;
                glow = GlowDisc_Create(model->worldPos, sOlympusGlowColors[index], 16, 0.1f);
                glow->worldPos[1] += 30.0f;
                obj->vars.shrine.glow = glow;
                obj->vars.shrine.baseY = obj->worldPos[1];
                gSpellTargetCount = Spell_AddObjects(model, 2000, 0xFFF0, 1, 0);
                if (gSpellTargetCount >= 5) {
                    gSpellTargetCount = 4;
                }
                count = 0;
                for (i = 0; i < gSpellTargetCount; i++) {
                    if (count < 15) {
                        gSpellEffects[count++] = LightningBolt_Create(glow, gSpellTargets[i]);
                    }
                }
                gSpellEffects[count++] = ParticleGen_Create(2, 0, 0, 70, 5, 0, model, NULL, 700, 300, -1100,
                                                    (void *)11, 12);
                obj->vars.shrine.effectCount = count;
                Audio_PlaySfxAt(SFX0_UNK_101, 0, 4000.0f, model->worldPos, 0);
                Audio_PlaySfxAt(SFX2_UNK_25, 2, 7000.0f, model->worldPos, 0);
                state = 2;
            }
            break;
        case 2:
            scale = glow->scale[0] + gDeltaTicks * 2.8f / 100.0f;
            glow->scale[0] = scale;
            glow->scale[2] = scale;
            glow->scale[1] = scale;
            if (glow->scale[0] / 6.0f >= 1.0f) {
                Player_GiveControl(gPlayer);
                for (i = 0; i < count; i++) {
                    switch (gSpellEffects[i]->type) {
                        case OBJ_TYPE_LIGHTNING_BOLT:
                            gSpellEffects[i]->vars.beam.state = 2;
                            break;
                        case OBJ_TYPE_PARTICLE_GEN:
                            gSpellEffects[i]->vars.pgen.state = 3;
                            break;
                    }
                }
                obj->vars.shrine.done = 1;
                state = 10;
            }
            model->rotY += 600;
            break;
        case 10:
            model->rotY += 600;
            break;
    }
    obj->vars.shrine.state = state;
}

/* olympus lift watcher (update): once dialog variable 54 is 0xFF the platform `watched` rises at
 * 80 with rumbling until 700 above its start, then a sound and four effect objects (once). */
void OlympusKeyWarp_Update(Object *obj) {
    Object *platform = obj->vars.warp.watched;
    s32 volume;

    if (gDialogVars.olympusGems == 0xFF) {
        platform->vel[1] = 80.0f;
        Obj_ApplyVelocity(platform);
        if (platform->worldPos[1] - platform->vars.olympusLift.baseY > 700.0f) {
            platform->worldPos[1] = platform->vars.olympusLift.baseY + 700.0f;
            if (obj->vars.warp.fxStarted == 0) {
                obj->vars.warp.fxStarted = 1;
                volume = Audio_GetSfxVolume(0, SFX0_UNK_94);
                Audio_SetSfxVolume(0, SFX0_UNK_94, 225);
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                Audio_SetSfxVolume(0, SFX0_UNK_94, volume);
                obj->vars.warp.effects[0] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER0);
                obj->vars.warp.effects[1] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER1);
                obj->vars.warp.effects[2] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER2);
                obj->vars.warp.effects[3] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER3);
                Audio_PlaySfxAt(SFX0_UNK_59, 0, 0.0f, NULL, 0);
            }
        } else if ((Rand() & 7) == 3) {
            Audio_PlaySfxAt(SFX0_UNK_128, 0, 6000.0f, platform->worldPos, 0);
        }
    } else {
        platform->vars.olympusLift.baseY = platform->worldPos[1];
    }
}

/* Once dialog variable 55 is 92: a sound and four effect objects (once), then
 * Warp_Update each frame. */
void OlympusBraxWarp_Update(Object *obj) {
    s32 volume;

    if (gDialogVars.olympusSwitch == 92) {
        if (obj->vars.warp.fxStarted == 0) {
            obj->vars.warp.fxStarted = 1;
            volume = Audio_GetSfxVolume(0, SFX0_UNK_94);
            Audio_SetSfxVolume(0, SFX0_UNK_94, 225);
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
            Audio_SetSfxVolume(0, SFX0_UNK_94, volume);
            obj->vars.warp.effects[0] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER0);
            obj->vars.warp.effects[1] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER1);
            obj->vars.warp.effects[2] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER2);
            obj->vars.warp.effects[3] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER3);
        }
        Warp_Update(obj);
    }
}

/* Pedestal watcher: once its pedestal `watched` is down (shrine `done`), a sound and four effect
 * objects (once; the `statue` takes the pedestal's model), then Warp_Update each frame. */
void OlympusPedWarp_Update(Object *obj) {
    Object *pedestal = obj->vars.warp.watched;
    s32 volume;

    if (pedestal != NULL && pedestal->vars.shrine.done == 1) {
        if (obj->vars.warp.fxStarted == 0) {
            obj->vars.warp.fxStarted = 1;
            volume = Audio_GetSfxVolume(0, SFX0_UNK_94);
            Audio_SetSfxVolume(0, SFX0_UNK_94, 225);
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
            Audio_SetSfxVolume(0, SFX0_UNK_94, volume);
            obj->vars.warp.effects[0] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER0);
            obj->vars.warp.effects[1] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER1);
            obj->vars.warp.effects[2] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER2);
            obj->vars.warp.effects[3] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER3);
            obj->vars.warp.statue->vars.shrine.model = pedestal->vars.shrine.model;
        }
        Warp_Update(obj);
    }
}

/* olympus push block (update): olympus.zone is 2 past z 3950, 0 before z 3410, else 1; a sound when
 * it reaches either end. */
void OlympusBlock_Update(Object *obj) {
    PushBlock_Update(obj);
    if (obj->worldPos[2] >= 3950.0f) {
        if (obj->vars.pushBlock.olympus.zone != 2) {
            obj->vars.pushBlock.olympus.zone = 2;
            Audio_PlaySfxAt(SFX0_UNK_59, 0, 0.0f, NULL, 0);
        }
    } else if (obj->worldPos[2] <= 3410.0f) {
        if (obj->vars.pushBlock.olympus.zone != 0) {
            obj->vars.pushBlock.olympus.zone = 0;
            Audio_PlaySfxAt(SFX0_UNK_59, 0, 0.0f, NULL, 0);
        }
    } else {
        obj->vars.pushBlock.olympus.zone = 1;
    }
}

/* While the three push blocks are at 2, 0, 2: a sound and four effect objects (once), then
 * Warp_Update each frame; otherwise removes the effects with another sound. */
void OlympusBlockWarp_Update(Object *obj) {
    s32 volume;
    Object *effect;
    s32 open;

    open = TRUE;
    if (gOlympusBlock1->vars.pushBlock.olympus.zone != 2) {
        open = FALSE;
    }
    if (gOlympusBlock2->vars.pushBlock.olympus.zone != 0) {
        open = FALSE;
    }
    if (gOlympusBlock3->vars.pushBlock.olympus.zone != 2) {
        open = FALSE;
    }
    if (!open) {
        if (obj->vars.warp.effects[0] != NULL) {
            volume = Audio_GetSfxVolume(1, SFX1_UNK_134);
            Audio_SetSfxVolume(1, SFX1_UNK_134, 225);
            Audio_PlaySfxAt(SFX1_UNK_134, 1, 0.0f, NULL, 0);
            Audio_SetSfxVolume(1, SFX1_UNK_134, volume);
            effect = obj->vars.warp.effects[0];
            obj->vars.warp.effects[0] = NULL;
            effect->destroy(effect);
            effect = obj->vars.warp.effects[1];
            obj->vars.warp.effects[1] = NULL;
            effect->destroy(effect);
            effect = obj->vars.warp.effects[2];
            obj->vars.warp.effects[2] = NULL;
            effect->destroy(effect);
            effect = obj->vars.warp.effects[3];
            obj->vars.warp.effects[3] = NULL;
            effect->destroy(effect);
        }
    } else {
        if (obj->vars.warp.effects[0] == NULL) {
            volume = Audio_GetSfxVolume(0, SFX0_UNK_94);
            Audio_SetSfxVolume(0, SFX0_UNK_94, 225);
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
            Audio_SetSfxVolume(0, SFX0_UNK_94, volume);
            obj->vars.warp.effects[0] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER0);
            obj->vars.warp.effects[1] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER1);
            obj->vars.warp.effects[2] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER2);
            obj->vars.warp.effects[3] = WarpFx_CreateLayer(obj->worldPos, MSLOT_WARP_LAYER3);
        }
        Warp_Update(obj);
    }
}

/* chasm trigger callback, by step sChasmStep (restarted when gChasmRestart > 0): 0 swaps in the
 * object and hides its `link`; 1 waits for D_800BDA98[0] and [1]; 2 tilts it (rotX) at
 * a growing speed to 0x3FFF; 3 swaps back to the link and records the frame in `doneFrame`. */
void Chasm_TriggerUpdate(Object *obj) {
    Object *link;

    if (gChasmRestart > 0) {
        gChasmRestart = 0;
        sChasmStep = 0;
    }
    switch (sChasmStep) {
        case 0:
            link = obj->vars.chasm.link;
            obj->draw = (void *)Obj_DrawModelProp;
            obj->collision = 1;
            sChasmStep = 1;
            link->draw = Obj_NoOp;
            link->collision = 0;
            obj->vars.chasm.tiltSpeed = 0;
            break;
        case 1:
            if (D_800BDA98[0] > 0 && D_800BDA98[1] > 0) {
                sChasmStep = 2;
            }
            break;
        case 2:
            if (gDialogActive == 0) {
                obj->vars.chasm.tiltSpeed += 40;
                obj->rotX += obj->vars.chasm.tiltSpeed;
                if (obj->rotX >= 0x4000) {
                    obj->rotX = 0x3FFF;
                    sChasmStep = 3;
                }
            }
            break;
        case 3:
            link = obj->vars.chasm.link;
            obj->draw = Obj_NoOp;
            sChasmStep = 4;
            obj->collision = 0;
            link->draw = (void *)Obj_DrawModelProp;
            link->collision = 1;
            obj->vars.chasm.doneFrame = gFrameCount;
            break;
        case 4:
            break;
    }
}

/* Spins rotZ while dialog variable 27 is set: by -0x100, -0x280 or +0x280 for `spinMode` 0..2. */
void Mill_Update(Object *obj) {
    if (gDialogVars.cyclopsState != 0) {
        switch (obj->vars.mill.spinMode) {
            case 0:
                obj->rotZ -= 0x100;
                break;
            case 1:
                obj->rotZ -= 0x280;
                break;
            case 2:
                obj->rotZ += 0x280;
                break;
        }
    }
}

/* forest gate (update), by `step`: 0 waits for dialog variable `openVar`, then opens with a
 * sound; 1 swings it and its other half `otherHalf` by 0x200 per frame to 90 degrees (direction by
 * `swingDir`), then swaps the open models `openLeft`/`openRight` in; 2 after 30 frames sets dialog
 * variable `doneVar` (unless -1). */
void ForestGate_Update(Object *obj) {
    Object *other;
    Object *open1;
    Object *open2;

    switch (obj->vars.forestGate.step) {
        case 0:
            if (DIALOG_VARS[obj->vars.forestGate.openVar] != 0) {
                Obj_ReplaceModel(OBJ(gForestLever), MSLOT_SWITCH_PRESSED0);
                Player_TakeControl(gPlayer);
                other = obj->vars.forestGate.otherHalf;
                obj->collision = 0;
                other->collision = 0;
                obj->vars.forestGate.step = 1;
                obj->vars.forestGate.closedRotY = obj->rotY;
                Audio_PlaySfxAt(SFX2_UNK_3, 2, 10000.0f, obj->worldPos, 0);
            }
            break;
        case 1:
            other = obj->vars.forestGate.otherHalf;
            if (obj->vars.forestGate.swingDir != 0) {
                obj->rotY = WrapAngleS16(obj->rotY + 0x200);
                other->rotY = WrapAngleS16(other->rotY - 0x200);
                if (obj->rotY >= WrapAngleS16(obj->vars.forestGate.closedRotY + 0x4000)) {
                    obj->rotY = WrapAngleS16(obj->vars.forestGate.closedRotY + 0x4000);
                    other->rotY = WrapAngleS16(other->vars.forestGate.closedRotY - 0x4000);
                    obj->vars.forestGate.step = 2;
                    obj->vars.forestGate.waitFrames = 30;
                    obj->draw = Obj_NoOp;
                    other->draw = Obj_NoOp;
                    open1 = obj->vars.forestGate.openLeft;
                    open1->collision = 1;
                    open1->draw = (void *)Obj_DrawModelProp;
                    open2 = obj->vars.forestGate.openRight;
                    open2->collision = 1;
                    open2->draw = (void *)Obj_DrawModelProp;
                }
            } else {
                obj->rotY = WrapAngleS16(obj->rotY - 0x200);
                other->rotY = WrapAngleS16(other->rotY + 0x200);
                if (obj->rotY == WrapAngleS16(obj->vars.forestGate.closedRotY - 0x4000)) {
                    obj->rotY = WrapAngleS16(obj->vars.forestGate.closedRotY - 0x4000);
                    other->rotY = WrapAngleS16(other->vars.forestGate.closedRotY + 0x4000);
                    obj->vars.forestGate.step = 2;
                    obj->vars.forestGate.waitFrames = 30;
                    obj->draw = Obj_NoOp;
                    other->draw = Obj_NoOp;
                    open1 = obj->vars.forestGate.openLeft;
                    open1->collision = 1;
                    open1->draw = (void *)Obj_DrawModelProp;
                    open2 = obj->vars.forestGate.openRight;
                    open2->collision = 1;
                    open2->draw = (void *)Obj_DrawModelProp;
                }
            }
            break;
        case 2:
            if (--obj->vars.forestGate.waitFrames <= 0) {
                obj->update = Obj_NoOp;
                if (obj->vars.forestGate.doneVar != -1) {
                    DIALOG_VARS[obj->vars.forestGate.doneVar] = 1;
                }
                Player_GiveControl(gPlayer);
            }
            break;
    }
}

/* Front-end controller (update of the object made by FrontEnd_Init), by `state`:
 * 0 sets the fixed title camera and parks the player; 2 starts the object `pressStart`; 3 lowers the
 * `logo`, sets bit 1 of `screens` (PAL: bit 2), starts the main `menu` (PAL: the
 * `languageMenu`) and fades the music out; 4 sets bit 1 and starts the main menu. */
void FrontEnd_Update(Object *obj) {
    s32 state = obj->vars.frontEnd.state;
    Object *logo = obj->vars.frontEnd.logo;
    Object *intro = obj->vars.frontEnd.pressStart;
    Object *menu = obj->vars.frontEnd.menu;
#if defined(VERSION_PAL)
    Object *languageMenu = obj->vars.frontEnd.languageMenu;
#endif

    switch (state) {
        case 0:
            state = 999;
            gCamera->update = Camera_UpdateFixed;
            gCamera->rotY = -0x7FFF;
            gCamera->worldPos[0] = 0.0f;
            gCamera->worldPos[1] = 200.0f;
            gCamera->worldPos[2] = -2245.0f;
            gCamera->rotX = 0;
            gCamera->rotZ = 0;
            gPlayer->update = Obj_NoOp;
            gPlayer->draw = Obj_NoOp;
            gPlayer->worldPos[0] = 0.0f;
            gPlayer->worldPos[1] = 0.0f;
            gPlayer->worldPos[2] = 0.0f;
            break;
        case 2:
            intro->vars.pressStart.state = 1;
            state = 999;
            break;
        case 3:
            logo->vars.frontEndLogo.state = 2;
            state = 999;
#if defined(VERSION_PAL)
            obj->vars.frontEnd.screens |= 4;
            languageMenu->vars.frontEndMenu.state = 0;
#else
            obj->vars.frontEnd.screens |= 2;
            menu->vars.frontEndMenu.state = 0;
#endif
            Audio_SetMusicFade(-(gMusicVolume / 55));
            break;
        case 4:
            state = 999;
            obj->vars.frontEnd.screens |= 2;
            menu->vars.frontEndMenu.state = 0;
            break;
        case 999:
            break;
        default:
            fatal_error("Unknown FE state:%d\n", state);
            break;
    }
    obj->vars.frontEnd.state = state;
}

/* Front-end drawing (draw of the FrontEnd_Init object): the scrolling panorama (`screens` bit 0),
 * the press-start picture of `pressStart` with its pulsing prompt, the main `menu` (bit 1:
 * background, title, the highlighted save slot 0..2 with its picture, the effects and music
 * volume bars of `sfxLevel`/`musicLevel` dots, the confirmation box in its states 4 and 8) and
 * the `languageMenu` (bit 2). */
void FrontEnd_Draw(Object *obj) {
    u8 color[4] = { 255, 255, 255, 0 };
    Object *intro = obj->vars.frontEnd.pressStart;
    Object *menu = obj->vars.frontEnd.menu;
    Object *languageMenu = obj->vars.frontEnd.languageMenu;
    s32 sfxLevel = menu->vars.frontEndMenu.sfxLevel;
    s32 musicLevel = menu->vars.frontEndMenu.musicLevel;
    s32 sel;
    s32 i;

    if (obj->vars.frontEnd.screens & 1) {
        DrawScrollingPanorama(MENU_RSC(RSLOT_PANORAMA), MENU_RSC(RSLOT_PANORAMA_TLUT), 28);
    }
    if (intro->vars.pressStart.fade > 0) {
        color[3] = intro->vars.pressStart.fade;
        DrawImage(MENU_RSC(RSLOT_PRESS_START), 46, 150, 0, 0, 0, 0, color);
        if (intro->vars.pressStart.fade == 255) {
            color[0] = color[1] = color[2] = color[3] = sinf(obj->vars.frontEnd.promptTime * 0.025f) * 79.0f + 175.0f;
            DrawImage(MENU_RSC(RSLOT_PROMPT), 109, 197, 0, 0, 0, 0, color);
            obj->vars.frontEnd.promptTime += gDeltaTicks;
        }
    }
    if (obj->vars.frontEnd.screens & 2) {
        color[0] = color[1] = color[2] = color[3] = menu->vars.frontEndMenu.fade;
        DrawImageCI8(MENU_RSC(RSLOT_MAIN_BG), MENU_RSC(RSLOT_MAIN_TLUT), 0, 0, 1, 0, 0, 328, 240,
                     color);
        if (menu->vars.frontEndMenu.fade == 255) {
            DrawImageCI8(MENU_RSC(RSLOT_TITLE), MENU_RSC(RSLOT_TITLE_TLUT), 54, 25, 1, 0, 0, 144,
                         18, color);
            sel = menu->vars.frontEndMenu.sel;
            if (sel == 0 || sel == 1 || sel == 2) {
                color[0] = color[1] = color[2] = color[3] =
                    sinf(gTimeTicks * 0.09f) * 79.0f + 175.0f;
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
                if (menu->vars.frontEndMenu.state == 4) {
                    color[0] = color[1] = color[2] = color[3] = 255;
                    DrawImageCI8(MENU_RSC(RSLOT_BOX), MENU_RSC(RSLOT_BOX_TLUT), 84, 82, 1, 0, 0,
                                 152, 73, color);
                    SetPrimColor(255, 255, 255, 255);
                    Text_SetFont(0);
                    Text_SetPos(116, 101);
                    Text_Puts(Strings_Get(gSystemStrings, 52));
                    Text_SetPos(116, 125);
                    Text_Puts(Strings_Get(gSystemStrings, 54));
                } else if (menu->vars.frontEndMenu.state == 8) {
                    color[0] = color[1] = color[2] = color[3] = 255;
                    DrawImageCI8(MENU_RSC(RSLOT_BOX), MENU_RSC(RSLOT_BOX_TLUT), 84, 82, 1, 0, 0,
                                 152, 73, color);
                    SetPrimColor(255, 255, 255, 255);
                    Text_SetFont(0);
                    Text_SetPos(116, 101);
                    Text_Puts(Strings_Get(gSystemStrings, 53));
                    Text_SetPos(116, 125);
                    Text_Puts(Strings_Get(gSystemStrings, 54));
                }
            } else if (sel == 3) {
                color[0] = color[1] = color[2] = color[3] = 255;
                for (i = 0; i <= sfxLevel - 1; i++) {
                    DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 176, 0, 0, 0, 0, color);
                }
                color[0] = color[1] = color[2] = color[3] =
                    sinf(gTimeTicks * 0.18f) * 79.0f + 175.0f;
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
                    sinf(gTimeTicks * 0.18f) * 79.0f + 175.0f;
                DrawImage(MENU_RSC(RSLOT_DOT), 128 + i * 6, 200, 0, 0, 0, 0, color);
            }
        }
    }
    if (obj->vars.frontEnd.screens & 4) {
        color[0] = color[1] = color[2] = color[3] = languageMenu->vars.frontEndMenu.fade;
        DrawImageCI8(MENU_RSC(RSLOT_LANG_BG), MENU_RSC(RSLOT_LANG_TLUT), 0, 0, 1, 0, 0, 328, 240,
                     color);
        if (languageMenu->vars.frontEndMenu.fade == 255) {
            sel = languageMenu->vars.frontEndMenu.sel;
            color[0] = color[1] = color[2] = color[3] = sinf(gTimeTicks * 0.09f) * 79.0f + 175.0f;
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

/* Front-end logo model (update), by `state`: 0 sets its spin and flight and fades the
 * music and effects in; 100 waits 31 frames; 1 flies it in to z 8704 and tilts it upright, then
 * resets it above the menu and tells the `controller` (state 2); 2 lowers it to z -3456.
 * Each frame also sets the reflection eye, look-at point and a slowly turning up vector. */
void FrontEnd_LogoUpdate(Object *obj) {
    s32 state = obj->vars.frontEndLogo.state;
    Object *controller = obj->vars.frontEndLogo.controller;
    f32 len;
    f32 len2;

    gUseReflectLookAt = 1;
    switch (state) {
        case 0:
            obj->vel[0] = 0.0f;
            obj->rotX = 0x4000;
            obj->vel[1] = 170.66667f;
            obj->vel[2] = 2026.6666f;
            Fade_ResetDissolve();
            state = 100;
            Audio_SetMusicFade(gMusicVolumeMax);
            Audio_SetSfxFade(gSfxVolumeMax);
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_10);
            break;
        case 100:
            if (gFrameCount - obj->vars.frontEndLogo.startFrame >= 31) {
                state = 1;
            }
            break;
        case 1:
            obj->rotX -= 0x60;
            if (obj->rotX < 0) {
                obj->rotX = 0;
            }
            Obj_ApplyVelocity(obj);
            if (obj->worldPos[2] > 8704.0f) {
                state = 999;
                obj->rotX = 0;
                obj->worldPos[0] = 0.0f;
                obj->worldPos[2] = 8704.0f;
                obj->vel[0] = 0.0f;
                obj->worldPos[1] = 640.0f;
                obj->vel[1] = -512.0f;
                obj->vel[2] = -6080.0f;
                controller->vars.frontEnd.state = 2;
            }
            break;
        case 2:
            obj->accel[2] = -2000.0f;
            Obj_ApplyAccel(obj);
            Obj_ApplyVelocity(obj);
            if (obj->worldPos[2] < -3456.0f) {
                obj->worldPos[2] = -3456.0f;
                state = 999;
            }
            break;
        case 999:
            break;
    }
    gReflectEye[0] = 0.0f;
    gReflectEye[1] = 0.0f;
    gReflectEye[2] = 0.0f;
    gReflectAt[0] = 0.0f;
    gReflectAt[1] = 0.0f;
    gReflectAt[2] = 1.0f;
    len = sqrtf(gReflectAt[0] * gReflectAt[0] + gReflectAt[1] * gReflectAt[1] +
                gReflectAt[2] * gReflectAt[2]);
    gReflectAt[0] /= len;
    gReflectAt[1] /= len;
    gReflectAt[2] /= len;
    gReflectUp[0] = sinf(gTimeTicks * 0.012f) * 500.0f;
    gReflectUp[1] = cosf(gTimeTicks * 0.012f) * 500.0f;
    gReflectUp[2] = 0.0f;
    len2 = sqrtf(gReflectUp[0] * gReflectUp[0] + gReflectUp[1] * gReflectUp[1] +
                gReflectUp[2] * gReflectUp[2]);
    gReflectUp[0] /= len2;
    gReflectUp[1] /= len2;
    gReflectUp[2] /= len2;
    obj->vars.frontEndLogo.state = state;
}

/* Front-end "press start" picture (update), by `state`: 1 fades it in (A or START skips);
 * 2 waits for A or START (tells the `controller`, state 3, with a sound) or, after 1571
 * frames, starts the demo; 3 fades it out. */
void FrontEnd_PressStartUpdate(Object *obj) {
    s32 state = obj->vars.pressStart.state;
    Object *controller = obj->vars.pressStart.controller;

    switch (state) {
        case 0:
            break;
        case 1:
            obj->vars.pressStart.fade += 2;
            if (obj->vars.pressStart.fade >= 256 || (gContPressed[CONTROLLER_1] & (A_BUTTON | START_BUTTON))) {
                obj->vars.pressStart.fade = 255;
                state = 2;
            }
            break;
        case 2:
            if (gContPressed[CONTROLLER_1] & (A_BUTTON | START_BUTTON)) {
                controller->vars.frontEnd.state = 3;
                state = 3;
                Audio_PlaySfxAt(SFX1_UNK_133, 1, 0.0f, NULL, 0);
            } else if (gFrameCount - obj->vars.pressStart.idleStart >= 1571) {
                obj->vars.pressStart.idleStart = gFrameCount;
                gDemoPlaying = 1;
                state = 999;
            }
            break;
        case 3:
            obj->vars.pressStart.fade -= 16;
            if (obj->vars.pressStart.fade < 0) {
                obj->vars.pressStart.fade = 0;
                state = 999;
            }
            break;
        case 999:
            break;
    }
    obj->vars.pressStart.state = state;
}

/* Front-end main menu (update of the controller's `menu`), by `state`: 0 fades it in; 100 frees the
 * title resources (PAL: also the language menu's), loads the menu's and each save slot's picture
 * (by its area; empty slots get the "new game" picture) and fades the music in; 1 reads the stick
 * and d-pad (repeat delay timer): left/right (state 2) change the volume of the selected bar,
 * up/down (state 3) move the selection `sel` over three save slots and two volume bars; A/START on
 * a slot asks to start (state 4), B on a used slot asks to erase it (state 8); 4/8 confirm with
 * A/START (erasing writes an empty slot to the Controller Pak) or cancel with B; 5 fades out and
 * 6/7 start the game from the slot (new game or checkpoint). The music and effects volumes are
 * applied when changed. */
void FrontEnd_MenuUpdate(Object *obj) {
    u8 color[4] = { 255, 255, 255, 255 };
    s32 state = obj->vars.frontEndMenu.state;
    s32 sel = obj->vars.frontEndMenu.sel;
    s32 dx = obj->vars.frontEndMenu.dx;
    s32 dy = obj->vars.frontEndMenu.dy;
    s32 sfxLevel = obj->vars.frontEndMenu.sfxLevel;
    s32 musicLevel = obj->vars.frontEndMenu.musicLevel;
    Object *controller = obj->vars.frontEndMenu.controller;
    s32 i;

    if (sMusicLevelChanged != 0) {
        sMusicLevelChanged = 0;
        if (musicLevel == 22) {
            gMusicVolume = 32767;
            gMusicVolumeMax = 32767;
        } else {
            gMusicVolume = musicLevel * 1424;
            gMusicVolumeMax = musicLevel * 1424;
        }
        Audio_SendCmd(AUDIO_CMD_MUSIC_VOLUME, gMusicVolume);
    }
    if (sSfxLevelChanged != 0 || sSfxLevelLoaded != 0) {
        if (sfxLevel == 22) {
            gSfxVolume = 32767;
            gSfxVolumeMax = 32767;
        } else {
            gSfxVolume = sfxLevel * 1424;
            gSfxVolumeMax = sfxLevel * 1424;
        }
        Audio_SendCmd(AUDIO_CMD_SFX_VOLUME, gSfxVolumeMax);
        if (sSfxLevelChanged != 0) {
            Audio_PlaySfxAt(SFX0_UNK_114, 0, 0.0f, NULL, 0);
        }
        sSfxLevelChanged = 0;
        sSfxLevelLoaded = 0;
    }
    switch (state) {
        case 0:
            obj->vars.frontEndMenu.fade += 4;
            if (obj->vars.frontEndMenu.fade >= 255) {
                state = 100;
                controller->vars.frontEnd.screens &= 0xFFFA;
                obj->vars.frontEndMenu.fade = 254;
                obj->vars.frontEndMenu.delay = 6;
            }
            break;
        case 100:
            if (--obj->vars.frontEndMenu.delay <= 0) {
                obj->vars.frontEndMenu.delay = 6;
                obj->vars.frontEndMenu.fade = 255;
#if !defined(VERSION_PAL)
                Audio_SetMusicFade(gMusicVolumeMax);
                Audio_SetSfxFade(gSfxVolumeMax);
                Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_12);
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
                gSystemStringsId = Resource_Load(STRINGS_SYSTEM + gLanguage);
                gSystemStrings = rsc_get_data(gSystemStringsId);
                SetAllocTag(14);
                gMenuResIds[RSLOT_BOX] = Resource_Load(CI8_UNK_522);
                gMenuResIds[RSLOT_BOX_TLUT] = Resource_Load(TLUT_UNK_521);
                Tlut_SetAlphaAll(MENU_RSC(RSLOT_BOX_TLUT));
                gMenuResIds[RSLOT_DOT] = Resource_Load(IMAGE_UNK_1985);
                gMenuResIds[RSLOT_SLOT1] = Resource_Load(IMAGE_UNK_902);
                gMenuResIds[RSLOT_SLOT2] = Resource_Load(IMAGE_UNK_903);
                gMenuResIds[RSLOT_SLOT3] = Resource_Load(IMAGE_UNK_904);
                gMenuResIds[RSLOT_TITLE] = Resource_Load(CI8_UNK_1945 + gLanguage);
                gMenuResIds[RSLOT_TITLE_TLUT] = Resource_Load(TLUT_UNK_1944);
                Tlut_SetAlphaAll(MENU_RSC(RSLOT_TITLE_TLUT));
                for (i = 0; i < 3; i++) {
                    if (gSaveFile[i].area > 0) {
                        switch (gSaveFile[i].area) {
                            case AREA_ROOM25:
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(CI8_UNK_1886);
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(TLUT_UNK_1885);
                                break;
                            case AREA_ROOM7:
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(CI8_UNK_1896);
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(TLUT_UNK_1895);
                                break;
                            case AREA_ROOM14:
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(CI8_UNK_1888);
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(TLUT_UNK_1887);
                                break;
                            case AREA_ROOM18:
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(CI8_UNK_1894);
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(TLUT_UNK_1893);
                                break;
                            case AREA_ROOM20:
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(CI8_UNK_1884);
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(TLUT_UNK_1883);
                                break;
                            case AREA_ROOM19:
                            case AREA_ROOM21:
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(CI8_UNK_1892);
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(TLUT_UNK_1891);
                                break;
                            case AREA_ROOM22:
                                gMenuResIds[RSLOT_SLOT_PIC + i] = Resource_Load(CI8_UNK_1890);
                                gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(TLUT_UNK_1889);
                                break;
                            default:
                                fatal_error("unknown level (%d) in gamefile[%d]\n",
                                            gSaveFile[i].area, i);
                                break;
                        }
                    } else {
                        gMenuResIds[RSLOT_SLOT_PIC + i] =
                            Resource_Load(CI8_UNK_2030 + gLanguage);
                        gMenuResIds[RSLOT_SLOT_TLUT + i] = Resource_Load(TLUT_UNK_2029);
                    }
                    Tlut_SetAlphaAll(MENU_RSC(RSLOT_SLOT_TLUT + i));
                }
                sfxLevel = gSaveFile[0].sfxLevel;
                musicLevel = gSaveFile[0].musicLevel;
                state = 1;
            }
            break;
        case 1:
            if (Obj_TickTimer(obj)) {
                obj->timer = 0;
                if (gContStickX[CONTROLLER_1] < -30 || (gContHeld[CONTROLLER_1] & L_JPAD)) {
                    dx = -1;
                    obj->timer = 9;
                } else if (gContStickX[CONTROLLER_1] > 30 || (gContHeld[CONTROLLER_1] & R_JPAD)) {
                    dx = 1;
                    obj->timer = 9;
                } else if (gContStickY[CONTROLLER_1] > 30 || (gContHeld[CONTROLLER_1] & U_JPAD)) {
                    dy = -1;
                    obj->timer = 9;
                } else if (gContStickY[CONTROLLER_1] < -30 || (gContHeld[CONTROLLER_1] & D_JPAD)) {
                    dy = 1;
                    obj->timer = 9;
                }
            }
            if (dx != 0) {
                state = 2;
            } else if (dy != 0) {
                state = 3;
            } else if (sel == 0 || sel == 1 || sel == 2) {
                if (gContPressed[CONTROLLER_1] & (A_BUTTON | START_BUTTON)) {
                    Audio_PlaySfxAt(SFX0_UNK_136, 0, 0.0f, NULL, 0);
                    state = 4;
                } else if ((gContPressed[CONTROLLER_1] & B_BUTTON) && gSaveFile[sel].area > 0) {
                    Audio_PlaySfxAt(SFX0_UNK_136, 0, 0.0f, NULL, 0);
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
                sSfxLevelChanged = 1;
                gSaveFile[0].sfxLevel = gSaveFile[1].sfxLevel = gSaveFile[2].sfxLevel = sfxLevel;
            } else if (sel == 4) {
                musicLevel += dx;
                if (musicLevel < 0) {
                    musicLevel = 0;
                } else if (musicLevel >= 23) {
                    musicLevel = 22;
                }
                sMusicLevelChanged = 1;
                gSaveFile[0].musicLevel = gSaveFile[1].musicLevel = gSaveFile[2].musicLevel = musicLevel;
            }
            dx = 0;
            state = 1;
            break;
        case 3:
            if (IN_RANGE(sel + dy, 0, 5)) {
                Audio_PlaySfxAt(SFX0_UNK_43, 0, 0.0f, NULL, 0);
            }
            sel += dy;
            if (sel < 0) {
                sel = 0;
            } else if (sel >= 5) {
                sel = 4;
            }
            if (sel == 0 || sel == 1 || sel == 2) {
                sfxLevel = gSaveFile[sel].sfxLevel;
                musicLevel = gSaveFile[sel].musicLevel;
                sSfxLevelLoaded = 1;
                sMusicLevelChanged = 1;
            } else if (sel == 3) {
                gSaveFile[0].sfxLevel = gSaveFile[1].sfxLevel = gSaveFile[2].sfxLevel = sfxLevel;
            } else if (sel == 4) {
                gSaveFile[0].musicLevel = gSaveFile[1].musicLevel = gSaveFile[2].musicLevel = musicLevel;
            }
            dy = 0;
            state = 1;
            break;
        case 4:
            if (gContPressed[CONTROLLER_1] & (A_BUTTON | START_BUTTON)) {
                Audio_PlaySfxAt(SFX0_UNK_134, 0, 0.0f, NULL, 0);
                state = 5;
            } else if (gContPressed[CONTROLLER_1] & B_BUTTON) {
                Audio_PlaySfxAt(SFX0_UNK_137, 0, 0.0f, NULL, 0);
                state = 1;
            }
            break;
        case 5:
            if (--obj->vars.frontEndMenu.delay < 0) {
                obj->vars.frontEndMenu.delay = 6;
                gSaveSlot = sel;
                if (gSaveFile[sel].area == 0) {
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
            if (gSaveFile[gSaveSlot].area == 0) {
                Items_Reset();
                Game_ResetProgress();
                gDialogVars.playerType = 1;
                gPlayerType = 1;
                gDialogVars.storyArg = state;
                gDialogVars.storyCommand = 1;
            } else {
                gDialogVars.mempakCommand = 100;
            }
            state = 999;
            break;
        case 8:
            if (gContPressed[CONTROLLER_1] & (A_BUTTON | START_BUTTON)) {
                Audio_PlaySfxAt(SFX0_UNK_134, 0, 0.0f, NULL, 0);
                Mempak_ClearDamaged();
                Pak_PollPlugged(CONTROLLER_1);
                gPakReady = 0;
                if (Pak_Identify() == 1) {
                    memset((char *)&gSaveFile[sel], 0, sizeof(SaveSlot));
                    gSaveFile[sel].sfxLevel = 13;
                    gSaveFile[sel].musicLevel = 7;
                    Save_WriteSlot(sel);
                    SetAllocTag(14);
                    gMenuResIds[RSLOT_SLOT_PIC + sel] =
                        Resource_Load(CI8_UNK_2030 + gLanguage);
                    gMenuResIds[RSLOT_SLOT_TLUT + sel] = Resource_Load(TLUT_UNK_2029);
                }
                state = 1;
            } else if (gContPressed[CONTROLLER_1] & B_BUTTON) {
                Audio_PlaySfxAt(SFX0_UNK_137, 0, 0.0f, NULL, 0);
                state = 1;
            }
            break;
        case 999:
            break;
    }
    obj->vars.frontEndMenu.state = state;
    obj->vars.frontEndMenu.sel = sel;
    obj->vars.frontEndMenu.dx = dx;
    obj->vars.frontEndMenu.dy = dy;
    obj->vars.frontEndMenu.sfxLevel = sfxLevel;
    obj->vars.frontEndMenu.musicLevel = musicLevel;
}

/* Front-end language menu (update of the controller's `languageMenu`), by `state`: 0 fades it in;
 * 100 loads the six language names and their TLUTs and fades the music in; 1 moves the selection
 * `sel` with the stick or d-pad (state 3) or takes it with A/START (state 4, starts the main menu);
 * 4 fades out and sets gLanguage. */
void FrontEnd_LanguageMenuUpdate(Object *obj) {
    u8 color[4] = { 255, 255, 255, 255 };
    s32 state = obj->vars.frontEndMenu.state;
    s32 sel = obj->vars.frontEndMenu.sel;
    s32 dy = obj->vars.frontEndMenu.dy;
    Object *controller = obj->vars.frontEndMenu.controller;

    switch (state) {
        case 0:
            obj->vars.frontEndMenu.fade += 4;
            if (obj->vars.frontEndMenu.fade >= 255) {
                state = 100;
                controller->vars.frontEnd.screens &= 0xFFFE;
                obj->vars.frontEndMenu.fade = 254;
                obj->vars.frontEndMenu.delay = 6;
            }
            break;
        case 100:
            if (--obj->vars.frontEndMenu.delay <= 0) {
                obj->vars.frontEndMenu.delay = 6;
                obj->vars.frontEndMenu.fade = 255;
                Audio_SetMusicFade(gMusicVolumeMax);
                Audio_SetSfxFade(gSfxVolumeMax);
                Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_12);
                SetAllocTag(14);
                gMenuResIds[RSLOT_LANG_NAME + 0] = Resource_Load(CI8_UNK_434);
                gMenuResIds[RSLOT_LANG_NAME + 1] = Resource_Load(CI8_UNK_439);
                gMenuResIds[RSLOT_LANG_NAME + 2] = Resource_Load(CI8_UNK_441);
                gMenuResIds[RSLOT_LANG_NAME + 3] = Resource_Load(CI8_UNK_450);
                gMenuResIds[RSLOT_LANG_NAME + 4] = Resource_Load(CI8_UNK_432);
                gMenuResIds[RSLOT_LANG_NAME + 5] = Resource_Load(CI8_UNK_473);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 0] = Resource_Load(TLUT_UNK_433);
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 0), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 1] = Resource_Load(TLUT_UNK_438);
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 1), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 2] = Resource_Load(TLUT_UNK_440);
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 2), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 3] = Resource_Load(TLUT_UNK_449);
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 3), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 4] = Resource_Load(TLUT_UNK_431);
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 4), 0);
                gMenuResIds[RSLOT_LANG_NAME_TLUT + 5] = Resource_Load(TLUT_UNK_472);
                Tlut_SetAlphaOnly(MENU_RSC(RSLOT_LANG_NAME_TLUT + 5), 0);
                state = 1;
            }
            break;
        case 1:
            if (Obj_TickTimer(obj)) {
                obj->timer = 0;
                if (gContStickY[CONTROLLER_1] > 30 || (gContHeld[CONTROLLER_1] & U_JPAD)) {
                    dy = -1;
                    obj->timer = 9;
                } else if (gContStickY[CONTROLLER_1] < -30 || (gContHeld[CONTROLLER_1] & D_JPAD)) {
                    dy = 1;
                    obj->timer = 9;
                }
            }
            if (dy != 0) {
                state = 3;
            } else if (gContPressed[CONTROLLER_1] & (A_BUTTON | START_BUTTON)) {
                Audio_PlaySfxAt(SFX0_UNK_136, 0, 0.0f, NULL, 0);
                controller->vars.frontEnd.state = 4;
                state = 4;
            }
            break;
        case 3:
            if (IN_RANGE(sel + dy, 0, 6)) {
                Audio_PlaySfxAt(SFX0_UNK_43, 0, 0.0f, NULL, 0);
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
            obj->vars.frontEndMenu.fade -= 4;
            if (obj->vars.frontEndMenu.fade <= 0) {
                state = 999;
                obj->vars.frontEndMenu.fade = 1;
                obj->vars.frontEndMenu.delay = 6;
                gLanguage = sel;
            }
            break;
        case 999:
            break;
    }
    obj->vars.frontEndMenu.state = state;
    obj->vars.frontEndMenu.sel = sel;
    obj->vars.frontEndMenu.dy = dy;
}

/* Creates the front end: loads its pictures and the logo model (slot MSLOT_FRONTEND_LOGO), and creates the
 * controller (FrontEnd_Update, drawn by FrontEnd_Draw) with its logo (FrontEnd_LogoUpdate), "press
 * start" (FrontEnd_PressStartUpdate), main menu (FrontEnd_MenuUpdate) and language menu (FrontEnd_LanguageMenuUpdate) objects.
 * When gFrontEndSkipIntro is set (returning to the front end) the intro is skipped. */
void FrontEnd_Init(void) {
    Object *controller;
    Object *logo;
    Object *intro;
    Object *menu;
    Object *languageMenu;

    SetAllocTag(14);
    Resource_LoadModelMode0(MSLOT_FRONTEND_LOGO, MODEL_UNK_2110, 0, 0);
    gMenuResIds[RSLOT_PANORAMA] = Resource_Load(CI8_UNK_2114);
    gMenuResIds[RSLOT_PANORAMA_TLUT] = Resource_Load(TLUT_UNK_2113);
    Tlut_SetAlphaAll(MENU_RSC(RSLOT_PANORAMA_TLUT));
    gMenuResIds[RSLOT_PRESS_START] = Resource_Load(IMAGE_UNK_1488);
    gMenuResIds[RSLOT_PROMPT] = Resource_Load(IMAGE_UNK_2028);
    gMenuResIds[RSLOT_MAIN_BG] = Resource_Load(CI8_UNK_1671);
    gMenuResIds[RSLOT_MAIN_TLUT] = Resource_Load(TLUT_UNK_1670);
    Tlut_SetAlphaAll(MENU_RSC(RSLOT_MAIN_TLUT));
    gMenuResIds[RSLOT_LANG_BG] = Resource_Load(CI8_UNK_1464);
    gMenuResIds[RSLOT_LANG_TLUT] = Resource_Load(TLUT_UNK_1463);
    Tlut_SetAlphaAll(MENU_RSC(RSLOT_LANG_TLUT));

    controller = Obj_CreateGeneric();
    logo = Obj_CreateModel(MSLOT_FRONTEND_LOGO);
    intro = Obj_CreateGeneric();
    menu = Obj_CreateGeneric();
    languageMenu = Obj_CreateGeneric();

    controller->update = FrontEnd_Update;
    controller->draw = FrontEnd_Draw;
    controller->priority = 0;
    controller->type = OBJ_TYPE_GENERIC;
    controller->vars.frontEnd.state = 0;
    controller->vars.frontEnd.logo = logo;
    controller->vars.frontEnd.pressStart = intro;
    controller->vars.frontEnd.menu = menu;
    controller->vars.frontEnd.languageMenu = languageMenu;
    controller->vars.frontEnd.unk_68 = 6;
    if (gFrontEndSkipIntro == 0) {
        controller->vars.frontEnd.screens = 1;
    } else {
        controller->vars.frontEnd.screens = 2;
    }
    controller->vars.frontEnd.promptTime = 31;

    logo->update = FrontEnd_LogoUpdate;
    logo->renderState = RenderState_Pack(1, 1, 0, 3, 0, 1, 1, 0);
    logo->type = OBJ_TYPE_UNK_69;
    logo->priority = 2;
    if (gFrontEndSkipIntro == 0) {
        logo->vars.frontEndLogo.state = 0;
    } else {
        logo->vars.frontEndLogo.state = 999;
    }
    logo->vars.frontEndLogo.controller = controller;
    logo->alpha = 255;
    logo->vars.frontEndLogo.startFrame = gFrameCount;
    if (gFrontEndSkipIntro == 0) {
        logo->worldPos[0] = 0.0f;
        logo->worldPos[1] = -384.0f;
        logo->worldPos[2] = -3456.0f;
    } else {
        logo->worldPos[0] = 0.0f;
        logo->worldPos[1] = 640.0f;
        logo->worldPos[2] = -3456.0f;
    }
    logo->scale[0] = 170.0f;
    logo->scale[1] = 170.0f;
    logo->scale[2] = 170.0f;

    intro->update = FrontEnd_PressStartUpdate;
    intro->priority = 2;
    intro->type = OBJ_TYPE_GENERIC;
    intro->vars.pressStart.state = 0;
    intro->vars.pressStart.controller = controller;
    intro->vars.pressStart.fade = 0;
    intro->vars.pressStart.idleStart = gFrameCount;

    menu->update = FrontEnd_MenuUpdate;
    menu->priority = 2;
    menu->type = OBJ_TYPE_GENERIC;
    menu->timer = 9;
    if (gFrontEndSkipIntro == 0) {
        menu->vars.frontEndMenu.state = 999;
    } else {
        menu->vars.frontEndMenu.state = 0;
    }
    menu->vars.frontEndMenu.sfxLevel = 13;
    menu->vars.frontEndMenu.musicLevel = 7;
    menu->vars.frontEndMenu.controller = controller;
    menu->vars.frontEndMenu.fade = 0;
    menu->vars.frontEndMenu.sel = 0;
    menu->vars.frontEndMenu.dx = 0;
    menu->vars.frontEndMenu.dy = 0;
    menu->vars.frontEndMenu.delay = 6;

    languageMenu->update = FrontEnd_LanguageMenuUpdate;
    languageMenu->priority = 2;
    languageMenu->type = OBJ_TYPE_GENERIC;
    languageMenu->timer = 9;
    languageMenu->vars.frontEndMenu.state = 999;
    languageMenu->vars.frontEndMenu.controller = controller;
    languageMenu->vars.frontEndMenu.fade = 0;
    languageMenu->vars.frontEndMenu.dy = 0;
    languageMenu->vars.frontEndMenu.delay = 6;
    languageMenu->vars.frontEndMenu.sel = gLanguage;
}

/* Attract-mode demo, by step sDemoState: 0 waits 6 frames and fades out; 1 waits for black;
 * 2 loads the next of the three demo areas (demo1, demo2, demo3 with player types 2, 3, 5) and
 * fades in; 3 waits for a button (or gDemoEnded), then fades out; 4 returns to the front end. */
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
                    gPlayerType = gDialogVars.playerType = 2;
                    gPlayer = NULL;
                    Area_Enter(AREA_DEMO1, 1);
                    break;
                case 1:
                    gPlayerType = gDialogVars.playerType = 3;
                    gPlayer = NULL;
                    Area_Enter(AREA_DEMO2, 1);
                    break;
                case 2:
                    gPlayerType = gDialogVars.playerType = 5;
                    gPlayer = NULL;
                    Area_Enter(AREA_DEMO3, 1);
                    break;
            }
            Fade_Start(0, 0);
            sDemoState = 3;
            break;
        case 3:
            if (gDemoEnded != 0 || (gContHeld[CONTROLLER_1] & (A_BUTTON | B_BUTTON | START_BUTTON))) {
                gDemoEnded = 1;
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
                gDemoPlaying = 0;
                gDemoEnded = 0;
                gPlayer = NULL;
                Area_Enter(AREA_TITLELEV, 1);
            }
            break;
        default:
            fatal_error("unknown demo state:%d\n", sDemoState);
            break;
    }
}

static char *gStoryDialogs[8] = {
    "DLSTR00_START", "DLSTR01_START", "DLSTR02_START", "DLSTR03_START", "DLSTR04_START",
    "DLSTR05_START", "DLSTR06_START", "DLSTR07_START",
}; /* dialog of each story sequence ("DLSTR00_START"...) */
#if defined(VERSION_US) || defined(VERSION_P1999) || defined(VERSION_P2000)
static s32 gStoryPictureIds[41] = {
    456, 1897, 1898, 1899, 1900, 1901, 1902, 1903, 1904, 1905, 1906, 1907, 1908, 1909, 1910, 1911,
    1912, 1913, 1914, 1915, 1916, 1917, 1918, 1919, 1920, 1921, 1922, 1923, 1924, 1925, 1926, 1927,
    1928, 1929, 1930, 1931, 1932, 1933, 1934, 1935, 1936,
};
#elif defined(VERSION_PAL)
static s32 gStoryPictureIds[41] = {
    458, 1866, 1867, 1868, 1869, 1870, 1871, 1872, 1873, 1874, 1875, 1876, 1877, 1878, 1879, 1880,
    1881, 1882, 1883, 1884, 1885, 1886, 1887, 1888, 1889, 1890, 1891, 1892, 1893, 1894, 1895, 1896,
    1897, 1898, 1899, 1900, 1901, 1902, 1903, 1904, 1905,
};
#endif

/* Starts story sequence `story` (its dialog is gStoryDialogs[story]): loads the titlelev area, and
 * creates the story-picture actor (StoryPicture_Update) with the frame picture 875 and TLUTs
 * 874 and 528; fixed title camera, player parked. */
void StoryPicture_Init(s32 story) {
    Object *obj;

    Area_Enter(AREA_TITLELEV_2, 1);
    gDialogPaused = 1;
    obj = Obj_CreateGeneric();
    obj->update = StoryPicture_Update;
    gStoryPictureObj = obj;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_GENERIC;
    obj->priority = 0;
    obj->vars.storyPicture.state = 0;
    obj->vars.storyPicture.story = story;
    obj->vars.storyPicture.nextPicture = -1;
    obj->vars.storyPicture.nextPictureRsc = -1;
    obj->vars.storyPicture.picture = -1;
    obj->vars.storyPicture.pictureRsc = -1;
    obj->vars.storyPicture.crossFade = 0;
    obj->vars.storyPicture.frameRsc = Resource_Load(CI8_MENU_BG);
    obj->vars.storyPicture.frameTlutRsc = Resource_Load(TLUT_MENU_BG);
    Tlut_SetAlphaAll(rsc_get_data(obj->vars.storyPicture.frameTlutRsc));
    obj->vars.storyPicture.fullTlutRsc = Resource_Load(TLUT_UNK_528);
    Tlut_SetAlphaAll(rsc_get_data(obj->vars.storyPicture.fullTlutRsc));
    obj->vars.storyPicture.fadeStep = 4;
    obj->vars.storyPicture.narrator = NULL;
    obj->vars.storyPicture.narratorFading = 1;
    gCamera->update = Camera_UpdateFixed;
    gCamera->worldPos[0] = 0.0f;
    gCamera->worldPos[1] = 200.0f;
    gCamera->worldPos[2] = -2245.0f;
    gCamera->rotY = -0x7FFF;
    gCamera->rotX = 0;
    gCamera->rotZ = 0;
    gPlayer->update = Obj_NoOp;
    gPlayer->draw = Obj_NoOp;
    gPlayer->worldPos[0] = 0.0f;
    gPlayer->worldPos[1] = 0.0f;
    gPlayer->worldPos[2] = 0.0f;
}

/* Story-picture actor, by `state`: 0 starts the story's dialog; 200 spawns the narrator (actor type
 * 10, `narrator`, faded in), loads picture 0 and fades in; 100 waits for the fade, then draws with
 * StoryPicture_Draw; 1 waits for the dialog to pick a picture (dialog variable 44) and loads it;
 * 2 cross-fades to it (`crossFade` by `fadeStep` per frame); 10 fades out; 11 waits for the fade
 * and asks for story command 4; 12 idles. */
void StoryPicture_Update(Object *obj) {
    s32 state = obj->vars.storyPicture.state;
    Object *narrator = obj->vars.storyPicture.narrator;
    s32 picture;

    switch (state) {
        case 0:
            gDialogVars.storyPicture = -1;
            if (Dialog_LoadByName(gStoryDialogs[obj->vars.storyPicture.story])) {
                state = 200;
            }
            break;
        case 200:
            if (sCurrentStory == 6) {
                obj->vars.storyPicture.narrator = actor_spawn(ACTOR_SCRIBE, 300, 0, -1800);
            } else {
                obj->vars.storyPicture.narrator = actor_spawn(ACTOR_SCRIBE, 160, 0, -1800);
            }
            narrator = obj->vars.storyPicture.narrator;
            narrator->rotY = -0x6300;
            narrator->alpha = 0;
            obj->vars.storyPicture.picture = 0;
            state = 100;
            obj->vars.storyPicture.pictureRsc = Resource_Load(gStoryPictureIds[0]);
            Fade_Start(1, 2);
            Audio_SetMusicFade(gMusicVolumeMax);
            Audio_SetSfxFade(gSfxVolumeMax);
            Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_12);
            break;
        case 1:
            picture = gDialogVars.storyPicture;
            if (picture >= 0) {
                obj->vars.storyPicture.nextPicture = picture;
                gDialogPaused = state;
                state = 2;
                obj->vars.storyPicture.nextPictureRsc = Resource_Load(gStoryPictureIds[picture]);
                gDialogVars.storyPicture = -1;
            }
            break;
        case 2:
            if (obj->vars.storyPicture.narratorFading != 0) {
                narrator->alpha += obj->vars.storyPicture.fadeStep;
                if (narrator->alpha >= 255) {
                    obj->vars.storyPicture.narratorFading = 0;
                    narrator->alpha = 255;
                }
            }
            obj->vars.storyPicture.crossFade += obj->vars.storyPicture.fadeStep;
            if (obj->vars.storyPicture.crossFade >= 255) {
                gDialogPaused = 0;
                obj->vars.storyPicture.crossFade = 0;
                Resource_Free(obj->vars.storyPicture.pictureRsc);
                state = 1;
                obj->vars.storyPicture.picture = obj->vars.storyPicture.nextPicture;
                obj->vars.storyPicture.pictureRsc = obj->vars.storyPicture.nextPictureRsc;
            }
            break;
        case 10:
            Fade_Start(1, 2);
            state = 11;
            break;
        case 11:
            if (gFadeState == 7) {
                gDialogPaused = 1;
                narrator->alpha = 0;
                gDialogVars.storyCommand = 4;
                state = 12;
            }
            break;
        case 100:
            if (gFadeState == 7) {
                state = 1;
                gDialogPaused = 0;
                gFadeState = 0;
                obj->draw = StoryPicture_Draw;
            }
            break;
        case 12:
            break;
    }
    obj->vars.storyPicture.state = state;
}

/* Draws the story picture `pictureRsc` (number `picture`) under the frame picture, cross-fading
 * to the next one (`nextPictureRsc`, number `nextPicture`) while `crossFade` > 0, then the credits
 * lines over it. Pictures past the table (>= 41) are drawn full screen with TLUT `fullTlutRsc`. */
void StoryPicture_Draw(Object *obj) {
    u8 color[4] = { 0, 0, 0, 0 };
    s32 height;

    color[0] = color[1] = color[2] = color[3] = 255;
    height = 120;
    if (obj->vars.storyPicture.picture < 41) {
        DrawImageCI8(rsc_get_data(obj->vars.storyPicture.frameRsc), rsc_get_data(obj->vars.storyPicture.frameTlutRsc), 0, 120, 1, 121, 120,
                     328, 240, color);
        if (obj->vars.storyPicture.picture == 0) {
            height = 240;
        }
        DrawImageCI8(rsc_get_data(obj->vars.storyPicture.pictureRsc), rsc_get_data(obj->vars.storyPicture.frameTlutRsc), 0, 0, 1, 0, 0, 328,
                     height, color);
    } else {
        DrawImageCI8(rsc_get_data(obj->vars.storyPicture.pictureRsc), rsc_get_data(obj->vars.storyPicture.fullTlutRsc), 0, 0, 1, 0, 0, 328, 240,
                     color);
    }
    if (obj->vars.storyPicture.crossFade > 0) {
        color[0] = color[1] = color[2] = color[3] = obj->vars.storyPicture.crossFade;
        if (obj->vars.storyPicture.nextPicture < 41) {
            if (obj->vars.storyPicture.picture == 0) {
                DrawImageCI8(rsc_get_data(obj->vars.storyPicture.frameRsc), rsc_get_data(obj->vars.storyPicture.frameTlutRsc), 0, 120, 1, 121,
                             120, 328, 240, color);
            }
            DrawImageCI8(rsc_get_data(obj->vars.storyPicture.nextPictureRsc), rsc_get_data(obj->vars.storyPicture.frameTlutRsc), 0, 0, 1, 0, 0, 328,
                         120, color);
        } else {
            DrawImageCI8(rsc_get_data(obj->vars.storyPicture.nextPictureRsc), rsc_get_data(obj->vars.storyPicture.fullTlutRsc), 0, 0, 1, 0, 0, 328,
                         240, color);
        }
    }
    if (gCreditsStrings != NULL && color[3] > 50) {
        Credits_Draw(gCreditsLineCount, color);
    }
}

/* Draws the `count` credits lines of gCreditsLines centered, 10 pixels apart around y = 168, first
 * as a dark shadow one pixel down-right, then in white; alpha from color[3]. */
void Credits_Draw(s32 count, u8 *color) {
    s32 y;
    s32 i;
    s32 x;

    i = 168;
    y = i - count * 5;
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

/* Runs story command `cmd` (from dialog variable 45, which it clears): 1 fades out; 2 starts
 * story sequence dialog variable 43 once black; 3 ends the story pictures; 4 changes to the
 * area in dialog variable 43; 5 loads the credits strings (529 + language); 6 takes the next
 * credits group (its first string starts with the line count); 7 clears the credits. */
void Story_Command(s32 cmd) {
    char *s;
    s32 i;

    gDialogVars.storyCommand = 0;
    switch (cmd) {
        case 1:
            gFadeState = 0;
            Fade_Start(1, 2);
            Player_TakeControl(gPlayer);
            gDialogVars.storyCommand = 2;
            break;
        case 2:
            if (gFadeState == 7) {
                StoryPicture_Init(gDialogVars.storyArg);
                sCurrentStory = gDialogVars.storyArg;
                gDialogVars.storyArg = -1;
            } else {
                gDialogVars.storyCommand = 2;
            }
            break;
        case 3:
            gStoryPictureObj->vars.storyPicture.state = 10;
            break;
        case 4:
            Area_Load(gDialogVars.storyArg);
            break;
        case 5:
            gCreditsStringsId = Resource_Load(STRINGS_CREDITS + gLanguage);
            gCreditsStrings = rsc_get_data(gCreditsStringsId);
            gDialogVars.storyCommand = 6;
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

/* Removes the switch objects of gSwitchObjects whose bits (`varMask`) are set in the area's dialog
 * variable (56 in labrinth, 62 in rdthrace, 81 in gigamaze), leaving their
 * pressed model (MSLOT_SWITCH_PRESSED0 or MSLOT_SWITCH_PRESSED1 by `pressedModel`) in place. */
void SwitchObj_RemovePressed(void) {
    s32 var;
    s32 i;
    Object *obj;

    if (gSwitchObjectCount != 0) {
        switch (gCurrentArea) {
            case AREA_LABRINTH:
                var = 56;
                break;
            case AREA_RDTHRACE:
                var = 62;
                break;
            case AREA_GIGAMAZE:
                var = 81;
                break;
            default:
                return;
        }
    }
    for (i = 0; i < gSwitchObjectCount; i++) {
        obj = gSwitchObjects[i];
        if (obj != NULL && (DIALOG_VARS[var] & obj->vars.switchObj.varMask)) {
            gSwitchObjects[i] = NULL;
            switch (obj->vars.switchObj.pressedModel) {
                case 0:
                    Obj_ReplaceModel(obj, MSLOT_SWITCH_PRESSED0);
                    break;
                case 1:
                    Obj_ReplaceModel(obj, MSLOT_SWITCH_PRESSED1);
                    break;
            }
            obj->destroy(obj);
        }
    }
}

/* Replaces `obj` by a copy drawing model slot `slot` (same properties and rotation); `obj`
 * stops drawing but keeps updating. */
void Obj_ReplaceModel(Object *obj, s32 slot) {
    Object *copy = Obj_CreateModel(slot);

    Obj_CopyProps(copy, obj);
    copy->rotX = obj->rotX;
    copy->rotZ = obj->rotZ;
    copy->rotY = obj->rotY;
    obj->draw = Obj_NoOp;
}
