#include "common.h"
#include "ultra64.h"

#define INV_SLOTS 12 /* 4 columns x 3 rows */

static s32 sPauseSavedFov; /* field of view of the game, restored when the pause screens close */
static s32 sPauseDrawBlack; /* draw black behind the pause screen (set when switching screens) */
static s32 sPauseFadeStep; /* fade step of the pause screen */
static s32 sInventoryPage[INV_SLOTS]; /* item in each inventory slot, -1 = empty */
s32 gPauseScreen; /* pause screen shown: 0 none, 1-4 debug menus, 5 inventory, 6 map, 7 Vital Statistics */
void *gPauseHeapReserve; /* buffer freed while a pause screen is shown (malloc'd again on leaving) */

#include "src/game/core/audio.h"
#include "src/game/core/cont.h"
#include "src/game/ui/dialog.h"
#include "src/game/core/heap.h"
#include "src/game/core/main.h"
#include "src/game/world/object.h"
#include "src/game/core/resource.h"
#include "src/game/core/rsc.h"
#include "src/game/core/rumble.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/world/motion.h"
#include "src/game/player/iolaus.h"
#include "src/game/player/hercules.h"
#include "src/game/player/serena.h"
#include "src/game/ui/pause.h"
#include "types/pause.h"

/* Values of gPauseScreen (1-4: debug menus) */
#define PAUSE_NONE 0
#define PAUSE_INVENTORY 5
#define PAUSE_MAP 6
#define PAUSE_STATS 7

/* Values of `next`: the screen to switch to once faded out (0-1: none) */
#define NEXT_RESUME 2
#define NEXT_STATS 3
#define NEXT_INVENTORY 4
#define NEXT_MAP 5

extern s32 gLanguage; /* language */

/* PAUSED */
static PauseMenu gPauseMenu = {
    6,
    "PAUSED",
    {
        { "Level Select 1", 0, Pause_LevelSelect1 },
        { "Level Select 2", 0, Pause_LevelSelect2 },
        { "Level Select 3", 0, Pause_LevelSelect3 },
        { "Inventory", 0, Pause_OpenInventory },
        { "Map", 0, Pause_OpenMap },
        { "Vital Statistics", 0, Pause_OpenStats },
    },
};
/* LEVEL SELECT 1 */
static PauseMenu gLevelSelect1 = {
    17,
    "LEVEL SELECT 1",
    {
        { "Farm", 0, LevelSelect_Go },
        { "Forest Path", 1, LevelSelect_Go },
        { "Traycus", 2, LevelSelect_Go },
        { "Ruins Path", 3, LevelSelect_Go },
        { "Nespa", 4, LevelSelect_Go },
        { "Road To Thrace", 6, LevelSelect_Go },
        { "Thrace", 7, LevelSelect_Go },
        { "Snowy Mountain Pass", 8, LevelSelect_Go },
        { "Alpsius", 9, LevelSelect_Go },
        { "Seaside Path", 11, LevelSelect_Go },
        { "San Tomanicus", 12, LevelSelect_Go },
        { "Mount Olympus", 18, LevelSelect_Go },
        { "Labyrinth", 19, LevelSelect_Go },
        { "Mnemosyne's Lair", 20, LevelSelect_Go },
        { "Hephaestus' Forge", 21, LevelSelect_Go },
        { "Gigantus' Lair", 22, LevelSelect_Go },
        { "Asterius' Lair", 23, LevelSelect_Go },
    },
};
/* LEVEL SELECT 2 */
static PauseMenu gLevelSelect2 = {
    13,
    "LEVEL SELECT 2",
    {
        { "Ares' Lair", 45, LevelSelect_Go },
        { "Cave", 46, LevelSelect_Go },
        { "Cyclops Lair", 47, LevelSelect_Go },
        { "Garden of Shrines", 50, LevelSelect_Go },
        { "Braxis' Lair", 51, LevelSelect_Go },
        { "Asterius' Maze", 52, LevelSelect_Go },
        { "Gigantus' Maze", 53, LevelSelect_Go },
        { "Gryphus' Lair", 54, LevelSelect_Go },
        { "Room 21", 55, LevelSelect_Go },
        { "Room 22", 56, LevelSelect_Go },
        { "Room 23", 57, LevelSelect_Go },
        { "Room 24", 58, LevelSelect_Go },
        { "Room 25", 59, LevelSelect_Go },
    },
};
/* LEVEL SELECT 3 */
static PauseMenu gLevelSelect3 = {
    20,
    "LEVEL SELECT 3",
    {
        { "Room 1", 24, LevelSelect_Go },
        { "Room 2", 25, LevelSelect_Go },
        { "Room 3", 26, LevelSelect_Go },
        { "Room 4", 27, LevelSelect_Go },
        { "Room 5", 28, LevelSelect_Go },
        { "Room 6", 29, LevelSelect_Go },
        { "Room 7", 30, LevelSelect_Go },
        { "Room 8", 31, LevelSelect_Go },
        { "Room 9", 32, LevelSelect_Go },
        { "Room 10", 33, LevelSelect_Go },
        { "Room 11", 34, LevelSelect_Go },
        { "Room 12", 35, LevelSelect_Go },
        { "Room 13", 36, LevelSelect_Go },
        { "Room 14", 37, LevelSelect_Go },
        { "Room 15", 38, LevelSelect_Go },
        { "Room 16", 39, LevelSelect_Go },
        { "Room 17", 40, LevelSelect_Go },
        { "Room 18", 41, LevelSelect_Go },
        { "Room 19", 42, LevelSelect_Go },
        { "Room 20", 43, LevelSelect_Go },
    },
};

/* Per-frame function (update) of the pause object: opens the pause screens on START and handles
 * their input. */
