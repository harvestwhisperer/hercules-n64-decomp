#include "common.h"
#include "src/game/audio.h"
#include "src/game/dialog.h"
#include "src/game/fade.h"
#include "src/game/main.h"
#include "src/game/memory.h"
#include "src/game/object.h"
#include "src/game/resource.h"
#include "src/game/rsc.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/cont.h"
#include "src/game/tu_1FCA0.h"
#include "src/game/tu_26510.h"
#include "src/game/save.h"
#include "types/unknown.h"

/* Resources: the menu background (328x240 CI8) and its TLUT, the pictures of the legal screen
 * (96x107) and of the developer screen (96x162), and the system messages (+ language). */
#if defined(VERSION_PAL)
#define RES_MENU_BG 0x34D
#define RES_MENU_TLUT 0x34C
#define RES_LEGAL_PIC 0x824
#define RES_DEV_PIC 0x669
#define RES_SYSTEM_STRINGS 0x783
#elif defined(VERSION_P1999)
#define RES_MENU_BG 0x36B
#define RES_MENU_TLUT 0x36A
#define RES_LEGAL_PIC 0x842
#define RES_DEV_PIC 0x688
#define RES_SYSTEM_STRINGS 0x7A2
#elif defined(VERSION_P2000)
#define RES_MENU_BG 0x36B
#define RES_MENU_TLUT 0x36A
#define RES_LEGAL_PIC 0x842
#define RES_DEV_PIC 0x688
#define RES_SYSTEM_STRINGS 0x7A2
#else
#define RES_MENU_BG 0x36B
#define RES_MENU_TLUT 0x36A
#define RES_LEGAL_PIC 0x844
#define RES_DEV_PIC 0x688
#define RES_SYSTEM_STRINGS 0x7A2
#endif

/* Slots of gMenuResIds */
#define RSLOT_MENU_BG 0
#define RSLOT_MENU_TLUT 1
#define RSLOT_LEGAL_PIC 20
#define RSLOT_LEGAL_TLUT 21
#define RSLOT_DEV_PIC 22
#define RSLOT_DEV_TLUT 23

/* Sound effects */
#define SFX_SELECT 0x25
#define SFX_MOVE 0x2B
#define SFX_DELETE 0x86
#define SFX_DELETE_ASK 0x88

/* The save-menu object: a state machine over the table at `states` (sSaveMenuStates). */
#define state unk_30   /* index of the current state */
#define states unk_34  /* state table */
#define cursor unk_38  /* selected menu item */
#define entered unk_3C /* set on entering a state */
#define STATE_TABLE(obj) ((void (**)(Object *))(obj)->states)

#define MENU_BUTTONS (A_BUTTON | START_BUTTON)

/* .data */
extern s32 D_800B4BD0;          /* Pak_GetFilesUsed() */
extern u8 sMenuTextColor[4];        /* menu text color */
extern s32 sSaveFileRead;          /* the save file was read */
extern s32 D_800B4BE4;          /* Controller Pak status (Pak_Identify) */
extern s32 sFirstPakCheck;
extern void *sSaveMenuStates[]; /* state functions, NULL-terminated */
extern s32 D_800B4C2C;          /* fade-out started */
extern s32 D_800B4C30;
extern s32 sNoteDeleteAsked;          /* note manager: deletion asked */
extern s32 sNoteToDelete;          /* note manager: note to delete; -1 = none */

/* Globals of other objects */
extern s32 D_800B4BBC;
extern s32 D_800BCA30;          /* system strings loaded */
extern s32 D_800BD2E0;
extern s32 gMenuResIds[40];      /* resource IDs of the front end and the menus */
extern s32 D_800BDA14;
extern s32 D_800BDA8C;
extern Object D_800BDB38;
extern s32 D_800BDCD8;
extern s32 D_800BDD5C;          /* effects volume */
extern f32 D_800BDDB8[3];
extern s32 D_800BDDCC, D_800BDDD4, D_800BDDD8, D_800BDDDC;
extern s32 gLanguage;          /* language */
extern s32 D_800C7EB4;
extern s32 D_800C8194;
extern s32 D_8015078C;
extern Unk_80150860 gSaveFile[3]; /* save file */

