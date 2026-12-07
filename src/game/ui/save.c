#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/ui/dialog.h"
#include "src/game/gfx/fade.h"
#include "src/game/core/main.h"
#include "src/game/core/memory.h"
#include "src/game/world/object.h"
#include "src/game/core/resource.h"
#include "src/game/core/rsc.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/core/cont.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/world/motion.h"
#include "src/game/ui/save.h"
#include "types/save.h"

/* Slots of gMenuResIds */
#define RSLOT_MENU_BG 0
#define RSLOT_MENU_TLUT 1
#define RSLOT_LEGAL_PIC 20
#define RSLOT_LEGAL_TLUT 21
#define RSLOT_DEV_PIC 22
#define RSLOT_DEV_TLUT 23

#define MENU_BUTTONS (A_BUTTON | START_BUTTON)

/* Globals of other objects */
extern s32 D_800B4BBC;
extern s32 gSystemStringsLoaded;          /* system strings loaded */
extern s32 gSavedCameraRecenterBlocked;
extern s32 gSavedCameraAutoTurn;
extern s32 gSavedCameraSnap;
extern Object gSavedCamera;
extern s32 gSavedCameraBlockedFrames;
extern s32 gSfxVolume;          /* effects volume */
extern f32 gSavedCameraHoldPos[3];
extern s32 gSavedCameraDist0, gSavedCameraDist1, gSavedCameraDist2, gSavedCameraDist3;
extern s32 gLanguage;          /* language */
extern s32 gSavedStickIdleFrames;
extern s32 gSavedCameraHold;
extern SaveSlot gSaveFile[3]; /* save file */

/* Controller and Controller Pak state (tu_1DEA0) */
extern s32 gPakDamaged;
extern s32 gPakReady;
extern s32 gPakFreeBytes;          /* free bytes on the Controller Pak */

#if defined(VERSION_PAL)
extern s32 gFogR;
extern s32 gFogG;
extern s32 gFogB;
#endif

/* Clears the save file: three empty slots. */
#define SAVE_CLEAR()                                                                   \
    memset((char *)gSaveFile, 0, sizeof(gSaveFile));                                 \
    gSaveFile[0].sfxLevel = gSaveFile[1].sfxLevel = gSaveFile[2].sfxLevel = 13;          \
    gSaveFile[0].musicLevel = gSaveFile[1].musicLevel = gSaveFile[2].musicLevel = 7

/* The background of every menu screen. */
#define DRAW_MENU_BG()                                                                 \
    DrawImageCI8Plain(rsc_get_data(gMenuResIds[RSLOT_MENU_BG]),                             \
                  rsc_get_data(gMenuResIds[RSLOT_MENU_TLUT]), 0, 0, 1, 0, 0, 328, 240)

#define SET_MENU_TEXT_COLOR() \
    SetPrimColor(sMenuTextColor[0], sMenuTextColor[1], sMenuTextColor[2], sMenuTextColor[3])

/* Centered line `n` of gSystemStrings at y. */
#define MENU_LINE(y, n)            \
    Text_SetPos(160, y);         \
    Text_PutsCentered(Strings_Get(gSystemStrings, n))

/* Menu item `item` (highlighted when selected) showing line `n` at y. */
#define MENU_ITEM(obj, item, y, n) \
    Menu_SetItemColor(obj, item);      \
    MENU_LINE(y, n)

static s32 sSavePakFilesUsed = 0; /* Pak_GetFilesUsed() */
static u8 sMenuTextColor[4] = { 0x4A, 0x23, 0xF, 0xC8 }; /* menu text color */
s32 gSystemStringsId = -1; /* resource ID of gSystemStrings */
char *gSystemStrings = NULL; /* system messages of the current language */
static s32 sSaveFileRead = 1; /* the save file was read */
static s32 sPakStatus = 0; /* Controller Pak status (Pak_Identify) */
static s32 sFirstPakCheck = 1;
#if defined(VERSION_US) || defined(VERSION_P1999) || defined(VERSION_P2000)
static void *sSaveMenuStates[15] = {
    NoController_State, PakCheck_State, NoPak_State, PakDamaged_State, PakRepairAsk_State,
    PakRepairOk_State, PakRepairFailed_State, PakFull_State, NoteMenu_State, PakNotice_State,
    RumbleInsert_State, WaitButton_State, Legal_State, DevScreen_State, SaveMenu_End,
}; /* state functions, NULL-terminated */
#elif defined(VERSION_PAL)
static void *sSaveMenuStates[16] = {
    RegionCheck_State, NoController_State, PakCheck_State, NoPak_State, PakDamaged_State,
    PakRepairAsk_State, PakRepairOk_State, PakRepairFailed_State, PakFull_State, NoteMenu_State,
    PakNotice_State, RumbleInsert_State, WaitButton_State, Legal_State, DevScreen_State,
    SaveMenu_End,
}; /* state functions, NULL-terminated */
#endif
static u32 D_800B4C28 = 0;
static s32 sDevScreenFading = 0; /* fade-out started */
static s32 D_800B4C30 = 0;
static s32 sNoteDeleteAsked = 0; /* note manager: deletion asked */
static s32 sNoteToDelete = -1; /* note manager: note to delete; -1 = none */