void Pause_Update(Object *obj) {
    PauseMenu *menu;
    s32 ok;
    s32 moved;

    switch (gPauseScreen) {
        case PAUSE_NONE:
#if defined(VERSION_P2000)
            if (gGameOver == 0 && gDemoPlaying == 0 && gDialogActive == 0 &&
                (((gContPressed[CONTROLLER_1] & L_TRIG) && gCurrentArea == AREA_TITLELEV) ||
                 ((gContPressed[CONTROLLER_1] & START_BUTTON) && gCurrentArea != AREA_TITLELEV))) {
#else
            if (gGameOver == 0 && gDemoPlaying == 0 && gDialogActive == 0 && (gContPressed[CONTROLLER_1] & START_BUTTON) &&
                gCurrentArea != AREA_TITLELEV) {
#endif
                ok = TRUE;
#if defined(VERSION_P2000)
                /* AREA_TITLELEV: opened with L, whatever the player is doing */
                if (gCurrentArea != AREA_TITLELEV)
#endif
                switch (gPlayer->vid) {
                    case MSLOT_HERCULES_1:
                    case MSLOT_HERCULES_2:
                        if (gPlayer->update != Hercules_Update) {
                            ok = FALSE;
                        }
                        break;
                    case MSLOT_IOLAUS_1:
                    case MSLOT_IOLAUS_2:
                        if (gPlayer->update != Iolaus_Update) {
                            ok = FALSE;
                        }
                        break;
                    case MSLOT_SERENA:
                        if (gPlayer->update != Serena_Update) {
                            ok = FALSE;
                        }
                        break;
                }
                if (ok) {
                    Rumble_SendCmd(5, 0);
#if defined(VERSION_P2000)
                    obj->priority = 13;
                    gPauseScreen = 1;
                    obj->vars.pause.menu = &gPauseMenu;
                    obj->vars.pause.menuSel = 0;
                    obj->draw = PauseMenu_Draw;
#else
                    Rumble_StopNow(CONTROLLER_1);
                    obj->vars.pause.menuSel = 0;
                    sPauseDrawBlack = 0;
                    Pause_OpenStats(obj);
#endif
                    Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                    Audio_SendCmd(AUDIO_CMD_NOP_21, 0);
                    sPauseFadeStep = 256;
                }
            }
            break;
        case PAUSE_INVENTORY:
            if (gContPressed[CONTROLLER_1] & START_BUTTON) {
                sPauseDrawBlack = 0;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_RESUME;
                sPauseFadeStep = 256;
            } else if (gContPressed[CONTROLLER_1] & R_TRIG) {
                sPauseDrawBlack = 1;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_MAP;
                sPauseFadeStep = 32;
            } else if (gContPressed[CONTROLLER_1] & Z_TRIG) {
                sPauseDrawBlack = 1;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_STATS;
                sPauseFadeStep = 32;
            } else if (Obj_TickTimer(obj)) {
                obj->timer = 0;
                if ((gContPressed[CONTROLLER_1] & L_CBUTTONS) || gContStickX[CONTROLLER_1] < -30 || (gContPressed[CONTROLLER_1] & L_JPAD)) {
                    moved = TRUE;
                    if (--obj->vars.pause.invSel < 0) {
                        if (obj->vars.pause.invRow != 0) {
                            obj->vars.pause.invRow--;
                            Inventory_FillPage(obj);
                            obj->vars.pause.invSel = 3;
                        } else {
                            moved = FALSE;
                            obj->vars.pause.invSel = 0;
                        }
                    }
                    if (moved) {
                        Audio_PlaySfxAt(SFX0_UNK_96, 0, 0.0f, NULL, 0);
                    }
                    obj->timer = 18;
                } else if ((gContPressed[CONTROLLER_1] & R_CBUTTONS) || gContStickX[CONTROLLER_1] > 30 || (gContPressed[CONTROLLER_1] & R_JPAD)) {
                    moved = TRUE;
                    if (++obj->vars.pause.invSel >= INV_SLOTS) {
                        if (obj->vars.pause.invCount > INV_SLOTS && obj->vars.pause.invRow * 4 + INV_SLOTS < obj->vars.pause.invCount) {
                            obj->vars.pause.invRow++;
                            Inventory_FillPage(obj);
                            obj->vars.pause.invSel = 8;
                        } else {
                            obj->vars.pause.invSel = 11;
                            moved = FALSE;
                        }
                    }
                    if (moved) {
                        Audio_PlaySfxAt(SFX0_UNK_96, 0, 0.0f, NULL, 0);
                    }
                    obj->timer = 18;
                } else if ((gContPressed[CONTROLLER_1] & U_CBUTTONS) || gContStickY[CONTROLLER_1] > 30 || (gContPressed[CONTROLLER_1] & U_JPAD)) {
                    moved = TRUE;
                    obj->vars.pause.invSel -= 4;
                    if (obj->vars.pause.invSel < 0) {
                        if (obj->vars.pause.invRow != 0) {
                            obj->vars.pause.invRow--;
                            Inventory_FillPage(obj);
                        } else {
                            moved = FALSE;
                        }
                        obj->vars.pause.invSel += 4;
                    }
                    if (moved) {
                        Audio_PlaySfxAt(SFX0_UNK_96, 0, 0.0f, NULL, 0);
                    }
                    obj->timer = 18;
                } else if ((gContPressed[CONTROLLER_1] & D_CBUTTONS) || gContStickY[CONTROLLER_1] < -30 || (gContPressed[CONTROLLER_1] & D_JPAD)) {
                    obj->vars.pause.invSel += 4;
                    moved = TRUE;
                    if (obj->vars.pause.invSel >= INV_SLOTS) {
                        if (obj->vars.pause.invCount > INV_SLOTS && obj->vars.pause.invRow * 4 + INV_SLOTS < obj->vars.pause.invCount) {
                            obj->vars.pause.invRow++;
                            Inventory_FillPage(obj);
                        } else {
                            moved = FALSE;
                        }
                        obj->vars.pause.invSel -= 4;
                    }
                    if (moved) {
                        Audio_PlaySfxAt(SFX0_UNK_96, 0, 0.0f, NULL, 0);
                    }
                    obj->timer = 18;
                } else if (gContPressed[CONTROLLER_1] & A_BUTTON) {
                    if (sInventoryPage[obj->vars.pause.invSel] != -1) {
                        gIconTable[ICON_HUD_ITEM] = 0;
                        gDialogVars.currentItem = sInventoryPage[obj->vars.pause.invSel];
                        Audio_PlaySfxAt(SFX0_UNK_134, 0, 0.0f, NULL, 0);
                    } else {
                        Audio_PlaySfxAt(SFX0_UNK_136, 0, 0.0f, NULL, 0);
                    }
                }
            }
            break;
        case PAUSE_MAP:
            if (gContPressed[CONTROLLER_1] & START_BUTTON) {
                sPauseDrawBlack = 0;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_RESUME;
                sPauseFadeStep = 256;
            } else if (gContPressed[CONTROLLER_1] & R_TRIG) {
                sPauseDrawBlack = 1;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_STATS;
                sPauseFadeStep = 32;
            } else if (gContPressed[CONTROLLER_1] & Z_TRIG) {
                sPauseDrawBlack = 1;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_INVENTORY;
                sPauseFadeStep = 32;
            }
            break;
        case PAUSE_STATS:
            if (gContPressed[CONTROLLER_1] & START_BUTTON) {
                sPauseDrawBlack = 0;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_RESUME;
                sPauseFadeStep = 256;
            } else if (gContPressed[CONTROLLER_1] & R_TRIG) {
                sPauseDrawBlack = 1;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_INVENTORY;
                sPauseFadeStep = 32;
            } else if (gContPressed[CONTROLLER_1] & Z_TRIG) {
                sPauseDrawBlack = 1;
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_MAP;
                sPauseFadeStep = 32;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        default:
            menu = obj->vars.pause.menu;
            if (gContPressed[CONTROLLER_1] & START_BUTTON) {
                obj->priority = -1;
                obj->draw = Obj_NoOp;
                gPauseScreen = PAUSE_NONE;
                sPauseFadeStep = 256;
            } else if (gContPressed[CONTROLLER_1] & A_BUTTON) {
                Audio_PlaySfxAt(SFX0_UNK_94, 0, 0.0f, NULL, 0);
                menu->items[obj->vars.pause.menuSel].func(obj);
            } else if (Obj_TickTimer(obj)) {
                obj->timer = 0;
                if ((gContPressed[CONTROLLER_1] & D_CBUTTONS) || gContStickY[CONTROLLER_1] < -30 || (gContPressed[CONTROLLER_1] & D_JPAD)) {
                    obj->timer = 18;
                    obj->vars.pause.menuSel++;
                } else if ((gContPressed[CONTROLLER_1] & U_CBUTTONS) || gContStickY[CONTROLLER_1] > 30 || (gContPressed[CONTROLLER_1] & U_JPAD)) {
                    obj->timer = 18;
                    obj->vars.pause.menuSel--;
                }
            }
            if (obj->vars.pause.menuSel < 0) {
                obj->vars.pause.menuSel = menu->count - 1;
            }
            if (obj->vars.pause.menuSel > menu->count - 1) {
                obj->vars.pause.menuSel = 0;
            }
            break;
    }
}

/* Leaves the pause screens: reloads the common resources, allocates gPauseHeapReserve again and restores
 * the field of view. */
void Pause_Close(Object *obj) {
    Hud_LoadPictures();
#if defined(VERSION_PAL)
    gPauseHeapReserve = malloc(0x208B0);
#else
    gPauseHeapReserve = malloc(0x1D9C0);
#endif
    obj->draw = Obj_NoOp;
    gPauseScreen = PAUSE_NONE;
    obj->priority = -1;
    gCameraFov = sPauseSavedFov;
    gIconTable[ICON_HUD_ITEM] = 0;
    Audio_SendCmd(AUDIO_CMD_NOP_22, 0);
}

/* Opens the map screen. */
void Pause_OpenMap(Object *obj) {
#if defined(VERSION_PAL)
    s32 title;
    s32 tlut;
#endif

    Resource_FreeTag(3);
    DelayLoop();
    free(gPauseHeapReserve);
    sPauseSavedFov = gCameraFov;
    gCameraFov = 45.0f;
    SetAllocTag(3);
    gIconTable[ICON_TAB_R] = Resource_Load(CI8_UNK_1540);
    gIconTable[ICON_TAB_R + 1] = Resource_Load(TLUT_UNK_1539);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_TAB_R + 1]), 0xFF);
    gIconTable[ICON_TAB_Z] = Resource_Load(CI8_UNK_1542);
    gIconTable[ICON_TAB_Z + 1] = Resource_Load(TLUT_UNK_1541);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_TAB_Z + 1]), 0xFF);
    gIconTable[ICON_MAP_BG] = Resource_Load(CI8_UNK_1500);
    gIconTable[ICON_MAP_BG + 1] = Resource_Load(TLUT_UNK_1499);
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_MAP_BG + 1]));
#if defined(VERSION_PAL)
    switch (gLanguage) {
        case 0:
            title = 0;
            break;
        case 1:
            title = CI8_UNK_1502;
            tlut = TLUT_UNK_1501;
            break;
        case 2:
            title = CI8_UNK_1504;
            tlut = TLUT_UNK_1503;
            break;
        case 3:
            title = CI8_UNK_1506;
            tlut = TLUT_UNK_1505;
            break;
        case 4:
            title = CI8_UNK_1508;
            tlut = TLUT_UNK_1507;
            break;
        case 5:
        default:
            title = CI8_UNK_1510;
            tlut = TLUT_UNK_1509;
            break;
    }
    if (title != 0) {
        gIconTable[ICON_PAUSE_TITLE] = Resource_Load(title);
        gIconTable[ICON_PAUSE_TITLE + 1] = Resource_Load(tlut);
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_PAUSE_TITLE + 1]));
    }