/* Controller and Controller Pak state (tu_1DEA0) */
extern s32 D_800AE024;
extern s32 D_800AE028;
extern s32 D_800AE040;          /* free bytes on the Controller Pak */
extern s32 gContHeld;          /* buttons held */
extern s32 gPakNoteErr[16];      /* per note: 0 = in use */
extern s32 gContStickX;          /* stick x */
extern s32 gContStickY;          /* stick y */
extern OSPfsState gPakNotes[16];

#if defined(VERSION_PAL)
extern s32 gFogR;
extern s32 gFogG;
extern s32 gFogB;
#endif

/* Clears the save file: three empty slots. */
#define SAVE_CLEAR()                                                                   \
    memset((char *)gSaveFile, 0, sizeof(gSaveFile));                                 \
    gSaveFile[0].unk_3C = gSaveFile[1].unk_3C = gSaveFile[2].unk_3C = 13;          \
    gSaveFile[0].unk_40 = gSaveFile[1].unk_40 = gSaveFile[2].unk_40 = 7

/* The background of every menu screen. */
#define DRAW_MENU_BG()                                                                 \
    func_800206C8(rsc_get_data(gMenuResIds[RSLOT_MENU_BG]),                             \
                  rsc_get_data(gMenuResIds[RSLOT_MENU_TLUT]), 0, 0, 1, 0, 0, 328, 240)

#define SET_MENU_TEXT_COLOR() \
    func_8001F1D4(sMenuTextColor[0], sMenuTextColor[1], sMenuTextColor[2], sMenuTextColor[3])

/* Centered line `n` of gSystemStrings at y. */
#define MENU_LINE(y, n)            \
    func_8001F3E4(160, y);         \
    Text_PutsCentered(Strings_Get(gSystemStrings, n))

/* Menu item `item` (highlighted when selected) showing line `n` at y. */
#define MENU_ITEM(obj, item, y, n) \
    Menu_SetItemColor(obj, item);      \
    MENU_LINE(y, n)

/* Moves `step` states on and enters that state. */
void SaveMenu_Step(Object *obj, s32 step) {
    void (*func)(Object *) = STATE_TABLE(obj)[obj->state += step];

    obj->entered = TRUE;
    obj->cursor = 0;
    obj->unk_170 = func;
}

/* Draws the full-screen picture obj->unk_1C. */
void func_80027340(Object *obj) {
    func_8001F8BC(obj->unk_1C, 0x400, 0x400, 0x7FFF);
}

/* State: loads the menu pictures; stays on the no-controller screen without controller 1. */
void NoController_State(Object *obj) {
    SetAllocTag(14);
    gMenuResIds[RSLOT_MENU_BG] = Resource_Load(RES_MENU_BG);
    gMenuResIds[RSLOT_MENU_TLUT] = Resource_Load(RES_MENU_TLUT);
    func_800205C8(rsc_get_data(gMenuResIds[RSLOT_MENU_TLUT]));
    gMenuResIds[RSLOT_LEGAL_PIC] = Resource_Load(RES_LEGAL_PIC);
    gMenuResIds[RSLOT_LEGAL_TLUT] = gMenuResIds[RSLOT_MENU_TLUT];
    gMenuResIds[RSLOT_DEV_PIC] = Resource_Load(RES_DEV_PIC);
    gMenuResIds[RSLOT_DEV_TLUT] = gMenuResIds[RSLOT_MENU_TLUT];
    if (obj->entered) {
        D_800A9310 = TRUE;
        obj->entered = FALSE;
    }
    if (Cont_IsConnected(0)) {
        obj->unk_20 = 200;
        SaveMenu_Step(obj, 1);
        return;
    }
    if (!D_800BCA30) {
        D_800BCA30 = TRUE;
        gSystemStringsId = Resource_Load(RES_SYSTEM_STRINGS);
        gSystemStrings = rsc_get_data(gSystemStringsId);
    }
    obj->update = NoController_Draw;
}

/* State: the Rumble Pak / Controller Pak notice until START. */
void PakNotice_State(Object *obj) {
    obj->update = PakNotice_Draw;
    if (gContPressed[0] & START_BUTTON) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        gContPressed[0] = 0;
        SaveMenu_Step(obj, 1);
    }
}