/* Moves `step` states on and enters that state. */
void SaveMenu_Step(Object *obj, s32 step) {
    void (*func)(Object *) = obj->vars.saveMenu.states[obj->vars.saveMenu.state += step];

    obj->vars.saveMenu.entered = TRUE;
    obj->vars.saveMenu.cursor = 0;
    obj->update = func;
}

/* Draws the full-screen picture obj->image. */
void ScrollingBackdrop_Draw(Object *obj) {
    DrawScrollingTile(obj->image, 0x400, 0x400, 0x7FFF);
}

/* State: loads the menu pictures; stays on the no-controller screen without controller 1. */
void NoController_State(Object *obj) {
    SetAllocTag(14);
    gMenuResIds[RSLOT_MENU_BG] = Resource_Load(CI8_MENU_BG); /* menu background, 328x240 */
    gMenuResIds[RSLOT_MENU_TLUT] = Resource_Load(TLUT_MENU_BG);
    Tlut_SetAlphaAll(rsc_get_data(gMenuResIds[RSLOT_MENU_TLUT]));
    gMenuResIds[RSLOT_LEGAL_PIC] = Resource_Load(CI8_LEGAL_PIC); /* legal screen picture, 96x107 */
    gMenuResIds[RSLOT_LEGAL_TLUT] = gMenuResIds[RSLOT_MENU_TLUT];
    gMenuResIds[RSLOT_DEV_PIC] = Resource_Load(CI8_DEV_PIC); /* developer screen picture, 96x162 */
    gMenuResIds[RSLOT_DEV_TLUT] = gMenuResIds[RSLOT_MENU_TLUT];
    if (obj->vars.saveMenu.entered) {
        gClearFramebuffer = TRUE;
        obj->vars.saveMenu.entered = FALSE;
    }
    if (Cont_IsConnected(CONTROLLER_1)) {
        obj->timer = 200;
        SaveMenu_Step(obj, 1);
        return;
    }
    if (!gSystemStringsLoaded) {
        gSystemStringsLoaded = TRUE;
        gSystemStringsId = Resource_Load(STRINGS_SYSTEM);
        gSystemStrings = rsc_get_data(gSystemStringsId);
    }
    obj->draw = NoController_Draw;
}

/* State: the Rumble Pak / Controller Pak notice until START. */
void PakNotice_State(Object *obj) {
    obj->draw = PakNotice_Draw;
    if (gContPressed[CONTROLLER_1] & START_BUTTON) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        gContPressed[CONTROLLER_1] = 0;
        SaveMenu_Step(obj, 1);
    }
}

/* State: "insert a Rumble Pak now" menu; goes on once "Don't use" is chosen or a Rumble Pak
 * starts. */
void RumbleInsert_State(Object *obj) {
    obj->draw = RumbleInsert_Draw;
    Menu_MoveCursor(obj, 2);
    if (gContPressed[CONTROLLER_1] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        if (obj->vars.saveMenu.cursor == 0 || (obj->vars.saveMenu.cursor == 1 && Mempak_CheckRumble() == 14)) {
            obj->vars.saveMenu.cursor = 0;
            SaveMenu_Step(obj, 1);
        }
        obj->draw = SaveMenu_DrawBackground;
    }
}

void RumbleInsert_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(90, 28);       /* If you would like to use a Rumble Pak, */
    MENU_LINE(100, 29);      /* please insert it now. */
    MENU_ITEM(obj, 0, 130, 31); /* Don't use Rumble Pak */
    MENU_ITEM(obj, 1, 140, 30); /* Use Rumble Pak */
}

