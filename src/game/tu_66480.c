#include "common.h"
#include "src/game/dialog.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1DEA0.h"
#include "src/game/tu_304C0.h"
#include "src/game/tu_66480.h"

extern s32 D_801517DC;
extern s32 D_801517E0;
extern s32 D_801517E4;
extern s32 D_801517E8;
extern s32 D_80151F0C;
extern s32 D_80151F10;
extern s32 D_80151F14;

extern char D_80004FB0[];

/* Tests the triggers of the given kind (0 = all) that have not fired; for each that fires,
 * starts its dialog and calls its callback. Kinds 3-7 never fire for player characters 1/2
 * while unk_4C or unk_50 is set. */
void Trigger_Update(s32 kind) {
    s32 i;
    s32 fire;
    s32 dist;
    char *dialog;

    for (i = 0; i < gTriggerCount; i++) {
        fire = FALSE;
        if ((gTriggers[i].kind == kind || kind == 0) && !gTriggers[i].done) {
            if (gTriggers[i].kind == 1) {
                fire = gTriggers[i].unk_C != 0;
            }
            if (gTriggers[i].kind == 3) {
                if (func_8002F8C0(D_800BD2D0, gTriggers[i].obj, 1, 1) <= gTriggers[i].range &&
                    func_80030F68(D_800BD2D0, gTriggers[i].obj, 0x5000, 0)) {
                    fire = TRUE;
                }
                if ((D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) &&
                    (D_800BD2D0->unk_4C.w != 0 || D_800BD2D0->unk_50 != 0)) {
                    fire = FALSE;
                }
            }
            if (gTriggers[i].kind == 4) {
                if (func_8002F98C(D_800BD2D0, gTriggers[i].unk_14, gTriggers[i].unk_1C) <=
                    gTriggers[i].range) {
                    fire = TRUE;
                }
                if ((D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) &&
                    (D_800BD2D0->unk_4C.w != 0 || D_800BD2D0->unk_50 != 0)) {
                    fire = FALSE;
                }
            }
            if (gTriggers[i].kind == 5) {
                if (func_8002F9F0(D_800BD2D0, gTriggers[i].unk_14, gTriggers[i].unk_18,
                                  gTriggers[i].unk_1C) <= gTriggers[i].range) {
                    fire = TRUE;
                }
                if ((D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) &&
                    (D_800BD2D0->unk_4C.w != 0 || D_800BD2D0->unk_50 != 0)) {
                    fire = FALSE;
                }
            }
            if (gTriggers[i].kind == 2 && D_8014606C != 0) {
                fire = TRUE;
            }
            if (gTriggers[i].kind == 6) {
                if (D_8014606C != 0 && func_80030F68(D_800BD2D0, gTriggers[i].obj, 0x5000, 0)) {
                    if (gTriggers[i].obj->type == 0x18 && gTriggers[i].obj->unk_130 == 0.0f) {
                        dist = func_8002F8C0(D_800BD2D0, gTriggers[i].obj, 0, 1);
                    } else {
                        dist = func_8002F8C0(D_800BD2D0, gTriggers[i].obj, 1, 1);
                    }
                    if (dist <= gTriggers[i].range) {
                        gTriggers[i].unk_C = 1;
                        fire = TRUE;
                    }
                }
                if ((D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) &&
                    (D_800BD2D0->unk_4C.w != 0 || D_800BD2D0->unk_50 != 0)) {
                    fire = FALSE;
                }
            }
            if (gTriggers[i].kind == 7) {
                if (D_8014606C != 0 &&
                    func_8002F8C0(D_800BD2D0, gTriggers[i].obj, 1, 1) <= gTriggers[i].range &&
                    func_800311B4(D_800BD2D0, gTriggers[i].obj, 0x5000)) {
                    gTriggers[i].unk_C = 1;
                    fire = TRUE;
                }
                if ((D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) &&
                    (D_800BD2D0->unk_4C.w != 0 || D_800BD2D0->unk_50 != 0)) {
                    fire = FALSE;
                }
            }
        }
        if (fire) {
            dialog = gTriggers[i].dialog;
            if (strlen(dialog) != 0 && Dialog_LoadByName(dialog) != 0) {
                s32 *buttons = &D_801033C0;

                *buttons &= ~0x8000;
            }
            if (gTriggers[i].callback != NULL && gTriggers[i].obj != NULL) {
                gTriggers[i].callback(gTriggers[i].obj);
            }
            if (!gTriggers[i].repeat) {
                gTriggers[i].done = TRUE;
            }
        }
    }
}

/* Adds a trigger and returns its index; dialog may be NULL. */
s32 Trigger_Add(Object *obj, s32 kind, s32 repeat, s32 range, s32 arg4, char *dialog,
                   void (*callback)(Object *obj)) {
    gTriggers[gTriggerCount].kind = kind;
    gTriggers[gTriggerCount].repeat = repeat;
    gTriggers[gTriggerCount].done = FALSE;
    gTriggers[gTriggerCount].unk_C = 0;
    gTriggers[gTriggerCount].range = range;
    gTriggers[gTriggerCount].obj = obj;
    gTriggers[gTriggerCount].callback = callback;
    if (dialog != NULL) {
        strcpy(gTriggers[gTriggerCount].dialog, dialog);
    } else {
        gTriggers[gTriggerCount].dialog[0] = D_80004FB0[0];
    }
    return gTriggerCount++;
}

void func_80065E6C(void) {
    D_80151EEC = 0;
    D_80151EF4 = 0;
    D_801517F4 = 0;
    D_801517F8 = 0;
    D_80151EDC = 0;
    D_801517CC = 0;
    D_801517D0 = 0;
    D_801517EC = 0;
    D_801517F0 = 0;
    D_80151EAC = 0;
    D_80151F24 = 0;
    D_80151858 = 0;
    D_80151E5C = 0;
    D_80151EB0 = 0;
    D_80151F28 = 0;
    D_8015185C = 0;
    D_80151E60 = 0;
    D_80151E9C = 0;
    D_80151E58 = 0;
    D_801517D8 = 0;
    D_801517DC = 0;
    D_801517E0 = 0;
    D_801517E4 = 0;
    D_801517E8 = 0;
    D_80151ED0 = 0;
    D_80151ED4 = 0;
    D_80151ED8 = 0;
    D_80151EA0 = 0;
    D_80151F18 = 0;
    D_80151828 = 0;
    D_80151830 = 0;
    D_80151834 = 0;
    D_80151838 = 0;
    D_80151E7C = 0;
    D_80151E80 = 0;
    D_80151E84 = 0;
    D_80151E88 = 0;
    D_80151EA8 = 0;
    D_80151F1C = 0;
    D_80151E6C = 0;
    D_80151E8C = 0;
    D_80151E90 = 0;
    D_80151E94 = 0;
    D_80151E98 = 0;
    D_80151EF0 = NULL;
    D_80151EF8 = NULL;
    D_80151EFC = NULL;
    D_80151F20 = 0;
    D_801517C8 = 0;
    D_801517FC = 0;
    D_80151860 = 0;
    D_8015183C = 0;
    D_80151F30 = 0;
    D_80151EB4 = 0;
    D_80151F08 = 0;
    D_80151F0C = 0;
    D_80151F10 = 0;
    D_80151F14 = 0;
}

INCLUDE_RODATA("src/game/tu_66480", D_80004FB0);