#endif
    switch (gPlayer->vid) {
        case MSLOT_HERCULES_1:
        case MSLOT_HERCULES_2:
            gIconTable[ICON_MAP_MARKER] = Resource_Load(IMAGE_UNK_1180);
            break;
        case MSLOT_IOLAUS_1:
        case MSLOT_IOLAUS_2:
            gIconTable[ICON_MAP_MARKER] = Resource_Load(IMAGE_UNK_1448);
            break;
        case MSLOT_SERENA:
            gIconTable[ICON_MAP_MARKER] = Resource_Load(IMAGE_UNK_1208);
            break;
    }
    SetAllocTag(1);
    gPauseScreen = PAUSE_MAP;
    obj->priority = 13;
    obj->draw = Pause_DrawMap;
    obj->vars.pause.invSel = -1;
    obj->vars.pause.next = 1;
    obj->alpha = 0;
}

/* Fills sInventoryPage with the owned items of inventory page `invRow` (rows of 4). */
void Inventory_FillPage(Object *obj) {
    s32 i;
    s32 owned;
    s32 slot;

    for (i = 0; i < INV_SLOTS; i++) {
        sInventoryPage[i] = -1;
    }
    owned = 0;
    slot = 0;
    for (i = 0; i < ITEM_COUNT; i++) {
        if (gItems[i].inInventory != 0 && gItems[i].count > 0) {
            owned++;
            if (obj->vars.pause.invRow * 4 < owned) {
                sInventoryPage[slot] = i;
                slot++;
                if (slot >= INV_SLOTS) {
                    break;
                }
            }
        }
    }
}

