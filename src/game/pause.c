#include "common.h"
#include "src/game/audio.h"
#include "src/game/cont.h"
#include "src/game/dialog.h"
#include "src/game/heap.h"
#include "src/game/main.h"
#include "src/game/object.h"
#include "src/game/resource.h"
#include "src/game/rsc.h"
#include "src/game/rumble.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/draw2d.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_66C50.h"
#include "src/game/tu_6BA50.h"
#include "src/game/serena.h"
#include "src/game/pause.h"
#include "types/unknown.h"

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

/* Values of obj->unk_7C: the screen to switch to once faded out (0-1: none) */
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

extern s32 D_800BDA30;
extern s32 gLanguage; /* language */

extern Unk_800B7810 gPauseMenu; /* PAUSED */
extern Unk_800B7810 gLevelSelect1; /* LEVEL SELECT 1 */
extern Unk_800B7810 gLevelSelect2; /* LEVEL SELECT 2 */
extern Unk_800B7810 gLevelSelect3; /* LEVEL SELECT 3 */

/* Per-frame function (unk_170) of the pause object: opens the pause screens on START and handles
 * their input. */
void Pause_Update(Object *obj) {
    Unk_800B7810 *menu;
    s32 ok;
    s32 moved;

    switch (gPauseScreen) {
        case PAUSE_NONE:
#if defined(VERSION_P2000)
            if (D_800BDE10 == 0 && D_800BDDD0 == 0 && D_800BCCD0 == 0 &&
                (((gContPressed[0] & L_TRIG) && D_800BCC58 == 0x2C) ||
                 ((gContPressed[0] & START_BUTTON) && D_800BCC58 != 0x2C))) {
#else
            if (D_800BDE10 == 0 && D_800BDDD0 == 0 && D_800BCCD0 == 0 && (gContPressed[0] & START_BUTTON) &&
                D_800BCC58 != 0x2C) {
#endif
                ok = TRUE;
#if defined(VERSION_P2000)
                /* area 0x2C: opened with L, whatever the player is doing */
                if (D_800BCC58 != 0x2C)
#endif
                switch (D_800BD2D0->unk_10) {
                    case 1:
                    case 2:
                        if (D_800BD2D0->unk_170 != func_8006DAAC) {
                            ok = FALSE;
                        }
                        break;
                    case 3:
                    case 4:
                        if (D_800BD2D0->unk_170 != func_800680BC) {
                            ok = FALSE;
                        }
                        break;
                    case 5:
                        if (D_800BD2D0->unk_170 != Serena_Update) {
                            ok = FALSE;
                        }
                        break;
                }
                if (ok) {
                    Rumble_SendCmd(5, 0);
#if defined(VERSION_P2000)
                    obj->priority = 13;
                    gPauseScreen = 1;
                    obj->unk_84 = (s32)&gPauseMenu;
                    obj->unk_48 = 0;
                    obj->update = PauseMenu_Draw;
#else
                    Rumble_StopNow(0);
                    obj->unk_48 = 0;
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
                obj->unk_7C = NEXT_RESUME;
                D_80152568 = 0x100;
            } else if (gContPressed[0] & R_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->unk_7C = NEXT_MAP;
                D_80152568 = 0x20;
            } else if (gContPressed[0] & Z_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->unk_7C = NEXT_STATS;
                D_80152568 = 0x20;
            } else if (Obj_TickTimer(obj)) {
                obj->unk_20 = 0;
                if ((gContPressed[0] & L_CBUTTONS) || gContStickX[0] < -30 || (gContPressed[0] & L_JPAD)) {
                    moved = TRUE;
                    if (--obj->unk_78 < 0) {
                        if (obj->unk_94 != 0) {
                            obj->unk_94--;
                            Inventory_FillPage(obj);
                            obj->unk_78 = 3;
                        } else {
                            moved = FALSE;
                            obj->unk_78 = 0;
                        }
                    }
                    if (moved) {
                        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
                    }
                    obj->unk_20 = 18;
                } else if ((gContPressed[0] & R_CBUTTONS) || gContStickX[0] > 30 || (gContPressed[0] & R_JPAD)) {
                    moved = TRUE;
                    if (++obj->unk_78 >= INV_SLOTS) {
                        if (obj->unk_90 > INV_SLOTS && obj->unk_94 * 4 + INV_SLOTS < obj->unk_90) {
                            obj->unk_94++;
                            Inventory_FillPage(obj);
                            obj->unk_78 = 8;
                        } else {
                            obj->unk_78 = 11;
                            moved = FALSE;
                        }
                    }
                    if (moved) {
                        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
                    }
                    obj->unk_20 = 18;
                } else if ((gContPressed[0] & U_CBUTTONS) || gContStickY[0] > 30 || (gContPressed[0] & U_JPAD)) {
                    moved = TRUE;
                    obj->unk_78 -= 4;
                    if (obj->unk_78 < 0) {
                        if (obj->unk_94 != 0) {
                            obj->unk_94--;
                            Inventory_FillPage(obj);
                        } else {
                            moved = FALSE;
                        }
                        obj->unk_78 += 4;
                    }
                    if (moved) {
                        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
                    }
                    obj->unk_20 = 18;
                } else if ((gContPressed[0] & D_CBUTTONS) || gContStickY[0] < -30 || (gContPressed[0] & D_JPAD)) {
                    obj->unk_78 += 4;
                    moved = TRUE;
                    if (obj->unk_78 >= INV_SLOTS) {
                        if (obj->unk_90 > INV_SLOTS && obj->unk_94 * 4 + INV_SLOTS < obj->unk_90) {
                            obj->unk_94++;
                            Inventory_FillPage(obj);
                        } else {
                            moved = FALSE;
                        }
                        obj->unk_78 -= 4;
                    }
                    if (moved) {
                        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
                    }
                    obj->unk_20 = 18;
                } else if (gContPressed[0] & A_BUTTON) {
                    if (gInventoryPage[obj->unk_78] != -1) {
                        gIconTable[SLOT_HUD_ITEM] = 0;
                        gDialogVars.unk_C8 = gInventoryPage[obj->unk_78];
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
                obj->unk_7C = NEXT_RESUME;
                D_80152568 = 0x100;
            } else if (gContPressed[0] & R_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->unk_7C = NEXT_STATS;
                D_80152568 = 0x20;
            } else if (gContPressed[0] & Z_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->unk_7C = NEXT_INVENTORY;
                D_80152568 = 0x20;
            }
            break;
        case PAUSE_STATS:
            if (gContPressed[0] & START_BUTTON) {
                D_80152564 = 0;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->unk_7C = NEXT_RESUME;
                D_80152568 = 0x100;
            } else if (gContPressed[0] & R_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->unk_7C = NEXT_INVENTORY;
                D_80152568 = 0x20;
            } else if (gContPressed[0] & Z_TRIG) {
                D_80152564 = 1;
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                obj->unk_7C = NEXT_MAP;
                D_80152568 = 0x20;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        default:
            menu = (Unk_800B7810 *)obj->unk_84;
            if (gContPressed[0] & START_BUTTON) {
                obj->priority = -1;
                obj->update = Obj_NoOp;
                gPauseScreen = PAUSE_NONE;
                D_80152568 = 0x100;
            } else if (gContPressed[0] & A_BUTTON) {
                Audio_PlaySfxAt(SFX_PAUSE, 0, 0.0f, NULL, 0);
                menu->items[obj->unk_48].func(obj);
            } else if (Obj_TickTimer(obj)) {
                obj->unk_20 = 0;
                if ((gContPressed[0] & D_CBUTTONS) || gContStickY[0] < -30 || (gContPressed[0] & D_JPAD)) {
                    obj->unk_20 = 18;
                    obj->unk_48++;
                } else if ((gContPressed[0] & U_CBUTTONS) || gContStickY[0] > 30 || (gContPressed[0] & U_JPAD)) {
                    obj->unk_20 = 18;
                    obj->unk_48--;
                }
            }
            if (obj->unk_48 < 0) {
                obj->unk_48 = menu->count - 1;
            }
            if (obj->unk_48 > menu->count - 1) {
                obj->unk_48 = 0;
            }
            break;
    }
}

/* Leaves the pause screens: reloads the common resources, allocates D_801525A4 again and restores
 * the field of view. */
void Pause_Close(Object *obj) {
    func_8000CAC8();
#if defined(VERSION_PAL)
    D_801525A4 = malloc(0x208B0);
#else
    D_801525A4 = malloc(0x1D9C0);
#endif
    obj->update = Obj_NoOp;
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
    func_80009850();
    free(D_801525A4);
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
    switch (D_800BD2D0->unk_10) {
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
    obj->update = Pause_DrawMap;
    obj->unk_78 = -1;
    obj->unk_7C = 1;
    obj->unk_18 = 0;
}

/* Fills gInventoryPage with the owned items of inventory page unk_94 (rows of 4). */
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
        if (gItems[i][3] != 0 && gItems[i][0] > 0) {
            owned++;
            if (obj->unk_94 * 4 < owned) {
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
INCLUDE_ASM("src/game/pause", Inventory_FillPage);
#endif

/* Opens the inventory screen. */
void Pause_OpenInventory(Object *obj) {
    s32 item;
#if defined(VERSION_PAL)
    s32 title;
    s32 tlut;
#endif

    Resource_FreeTag(3);
    func_80009850();
    free(D_801525A4);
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
    obj->unk_90 = 0;
    for (item = 0; item < ITEM_COUNT; item++) {
        if (gItems[item][3] != 0) {
            if (gItems[item][0] > 0) {
                obj->unk_90++;
            }
            Item_LoadIcon(gItems[item][5], item);
        }
    }
    gIconTable[SLOT_ARROW_UP] = Resource_Load(RES(0x19E, 0x1A0));
    gIconTable[SLOT_ARROW_DOWN] = Resource_Load(RES(0x19D, 0x19F));
    gIconTable[SLOT_ARROW_TLUT] = Resource_Load(RES(0x19C, 0x19E));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[SLOT_ARROW_TLUT]), 0);
    SetAllocTag(1);
    gPauseScreen = PAUSE_INVENTORY;
    obj->priority = 13;
    obj->update = Pause_DrawInventory;
    obj->unk_78 = 0;
    obj->unk_7C = 1;
    obj->unk_18 = 0;
    obj->unk_94 = 0;
    Inventory_FillPage(obj);
}

/* Opens the Vital Statistics screen. */
void Pause_OpenStats(Object *obj) {
#if defined(VERSION_PAL)
    s32 title;
    s32 tlut;
#endif

    Resource_FreeTag(3);
    func_80009850();
    free(D_801525A4);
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
    /* Icons (slots gItems[i][5]) of the medallions (items 12-17), rings (36-41) and hearts (9-11, 55) */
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
    switch (D_800BD2D0->unk_10) {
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
    obj->update = Pause_DrawStats;
    obj->unk_78 = -1;
    obj->unk_7C = 1;
    obj->unk_18 = 0;
}

/* Debug menu entry: goes to the area of the selected level-select entry. */
void LevelSelect_Go(Object *obj) {
    s32 area = ((Unk_800B7810 *)obj->unk_84)->items[obj->unk_48].arg;

    D_800BDA30 = 1;
    func_80009E74(area, -1);
    func_80009F54(area, 1);
    obj->priority = -1;
    D_800BDA30 = 0;
    gPauseScreen = PAUSE_NONE;
    obj->update = Obj_NoOp;
}

/* Debug menu entry "Level Select 1" */
void Pause_LevelSelect1(Object *obj) {
    obj->priority = 13;
    gPauseScreen = 2;
    obj->unk_84 = (s32)&gLevelSelect1;
    obj->unk_48 = 0;
    obj->update = PauseMenu_Draw;
}

/* Debug menu entry "Level Select 2" */
void Pause_LevelSelect2(Object *obj) {
    obj->priority = 13;
    gPauseScreen = 3;
    obj->unk_84 = (s32)&gLevelSelect2;
    obj->unk_48 = 0;
    obj->update = PauseMenu_Draw;
}

/* Debug menu entry "Level Select 3" */
void Pause_LevelSelect3(Object *obj) {
    obj->priority = 13;
    gPauseScreen = 4;
    obj->unk_84 = (s32)&gLevelSelect3;
    obj->unk_48 = 0;
    obj->update = PauseMenu_Draw;
}

/* Draws the debug menu obj->unk_84 with entry unk_48 highlighted. */
void PauseMenu_Draw(Object *obj) {
    Unk_800B7810 *menu = (Unk_800B7810 *)obj->unk_84;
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
        if (i == obj->unk_48) {
            Text_SetColor(0xFF, 0xFF, 0xFF);
        } else {
            Text_SetColor(0x77, 0x77, 0x77);
        }
        Text_PutsCentered(menu->items[i].name);
    }
}

/* Frees the resources of the Vital Statistics screen. */
void func_800778E0(Object *obj) {
    Resource_FreeTag(3);
    func_80009850();
}

/* Draws the icon of item (w x h, slot gItems[item][5]) at (x, y) when the player has it. */
#define DRAW_ITEM_ICON(item, x, y, w, h)                                                        \
    if (gItems[item][0] > 0) {                                                              \
        DrawImageCI8(rsc_get_data(gIconTable[gItems[item][5]]),                             \
                     rsc_get_data(gIconTable[gItems[item][5] + 1]), x, y, 0, 0, 0, w, h, color); \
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
    if (obj->unk_18 > 32) {
        color[0] = color[2] = color[1] = 0xFF;
        color[3] = obj->unk_18;
        DrawImageCI8(rsc_get_data(gIconTable[SLOT_STATS_BG]), rsc_get_data(gIconTable[SLOT_STATS_BG + 1]), 0, 0, 1, 0, 0, 320, 240, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TITLE]), rsc_get_data(gIconTable[SLOT_TITLE + 1]), 95, 16, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_R]), rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 243, 7, 0, 0, 0, 64, 36, color);
        } else if (gContHeld & Z_TRIG) {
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
        sprintf(buf, "%d / %d", D_800BD2D0->unk_B4, D_800BD2D0->unk_B8);
        func_8001F28C(0, 0, 0, obj->unk_18);
        Text_SetPos(141, 140);
        Text_PutsCentered(buf);
        func_8001F28C(196, 196, 0, obj->unk_18);
        Text_SetPos(140, 139);
        Text_PutsCentered(buf);
        func_8000A570(96, 146, (f32)D_800BD2D0->unk_B4 / (f32)D_800BD2D0->unk_B8, 0, obj->unk_18);
        sprintf(buf, "%d", gItems[1][0]);
        func_8001F28C(0, 0, 0, obj->unk_18);
        Text_SetPos(172, 164);
        Text_PutsCentered(buf);
        func_8001F28C(255, 255, 255, obj->unk_18);
        Text_SetPos(171, 163);
        Text_PutsCentered(buf);
    }
    switch (obj->unk_7C) {
        case 0:
        case 1:
        case NEXT_STATS:
            obj->unk_18 += D_80152568;
            if (obj->unk_18 >= 255) {
                obj->unk_18 = 255;
            }
            break;
        case NEXT_RESUME:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_800778E0(obj);
                Pause_Close(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
        case NEXT_INVENTORY:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_800778E0(obj);
                Pause_OpenInventory(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
        case NEXT_MAP:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_800778E0(obj);
                Pause_OpenMap(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
    }
}

/* Frees the resources of the map screen. */
void func_800784AC(void) {
    Resource_FreeTag(3);
    func_80009850();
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
    color[3] = obj->unk_18;
    if (obj->unk_18 > 32) {
        DrawImageCI8(rsc_get_data(gIconTable[SLOT_MAP_BG]), rsc_get_data(gIconTable[SLOT_MAP_BG + 1]), 0, 0, 1, 0, 0, 328, 230, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TITLE]), rsc_get_data(gIconTable[SLOT_TITLE + 1]), 99, 206, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_R]), rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 240, 197, 0, 0, 0, 64, 36, color);
        } else if (gContHeld & Z_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_Z]), rsc_get_data(gIconTable[SLOT_TAB_Z + 1]), 54, 197, 0, 0, 0, 64, 36, color);
        }
        switch (D_800BCC58) {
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
        if (obj->unk_18 >= 255) {
            color[3] = func_8001C6E4(0x7F, D_800A952C * 0x300) - 0x80;
            DrawImage(rsc_get_data(gIconTable[SLOT_MAP_MARKER]), x, y, 0, 0, 0, 0, color);
        }
    }
    switch (obj->unk_7C) {
        case 0:
        case 1:
        case NEXT_MAP:
            obj->unk_18 += D_80152568;
            if (obj->unk_18 >= 255) {
                obj->unk_18 = 255;
            }
            break;
        case NEXT_RESUME:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_800784AC();
                Pause_Close(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
        case NEXT_INVENTORY:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_800784AC();
                Pause_OpenInventory(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
        case NEXT_STATS:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_800784AC();
                Pause_OpenStats(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
    }
}

/* Frees the resources of the inventory screen. */
void func_8007888C(Object *obj) {
    Resource_FreeTag(3);
    func_80009850();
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
    color[3] = obj->unk_18;
    if (obj->unk_18 > 32) {
        DrawImageCI8(rsc_get_data(gIconTable[SLOT_INV_BG]), rsc_get_data(gIconTable[SLOT_INV_BG + 1]), 0, 0, 1, 0, 0, 320, 240, color);
#if defined(VERSION_PAL)
        if (gLanguage != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TITLE]), rsc_get_data(gIconTable[SLOT_TITLE + 1]), 95, 16, 1, 0, 0, 128, 17,
                         color);
        }
#endif
        if (gContHeld & R_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_R]), rsc_get_data(gIconTable[SLOT_TAB_R + 1]), 243, 7, 0, 0, 0, 64, 36, color);
        } else if (gContHeld & Z_TRIG) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_TAB_Z]), rsc_get_data(gIconTable[SLOT_TAB_Z + 1]), 45, 7, 0, 0, 0, 64, 36, color);
        }
        if (obj->unk_94 != 0) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_ARROW_UP]), rsc_get_data(gIconTable[SLOT_ARROW_TLUT]), 152, 45, 0, 0, 0, 16, 16, color);
        }
        if (obj->unk_90 > INV_SLOTS && obj->unk_94 * 4 + INV_SLOTS < obj->unk_90) {
            DrawImageCI8(rsc_get_data(gIconTable[SLOT_ARROW_DOWN]), rsc_get_data(gIconTable[SLOT_ARROW_TLUT]), 152, 180, 0, 0, 0, 16, 16, color);
        }
        for (i = 0; i < INV_SLOTS; i++) {
            if (gInventoryPage[i] != -1) {
                Inventory_SlotPos(i, &x, &y);
                DrawImageCI8(rsc_get_data(gIconTable[gItems[gInventoryPage[i]][5]]),
                             rsc_get_data(gIconTable[gItems[gInventoryPage[i]][5] + 1]), x, y, 0, 0, 0, 32, 32, color);
                if (i == obj->unk_78) {
                    Text_SetFont(0);
                    func_8001F28C(0, 0, 0, obj->unk_18);
                    Text_SetPos(161, 209);
                    Text_PutsCentered(gItemTable[gInventoryPage[obj->unk_78]][0]);
                    func_8001F28C(0, 255, 128, obj->unk_18);
                    Text_SetPos(160, 208);
                    Text_PutsCentered(gItemTable[gInventoryPage[obj->unk_78]][0]);
                }
                if (gDialogVars.unk_C8 == gInventoryPage[i]) {
                    Inventory_DrawCurrentMark(x + 2, y + 2, obj->unk_18);
                }
            }
        }
        Inventory_SlotPos(obj->unk_78, &x, &y);
        Inventory_DrawCursor(x, y, obj->unk_18);
    }
    switch (obj->unk_7C) {
        case 0:
        case 1:
        case NEXT_INVENTORY:
            obj->unk_18 += D_80152568;
            if (obj->unk_18 >= 255) {
                obj->unk_18 = 255;
            }
            break;
        case NEXT_RESUME:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_8007888C(obj);
                Pause_Close(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
        case NEXT_MAP:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_8007888C(obj);
                Pause_OpenMap(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
        case NEXT_STATS:
            if (obj->unk_18 <= 0) {
                obj->unk_18 = 0;
                func_8007888C(obj);
                Pause_OpenStats(obj);
            } else {
                obj->unk_18 -= D_80152568;
            }
            break;
    }
}

/* Color component cycling with the frame counter; phase 0x4000 = a quarter turn. */
#define CYCLE(phase) ((func_8001C69C((D_800BDE08 << 11) + (phase)) >> 8) - 0x80)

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