/* State: checks the Controller Pak, reads the save file and picks the next screen. */
void PakCheck_State(Object *obj) {
    s32 full = FALSE;

    obj->draw = SaveMenu_DrawBackground;
    gPakDamaged = 0;
    Pak_PollPlugged(CONTROLLER_1);
    gPakReady = 0;
    sPakStatus = Pak_Identify();
    switch (sPakStatus) {
        case 0:
        case 2:
            SAVE_CLEAR();
            SaveMenu_Step(obj, 1);
            break;
        case 1:
        case 3:
            Pak_Lock();
            sSavePakFilesUsed = Pak_GetFilesUsed(0);
            Pak_Unlock();
            if (sSavePakFilesUsed != 0) {
                Save_ReadFile();
                gDialogVars.mempakCommand = 0;
            } else {
                SAVE_CLEAR();
            }
            if (!sSaveFileRead && (sSavePakFilesUsed == 16 || gPakFreeBytes / 256 < 16)) {
                full = TRUE;
            }
            if (gPakDamaged) {
                SaveMenu_Step(obj, 2);
            } else if (full) {
                SaveMenu_Step(obj, 6);
            } else {
                if ((gContHeld[CONTROLLER_1] & START_BUTTON) && sFirstPakCheck) {
                    Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
                    SaveMenu_Step(obj, 7);
                } else {
                    SaveMenu_Step(obj, 8);
                }
                sFirstPakCheck = FALSE;
            }
            break;
    }
    gSfxVolumeMax = gSfxVolume = 18512;
    gMusicVolumeMax = gMusicVolume = 9968;
    Audio_SendCmd(AUDIO_CMD_MUSIC_VOLUME, gMusicVolume);
    Audio_SendCmd(AUDIO_CMD_SFX_VOLUME, gSfxVolume);
    Audio_SendCmd(AUDIO_CMD_NEXT_SFX_VOLUME, 48);
    Audio_SendCmd(AUDIO_CMD_NEXT_SFX_PAN, 128);
    gSystemStringsId = Resource_Load(STRINGS_SYSTEM + gLanguage);
    gSystemStrings = rsc_get_data(gSystemStringsId);
}

/* State: no Controller Pak: Retry / Continue without saving. */
void NoPak_State(Object *obj) {
    obj->draw = NoPak_Draw;
    Menu_MoveCursor(obj, 2);
    if (gContPressed[CONTROLLER_1] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        switch (obj->vars.saveMenu.cursor) {
            case 0:
                SaveMenu_Step(obj, -1);
                break;
            case 1:
                SaveMenu_Step(obj, 7);
                break;
        }
        obj->draw = SaveMenu_DrawBackground;
        obj->vars.saveMenu.cursor = 0;
    }
}

void NoPak_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(50, 0);           /* WARNING */
    Text_SetFont(0);
    MENU_LINE(90, 15);          /* Game cannot be saved. */
    MENU_LINE(100, 16);         /* No Controller Pak present. */
    MENU_ITEM(obj, 0, 130, 49); /* Retry Controller Pak */
    MENU_ITEM(obj, 1, 140, 50); /* Continue without saving */
}

/* State: damaged Controller Pak: Retry / Attempt to repair / Continue without saving. */
void PakDamaged_State(Object *obj) {
    obj->draw = PakDamaged_Draw;
    Menu_MoveCursor(obj, 3);
    if (gContPressed[CONTROLLER_1] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        switch (obj->vars.saveMenu.cursor) {
            case 0:
                SaveMenu_Step(obj, -2);
                break;
            case 1:
                SaveMenu_Step(obj, 1);
                break;
            case 2:
                Pak_ClearPlugged(CONTROLLER_1);
                SaveMenu_Step(obj, 6);
                break;
        }
        obj->draw = SaveMenu_DrawBackground;
        obj->vars.saveMenu.cursor = 0;
    }
}

/* State: "Are you sure?" before the repair: Retry / Attempt to repair / Continue. */
void PakRepairAsk_State(Object *obj) {
    obj->draw = PakRepairAsk_Draw;
    Menu_MoveCursor(obj, 3);
    if (gContPressed[CONTROLLER_1] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        switch (obj->vars.saveMenu.cursor) {
            case 0:
                SaveMenu_Step(obj, -3);
                break;
            case 1:
                if (Pak_Repair(CONTROLLER_1)) {
                    SaveMenu_Step(obj, 2);
                } else {
                    SaveMenu_Step(obj, 1);
                }
                break;
            case 2:
                Pak_ClearPlugged(CONTROLLER_1);
                SaveMenu_Step(obj, 5);
                break;
        }
        obj->draw = SaveMenu_DrawBackground;
        obj->vars.saveMenu.cursor = 0;
    }
}