/* Opens the inventory screen. */
void Pause_OpenInventory(Object *obj) {
    s32 item;
#if defined(VERSION_PAL)
    s32 title;
    s32 tlut;
#endif

    Resource_FreeTag(3);
    DelayLoop();
    free(gPauseHeapReserve);
    sPauseSavedFov = gCameraFov;
    gCameraFov = 45.0f;
    SetAllocTag(3);
    gIconTable[ICON_TAB_R] = Resource_Load(CI8_UNK_1540);
    gIconTable[ICON_TAB_R + 1] = Resource_Load(TLUT_UNK_1539);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_TAB_R + 1]), 0xFF);
    gIconTable[ICON_TAB_Z] = Resource_Load(CI8_UNK_1542);
    gIconTable[ICON_TAB_Z + 1] = Resource_Load(TLUT_UNK_1541);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_TAB_Z + 1]), 0xFF);
    gIconTable[ICON_INV_BG] = Resource_Load(CI8_UNK_1385);
    gIconTable[ICON_INV_BG + 1] = Resource_Load(TLUT_UNK_1384);
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_INV_BG + 1]));
#if defined(VERSION_PAL)
    switch (gLanguage) {
        case 0:
            title = 0;
            break;
        case 1:
            title = CI8_UNK_1298;
            tlut = TLUT_UNK_1297;
            break;
        case 2:
            title = CI8_UNK_1300;
            tlut = TLUT_UNK_1299;
            break;
        case 3:
        case 5:
            title = CI8_UNK_1302;
            tlut = TLUT_UNK_1301;
            break;
        case 4:
        default:
            title = CI8_UNK_1304;
            tlut = TLUT_UNK_1303;
            break;
    }
    if (title != 0) {
        gIconTable[ICON_PAUSE_TITLE] = Resource_Load(title);
        gIconTable[ICON_PAUSE_TITLE + 1] = Resource_Load(tlut);
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_PAUSE_TITLE + 1]));
    }
#endif
    obj->vars.pause.invCount = 0;
    for (item = 0; item < ITEM_COUNT; item++) {
        if (gItems[item].inInventory != 0) {
            if (gItems[item].count > 0) {
                obj->vars.pause.invCount++;
            }
            Item_LoadIcon(gItems[item].icon, item);
        }
    }
    gIconTable[ICON_ARROW_UP] = Resource_Load(CI8_UNK_414);
    gIconTable[ICON_ARROW_DOWN] = Resource_Load(CI8_UNK_413);
    gIconTable[ICON_ARROW_TLUT] = Resource_Load(TLUT_UNK_412);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_ARROW_TLUT]), 0);
    SetAllocTag(1);
    gPauseScreen = PAUSE_INVENTORY;
    obj->priority = 13;
    obj->draw = Pause_DrawInventory;
    obj->vars.pause.invSel = 0;
    obj->vars.pause.next = 1;
    obj->alpha = 0;
    obj->vars.pause.invRow = 0;
    Inventory_FillPage(obj);
}

/* Opens the Vital Statistics screen. */
void Pause_OpenStats(Object *obj) {
#if defined(VERSION_PAL)
    s32 title;
    s32 tlut;
#endif

    Resource_FreeTag(3);
    DelayLoop();
    free(gPauseHeapReserve);
    sPauseSavedFov = gCameraFov;
    gCameraFov = 45.0f;
    SetAllocTag(3);
    gIconTable[ICON_TAB_R] = Resource_Load(CI8_UNK_1540);
    gIconTable[ICON_TAB_R + 1] = Resource_Load(TLUT_UNK_1539);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_TAB_R + 1]), 0xFF);
    gIconTable[ICON_TAB_Z] = Resource_Load(CI8_UNK_1542);
    gIconTable[ICON_TAB_Z + 1] = Resource_Load(TLUT_UNK_1541);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_TAB_Z + 1]), 0xFF);
    gIconTable[ICON_STATS_BG] = Resource_Load(CI8_STATS_BG);
    gIconTable[ICON_STATS_BG + 1] = Resource_Load(TLUT_STATS_BG);
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_STATS_BG + 1]));
#if defined(VERSION_PAL)
    switch (gLanguage) {
        case 0:
            title = 0;
            break;
        case 1:
        case 2:
            title = CI8_UNK_1727;
            tlut = TLUT_UNK_1726;
            break;
        case 3:
            title = CI8_UNK_1729;
            tlut = TLUT_UNK_1728;
            break;
        case 4:
            title = CI8_UNK_1731;
            tlut = TLUT_UNK_1730;
            break;
        case 5:
        default:
            title = CI8_UNK_1733;
            tlut = TLUT_UNK_1732;
            break;
    }
    if (title != 0) {
        gIconTable[ICON_PAUSE_TITLE] = Resource_Load(title);
        gIconTable[ICON_PAUSE_TITLE + 1] = Resource_Load(tlut);
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_PAUSE_TITLE + 1]));
    }
