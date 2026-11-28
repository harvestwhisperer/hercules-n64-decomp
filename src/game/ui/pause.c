#include "common.h"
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

/* Resource IDs: the PAL archive numbers them differently. */
#if defined(VERSION_PAL)
#define RES(us, pal) (pal)
#else
#define RES(us, pal) (us)
#endif

/* Background of the Vital Statistics screen (320x240 CI8) and its TLUT */
#if defined(VERSION_PAL)
#define RES_STATS_BG 0x84D
#define RES_STATS_TLUT 0x84C
#elif defined(VERSION_P1999)
#define RES_STATS_BG 0x86B
#define RES_STATS_TLUT 0x86A
#elif defined(VERSION_P2000)
#define RES_STATS_BG 0x86B
#define RES_STATS_TLUT 0x86A
#else
#define RES_STATS_BG 0x86D
#define RES_STATS_TLUT 0x86C
#endif

/* Slots of gIconTable (resource IDs: an image, then its TLUT). PAL inserts the title of the
 * pause screens at 78, which moves the later slots up by 2. */
#define SLOT_HUD_ITEM 13   /* icon of the current item, 0 = load it again */
#define SLOT_STATS_BG 41   /* Vital Statistics background */
#define SLOT_PORTRAIT 43   /* Vital Statistics portrait of the player */
#define SLOT_MAP_BG 75     /* map background */
#define SLOT_MAP_MARKER 77 /* map marker of the player (RGBA image) */
#if defined(VERSION_PAL)
#define SLOT_TITLE 78      /* title of the pause screens in the current language */
#define SLOT_TAB_R 80
#define SLOT_TAB_Z 82
#define SLOT_INV_BG 86
#define SLOT_ICON_ITEM55 150
#define SLOT_ARROW_UP 226
#define SLOT_ARROW_DOWN 227
#define SLOT_ARROW_TLUT 228
#else
#define SLOT_TAB_R 78      /* R tab (drawn while R is held) */
#define SLOT_TAB_Z 80      /* Z tab (drawn while Z is held) */
#define SLOT_INV_BG 84     /* inventory background */
#define SLOT_ICON_ITEM55 148
#define SLOT_ARROW_UP 224  /* inventory: more items above */
#define SLOT_ARROW_DOWN 225 /* inventory: more items below */
#define SLOT_ARROW_TLUT 226
#endif

/* Sound effects */
#define SFX_PAUSE 0x5E
#define SFX_MOVE 0x60
#define SFX_SELECT 0x86
#define SFX_REFUSE 0x88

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

#define ITEM_COUNT 91
#define INV_SLOTS 12 /* 4 columns x 3 rows */

extern s32 gPauseSavedFov;            /* field of view of the game, restored when the pause screens close */
extern s32 D_80152564;            /* draw black behind the pause screen (set when switching screens) */
extern s32 D_80152568;            /* fade step of the pause screen */
extern s32 gInventoryPage[INV_SLOTS]; /* item in each inventory slot, -1 = empty */

extern s32 gLanguage; /* language */