/* State: "insert a Rumble Pak now" menu; goes on once "Don't use" is chosen or a Rumble Pak
 * starts. */
void RumbleInsert_State(Object *obj) {
    obj->update = RumbleInsert_Draw;
    Menu_MoveCursor(obj, 2);
    if (gContPressed[0] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        if (obj->cursor == 0 || (obj->cursor == 1 && func_8001E5C8() == 14)) {
            obj->cursor = 0;
            SaveMenu_Step(obj, 1);
        }
        obj->update = SaveMenu_DrawBackground;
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

    obj->update = SaveMenu_DrawBackground;
    D_800AE024 = 0;
    Pak_PollPlugged(0);
    D_800AE028 = 0;
    D_800B4BE4 = Pak_Identify();
    switch (D_800B4BE4) {
        case 0:
        case 2:
            SAVE_CLEAR();
            SaveMenu_Step(obj, 1);
            break;
        case 1:
        case 3:
            Pak_Lock();
            D_800B4BD0 = Pak_GetFilesUsed(0);
            Pak_Unlock();
            if (D_800B4BD0 != 0) {
                Save_ReadFile();
                D_8015078C = 0;
            } else {
                SAVE_CLEAR();
            }
            if (!sSaveFileRead && (D_800B4BD0 == 16 || D_800AE040 / 256 < 16)) {
                full = TRUE;
            }
            if (D_800AE024) {
                SaveMenu_Step(obj, 2);
            } else if (full) {
                SaveMenu_Step(obj, 6);
            } else {
                if ((gContHeld & START_BUTTON) && sFirstPakCheck) {
                    Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
                    SaveMenu_Step(obj, 7);
                } else {
                    SaveMenu_Step(obj, 8);
                }
                sFirstPakCheck = FALSE;
            }
            break;
    }
    D_800C7FA0 = D_800BDD5C = 0x4850;
    D_800BDA1C = D_800BD464 = 0x26F0;
    Audio_SendCmd(0, D_800BD464); /* music volume */
    Audio_SendCmd(1, D_800BDD5C); /* effects volume */
    Audio_SendCmd(10, 0x30);
    Audio_SendCmd(11, 0x80);
    gSystemStringsId = Resource_Load(RES_SYSTEM_STRINGS + gLanguage);
    gSystemStrings = rsc_get_data(gSystemStringsId);
}

/* State: no Controller Pak: Retry / Continue without saving. */
void NoPak_State(Object *obj) {
    obj->update = NoPak_Draw;
    Menu_MoveCursor(obj, 2);
    if (gContPressed[0] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        switch (obj->cursor) {
            case 0:
                SaveMenu_Step(obj, -1);
                break;
            case 1:
                SaveMenu_Step(obj, 7);
                break;
        }
        obj->update = SaveMenu_DrawBackground;
        obj->cursor = 0;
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
    obj->update = PakDamaged_Draw;
    Menu_MoveCursor(obj, 3);
    if (gContPressed[0] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        switch (obj->cursor) {
            case 0:
                SaveMenu_Step(obj, -2);
                break;
            case 1:
                SaveMenu_Step(obj, 1);
                break;
            case 2:
                Pak_ClearPlugged(0);
                SaveMenu_Step(obj, 6);
                break;
        }
        obj->update = SaveMenu_DrawBackground;
        obj->cursor = 0;
    }
}

/* State: "Are you sure?" before the repair: Retry / Attempt to repair / Continue. */
void PakRepairAsk_State(Object *obj) {
    obj->update = PakRepairAsk_Draw;
    Menu_MoveCursor(obj, 3);
    if (gContPressed[0] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        switch (obj->cursor) {
            case 0:
                SaveMenu_Step(obj, -3);
                break;
            case 1:
                if (Pak_Repair(0)) {
                    SaveMenu_Step(obj, 2);
                } else {
                    SaveMenu_Step(obj, 1);
                }
                break;
            case 2:
                Pak_ClearPlugged(0);
                SaveMenu_Step(obj, 5);
                break;
        }
        obj->update = SaveMenu_DrawBackground;
        obj->cursor = 0;
    }
}

/* State: repair succeeded: Manage the Controller Pak / Press START to continue. */
void PakRepairOk_State(Object *obj) {
    obj->update = PakRepairOk_Draw;
    Menu_MoveCursor(obj, 2);
    if (gContPressed[0] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        gContPressed[0] = 0;
        switch (obj->cursor) {
            case 0:
                SaveMenu_Step(obj, 3);
                break;
            case 1:
                SaveMenu_Step(obj, -4);
                break;
        }
        obj->update = SaveMenu_DrawBackground;
        obj->cursor = 0;
    }
}

/* State: repair failed: Retry / Continue without saving. */
void PakRepairFailed_State(Object *obj) {
    obj->update = PakRepairFailed_Draw;
    Menu_MoveCursor(obj, 2);
    if (gContPressed[0] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        switch (obj->cursor) {
            case 0:
                SaveMenu_Step(obj, -5);
                break;
            case 1:
                Pak_ClearPlugged(0);
                SaveMenu_Step(obj, 3);
                break;
        }
        obj->update = SaveMenu_DrawBackground;
        obj->cursor = 0;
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
    obj->update = PakFull_Draw;
    Menu_MoveCursor(obj, 3);
    if (gContPressed[0] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        switch (obj->cursor) {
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
        obj->update = SaveMenu_DrawBackground;
        obj->cursor = 0;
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
    obj->update = NoteMenu_Draw;
    if ((gContPressed[0] & MENU_BUTTONS) && obj->cursor == 16) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        obj->update = SaveMenu_DrawBackground;
        SaveMenu_Step(obj, -7);
    }
}

/* State: pulses the clear color red until A or START (skipped when D_800B4BBC is 0). */
void func_800288EC(Object *obj) {
    if (obj->entered && !D_800B4BBC) {
        SaveMenu_Step(obj, 1);
        return;
    }
    SetClearColor(func_8001C6E4(64, D_800A952C * 800) + 128, 0, 0);
    if (gContPressed[0] & MENU_BUTTONS) {
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        SaveMenu_Step(obj, 1);
        SetClearColor(0, 0, 0);
    }
}

/* State: the last one: stops drawing and frees the menu resources. */
void SaveMenu_End(Object *obj) {
    if (obj->entered) {
        obj->entered = FALSE;
        obj->unk_50 = 0;
        obj->update = Obj_NoOp;
        func_8000A418();
    }
}

/* State: the legal screen, for a while or until A or START. */
void Legal_State(Object *obj) {
    Object *pic;

    if (obj->entered) {
        pic = Obj_Create(1, 0, 0, 0);
        pic->type = 1;
        pic->unk_1C = gMenuResIds[RSLOT_LEGAL_PIC];
        pic->update = func_80027340;
        pic->priority = -1;
        D_800A9310 = FALSE;
        SetAllocTag(1);
        obj->entered = FALSE;
#if defined(VERSION_PAL)
        obj->unk_20 = 300;
#else
        obj->unk_20 = 500;
#endif
    }
    obj->update = Legal_Draw;
    if (obj->unk_20 != 0) {
        if (Obj_TickTimer(obj)) {
            obj->unk_20 = 0;
        }
    }
#if defined(VERSION_PAL)
    if (obj->unk_20 == 0 && (gContPressed[0] & MENU_BUTTONS)) {
#else
    if (obj->unk_20 == 0 || (obj->unk_20 < 400 && (gContPressed[0] & MENU_BUTTONS))) {
#endif
        Audio_PlaySfxAt(SFX_SELECT, 0, 0.0f, NULL, 0);
        obj->unk_54 = 5000;
        SaveMenu_Step(obj, 1);
        Obj_DestroyType(1);
        D_800A9310 = TRUE;
    }
}

/* State: the developer screen, then a fade out. */
void DevScreen_State(Object *obj) {
    Object *pic;

    if (obj->entered) {
        pic = Obj_Create(1, 0, 0, 0);
        pic->type = 1;
        pic->unk_1C = gMenuResIds[RSLOT_DEV_PIC];
        pic->update = func_80027340;
        pic->priority = -1;
        D_800A9310 = FALSE;
        SetAllocTag(1);
        obj->entered = FALSE;
        obj->unk_20 = 500;
    }
    obj->update = DevScreen_Draw;
    if (obj->unk_20 != 0 && Obj_TickTimer(obj)) {
        obj->unk_20 = 0;
    }
    if (!D_800B4C2C) {
        if (obj->unk_20 == 0 || (obj->unk_20 < 400 && (gContPressed[0] & MENU_BUTTONS))) {
            D_800B4C2C = TRUE;
            Fade_Start(1, 1);
        }
    } else if (gFadeState == 5) {
        D_800B4C2C = FALSE;
        obj->unk_54 = 5000;
        SaveMenu_Step(obj, 1);
        obj->update = Obj_NoOp;
        Obj_DestroyType(1);
        D_800A9310 = TRUE;
    }
}

/* Creates the save-menu object (type 5) and clears the menu resource IDs. */
void SaveMenu_Create(void) {
    Object *obj = Obj_Create(5, 0, 0, 0);

    obj->states = (s32)sSaveMenuStates;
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
    obj->unk_7C = 0;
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
    func_800206C8(rsc_get_data(gMenuResIds[RSLOT_LEGAL_PIC]),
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
    func_800206C8(rsc_get_data(gMenuResIds[RSLOT_DEV_PIC]),
                  rsc_get_data(gMenuResIds[RSLOT_DEV_TLUT]), 109, 34, 1, 0, 0, 96, 162);
    Text_SetFont(0);
    MENU_LINE(206, 14); /* Developed by Player 1, Inc. */
}

/* Moves the menu cursor over `count` items with the stick or the D-pad (wrapping); the first
 * move is immediate, then one every 25 ticks while held. */
void Menu_MoveCursor(Object *obj, s32 count) {
    if (ABS(gContStickX) < 20 && ABS(gContStickY) < 20) {
        obj->unk_20 = 0;
    }
    if (Obj_TickTimer(obj)) {
        obj->unk_20 = 0;
        if ((gContPressed[0] & U_JPAD) || gContStickY > 30) {
            if (--obj->cursor < 0) {
                obj->cursor = count - 1;
            }
        } else if ((gContPressed[0] & D_JPAD) || gContStickY < -30) {
            if (++obj->cursor >= count) {
                obj->cursor = 0;
            }
        } else {
            return;
        }
        Audio_PlaySfxAt(SFX_MOVE, 0, 0.0f, NULL, 0);
        obj->unk_20 = 25;
        obj->unk_4C.w = D_800A952C;
    }
}

/* Text color of menu item `item`: red when selected, grey otherwise. */
void Menu_SetItemColor(Object *obj, s32 item) {
    if (obj->cursor == item) {
        func_8001F21C(175, 0, 0);
    } else {
        func_8001F21C(80, 80, 80);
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
 * The ROM indexes the arrays in the loop with i * 4 and i * 0x20 (one register each); this
 * version makes pointer induction variables and needs two more saved registers. */
#ifdef NON_MATCHING
void NoteMenu_Draw(Object *obj) {
    s32 i;
    s32 y;
    char *name;

    DRAW_MENU_BG();
    SET_MENU_TEXT_COLOR();
    Text_SetFont(0);
    MENU_LINE(18, 38); /* Controller Pak menu */
    func_8001F3E4(50, 28);
    Text_Puts(Strings_Get(gSystemStrings, 39)); /* Note Name */
    func_8001F3E4(224, 28);
    Text_Puts(Strings_Get(gSystemStrings, 40)); /* Ext */
    func_8001F3E4(245, 28);
    Text_Puts(Strings_Get(gSystemStrings, 41)); /* Pages */
#if defined(VERSION_PAL)
    func_8001F3E4(150, 202);
#else
    func_8001F3E4(180, 202);
#endif
    Text_Puts(Strings_Get(gSystemStrings, 42)); /* Pages Free */
    func_8001F3E4(265, 202);
    Text_PutInt(Pak_GetFreeBytes() / 256);
    func_8001F3E4(160, 212);
    if (!sNoteDeleteAsked) {
        if (obj->cursor < 16) {
            Text_PutsCentered(Strings_Get(gSystemStrings, 43)); /* Press A Button to delete note */
        }
        if (obj->cursor == 16) {
            Text_PutsCentered(Strings_Get(gSystemStrings, 44)); /* Press A Button to exit */
        }
    } else {
        Text_PutsCentered(Strings_Get(gSystemStrings, 45)); /* Press B Button to confirm deletion */
    }
    func_8001F21C(255, 255, 255);
    for (i = 0, y = 40; i < 16; i++, y += 10) {
        Menu_SetItemColor(obj, i);
        func_8001F3E4(33, y);
        Text_PutInt(i + 1);
        if (gPakNoteErr[i] == 0) {
            func_8001F3E4(50, y);
            name = Pak_DecodeName(gPakNotes[i].game_name, 16);
            if (name[0] == '\0') {
                name = "********";
            }
            Text_Puts(name);
            func_8001F3E4(230, y);
            Text_Puts(Pak_DecodeName(gPakNotes[i].ext_name, 1));
            func_8001F3E4(245, y);
            Text_PutInt(gPakNotes[i].file_size >> 8);
        } else {
            func_8001F3E4(50, y);
            Text_Puts(Strings_Get(gSystemStrings, 46)); /* EMPTY NOTE */
        }
    }
    Menu_SetItemColor(obj, 16);
    func_8001F3E4(40, 202);
    Text_Puts(Strings_Get(gSystemStrings, 47)); /* EXIT */

    Menu_MoveCursor(obj, 17);
    if (gContPressed[0] & A_BUTTON) {
        if (obj->cursor < 16 && gPakNoteErr[obj->cursor] == 0) {
            Audio_PlaySfxAt(SFX_DELETE_ASK, 0, 0.0f, NULL, 0);
            sNoteDeleteAsked = TRUE;
            sNoteToDelete = obj->cursor;
        }
    }
    if (gContPressed[0] & B_BUTTON) {
        if (obj->cursor == sNoteToDelete) {
            func_8001E6A4();
            Pak_PollPlugged(0);
            D_800AE028 = 0;
            if (Pak_Identify() == 1) {
                Pak_DeleteNote(obj->cursor);
                SAVE_CLEAR();
            }
            Audio_PlaySfxAt(SFX_DELETE, 0, 0.0f, NULL, 0);
        }
        sNoteToDelete = -1;
        sNoteDeleteAsked = FALSE;
    }
    if (sNoteToDelete != -1 && obj->cursor != sNoteToDelete && sNoteDeleteAsked == TRUE) {
        sNoteToDelete = -1;
        sNoteDeleteAsked = FALSE;
    }
}
#else
INCLUDE_ASM("src/game/save", NoteMenu_Draw);
#endif

/* Saves the game state into slot `slot` and writes it to the Controller Pak.
 * The ROM keeps &gSaveFile[0].unk_320 in $s2 and derives the file pointer from it;
 * otherwise the same code. */
#ifdef NON_MATCHING
s32 Save_WriteSlot(s32 slot) {
    s32 i;

    __builtin_memcpy(&gSaveFile[slot], "hercdatafile44", 15);
    i = 0;
    if (D_800BCC58 != 0x2C) {
        gSaveFile[slot].unk_10 = D_800BCC58;
        gSaveFile[slot].unk_14 = D_800BD2D0->unk_10;
        switch (D_800BD2D0->unk_10) {
            case 1:
            case 2:
                D_800BD450[0] = D_800BD2D0->unk_B4;
                break;
            case 3:
            case 4:
                D_800BD450[1] = D_800BD2D0->unk_B4;
                break;
            case 5:
                D_800BD450[2] = D_800BD2D0->unk_B4;
                break;
        }
        gSaveFile[slot].unk_18[0] = D_800BD450[0];
        gSaveFile[slot].unk_18[1] = D_800BD450[1];
        gSaveFile[slot].unk_18[2] = D_800BD450[2];
        gSaveFile[slot].unk_24[0] = D_800BD2D0->unk_FC[0];
        gSaveFile[slot].unk_24[1] = D_800BD2D0->unk_FC[1];
        gSaveFile[slot].unk_24[2] = D_800BD2D0->unk_FC[2];
        gSaveFile[slot].unk_30 = D_800BD2D0->unk_4;
        gSaveFile[slot].unk_34 = D_800BD2D0->unk_8;
        gSaveFile[slot].unk_38 = D_800BD2D0->unk_C;
        i = 0;
    }
    for (; i < 91; i++) {
        gSaveFile[slot].unk_44[i] = gItems[i][0];
    }
    gSaveFile[slot].unk_1B0 = gDialogVars;
    gSaveFile[slot].unk_320 = D_800BDB38;
    gSaveFile[slot].unk_4B8 = D_800C8194;
    gSaveFile[slot].unk_4BC[0] = D_800BDDB8[0];
    gSaveFile[slot].unk_4BC[1] = D_800BDDB8[1];
    gSaveFile[slot].unk_4BC[2] = D_800BDDB8[2];
    gSaveFile[slot].unk_4C8 = D_800BDA14;
    gSaveFile[slot].unk_4CC = D_800BD2E0;
    gSaveFile[slot].unk_4D0 = D_800C7EB4;
    gSaveFile[slot].unk_4D4 = D_800BDDCC;
    gSaveFile[slot].unk_4D8 = D_800BDDD4;
    gSaveFile[slot].unk_4DC = D_800BDDD8;
    gSaveFile[slot].unk_4E0 = D_800BDDDC;
    gSaveFile[slot].unk_4E4 = D_800BDA8C;
    gSaveFile[slot].unk_4E8 = D_800BDCD8;
    gSaveFile[slot].unk_4EC = gLanguage;
    if (Pak_IsPlugged(0)) {
        return Pak_WriteFile("HERCULES", &gSaveFile[slot], sizeof(Unk_80150860), slot);
    }
    return 0;
}
#else
INCLUDE_ASM("src/game/save", Save_WriteSlot);
#endif

/* Reads the save file from the Controller Pak (or clears it) and takes the language from it.
 * Only the return-value copy is scheduled earlier than in the ROM. */
#ifdef NON_MATCHING
s32 Save_ReadFile(void) {
    char unused[0x100];
    s32 ok;
    s32 i;

    if (Pak_IsPlugged(0)) {
        if (Pak_ReadFile("HERCULES", gSaveFile, sizeof(gSaveFile))) {
            ok = TRUE;
            sSaveFileRead = ok;
            for (i = 0; i < 3; i++) {
                if (gSaveFile[i].unk_10 <= 0) {
                    gSaveFile[i].unk_3C = 13;
                    gSaveFile[i].unk_40 = 7;
                    gSaveFile[i].unk_4EC = 0;
                    if (gLanguage == 0) {
                        gLanguage = gSaveFile[i].unk_4EC;
                    }
                } else {
                    gLanguage = gSaveFile[i].unk_4EC;
                }
            }
            return ok;
        }
        ok = FALSE;
        sSaveFileRead = FALSE;
        SAVE_CLEAR();
    } else {
        ok = FALSE;
        SAVE_CLEAR();
        gSaveFile[0].unk_4EC = gSaveFile[1].unk_4EC = gSaveFile[2].unk_4EC = 0;
    }
    gSaveFile[0].unk_4EC = gSaveFile[1].unk_4EC = gSaveFile[2].unk_4EC = 0;
    gLanguage = 0;
    return ok;
}
#else
INCLUDE_ASM("src/game/save", Save_ReadFile);
#endif

static const char D_800018CC[] = "HERCULES";

INCLUDE_RODATA("src/game/save", jtbl_800018D8);

#if defined(VERSION_PAL)
/* Shown instead of the menus on a console that is not PAL. */
void RegionLockout_Draw(Object *obj) {
    Text_SetFont(0);
    func_8001F28C(255, 255, 255, 255);
    func_8001F3E4(160, 106);
    Text_PutsCentered("This game is not designed");
    func_8001F3E4(160, 120);
    Text_PutsCentered("for use on this system.");
}

/* State: goes on to the menus only on a PAL console. */
void RegionCheck_State(Object *obj) {
    if (obj->entered) {
        obj->entered = FALSE;
        gFogR = gFogG = gFogB = 0;
    }
    if (osTvType != OS_TV_PAL) {
        obj->update = RegionLockout_Draw;
    } else {
        SaveMenu_Step(obj, 1);
    }
}
#endif