#endif
    /* Icons (slots gItems[i].icon) of the medallions (items 12-17), rings (36-41) and hearts (9-11, 55) */
    gIconTable[ICON_UNK_45] = Resource_Load(CI8_UNK_1528);
    gIconTable[ICON_UNK_45 + 1] = Resource_Load(TLUT_UNK_1527);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_45 + 1]), 0);
    gIconTable[ICON_UNK_47] = Resource_Load(CI8_UNK_1536);
    gIconTable[ICON_UNK_47 + 1] = Resource_Load(TLUT_UNK_1535);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_47 + 1]), 0);
    gIconTable[ICON_UNK_49] = Resource_Load(CI8_UNK_1534);
    gIconTable[ICON_UNK_49 + 1] = Resource_Load(TLUT_UNK_1533);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_49 + 1]), 0);
    gIconTable[ICON_UNK_51] = Resource_Load(CI8_UNK_1530);
    gIconTable[ICON_UNK_51 + 1] = Resource_Load(TLUT_UNK_1529);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_51 + 1]), 0);
    gIconTable[ICON_UNK_53] = Resource_Load(CI8_UNK_1532);
    gIconTable[ICON_UNK_53 + 1] = Resource_Load(TLUT_UNK_1531);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_53 + 1]), 0);
    gIconTable[ICON_UNK_55] = Resource_Load(CI8_UNK_1538);
    gIconTable[ICON_UNK_55 + 1] = Resource_Load(TLUT_UNK_1537);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_55 + 1]), 0);
    gIconTable[ICON_UNK_57] = Resource_Load(CI8_UNK_1408);
    gIconTable[ICON_UNK_57 + 1] = Resource_Load(TLUT_UNK_1407);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_57 + 1]), 0);
    gIconTable[ICON_UNK_59] = Resource_Load(CI8_UNK_1416);
    gIconTable[ICON_UNK_59 + 1] = Resource_Load(TLUT_UNK_1415);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_59 + 1]), 0);
    gIconTable[ICON_UNK_61] = Resource_Load(CI8_UNK_1414);
    gIconTable[ICON_UNK_61 + 1] = Resource_Load(TLUT_UNK_1413);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_61 + 1]), 0);
    gIconTable[ICON_UNK_63] = Resource_Load(CI8_UNK_1410);
    gIconTable[ICON_UNK_63 + 1] = Resource_Load(TLUT_UNK_1409);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_63 + 1]), 0);
    gIconTable[ICON_UNK_65] = Resource_Load(CI8_UNK_1412);
    gIconTable[ICON_UNK_65 + 1] = Resource_Load(TLUT_UNK_1411);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_65 + 1]), 0);
    gIconTable[ICON_UNK_67] = Resource_Load(CI8_UNK_1418);
    gIconTable[ICON_UNK_67 + 1] = Resource_Load(TLUT_UNK_1417);
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_UNK_67 + 1]), 0);
    gIconTable[ICON_UNK_69] = Resource_Load(CI8_UNK_1346);
    gIconTable[ICON_UNK_69 + 1] = Resource_Load(TLUT_UNK_1345);
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_UNK_69 + 1]));
    gIconTable[ICON_UNK_71] = Resource_Load(CI8_UNK_1350);
    gIconTable[ICON_UNK_71 + 1] = Resource_Load(TLUT_UNK_1349);
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_UNK_71 + 1]));
    gIconTable[ICON_UNK_73] = Resource_Load(CI8_UNK_1348);
    gIconTable[ICON_UNK_73 + 1] = Resource_Load(TLUT_UNK_1347);
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_UNK_73 + 1]));
    gIconTable[ICON_ITEM_55] = Resource_Load(CI8_UNK_1352);
    gIconTable[ICON_ITEM_55 + 1] = Resource_Load(TLUT_UNK_1351);
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[ICON_ITEM_55 + 1]));
    gIconTable[0] = Resource_Load(IMAGE_UNK_1174);
    switch (gPlayer->vid) {
        case MSLOT_HERCULES_1:
        case MSLOT_HERCULES_2:
            gIconTable[ICON_PORTRAIT] = Resource_Load(CI8_UNK_1177);
            gIconTable[ICON_PORTRAIT + 1] = Resource_Load(TLUT_UNK_1176);
            break;
        case MSLOT_IOLAUS_1:
        case MSLOT_IOLAUS_2:
            gIconTable[ICON_PORTRAIT] = Resource_Load(CI8_UNK_1450);
            gIconTable[ICON_PORTRAIT + 1] = Resource_Load(TLUT_UNK_1449);
            break;
        case MSLOT_SERENA:
            gIconTable[ICON_PORTRAIT] = Resource_Load(CI8_UNK_1206);
            gIconTable[ICON_PORTRAIT + 1] = Resource_Load(TLUT_UNK_1205);
            break;
    }
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON_PORTRAIT + 1]), 0xFF);
    SetAllocTag(1);
    gPauseScreen = PAUSE_STATS;
    obj->priority = 13;
    obj->draw = Pause_DrawStats;
    obj->vars.pause.invSel = -1;
    obj->vars.pause.next = 1;
    obj->alpha = 0;
}

/* Debug menu entry: goes to the area of the selected level-select entry. */
void LevelSelect_Go(Object *obj) {
    s32 area = obj->vars.pause.menu->items[obj->vars.pause.menuSel].arg;

    gLevelSelectWarp = 1;
    Area_SelectPlayerType(area, -1);
    Area_Enter(area, 1);
    obj->priority = -1;
    gLevelSelectWarp = 0;
    gPauseScreen = PAUSE_NONE;
    obj->draw = Obj_NoOp;
}

/* Debug menu entry "Level Select 1" */
void Pause_LevelSelect1(Object *obj) {
    obj->priority = 13;
    gPauseScreen = 2;
    obj->vars.pause.menu = &gLevelSelect1;
    obj->vars.pause.menuSel = 0;
    obj->draw = PauseMenu_Draw;
}