/* State: repair succeeded: Manage the Controller Pak / Press START to continue. */
void PakRepairOk_State(Object *obj) {
    obj->draw = PakRepairOk_Draw;
    Menu_MoveCursor(obj, 2);
    if (gContPressed[CONTROLLER_1] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        gContPressed[CONTROLLER_1] = 0;
        switch (obj->vars.saveMenu.cursor) {
            case 0:
                SaveMenu_Step(obj, 3);
                break;
            case 1:
                SaveMenu_Step(obj, -4);
                break;
        }
        obj->draw = SaveMenu_DrawBackground;
        obj->vars.saveMenu.cursor = 0;
    }
}

/* State: repair failed: Retry / Continue without saving. */
void PakRepairFailed_State(Object *obj) {
    obj->draw = PakRepairFailed_Draw;
    Menu_MoveCursor(obj, 2);
    if (gContPressed[CONTROLLER_1] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        switch (obj->vars.saveMenu.cursor) {
            case 0:
                SaveMenu_Step(obj, -5);
                break;
            case 1:
                Pak_ClearPlugged(CONTROLLER_1);
                SaveMenu_Step(obj, 3);
                break;
        }
        obj->draw = SaveMenu_DrawBackground;
        obj->vars.saveMenu.cursor = 0;
    }
}

void PakDamaged_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(40, 0);           /* WARNING */
    MENU_LINE(60, 15);          /* Game cannot be saved. */
    MENU_LINE(70, 24);          /* Controller Pak may be damaged */
    MENU_LINE(80, 25);
    MENU_LINE(90, 26);
    MENU_LINE(100, 27);
    MENU_ITEM(obj, 0, 130, 49); /* Retry Controller Pak */
    MENU_ITEM(obj, 1, 140, 51); /* Attempt to repair */
    MENU_ITEM(obj, 2, 150, 50); /* Continue without saving */
}

void PakRepairAsk_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(80, 48);          /* Are you sure? */
    MENU_ITEM(obj, 0, 110, 49); /* Retry Controller Pak */
    MENU_ITEM(obj, 1, 120, 51); /* Attempt to repair */
    MENU_ITEM(obj, 2, 130, 50); /* Continue without saving */
}

void PakRepairOk_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(90, 32);          /* Repair attempt succeeded. */
    MENU_ITEM(obj, 0, 120, 37); /* Manage the Controller Pak. */
    MENU_ITEM(obj, 1, 130, 17); /* Press START to continue. */
}

void PakRepairFailed_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(90, 33);          /* Repair attempt failed. */
    MENU_ITEM(obj, 0, 120, 49); /* Retry Controller Pak */
    MENU_ITEM(obj, 1, 130, 50); /* Continue without saving */
}

/* State: Controller Pak full: Retry / Manage the Controller Pak / Continue without saving. */
void PakFull_State(Object *obj) {
    obj->draw = PakFull_Draw;
    Menu_MoveCursor(obj, 3);
    if (gContPressed[CONTROLLER_1] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        switch (obj->vars.saveMenu.cursor) {
            case 0:
                SaveMenu_Step(obj, -6);
                break;
            case 1:
                SaveMenu_Step(obj, 1);
                break;
            case 2:
                SaveMenu_Step(obj, 2);
                break;
        }
        obj->draw = SaveMenu_DrawBackground;
        obj->vars.saveMenu.cursor = 0;
    }
}

void PakFull_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(50, 0);           /* WARNING */
    MENU_LINE(70, 15);          /* Game cannot be saved. */
    MENU_LINE(80, 34);          /* Controller Pak is full. */
    MENU_LINE(90, 35);          /* 1 note and 16 pages needed */
    MENU_LINE(100, 36);         /* to save. */
    MENU_ITEM(obj, 0, 130, 49); /* Retry Controller Pak */
    MENU_ITEM(obj, 1, 140, 37); /* Manage the Controller Pak. */
    MENU_ITEM(obj, 2, 150, 50); /* Continue without saving */
}

/* Draws only the menu background. */
void SaveMenu_DrawBackground(Object *obj) {
    DRAW_MENU_BG();
}