extern PauseMenu gPauseMenu; /* PAUSED */
extern PauseMenu gLevelSelect1; /* LEVEL SELECT 1 */
extern PauseMenu gLevelSelect2; /* LEVEL SELECT 2 */
extern PauseMenu gLevelSelect3; /* LEVEL SELECT 3 */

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
                (((gContPressed[0] & L_TRIG) && gCurrentArea == 0x2C) ||
                 ((gContPressed[0] & START_BUTTON) && gCurrentArea != 0x2C))) {
#else
            if (gGameOver == 0 && gDemoPlaying == 0 && gDialogActive == 0 && (gContPressed[0] & START_BUTTON) &&
                gCurrentArea != 0x2C) {
#endif
                ok = TRUE;
#if defined(VERSION_P2000)
                /* area 0x2C: opened with L, whatever the player is doing */
                if (gCurrentArea != 0x2C)
#endif
                switch (gPlayer->vid) {
                    case 1:
                    case 2:
                        if (gPlayer->update != Hercules_Update) {
                            ok = FALSE;
                        }
                        break;
                    case 3:
                    case 4:
                        if (gPlayer->update != Iolaus_Update) {
                            ok = FALSE;
                        }
                        break;
                    case 5:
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
                    Rumble_StopNow(0);
                    obj->vars.pause.menuSel = 0;
                    D_80152564 = 0;
                    Pause_OpenStats(obj);
#endif
                    Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                    Audio_SendCmd(0x15, 0);
                    D_80152568 = 0x100;
                }
            }
            break;
        case PAUSE_INVENTORY:
            if (gContPressed[0] & START_BUTTON) {
                D_80152564 = 0;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_RESUME;
                D_80152568 = 0x100;
            } else if (gContPressed[0] & R_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_MAP;
                D_80152568 = 0x20;
            } else if (gContPressed[0] & Z_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_STATS;
                D_80152568 = 0x20;
            } else if (Obj_TickTimer(obj)) {
                obj->timer = 0;
                if ((gContPressed[0] & L_CBUTTONS) || gContStickX[0] < -30 || (gContPressed[0] & L_JPAD)) {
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
                        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
                    }
                    obj->timer = 18;
                } else if ((gContPressed[0] & R_CBUTTONS) || gContStickX[0] > 30 || (gContPressed[0] & R_JPAD)) {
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
                        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
                    }
                    obj->timer = 18;
                } else if ((gContPressed[0] & U_CBUTTONS) || gContStickY[0] > 30 || (gContPressed[0] & U_JPAD)) {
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
                        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
                    }
                    obj->timer = 18;
                } else if ((gContPressed[0] & D_CBUTTONS) || gContStickY[0] < -30 || (gContPressed[0] & D_JPAD)) {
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
                        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
                    }
                    obj->timer = 18;
                } else if (gContPressed[0] & A_BUTTON) {
                    if (gInventoryPage[obj->vars.pause.invSel] != -1) {
                        gIconTable[SLOT_HUD_ITEM] = 0;
                        gDialogVars.currentItem = gInventoryPage[obj->vars.pause.invSel];
                        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
                    } else {
                        Audio_PlaySfxAt(SFX_REFUSE, 0, 0.0f, NULL, 0);
                    }
                }
            }
            break;
        case PAUSE_MAP:
            if (gContPressed[0] & START_BUTTON) {
                D_80152564 = 0;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_RESUME;
                D_80152568 = 0x100;
            } else if (gContPressed[0] & R_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_STATS;
                D_80152568 = 0x20;
            } else if (gContPressed[0] & Z_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_INVENTORY;
                D_80152568 = 0x20;
            }
            break;
        case PAUSE_STATS:
            if (gContPressed[0] & START_BUTTON) {
                D_80152564 = 0;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_RESUME;
                D_80152568 = 0x100;
            } else if (gContPressed[0] & R_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_INVENTORY;
                D_80152568 = 0x20;
            } else if (gContPressed[0] & Z_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->vars.pause.next = NEXT_MAP;
                D_80152568 = 0x20;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        default:
            menu = obj->vars.pause.menu;
            if (gContPressed[0] & START_BUTTON) {
                obj->priority = -1;
                obj->draw = Obj_NoOp;
                gPauseScreen = PAUSE_NONE;
                D_80152568 = 0x100;
            } else if (gContPressed[0] & A_BUTTON) {
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                menu->items[obj->vars.pause.menuSel].func(obj);
            } else if (Obj_TickTimer(obj)) {
                obj->timer = 0;
                if ((gContPressed[0] & D_CBUTTONS) || gContStickY[0] < -30 || (gContPressed[0] & D_JPAD)) {
                    obj->timer = 18;
                    obj->vars.pause.menuSel++;
                } else if ((gContPressed[0] & U_CBUTTONS) || gContStickY[0] > 30 || (gContPressed[0] & U_JPAD)) {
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
    gCameraFov = gPauseSavedFov;
    gIconTable[SLOT_HUD_ITEM] = 0;
    Audio_SendCmd(0x16, 0);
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
    gPauseSavedFov = gCameraFov;
    gCameraFov = 45.0f;
    SetAllocTag(3);
    gIconTable[SLOT_TAB_R] = Resource_Load(RES(0x604, 0x5E5));
    gIconTable[SLOT_TAB_R + 1] = Resource_Load(RES(0x603, 0x5E4));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 0xFF);
    gIconTable[SLOT_TAB_Z] = Resource_Load(RES(0x606, 0x5E7));
    gIconTable[SLOT_TAB_Z + 1] = Resource_Load(RES(0x605, 0x5E6));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_TAB_Z + 1]), 0xFF);
    gIconTable[SLOT_MAP_BG] = Resource_Load(RES(0x5DC, 0x5BD));
    gIconTable[SLOT_MAP_BG + 1] = Resource_Load(RES(0x5DB, 0x5BC));
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[SLOT_MAP_BG + 1]));
#if defined(VERSION_PAL)
    switch (gLanguage) {
        case 0:
            title = 0;
            break;
        case 1:
            title = 0x5BF;
            tlut = 0x5BE;
            break;
        case 2:
            title = 0x5C1;
            tlut = 0x5C0;
            break;
        case 3:
            title = 0x5C3;
            tlut = 0x5C2;
            break;
        case 4:
            title = 0x5C5;
            tlut = 0x5C4;
            break;
        case 5:
        default:
            title = 0x5C7;
            tlut = 0x5C6;
            break;
    }
    if (title != 0) {
        gIconTable[SLOT_TITLE] = Resource_Load(title);
        gIconTable[SLOT_TITLE + 1] = Resource_Load(tlut);
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[SLOT_TITLE + 1]));
    }