/* Debug menu entry "Level Select 2" */
void Pause_LevelSelect2(Object *obj) {
    obj->priority = 13;
    gPauseScreen = 3;
    obj->vars.pause.menu = &gLevelSelect2;
    obj->vars.pause.menuSel = 0;
    obj->draw = PauseMenu_Draw;
}

/* Debug menu entry "Level Select 3" */
void Pause_LevelSelect3(Object *obj) {
    obj->priority = 13;
    gPauseScreen = 4;
    obj->vars.pause.menu = &gLevelSelect3;
    obj->vars.pause.menuSel = 0;
    obj->draw = PauseMenu_Draw;
}

/* Draws the debug menu `menu` with entry `menuSel` highlighted. */
void PauseMenu_Draw(Object *obj) {
    PauseMenu *menu = obj->vars.pause.menu;
    s32 i;

    Text_SetFont(0);
    Text_SetColor(0, 0, 0);
    Text_SetPos(161, 21);
    Text_PutsCentered(menu->title);
    Text_SetColor(255, 255, 255);
    Text_SetPos(160, 20);
    Text_PutsCentered(menu->title);
    for (i = 0; i < menu->count; i++) {
        Text_SetPos(161, 36 + i * 10);
        Text_SetColor(0, 0, 0);
        Text_PutsCentered(menu->items[i].name);
        Text_SetPos(160, 35 + i * 10);
        if (i == obj->vars.pause.menuSel) {
            Text_SetColor(0xFF, 0xFF, 0xFF);
        } else {
            Text_SetColor(0x77, 0x77, 0x77);
        }
        Text_PutsCentered(menu->items[i].name);
    }
}

/* Frees the resources of the Vital Statistics screen. */
void Pause_FreeStats(Object *obj) {
    Resource_FreeTag(3);
    DelayLoop();
}

/* Draws the icon of item (w x h, slot gItems[item].icon) at (x, y) when the player has it. */
#define DRAW_ITEM_ICON(item, x, y, w, h)                                                        \
    if (gItems[item].count > 0) {                                                               \
        DrawImageCI8(rsc_get_data(gIconTable[gItems[item].icon]),                               \
                     rsc_get_data(gIconTable[gItems[item].icon + 1]), x, y, 0, 0, 0, w, h, color); \
    }