/* Returns string n of a table of NUL-terminated strings. */
char *Strings_Get(char *table, s32 n) {
    s32 more = TRUE;

    if (n > 0) {
        do {
            while (more) {
                table++;
                if (*table == '\0') {
                    table++;
                    more = FALSE;
                }
            }
            more = TRUE;
        } while (--n != 0);
    }
    return table;
}

/* State: the note manager (NoteMenu_Draw) until EXIT is chosen. */
void NoteMenu_State(Object *obj) {
    obj->draw = NoteMenu_Draw;
    if ((gContPressed[CONTROLLER_1] & MENU_BUTTONS) && obj->vars.saveMenu.cursor == 16) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        obj->draw = SaveMenu_DrawBackground;
        SaveMenu_Step(obj, -7);
    }
}

/* State: pulses the clear color red until A or START (skipped when D_800B4BBC is 0). */
void WaitButton_State(Object *obj) {
    if (obj->vars.saveMenu.entered && !D_800B4BBC) {
        SaveMenu_Step(obj, 1);
        return;
    }
    SetClearColor(MulCos(64, gTimeTicks * 800) + 128, 0, 0);
    if (gContPressed[CONTROLLER_1] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        SaveMenu_Step(obj, 1);
        SetClearColor(0, 0, 0);
    }
}

/* State: the last one: stops drawing and frees the menu resources. */
void SaveMenu_End(Object *obj) {
    if (obj->vars.saveMenu.entered) {
        obj->vars.saveMenu.entered = FALSE;
        obj->vars.saveMenu.unk_50 = 0;
        obj->draw = Obj_NoOp;
        Game_Start();
    }
}

/* State: the legal screen, for a while or until A or START. */
void Legal_State(Object *obj) {
    Object *pic;

    if (obj->vars.saveMenu.entered) {
        pic = Obj_Create(1, 0, 0, 0);
        pic->type = OBJ_TYPE_UNK_1;
        pic->image = gMenuResIds[RSLOT_LEGAL_PIC];
        pic->draw = ScrollingBackdrop_Draw;
        pic->priority = -1;
        gClearFramebuffer = FALSE;
        SetAllocTag(1);
        obj->vars.saveMenu.entered = FALSE;
#if defined(VERSION_PAL)
        obj->timer = 300;
#else
        obj->timer = 500;
#endif
    }
    obj->draw = Legal_Draw;
    if (obj->timer != 0) {
        if (Obj_TickTimer(obj)) {
            obj->timer = 0;
        }
    }
#if defined(VERSION_PAL)
    if (obj->timer == 0 && (gContPressed[CONTROLLER_1] & MENU_BUTTONS)) {
#else
    if (obj->timer == 0 || (obj->timer < 400 && (gContPressed[CONTROLLER_1] & MENU_BUTTONS))) {
#endif
        Audio_PlaySfxAt(SFX0_UNK_37, 0, 0.0f, NULL, 0);
        obj->vars.saveMenu.unk_54 = 5000;
        SaveMenu_Step(obj, 1);
        Obj_DestroyType(1);
        gClearFramebuffer = TRUE;
    }
}

/* State: the developer screen, then a fade out. */
void DevScreen_State(Object *obj) {
    Object *pic;

    if (obj->vars.saveMenu.entered) {
        pic = Obj_Create(1, 0, 0, 0);
        pic->type = OBJ_TYPE_UNK_1;
        pic->image = gMenuResIds[RSLOT_DEV_PIC];
        pic->draw = ScrollingBackdrop_Draw;
        pic->priority = -1;
        gClearFramebuffer = FALSE;
        SetAllocTag(1);
        obj->vars.saveMenu.entered = FALSE;
        obj->timer = 500;
    }
    obj->draw = DevScreen_Draw;
    if (obj->timer != 0 && Obj_TickTimer(obj)) {
        obj->timer = 0;
    }
    if (!sDevScreenFading) {
        if (obj->timer == 0 || (obj->timer < 400 && (gContPressed[CONTROLLER_1] & MENU_BUTTONS))) {
            sDevScreenFading = TRUE;
            Fade_Start(1, 1);
        }
    } else if (gFadeState == 5) {
        sDevScreenFading = FALSE;
        obj->vars.saveMenu.unk_54 = 5000;
        SaveMenu_Step(obj, 1);
        obj->draw = Obj_NoOp;
        Obj_DestroyType(1);
        gClearFramebuffer = TRUE;
    }
}

/* Creates the save-menu object (type 5) and clears the menu resource IDs. */
void SaveMenu_Create(void) {
    Object *obj = Obj_Create(5, 0, 0, 0);

    obj->vars.saveMenu.states = (void (**)(Object *))sSaveMenuStates;
    obj->priority = 15;
    if (D_800B4C30 == 0) {
        SaveMenu_Step(obj, 0);
    } else if (D_800B4C30 == 1) {
        D_800B4C30 = 0;
    } else if (D_800B4C30 == 2) {
        D_800B4C30 = 0;
    } else if (D_800B4C30 == 3) {
        D_800B4C30 = 0;
    }
    obj->vars.saveMenu.unk_7C = 0;
    memset((char *)gMenuResIds, 0, sizeof(gMenuResIds));
}

/* No controller. */
void NoController_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(50, 0);   /* WARNING */
    MENU_LINE(100, 6);  /* No Nintendo 64 controller */
    MENU_LINE(110, 7);
    MENU_LINE(120, 8);
    MENU_LINE(130, 9);
    MENU_LINE(140, 10);
}