#endif
    switch (gPlayer->vid) {
        case 1:
        case 2:
            gIconTable[SLOT_MAP_MARKER] = Resource_Load(RES(0x49C, 0x47E));
            break;
        case 3:
        case 4:
            gIconTable[SLOT_MAP_MARKER] = Resource_Load(RES(0x5A8, 0x589));
            break;
        case 5:
            gIconTable[SLOT_MAP_MARKER] = Resource_Load(RES(0x4B8, 0x49A));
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

/* Fills gInventoryPage with the owned items of inventory page `invRow` (rows of 4). */
/* NON_MATCHING: the two constants before the first loop are scheduled in the other order. */
#ifdef NON_MATCHING
void Inventory_FillPage(Object *obj) {
    s32 i;
    s32 owned;
    s32 slot;

    for (i = INV_SLOTS - 1; i >= 0; i--) {
        gInventoryPage[i] = -1;
    }
    owned = 0;
    slot = 0;
    for (i = 0; i < ITEM_COUNT; i++) {
        if (gItems[i].inInventory != 0 && gItems[i].count > 0) {
            owned++;
            if (obj->vars.pause.invRow * 4 < owned) {
                gInventoryPage[slot] = i;
                slot++;
                if (slot >= INV_SLOTS) {
                    break;
                }
            }
        }
    }
}
#else
INCLUDE_ASM("src/game/ui/pause", Inventory_FillPage);
#endif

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
    gPauseSavedFov = gCameraFov;
    gCameraFov = 45.0f;
    SetAllocTag(3);
    gIconTable[SLOT_TAB_R] = Resource_Load(RES(0x604, 0x5E5));
    gIconTable[SLOT_TAB_R + 1] = Resource_Load(RES(0x603, 0x5E4));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 0xFF);
    gIconTable[SLOT_TAB_Z] = Resource_Load(RES(0x606, 0x5E7));
    gIconTable[SLOT_TAB_Z + 1] = Resource_Load(RES(0x605, 0x5E6));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_TAB_Z + 1]), 0xFF);
    gIconTable[SLOT_INV_BG] = Resource_Load(RES(0x569, 0x54A));
    gIconTable[SLOT_INV_BG + 1] = Resource_Load(RES(0x568, 0x549));
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[SLOT_INV_BG + 1]));
#if defined(VERSION_PAL)
    switch (gLanguage) {
        case 0:
            title = 0;
            break;
        case 1:
            title = 0x4F4;
            tlut = 0x4F3;
            break;
        case 2:
            title = 0x4F6;
            tlut = 0x4F5;
            break;
        case 3:
        case 5:
            title = 0x4F8;
            tlut = 0x4F7;
            break;
        case 4:
        default:
            title = 0x4FA;
            tlut = 0x4F9;
            break;
    }
    if (title != 0) {
        gIconTable[SLOT_TITLE] = Resource_Load(title);
        gIconTable[SLOT_TITLE + 1] = Resource_Load(tlut);
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[SLOT_TITLE + 1]));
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
    gIconTable[SLOT_ARROW_UP] = Resource_Load(RES(0x19E, 0x1A0));
    gIconTable[SLOT_ARROW_DOWN] = Resource_Load(RES(0x19D, 0x19F));
    gIconTable[SLOT_ARROW_TLUT] = Resource_Load(RES(0x19C, 0x19E));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_ARROW_TLUT]), 0);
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
    gPauseSavedFov = gCameraFov;
    gCameraFov = 45.0f;
    SetAllocTag(3);
    gIconTable[SLOT_TAB_R] = Resource_Load(RES(0x604, 0x5E5));
    gIconTable[SLOT_TAB_R + 1] = Resource_Load(RES(0x603, 0x5E4));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 0xFF);
    gIconTable[SLOT_TAB_Z] = Resource_Load(RES(0x606, 0x5E7));
    gIconTable[SLOT_TAB_Z + 1] = Resource_Load(RES(0x605, 0x5E6));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_TAB_Z + 1]), 0xFF);
    gIconTable[SLOT_STATS_BG] = Resource_Load(RES_STATS_BG);
    gIconTable[SLOT_STATS_BG + 1] = Resource_Load(RES_STATS_TLUT);
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[SLOT_STATS_BG + 1]));
#if defined(VERSION_PAL)
    switch (gLanguage) {
        case 0:
            title = 0;
            break;
        case 1:
        case 2:
            title = 0x6A0;
            tlut = 0x69F;
            break;
        case 3:
            title = 0x6A2;
            tlut = 0x6A1;
            break;
        case 4:
            title = 0x6A4;
            tlut = 0x6A3;
            break;
        case 5:
        default:
            title = 0x6A6;
            tlut = 0x6A5;
            break;
    }
    if (title != 0) {
        gIconTable[SLOT_TITLE] = Resource_Load(title);
        gIconTable[SLOT_TITLE + 1] = Resource_Load(tlut);
        Tlut_SetAlphaAll(rsc_get_data(gIconTable[SLOT_TITLE + 1]));
    }