/* Vital Statistics screen update: draws it while visible and fades to the next screen. */
void Pause_DrawStats(Object *obj) {
    char buf[16];
    u8 color[4];

    if (sPauseDrawBlack != 0) {
        color[3] = 0xFF;
        color[0] = color[2] = color[1] = 0;
        DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 4);
    }
    if (obj->alpha > 32) {
        color[0] = color[2] = color[1] = 0xFF;
        color[3] = obj->alpha;
        DrawImageCI8(rsc_get_data(gIconTable[ICON_STATS_BG]), rsc_get_data(gIconTable[ICON_STATS_BG + 1]), 0, 0, 1, 0, 0, 320, 240, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_PAUSE_TITLE]), rsc_get_data(gIconTable[ICON_PAUSE_TITLE + 1]), 95, 16, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld[CONTROLLER_1] & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_TAB_R]), rsc_get_data(gIconTable[ICON_TAB_R + 1]), 243, 7, 0, 0, 0, 64, 36, color);
        } else if (gContHeld[CONTROLLER_1] & Z_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_TAB_Z]), rsc_get_data(gIconTable[ICON_TAB_Z + 1]), 45, 7, 0, 0, 0, 64, 36, color);
        }
        DrawImageCI8(rsc_get_data(gIconTable[ICON_PORTRAIT]), rsc_get_data(gIconTable[ICON_PORTRAIT + 1]), 95, 55, 0, 0, 0, 128, 82, color);
        /* medallions */
        DRAW_ITEM_ICON(12, 213, 68, 32, 19);
        DRAW_ITEM_ICON(13, 235, 68, 32, 19);
        DRAW_ITEM_ICON(14, 248, 88, 32, 19);
        DRAW_ITEM_ICON(15, 235, 108, 32, 19);
        DRAW_ITEM_ICON(16, 213, 108, 32, 19);
        DRAW_ITEM_ICON(17, 200, 88, 32, 19);
        /* rings */
        DRAW_ITEM_ICON(36, 222, 154, 16, 16);
        DRAW_ITEM_ICON(37, 240, 159, 16, 16);
        DRAW_ITEM_ICON(38, 244, 177, 16, 16);
        DRAW_ITEM_ICON(39, 227, 180, 16, 16);
        DRAW_ITEM_ICON(40, 213, 167, 16, 16);
        DRAW_ITEM_ICON(41, 229, 167, 16, 16);
        /* hearts of the bosses */
        DRAW_ITEM_ICON(9, 45, 85, 32, 32);
        DRAW_ITEM_ICON(10, 45, 125, 32, 32);
        DRAW_ITEM_ICON(11, 45, 165, 32, 32);
        DRAW_ITEM_ICON(55, 45, 45, 32, 32);
        /* player health and its bar */
        Text_SetFont(1);
        sprintf(buf, "%d / %d", gPlayer->health, gPlayer->maxHealth);
        Text_SetColorRGBA(0, 0, 0, obj->alpha);
        Text_SetPos(141, 140);
        Text_PutsCentered(buf);
        Text_SetColorRGBA(196, 196, 0, obj->alpha);
        Text_SetPos(140, 139);
        Text_PutsCentered(buf);
        Hud_DrawHealthBar(96, 146, (f32)gPlayer->health / (f32)gPlayer->maxHealth, 0, obj->alpha);
        sprintf(buf, "%d", gItems[ITEM_DINARS].count);
        Text_SetColorRGBA(0, 0, 0, obj->alpha);
        Text_SetPos(172, 164);
        Text_PutsCentered(buf);
        Text_SetColorRGBA(255, 255, 255, obj->alpha);
        Text_SetPos(171, 163);
        Text_PutsCentered(buf);
    }
    switch (obj->vars.pause.next) {
        case 0:
        case 1:
        case NEXT_STATS:
            obj->alpha += sPauseFadeStep;
            if (obj->alpha >= 255) {
                obj->alpha = 255;
            }
            break;
        case NEXT_RESUME:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeStats(obj);
                Pause_Close(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
        case NEXT_INVENTORY:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeStats(obj);
                Pause_OpenInventory(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
        case NEXT_MAP:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeStats(obj);
                Pause_OpenMap(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
    }
}

/* Frees the resources of the map screen. */
void Pause_FreeMap(void) {
    Resource_FreeTag(3);
    DelayLoop();
}

/* Map screen update: draws the map with the player's marker and fades to the next screen. */
void Pause_DrawMap(Object *obj) {
    u8 color[4];
    s32 x;
    s32 y;

    if (sPauseDrawBlack != 0) {
        color[3] = 0xFF;
        color[0] = color[2] = color[1] = 0;
        DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 4);
    }
    color[0] = color[2] = color[1] = 0xFF;
    color[3] = obj->alpha;
    if (obj->alpha > 32) {
        DrawImageCI8(rsc_get_data(gIconTable[ICON_MAP_BG]), rsc_get_data(gIconTable[ICON_MAP_BG + 1]), 0, 0, 1, 0, 0, 328, 230, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_PAUSE_TITLE]), rsc_get_data(gIconTable[ICON_PAUSE_TITLE + 1]), 99, 206, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld[CONTROLLER_1] & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_TAB_R]), rsc_get_data(gIconTable[ICON_TAB_R + 1]), 240, 197, 0, 0, 0, 64, 36, color);
        } else if (gContHeld[CONTROLLER_1] & Z_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_TAB_Z]), rsc_get_data(gIconTable[ICON_TAB_Z + 1]), 54, 197, 0, 0, 0, 64, 36, color);
        }
        switch (gCurrentArea) {
            case AREA_FARM:
            case AREA_ROOM25:
                x = 90;
                y = 155;
                break;
            case AREA_FOREST:
            case AREA_CAVE:
                x = 130;
                y = 145;
                break;
            case AREA_TRAYCUS:
            case AREA_ROOM1:
            case AREA_ROOM2:
            case AREA_ROOM3:
            case AREA_ROOM4:
            case AREA_ROOM5:
            case AREA_ROOM6:
            case AREA_ROOM7:
            case AREA_ROOM15:
            case AREA_CYKELAIR:
                x = 175;
                y = 145;
                break;
            case AREA_RUINS:
                x = 130;
                y = 125;
                break;
            case AREA_NESPA:
            case AREA_ROOM8:
            case AREA_ROOM9:
            case AREA_ROOM10:
            case AREA_ROOM11:
            case AREA_ROOM12:
            case AREA_ROOM13:
            case AREA_ROOM14:
            case AREA_ROOM16:
                x = 105;
                y = 105;
                break;
            case AREA_RDTHRACE:
                x = 145;
                y = 110;
                break;
            case AREA_THRACE:
            case AREA_ROOM18:
            case AREA_GOS:
            case AREA_ROOM23:
                x = 170;
                y = 95;
                break;
            case AREA_SMPASS:
                x = 210;
                y = 85;
                break;
            case AREA_SEAPATH:
            case AREA_ROOM24:
                x = 175;
                y = 70;
                break;
            case AREA_PORTICUS:
            case AREA_ROOM17:
            case AREA_ROOM21:
                x = 155;
                y = 35;
                break;
            case AREA_LABRINTH:
            case AREA_GRYPLAIR:
                x = 195;
                y = 25;
                break;
            case AREA_OLYMPUS:
            case AREA_MNEMLAIR:
            case AREA_ARESLAIR:
            case AREA_BRAXLAIR:
            case AREA_ROOM22:
                x = 55;
                y = 25;
                break;
            case AREA_ALPSIUS:
            case AREA_FORGE:
            case AREA_ROOM19:
            case AREA_ROOM20:
                x = 260;
                y = 85;
                break;
            case AREA_GIGALAIR:
            case AREA_GIGAMAZE:
                x = 200;
                y = 120;
                break;
            case AREA_ASTRLAIR:
            case AREA_ASTRMAZE:
                x = 90;
                y = 95;
                break;
            default:
                x = 0;
                y = 0;
                break;
        }
        if (obj->alpha >= 255) {
            color[3] = MulCos(127, gTimeTicks * 0x300) - 128;
            DrawImage(rsc_get_data(gIconTable[ICON_MAP_MARKER]), x, y, 0, 0, 0, 0, color);
        }
    }
    switch (obj->vars.pause.next) {
        case 0:
        case 1:
        case NEXT_MAP:
            obj->alpha += sPauseFadeStep;
            if (obj->alpha >= 255) {
                obj->alpha = 255;
            }
            break;
        case NEXT_RESUME:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeMap();
                Pause_Close(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
        case NEXT_INVENTORY:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeMap();
                Pause_OpenInventory(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
        case NEXT_STATS:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeMap();
                Pause_OpenStats(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
    }
}

/* Frees the resources of the inventory screen. */
void Pause_FreeInventory(Object *obj) {
    Resource_FreeTag(3);
    DelayLoop();
}

/* Screen position of inventory slot 0-11 (4 columns, 3 rows). */
void Inventory_SlotPos(s32 slot, s32 *x, s32 *y) {
    switch (slot) {
        case 0:
            *x = 84;
            *y = 64;
            break;
        case 1:
            *x = 124;
            *y = 64;
            break;
        case 2:
            *x = 164;
            *y = 65;
            break;
        case 3:
            *x = 204;
            *y = 65;
            break;
        case 4:
            *x = 84;
            *y = 104;
            break;
        case 5:
            *x = 124;
            *y = 104;
            break;
        case 6:
            *x = 164;
            *y = 105;
            break;
        case 7:
            *x = 204;
            *y = 105;
            break;
        case 8:
            *x = 84;
            *y = 144;
            break;
        case 9:
            *x = 124;
            *y = 144;
            break;
        case 10:
            *x = 164;
            *y = 145;
            break;
        case 11:
            *x = 204;
            *y = 145;
            break;
    }
}

/* Inventory screen update: draws the owned items of the page and fades to the next screen. */
void Pause_DrawInventory(Object *obj) {
    u8 color[4];
    char unused[32];
    s32 x;
    s32 y;
    s32 i;

    if (sPauseDrawBlack != 0) {
        color[3] = 0xFF;
        color[0] = color[2] = color[1] = 0;
        DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 4);
    }
    color[0] = color[2] = color[1] = 0xFF;
    color[3] = obj->alpha;
    if (obj->alpha > 32) {
        DrawImageCI8(rsc_get_data(gIconTable[ICON_INV_BG]), rsc_get_data(gIconTable[ICON_INV_BG + 1]), 0, 0, 1, 0, 0, 320, 240, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_PAUSE_TITLE]), rsc_get_data(gIconTable[ICON_PAUSE_TITLE + 1]), 95, 16, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld[CONTROLLER_1] & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_TAB_R]), rsc_get_data(gIconTable[ICON_TAB_R + 1]), 243, 7, 0, 0, 0, 64, 36, color);
        } else if (gContHeld[CONTROLLER_1] & Z_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_TAB_Z]), rsc_get_data(gIconTable[ICON_TAB_Z + 1]), 45, 7, 0, 0, 0, 64, 36, color);
        }
        if (obj->vars.pause.invRow != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_ARROW_UP]), rsc_get_data(gIconTable[ICON_ARROW_TLUT]), 152, 45, 0, 0, 0, 16, 16, color);
        }
        if (obj->vars.pause.invCount > INV_SLOTS && obj->vars.pause.invRow * 4 + INV_SLOTS < obj->vars.pause.invCount) {
            DrawImageCI8(rsc_get_data(gIconTable[ICON_ARROW_DOWN]), rsc_get_data(gIconTable[ICON_ARROW_TLUT]), 152, 180, 0, 0, 0, 16, 16, color);
        }
        for (i = 0; i < INV_SLOTS; i++) {
            if (sInventoryPage[i] != -1) {
                Inventory_SlotPos(i, &x, &y);
                DrawImageCI8(rsc_get_data(gIconTable[gItems[sInventoryPage[i]].icon]),
                             rsc_get_data(gIconTable[gItems[sInventoryPage[i]].icon + 1]), x, y, 0, 0, 0, 32, 32, color);
                if (i == obj->vars.pause.invSel) {
                    Text_SetFont(0);
                    Text_SetColorRGBA(0, 0, 0, obj->alpha);
                    Text_SetPos(161, 209);
                    Text_PutsCentered(gItems[sInventoryPage[obj->vars.pause.invSel]].name);
                    Text_SetColorRGBA(0, 255, 128, obj->alpha);
                    Text_SetPos(160, 208);
                    Text_PutsCentered(gItems[sInventoryPage[obj->vars.pause.invSel]].name);
                }
                if (gDialogVars.currentItem == sInventoryPage[i]) {
                    Inventory_DrawCurrentMark(x + 2, y + 2, obj->alpha);
                }
            }
        }
        Inventory_SlotPos(obj->vars.pause.invSel, &x, &y);
        Inventory_DrawCursor(x, y, obj->alpha);
    }
    switch (obj->vars.pause.next) {
        case 0:
        case 1:
        case NEXT_INVENTORY:
            obj->alpha += sPauseFadeStep;
            if (obj->alpha >= 255) {
                obj->alpha = 255;
            }
            break;
        case NEXT_RESUME:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeInventory(obj);
                Pause_Close(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
        case NEXT_MAP:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeInventory(obj);
                Pause_OpenMap(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
        case NEXT_STATS:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeInventory(obj);
                Pause_OpenStats(obj);
            } else {
                obj->alpha -= sPauseFadeStep;
            }
            break;
    }
}