/* Legal screen. */
void Legal_Draw(Object *obj) {
    DRAW_MENU_BG();
    DrawImageCI8Plain(rsc_get_data(gMenuResIds[RSLOT_LEGAL_PIC]),
                  rsc_get_data(gMenuResIds[RSLOT_LEGAL_TLUT]), 109, 17, 1, 0, 0, 96, 107);
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(133, 11); /* (c) 2000 Titus */
    MENU_LINE(148, 1);  /* Hercules: The Legendary Journeys */
    MENU_LINE(158, 2);
    MENU_LINE(168, 3);
    MENU_LINE(178, 4);
    MENU_LINE(188, 5);
    MENU_LINE(198, 12); /* All rights reserved. */
    MENU_LINE(213, 13); /* LICENSED BY NINTENDO */
}

/* Developer screen. */
void DevScreen_Draw(Object *obj) {
    DRAW_MENU_BG();
    DrawImageCI8Plain(rsc_get_data(gMenuResIds[RSLOT_DEV_PIC]),
                  rsc_get_data(gMenuResIds[RSLOT_DEV_TLUT]), 109, 34, 1, 0, 0, 96, 162);
    Text_SetFont(0);
    MENU_LINE(206, 14); /* Developed by Player 1, Inc. */
}

/* Moves the menu cursor over `count` items with the stick or the D-pad (wrapping); the first
 * move is immediate, then one every 25 ticks while held. */
void Menu_MoveCursor(Object *obj, s32 count) {
    if (ABS(gContStickX[CONTROLLER_1]) < 20 && ABS(gContStickY[CONTROLLER_1]) < 20) {
        obj->timer = 0;
    }
    if (Obj_TickTimer(obj)) {
        obj->timer = 0;
        if ((gContPressed[CONTROLLER_1] & U_JPAD) || gContStickY[CONTROLLER_1] > 30) {
            if (--obj->vars.saveMenu.cursor < 0) {
                obj->vars.saveMenu.cursor = count - 1;
            }
        } else if ((gContPressed[CONTROLLER_1] & D_JPAD) || gContStickY[CONTROLLER_1] < -30) {
            if (++obj->vars.saveMenu.cursor >= count) {
                obj->vars.saveMenu.cursor = 0;
            }
        } else {
            return;
        }
        Audio_PlaySfxAt(SFX0_UNK_43, 0, 0.0f, NULL, 0);
        obj->timer = 25;
        obj->vars.saveMenu.cursorTime = gTimeTicks;
    }
}

/* Text color of menu item `item`: red when selected, grey otherwise. */
void Menu_SetItemColor(Object *obj, s32 item) {
    if (obj->vars.saveMenu.cursor == item) {
        Text_SetColor(175, 0, 0);
    } else {
        Text_SetColor(80, 80, 80);
    }
}

/* Rumble Pak / Controller Pak notice. */
void PakNotice_Draw(Object *obj) {
    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(35, 0);           /* WARNING */
    Text_SetFont(0);
    MENU_LINE(75, 18);          /* Hercules supports */
    MENU_LINE(85, 19);
    MENU_LINE(95, 20);
    MENU_LINE(115, 21);         /* Insert and remove the Controller */
    MENU_LINE(125, 22);
    MENU_LINE(135, 23);
    MENU_ITEM(obj, 0, 185, 17); /* Press START to continue. */
}

/* Note manager: draws the 16 notes of the Controller Pak and deletes one with A then B.
 * The note states are read through gPakNoteErrRecs (save.h). */