#endif
    /* Icons (slots gItems[i].icon) of the medallions (items 12-17), rings (36-41) and hearts (9-11, 55) */
    gIconTable[45] = Resource_Load(RES(0x5F8, 0x5D9));
    gIconTable[46] = Resource_Load(RES(0x5F7, 0x5D8));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[46]), 0);
    gIconTable[47] = Resource_Load(RES(0x600, 0x5E1));
    gIconTable[48] = Resource_Load(RES(0x5FF, 0x5E0));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[48]), 0);
    gIconTable[49] = Resource_Load(RES(0x5FE, 0x5DF));
    gIconTable[50] = Resource_Load(RES(0x5FD, 0x5DE));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[50]), 0);
    gIconTable[51] = Resource_Load(RES(0x5FA, 0x5DB));
    gIconTable[52] = Resource_Load(RES(0x5F9, 0x5DA));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[52]), 0);
    gIconTable[53] = Resource_Load(RES(0x5FC, 0x5DD));
    gIconTable[54] = Resource_Load(RES(0x5FB, 0x5DC));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[54]), 0);
    gIconTable[55] = Resource_Load(RES(0x602, 0x5E3));
    gIconTable[56] = Resource_Load(RES(0x601, 0x5E2));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[56]), 0);
    gIconTable[57] = Resource_Load(RES(0x580, 0x561));
    gIconTable[58] = Resource_Load(RES(0x57F, 0x560));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[58]), 0);
    gIconTable[59] = Resource_Load(RES(0x588, 0x569));
    gIconTable[60] = Resource_Load(RES(0x587, 0x568));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[60]), 0);
    gIconTable[61] = Resource_Load(RES(0x586, 0x567));
    gIconTable[62] = Resource_Load(RES(0x585, 0x566));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[62]), 0);
    gIconTable[63] = Resource_Load(RES(0x582, 0x563));
    gIconTable[64] = Resource_Load(RES(0x581, 0x562));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[64]), 0);
    gIconTable[65] = Resource_Load(RES(0x584, 0x565));
    gIconTable[66] = Resource_Load(RES(0x583, 0x564));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[66]), 0);
    gIconTable[67] = Resource_Load(RES(0x58A, 0x56B));
    gIconTable[68] = Resource_Load(RES(0x589, 0x56A));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[68]), 0);
    gIconTable[69] = Resource_Load(RES(0x542, 0x523));
    gIconTable[70] = Resource_Load(RES(0x541, 0x522));
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[70]));
    gIconTable[71] = Resource_Load(RES(0x546, 0x527));
    gIconTable[72] = Resource_Load(RES(0x545, 0x526));
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[72]));
    gIconTable[73] = Resource_Load(RES(0x544, 0x525));
    gIconTable[74] = Resource_Load(RES(0x543, 0x524));
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[74]));
    gIconTable[SLOT_ICON_ITEM55] = Resource_Load(RES(0x548, 0x529));
    gIconTable[SLOT_ICON_ITEM55 + 1] = Resource_Load(RES(0x547, 0x528));
    Tlut_SetAlphaAll(rsc_get_data(gIconTable[SLOT_ICON_ITEM55 + 1]));
    gIconTable[0] = Resource_Load(RES(0x496, 0x478));
    switch (gPlayer->vid) {
        case 1:
        case 2:
            gIconTable[SLOT_PORTRAIT] = Resource_Load(RES(0x499, 0x47B));
            gIconTable[SLOT_PORTRAIT + 1] = Resource_Load(RES(0x498, 0x47A));
            break;
        case 3:
        case 4:
            gIconTable[SLOT_PORTRAIT] = Resource_Load(RES(0x5AA, 0x58B));
            gIconTable[SLOT_PORTRAIT + 1] = Resource_Load(RES(0x5A9, 0x58A));
            break;
        case 5:
            gIconTable[SLOT_PORTRAIT] = Resource_Load(RES(0x4B6, 0x498));
            gIconTable[SLOT_PORTRAIT + 1] = Resource_Load(RES(0x4B5, 0x497));
            break;
    }
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_PORTRAIT + 1]), 0xFF);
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

    D_800BDA30 = 1;
    Area_SelectPlayerType(area, -1);
    Area_Enter(area, 1);
    obj->priority = -1;
    D_800BDA30 = 0;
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

    if (D_80152564 != 0) {
        color[3] = 0xFF;
        color[0] = color[2] = color[1] = 0;
        DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 4);
    }
    if (obj->alpha > 32) {
        color[0] = color[2] = color[1] = 0xFF;
        color[3] = obj->alpha;
        DrawImageCI8(rsc_get_data(gIconTable[SLOT_STATS_BG]), rsc_get_data(gIconTable[SLOT_STATS_BG + 1]), 0, 0, 1, 0, 0, 320, 240, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TITLE]), rsc_get_data(gIconTable[SLOT_TITLE + 1]), 95, 16, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld[0] & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_R]), rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 243, 7, 0, 0, 0, 64, 36, color);
        } else if (gContHeld[0] & Z_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_Z]), rsc_get_data(gIconTable[SLOT_TAB_Z + 1]), 45, 7, 0, 0, 0, 64, 36, color);
        }
        DrawImageCI8(rsc_get_data(gIconTable[SLOT_PORTRAIT]), rsc_get_data(gIconTable[SLOT_PORTRAIT + 1]), 95, 55, 0, 0, 0, 128, 82, color);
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
        sprintf(buf, "%d", gItems[1].count);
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
            obj->alpha += D_80152568;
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
                obj->alpha -= D_80152568;
            }
            break;
        case NEXT_INVENTORY:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeStats(obj);
                Pause_OpenInventory(obj);
            } else {
                obj->alpha -= D_80152568;
            }
            break;
        case NEXT_MAP:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeStats(obj);
                Pause_OpenMap(obj);
            } else {
                obj->alpha -= D_80152568;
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

    if (D_80152564 != 0) {
        color[3] = 0xFF;
        color[0] = color[2] = color[1] = 0;
        DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 4);
    }
    color[0] = color[2] = color[1] = 0xFF;
    color[3] = obj->alpha;
    if (obj->alpha > 32) {
        DrawImageCI8(rsc_get_data(gIconTable[SLOT_MAP_BG]), rsc_get_data(gIconTable[SLOT_MAP_BG + 1]), 0, 0, 1, 0, 0, 328, 230, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TITLE]), rsc_get_data(gIconTable[SLOT_TITLE + 1]), 99, 206, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld[0] & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_R]), rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 240, 197, 0, 0, 0, 64, 36, color);
        } else if (gContHeld[0] & Z_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_Z]), rsc_get_data(gIconTable[SLOT_TAB_Z + 1]), 54, 197, 0, 0, 0, 64, 36, color);
        }
        switch (gCurrentArea) {
            case 0x00:
            case 0x3B:
                x = 90;
                y = 155;
                break;
            case 0x01:
            case 0x2E:
                x = 130;
                y = 145;
                break;
            case 0x02:
            case 0x18:
            case 0x19:
            case 0x1A:
            case 0x1B:
            case 0x1C:
            case 0x1D:
            case 0x1E:
            case 0x26:
            case 0x2F:
                x = 175;
                y = 145;
                break;
            case 0x03:
                x = 130;
                y = 125;
                break;
            case 0x04:
            case 0x1F:
            case 0x20:
            case 0x21:
            case 0x22:
            case 0x23:
            case 0x24:
            case 0x25:
            case 0x27:
                x = 105;
                y = 105;
                break;
            case 0x06:
                x = 145;
                y = 110;
                break;
            case 0x07:
            case 0x29:
            case 0x32:
            case 0x39:
                x = 170;
                y = 95;
                break;
            case 0x08:
                x = 210;
                y = 85;
                break;
            case 0x0B:
            case 0x3A:
                x = 175;
                y = 70;
                break;
            case 0x0C:
            case 0x28:
            case 0x37:
                x = 155;
                y = 35;
                break;
            case 0x13:
            case 0x36:
                x = 195;
                y = 25;
                break;
            case 0x12:
            case 0x14:
            case 0x2D:
            case 0x33:
            case 0x38:
                x = 55;
                y = 25;
                break;
            case 0x09:
            case 0x15:
            case 0x2A:
            case 0x2B:
                x = 260;
                y = 85;
                break;
            case 0x16:
            case 0x35:
                x = 200;
                y = 120;
                break;
            case 0x17:
            case 0x34:
                x = 90;
                y = 95;
                break;
            default:
                x = 0;
                y = 0;
                break;
        }
        if (obj->alpha >= 255) {
            color[3] = MulCos(0x7F, gTimeTicks * 0x300) - 0x80;
            DrawImage(rsc_get_data(gIconTable[SLOT_MAP_MARKER]), x, y, 0, 0, 0, 0, color);
        }
    }
    switch (obj->vars.pause.next) {
        case 0:
        case 1:
        case NEXT_MAP:
            obj->alpha += D_80152568;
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
                obj->alpha -= D_80152568;
            }
            break;
        case NEXT_INVENTORY:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeMap();
                Pause_OpenInventory(obj);
            } else {
                obj->alpha -= D_80152568;
            }
            break;
        case NEXT_STATS:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeMap();
                Pause_OpenStats(obj);
            } else {
                obj->alpha -= D_80152568;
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

    if (D_80152564 != 0) {
        color[3] = 0xFF;
        color[0] = color[2] = color[1] = 0;
        DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 4);
    }
    color[0] = color[2] = color[1] = 0xFF;
    color[3] = obj->alpha;
    if (obj->alpha > 32) {
        DrawImageCI8(rsc_get_data(gIconTable[SLOT_INV_BG]), rsc_get_data(gIconTable[SLOT_INV_BG + 1]), 0, 0, 1, 0, 0, 320, 240, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TITLE]), rsc_get_data(gIconTable[SLOT_TITLE + 1]), 95, 16, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld[0] & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_R]), rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 243, 7, 0, 0, 0, 64, 36, color);
        } else if (gContHeld[0] & Z_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_Z]), rsc_get_data(gIconTable[SLOT_TAB_Z + 1]), 45, 7, 0, 0, 0, 64, 36, color);
        }
        if (obj->vars.pause.invRow != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_ARROW_UP]), rsc_get_data(gIconTable[SLOT_ARROW_TLUT]), 152, 45, 0, 0, 0, 16, 16, color);
        }
        if (obj->vars.pause.invCount > INV_SLOTS && obj->vars.pause.invRow * 4 + INV_SLOTS < obj->vars.pause.invCount) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_ARROW_DOWN]), rsc_get_data(gIconTable[SLOT_ARROW_TLUT]), 152, 180, 0, 0, 0, 16, 16, color);
        }
        for (i = 0; i < INV_SLOTS; i++) {
            if (gInventoryPage[i] != -1) {
                Inventory_SlotPos(i, &x, &y);
                DrawImageCI8(rsc_get_data(gIconTable[gItems[gInventoryPage[i]].icon]),
                             rsc_get_data(gIconTable[gItems[gInventoryPage[i]].icon + 1]), x, y, 0, 0, 0, 32, 32, color);
                if (i == obj->vars.pause.invSel) {
                    Text_SetFont(0);
                    Text_SetColorRGBA(0, 0, 0, obj->alpha);
                    Text_SetPos(161, 209);
                    Text_PutsCentered(gItems[gInventoryPage[obj->vars.pause.invSel]].name);
                    Text_SetColorRGBA(0, 255, 128, obj->alpha);
                    Text_SetPos(160, 208);
                    Text_PutsCentered(gItems[gInventoryPage[obj->vars.pause.invSel]].name);
                }
                if (gDialogVars.currentItem == gInventoryPage[i]) {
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
            obj->alpha += D_80152568;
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
                obj->alpha -= D_80152568;
            }
            break;
        case NEXT_MAP:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeInventory(obj);
                Pause_OpenMap(obj);
            } else {
                obj->alpha -= D_80152568;
            }
            break;
        case NEXT_STATS:
            if (obj->alpha <= 0) {
                obj->alpha = 0;
                Pause_FreeInventory(obj);
                Pause_OpenStats(obj);
            } else {
                obj->alpha -= D_80152568;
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