/* Color component cycling with the frame counter; phase 0x4000 = a quarter turn. */
#define CYCLE(phase) ((isin((gFrameCount << 11) + (phase)) >> 8) - 0x80)

/* Draws the inventory cursor: a 3-pixel frame around the 32x32 slot at (x, y) in cycling colors. */
void Inventory_DrawCursor(s32 x, s32 y, s32 alpha) {
    s32 unused[2];
    u8 c0[4];
    u8 c1[4];

    c0[3] = alpha;
    c1[3] = alpha;
    c0[0] = CYCLE(0);
    c0[1] = CYCLE(0x4000);
    c0[2] = CYCLE(0x8000);
    c1[0] = CYCLE(0xC000);
    c1[1] = CYCLE(0);
    c1[2] = CYCLE(0x4000);
    DrawScreenGourQuad(x - 3, y - 3, x, y + 35, c0, c0, c1, c1, 0);
    c1[0] = CYCLE(0x4000);
    c1[1] = CYCLE(0x8000);
    c1[2] = CYCLE(0xC000);
    DrawScreenGourQuad(x, y - 3, x + 32, y, c0, c1, c1, c0, 0);
    c0[0] = CYCLE(0x8000);
    c0[1] = CYCLE(0xC000);
    c0[2] = CYCLE(0);
    DrawScreenGourQuad(x + 32, y - 3, x + 35, y + 35, c1, c1, c0, c0, 0);
    c1[0] = CYCLE(0xC000);
    c1[1] = CYCLE(0);
    c1[2] = CYCLE(0x4000);
    DrawScreenGourQuad(x, y + 32, x + 32, y + 35, c1, c0, c0, c1, 0);
}

/* Marks the current item: a 2-pixel white frame around the 28x28 area at (x, y). */
void Inventory_DrawCurrentMark(s32 x, s32 y, s32 alpha) {
    u8 color[4];

    color[3] = alpha;
    color[0] = color[1] = color[2] = 0xFF;
    DrawScreenGourQuad(x - 2, y - 2, x, y + 30, color, color, color, color, 0);
    DrawScreenGourQuad(x, y - 2, x + 28, y, color, color, color, color, 0);
    DrawScreenGourQuad(x + 28, y - 2, x + 30, y + 30, color, color, color, color, 0);
    DrawScreenGourQuad(x, y + 28, x + 28, y + 30, color, color, color, color, 0);
}