void NoteMenu_Draw(Object *obj) {
    s32 i;
    s32 y;
    char *name;

    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(18, 38); /* Controller Pak menu */
    Text_SetPos(50, 28);
    Text_Puts(Strings_Get(gSystemStrings, 39)); /* Note Name */
    Text_SetPos(224, 28);
    Text_Puts(Strings_Get(gSystemStrings, 40)); /* Ext */
    Text_SetPos(245, 28);
    Text_Puts(Strings_Get(gSystemStrings, 41)); /* Pages */
#if defined(VERSION_PAL)
    Text_SetPos(150, 202);
#else
    Text_SetPos(180, 202);
#endif
    Text_Puts(Strings_Get(gSystemStrings, 42)); /* Pages Free */
    Text_SetPos(265, 202);
    Text_PutInt(Pak_GetFreeBytes() / 256);
    Text_SetPos(160, 212);
    if (!sNoteDeleteAsked) {
        if (obj->vars.saveMenu.cursor < 16) {
            Text_PutsCentered(Strings_Get(gSystemStrings, 43)); /* Press A Button to delete note */
        }
        if (obj->vars.saveMenu.cursor == 16) {
            Text_PutsCentered(Strings_Get(gSystemStrings, 44)); /* Press A Button to exit */
        }
    } else {
        Text_PutsCentered(Strings_Get(gSystemStrings, 45)); /* Press B Button to confirm deletion */
    }
    Text_SetColor(255, 255, 255);
    for (i = 0; i < 16; i++) {
        y = i * 10 + 40;
        Menu_SetItemColor(obj, i);
        Text_SetPos(33, y);
        Text_PutInt(i + 1);
        if (gPakNoteErrRecs[i].err == 0) {
            Text_SetPos(50, y);
            name = Pak_DecodeName(gPakNotes[i].game_name, 16);
            if (name[0] == '\0') {
                Text_Puts("********");
            } else {
                Text_Puts(name);
            }
            Text_SetPos(230, y);
            Text_Puts(Pak_DecodeName(gPakNotes[i].ext_name, 1));
            Text_SetPos(245, y);
            Text_PutInt(gPakNotes[i].file_size >> 8);
        } else {
            Text_SetPos(50, y);
            Text_Puts(Strings_Get(gSystemStrings, 46)); /* EMPTY NOTE */
        }
    }
    Menu_SetItemColor(obj, 16);
    Text_SetPos(40, 202);
    Text_Puts(Strings_Get(gSystemStrings, 47)); /* EXIT */

    Menu_MoveCursor(obj, 17);
    if (gContPressed[CONTROLLER_1] & A_BUTTON) {
        if (obj->vars.saveMenu.cursor < 16 && gPakNoteErrRecs[obj->vars.saveMenu.cursor].err == 0) {
            Audio_PlaySfxAt(SFX0_UNK_136, 0, 0.0f, NULL, 0);
            sNoteDeleteAsked = TRUE;
            sNoteToDelete = obj->vars.saveMenu.cursor;
        }
    }
    if (gContPressed[CONTROLLER_1] & B_BUTTON) {
        if (obj->vars.saveMenu.cursor == sNoteToDelete) {
            Mempak_ClearDamaged();
            Pak_PollPlugged(CONTROLLER_1);
            gPakReady = 0;
            if (Pak_Identify() == 1) {
                Pak_DeleteNote(obj->vars.saveMenu.cursor);
                SAVE_CLEAR();
            }
            Audio_PlaySfxAt(SFX0_UNK_134, 0, 0.0f, NULL, 0);
        }
        sNoteToDelete = -1;
        sNoteDeleteAsked = FALSE;
    }
    if (sNoteToDelete != -1 && obj->vars.saveMenu.cursor != sNoteToDelete && sNoteDeleteAsked == TRUE) {
        sNoteToDelete = -1;
        sNoteDeleteAsked = FALSE;
    }
}

/* Saves the game state into slot `slot` and writes it to the Controller Pak.
 * Returns Pak_WriteFile's result, or 0 when no pak is plugged in. */
s32 Save_WriteSlot(s32 slot) {
    s32 i;

    __builtin_memcpy(&gSaveFile[slot], "hercdatafile44", 15);
    if (gCurrentArea != AREA_TITLELEV) {
        gSaveFile[slot].area = gCurrentArea;
        gSaveFile[slot].playerType = gPlayer->vid;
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
        gSaveFile[slot].health[0] = gPlayerHealthByType[0];
        gSaveFile[slot].health[1] = gPlayerHealthByType[1];
        gSaveFile[slot].health[2] = gPlayerHealthByType[2];
        gSaveFile[slot].pos[0] = gPlayer->worldPos[0];
        gSaveFile[slot].pos[1] = gPlayer->worldPos[1];
        gSaveFile[slot].pos[2] = gPlayer->worldPos[2];
        gSaveFile[slot].unk_30 = gPlayer->rotX;
        gSaveFile[slot].heading = gPlayer->rotY;
        gSaveFile[slot].unk_38 = gPlayer->rotZ;
    }
    for (i = 0; i < 91; i++) {
        gSaveFile[slot].itemCounts[i] = gItems[i].count;
    }
    __builtin_memcpy(&gSaveFile[slot].dialogVars, &gDialogVars, sizeof(gDialogVars));
    __builtin_memcpy(&gSaveFile[slot].camera, &gSavedCamera, sizeof(gSavedCamera));
    gSaveFile[slot].unk_4B8 = gSavedCameraHold;
    gSaveFile[slot].unk_4BC[0] = gSavedCameraHoldPos[0];
    gSaveFile[slot].unk_4BC[1] = gSavedCameraHoldPos[1];
    gSaveFile[slot].unk_4BC[2] = gSavedCameraHoldPos[2];
    gSaveFile[slot].unk_4C8 = gSavedCameraAutoTurn;
    gSaveFile[slot].unk_4CC = gSavedCameraRecenterBlocked;
    gSaveFile[slot].unk_4D0 = gSavedStickIdleFrames;
    gSaveFile[slot].unk_4D4 = gSavedCameraDist0;
    gSaveFile[slot].unk_4D8 = gSavedCameraDist1;
    gSaveFile[slot].unk_4DC = gSavedCameraDist2;
    gSaveFile[slot].unk_4E0 = gSavedCameraDist3;
    gSaveFile[slot].unk_4E4 = gSavedCameraSnap;
    gSaveFile[slot].unk_4E8 = gSavedCameraBlockedFrames;
    gSaveFile[slot].language = gLanguage;
    if (!Pak_IsPlugged(CONTROLLER_1)) {
        return 0;
    }
    return Pak_WriteFile("HERCULES", &gSaveFile[slot], sizeof(SaveSlot), slot);
}

/* Reads the save file from the Controller Pak (or clears it) and takes the language from it. */
s32 Save_ReadFile(void) {
    char unused[256];
    s32 ok;
    s32 i;

    if (Pak_IsPlugged(CONTROLLER_1)) {
        if (Pak_ReadFile("HERCULES", gSaveFile, sizeof(gSaveFile))) {
            ok = TRUE;
            sSaveFileRead = ok;
            for (i = 0; i < 3; i++) {
                if (gSaveFile[i].area <= 0) {
                    gSaveFile[i].sfxLevel = 13;
                    gSaveFile[i].musicLevel = 7;
                    gSaveFile[i].language = 0;
                    if (gLanguage == 0) {
                        gLanguage = gSaveFile[i].language;
                    }
                } else {
                    gLanguage = gSaveFile[i].language;
                }
            }
            goto end;
        }
        ok = FALSE;
        sSaveFileRead = FALSE;
        SAVE_CLEAR();
    } else {
        ok = FALSE;
        SAVE_CLEAR();
        gSaveFile[0].language = gSaveFile[1].language = gSaveFile[2].language = 0;
    }
    gSaveFile[0].language = gSaveFile[1].language = gSaveFile[2].language = 0;
    gLanguage = 0;
end:
    return ok;
}

#if defined(VERSION_PAL)
/* Shown instead of the menus on a console that is not PAL. */
void RegionLockout_Draw(Object *obj) {
    Text_SetFont(0);
    Text_SetColorRGBA(255, 255, 255, 255);
    Text_SetPos(160, 106);
    Text_PutsCentered("This game is not designed");
    Text_SetPos(160, 120);
    Text_PutsCentered("for use on this system.");
}

/* State: goes on to the menus only on a PAL console. */
void RegionCheck_State(Object *obj) {
    if (obj->vars.saveMenu.entered) {
        obj->vars.saveMenu.entered = FALSE;
        gFogR = gFogG = gFogB = 0;
    }
    if (osTvType != OS_TV_PAL) {
        obj->draw = RegionLockout_Draw;
    } else {
        SaveMenu_Step(obj, 1);
    }
}
#endif
