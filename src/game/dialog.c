#include "common.h"
#include "src/game/audio.h"
#include "src/game/camera.h"
#include "src/game/dialog.h"
#include "src/game/level.h"
#include "src/game/main.h"
#include "src/game/object.h"
#include "src/game/resource.h"
#include "src/game/rumble.h"
#include "src/game/save.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/cont.h"
#include "src/game/tu_1FCA0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/tu_3E260.h"

/* Dialog variables: the words of gDialogVars. */
#define DIALOG_VARS ((s32 *)&gDialogVars)
#define DIALOG_VAR_COUNT 0x5C
#define ITEM_COUNT 91

extern s32 gDialogFileRsc;              /* resource of the loaded dialog file, -1 = none */
extern DialogPrefix gDialogPrefixes[];   /* dialog name prefixes, ended by "POOPY" */
extern s32 gDialogFaceIds[];        /* face image resource, by face */
extern s32 gDialogFaceTlutIds[];    /* face TLUT resource, by face */
extern char *D_800B5F98[];          /* %CURRNAME: player name at [language * 5 + player type (1-5)] */
extern s16 gDialogTypeChars;              /* characters shown of the line being typed out */
extern s16 gDialogTypeLine;              /* line being typed out */
extern Object *D_801500C0;          /* object being animated by the dialog */
extern DialogFile *gDialogFile;      /* loaded dialog file */
extern char gDialogText[0x100];      /* text with its %TOKENS% expanded */
extern char D_80150240[0x100];
extern DialogLine gDialogLines[10];   /* laid-out text lines */
extern Dialog *gDialogs;          /* dialogs of the loaded file */
extern s32 gDialogFaceTlutRsc[29];          /* dialog face TLUT resources, -1 = not loaded */
extern char D_80004E2C[];           /* "" */

extern Object *D_800BCA38[];
extern s32 D_800BCC78;
extern Object *D_800BCCA4;
extern s32 D_800BCEBC;
extern s32 D_800BCF04;              /* dialog box TLUT resource */
extern s32 D_800BCF10;              /* dialog box image resource */
extern s32 D_800BCF1C;              /* "more" marker resource */
extern s32 D_800BCF20;              /* "end" marker resource */
extern s32 D_800BCF24;              /* choice marker resource */
extern s32 gDialogBoxShown;              /* a dialog box is shown */
extern s32 D_800BDB20;
extern Object *D_800BDD20;
extern s32 D_800BDDC4;              /* dialog box loaded for this unk_4 + 28; -1 = none */
extern s32 D_800BDE08;
extern s32 gLanguage;              /* language */
extern Object *gDialogObj;          /* dialog object (Dialog_CreateObject) */
extern s32 gContStickY;              /* stick y */
extern Object *D_80145F70[];
#if defined(VERSION_PAL)
extern s32 D_pal_800BE008;
#endif

/* Sets the item names from the string table of the current language. */
void Items_LoadNames(void) {
    char *names;
    s32 i;

#if defined(VERSION_PAL)
    names = rsc_get_data(Resource_Load(gLanguage + 1292));
#else
    names = rsc_get_data(Resource_Load(gLanguage + 1322));
#endif
    for (i = 0; i < ITEM_COUNT; i++) {
        gItemTable[i][0] = Strings_Get(names, i);
    }
}

/* Creates the dialog object; DisplayDialog runs it. */
Object *Dialog_CreateObject(void) {
    Object *obj = func_800267EC();

    obj->update = Obj_NoOp;
    obj->unk_170 = (void (*)(Object *))DisplayDialog;
    obj->priority = 13;
    obj->type = 10;
    obj->unk_30 = -1;
    obj->unk_2C = 0;
    obj->unk_34 = 0;
    obj->unk_38 = 0;
    obj->unk_20 = 18;
    return obj;
}

/* Loads dialog face `face` and its TLUT unless already loaded; returns whether it loaded them. */
s32 Dialog_LoadFace(s32 face) {
    if (gDialogFaceRsc[face] >= 0) {
        return FALSE;
    }
    gDialogFaceRsc[face] = Resource_Load(gDialogFaceIds[face]);
    gDialogFaceTlutRsc[face] = Resource_Load(gDialogFaceTlutIds[face]);
    func_800205F0(rsc_get_data(gDialogFaceTlutRsc[face]), 0xFF);
    return TRUE;
}

INCLUDE_RODATA("src/game/dialog", D_80004C50);

INCLUDE_RODATA("src/game/dialog", D_80004CC0);

/* Starts dialog `name`: loads the dialog file of its prefix and opens the dialog. Returns FALSE
 * when no dialog can start yet. */
s32 Dialog_LoadByName(char *name) {
    s32 found = FALSE;
    s32 rsc;
    s32 i;
    s32 tag;
    Dialog *dialogs;
    s32 unused[2];

#if defined(VERSION_PAL)
    if (!Dialog_CanStart(0)) {
#else
    if (!Dialog_CanStart()) {
#endif
        return FALSE;
    }
    Rumble_SendCmd(5, 0);
    tag = GetAllocTag();
    SetAllocTag(12);
#if defined(VERSION_PAL)
    D_800BCF1C = Resource_Load(0x7A8);
    D_800BCF20 = Resource_Load(0x7A6);
    D_800BCF24 = Resource_Load(0x7A5);
#else
    D_800BCF1C = Resource_Load(0x7C8);
    D_800BCF20 = Resource_Load(0x7C6);
    D_800BCF24 = Resource_Load(0x7C5);
#endif
    SetAllocTag(tag);
    i = 0;
    while (strcmp("POOPY", gDialogPrefixes[i].prefix) != 0) {
        if (strncmp(name, gDialogPrefixes[i].prefix, strlen(gDialogPrefixes[i].prefix)) == 0) {
            found = TRUE;
            rsc = gDialogPrefixes[i].rscBase + gLanguage;
            break;
        }
        i++;
    }
    if (!found) {
        fatal_error("Unknown dialog prefix:%s\n", name);
    }
    gDialogFileRsc = Resource_Load(rsc);
    gDialogFile = rsc_get_data(gDialogFileRsc);
    Dialog_Relocate(gDialogFile);
    dialogs = gDialogFile->dialogs;
    gDialogObj->unk_30 = -1;
    D_800BCCD0 = 1;
#if defined(VERSION_PAL)
    D_pal_800BE008 = 1;
#endif
    gDialogs = dialogs;
    for (i = 0; i < gDialogFile->count; i++) {
        if (strcmp(name, dialogs[i].name) == 0) {
            gDialogObj->unk_2C = 1;
            gDialogObj->unk_30 = i;
            break;
        }
    }
    if (gDialogObj->unk_30 == -1) {
        fatal_error("Unknown dialog:%s\n", name);
    }
    return TRUE;
}

/* Continues with dialog `idx` of the loaded file. */
Dialog *ChainDialog(s32 idx) {
    if (idx < 0 || idx >= gDialogFile->count) {
        fatal_error("ChainDialog() idx out of range:%d\n", idx);
    }
    gDialogObj->unk_2C = 1;
    gDialogObj->unk_30 = idx;
    return &gDialogs[idx];
}

/* Dialog object: state 1 starts the dialog (Dialog_Update), state 2 closes it and frees its
 * resources. */
s32 DisplayDialog(Object *obj) {
    s32 state = obj->unk_2C;
    s32 cur = obj->unk_30;
    s32 ret = TRUE;
    s32 i;

    switch (state) {
        case 0:
            break;
        case 1:
            obj->update = Dialog_Update;
            break;
        case 2:
            obj->update = Obj_NoOp;
            Resource_Free(gDialogFileRsc);
            gDialogFileRsc = -1;
            for (i = 0; i < 29; i++) {
                if (gDialogFaceRsc[i] >= 0) {
                    Resource_Free(gDialogFaceRsc[i]);
                    Resource_Free(gDialogFaceTlutRsc[i]);
                }
                gDialogFaceRsc[i] = -1;
                gDialogFaceTlutRsc[i] = -1;
            }
            D_800BCCD0 = 0;
            Resource_FreeTag(11);
            Resource_FreeTag(12);
            D_800BDDC4 = -1;
            gDialogBoxShown = 0;
#if defined(VERSION_PAL)
            D_pal_800BE008 = 0;
#endif
            obj->unk_7C = D_800BDE08;
            func_8003D4CC();
            state = 0;
            break;
        default:
            fatal_error("Unknown DisplayDialog state:%d\n", state);
            break;
    }
    obj->unk_2C = state;
    obj->unk_30 = cur;
    return ret;
}

/* Restores the camera and player after a dialog ends. */
void Dialog_End(void) {
    s32 changed = FALSE;

    if (D_800BCCB8 != gDialogVars.unk_68) {
        changed = TRUE;
        D_800BDDC8 = 1;
        func_8000C1B4(D_800BCA38[D_800BCCB8], D_801500C0, gDialogVars.unk_68, 1);
        gDialogVars.unk_68 = D_800BCCB8;
    }
    if (gDialogObj->unk_34 != 0) {
        D_800BCCE4->unk_2C = gDialogObj->unk_34;
    }
    if (gDialogVars.unk_B4 == 0 && !changed) {
        func_8000E2E8(D_800BD2D0);
    }
    if (D_800BCCE4->unk_28 == 13) {
        D_800BDB20 = 1;
    } else {
        D_800BD2D0->unk_18 = 0xFF;
    }
    if (D_800BCCA4 != NULL) {
        D_800BDD20 = D_800BD2D0;
        D_800BCCE4->unk_2C = (s32)D_800BD2D0;
        D_800BCCE4->unk_80 = (s32)D_800BCCA4;
        func_8002B800(D_800BCCE4, 10, 0);
    } else if (gDialogObj->unk_38 != 0) {
        func_8002B800(D_800BCCE4, gDialogObj->unk_38, 1);
    }
    gDialogObj->unk_34 = 0;
    gDialogObj->unk_38 = 0;
}

/* Runs the open dialog each frame: tests its conditions, applies its changes, draws its box, face
 * and text, and moves on once the text is read or a choice is picked.
 * Register allocation differs from the ROM in places. */
#ifdef NON_MATCHING
void Dialog_Update(Object *obj) {
    char buf[0x50];
    u8 color[4];
    Dialog *dlg;
    DialogOp *op;
    DialogCam *cams;
    DialogAnim *anim;
    DialogChoice *choice;
    Object *target;
    s32 textX = 185;
    s32 choiceX = 185;
    s32 state = 1;
    s32 start;
    s32 showChoices = FALSE;
    s32 cur;
    s32 next;
    s32 old;
    s32 tag;
    s32 *buttons;
    s32 numLines;
    s32 y;
    s32 i;

    if (D_800BCC78 != 0) {
        return;
    }
    D_800BCCF4 = 45.0f;
    Text_SetFont(0);
    start = cur = obj->unk_30;
    if (gDialogFile->count - 1 < cur) {
        fatal_error("Currdialog out of range:%d  max:%d\n", cur, gDialogFile->count);
    }
    dlg = &gDialogs[cur];
    for (i = 0; i < dlg->numConds; i++) {
        next = Dialog_EvalIf(&dlg->conds[i]);
        if (next != -1) {
            cur = next;
            break;
        }
    }
    if (cur == start && dlg->numPages <= 0) {
        if (dlg->next != -1) {
            cur = dlg->next;
        }
        for (i = 0; i < dlg->numVarOps; i++) {
            op = &dlg->varOps[i];
            if (IN_RANGE(op->idx, 0, DIALOG_VAR_COUNT)) {
                if (op->mul >= -998) {
                    DIALOG_VARS[op->idx] = DIALOG_VARS[op->idx] * op->mul + op->add;
                    op->mul -= 5000;
                }
            } else {
                fatal_error("dialogtrigger1 out of range:%d\n", op->idx);
            }
        }
        for (i = 0; i < dlg->numItemOps; i++) {
            op = &dlg->itemOps[i];
            if (IN_RANGE(op->idx, 0, ITEM_COUNT)) {
                if (op->mul != 99) {
                    if (op->idx == 2) {
                        D_800BD2D0->unk_B4 += op->add;
                    } else {
                        old = gItems[op->idx][0];
                        if (gItems[op->idx][2] != 0) {
                            gItems[op->idx][0] = old * op->mul + op->add;
                        }
                        op->mul = 99;
                        if (old < gItems[op->idx][0] && gItems[op->idx][1] != 0) {
                            func_8000D78C();
                        }
                        if (gItems[op->idx][0] < old && gItems[op->idx][0] == -1 &&
                            gDialogVars.unk_C8 == op->idx) {
                            D_800BCEBC = 0;
                            gDialogVars.unk_C8 = 0;
                        }
                    }
                }
            } else {
                fatal_error("dialoginventory1 out of range:%d\n", op->idx);
            }
        }
    }
    if (dlg->numPages > 0 || dlg->numChoices > 0 || gDialogBoxShown != 0) {
        if (D_800BDDC4 != dlg->unk_4 + 28) {
            D_800BDDC4 = dlg->unk_4 + 28;
            Resource_FreeTag(11);
            tag = GetAllocTag();
            SetAllocTag(11);
#if defined(VERSION_PAL)
            D_800BCF04 = Resource_Load(0x7AA);
            D_800BCF10 = Resource_Load(0x7A9);
#else
            D_800BCF04 = Resource_Load(0x7CA);
            D_800BCF10 = Resource_Load(0x7C9);
#endif
            func_800205F0(rsc_get_data(D_800BCF04), 0xFF);
            SetAllocTag(tag);
        }
        color[3] = 0x80;
        color[0] = color[1] = color[2] = 0;
        DrawScreenGourQuad(45, 138, 276, 214, color, color, color, color, 2);
        func_800206C8(rsc_get_data(D_800BCF10), rsc_get_data(D_800BCF04), 40, 135, 0, 0, 0, 256, 83);
        if (IN_RANGE(dlg->face, 0, 29)) {
            if (dlg->face == 28) {
                switch (D_800BD2D0->unk_10) {
                    case 1:
                    case 2:
                        dlg->face = 0;
                        break;
                    case 3:
                    case 4:
                        dlg->face = 2;
                        break;
                    case 5:
                        dlg->face = 15;
                        break;
                    default:
                        fatal_error("Uknown player->vid for face:(%d)\n", D_800BD2D0->unk_10);
                        break;
                }
            }
            Dialog_LoadFace(dlg->face);
            if (dlg->faceRight <= 0) {
                textX = 184;
                choiceX = 184;
                func_800206C8(rsc_get_data(gDialogFaceRsc[dlg->face]), rsc_get_data(gDialogFaceTlutRsc[dlg->face]), 52,
                              143, 0, 0, 0, 48, 65);
            } else {
                textX = 136;
                choiceX = 136;
                func_800206C8(rsc_get_data(gDialogFaceRsc[dlg->face]), rsc_get_data(gDialogFaceTlutRsc[dlg->face]), 225,
                              143, 0, 0, 0, 48, 65);
            }
        } else {
            textX = 160;
            choiceX = 160;
        }
    }
    if (dlg->numCams > 0) {
        cams = dlg->cams;
        for (i = 0; i < 1; i++) {
            if (cams[i].mode < 0) {
                continue;
            }
            gDialogObj->unk_38 = 2;
            gDialogObj->unk_34 = D_800BCCE4->unk_2C;
            target = D_80145F70[cams[i].obj];
            if (target->type != 0x33) {
                func_80031F44(target, D_800BD2D0, 1);
            }
            D_800BCCE4->unk_80 = 0;
            if (IN_RANGE(cams[i].obj2, 0, 19)) {
                D_800BCCE4->unk_80 = (s32)D_80145F70[cams[i].obj2];
            }
            if (cams->mode == 13) {
                D_800BD2D0->unk_18 = 0;
            }
            if (cams->mode == 10) {
                D_800BCCE4->unk_34 = 0x226;
            }
            D_800BCCE4->unk_2C = (s32)target;
            D_800BCCE4->unk_28 = -1;
            func_8002B800(D_800BCCE4, cams->mode, 1);
            cams[i].mode = -cams[i].mode;
        }
    }
    if (cur != start) {
        state = 1;
        Dialog_Rearm(ChainDialog(cur));
        dlg->page = 0;
        dlg->choice = 0;
        obj->unk_2C = state;
        obj->unk_30 = cur;
        return;
    }
    func_8000E3A4(D_800BD2D0);
    if (dlg->sfx > 0) {
        Audio_PlaySfxAt(dlg->sfx, dlg->sfxBank, 0, NULL, 0);
        dlg->sfx = -dlg->sfx;
    }
    if (dlg->numAnims > 0) {
        anim = dlg->anims;
        for (i = 0; i < dlg->numAnims; i++) {
            if (anim[i].speed >= 0) {
                D_801500C0 = D_800BCA38[anim[i].obj];
                func_8003FCD4(D_801500C0, anim[i].anim, anim[i].speed);
                D_801500C0->unk_A0 = 1;
                if (anim[i].loops == 99) {
                    func_8003F9E4(D_801500C0);
                } else if (func_8003FA90(D_801500C0) == 1) {
                    if (--anim[i].count <= 0) {
                        D_801500C0->unk_A0 = 0;
                        anim[i].speed = -anim[i].speed;
                    } else {
                        func_8003FE34(D_801500C0, anim[i].anim, anim[i].speed);
                    }
                }
            }
        }
    }
    if (dlg->numPages > 0 && dlg->page < dlg->numPages) {
        gDialogBoxShown = 1;
        if (dlg->page == dlg->numPages - 1 && dlg->numChoices <= 0 && dlg->next == -1) {
            func_80021470(rsc_get_data(D_800BCF20), 153, 208, 0, 0, 0, 0);
        } else {
            func_80021470(rsc_get_data(D_800BCF1C), 153, 208, 0, 0, 0, 0);
        }
        numLines = Dialog_LayoutText(dlg->pages[dlg->page], textX, 2, gDialogLines, 10);
        buttons = gContPressed;
        if (*buttons & 0x8000) {
            if (gDialogTypeLine != numLines) {
                *buttons ^= 0x8000;
            }
            gDialogTypeLine = numLines;
        }
        func_8001F1D4(30, 30, 30, 255);
        for (i = 0, y = 145; i < numLines; i++, y += 10) {
            func_8001F3E4(gDialogLines[i].x + 2, y + 2);
            if (i < gDialogTypeLine) {
                Text_Puts(gDialogLines[i].text);
            } else if (i == gDialogTypeLine) {
                strncpy(buf, gDialogLines[i].text, gDialogTypeChars);
                Text_Puts(buf);
            }
        }
        func_8001F1D4(220, 220, 220, 255);
        for (i = 0, y = 145; i < numLines; i++, y += 10) {
            func_8001F3E4(gDialogLines[i].x, y);
            if (i < gDialogTypeLine) {
                Text_Puts(gDialogLines[i].text);
            } else if (i == gDialogTypeLine) {
                gDialogTypeChars++;
                strncpy(buf, gDialogLines[i].text, gDialogTypeChars);
                Text_Puts(buf);
                if (gDialogTypeChars >= (u32)strlen(gDialogLines[i].text)) {
                    gDialogTypeChars = 1;
                    gDialogTypeLine++;
                }
            }
        }
        if ((gContPressed[0] & 0x8000) && gDialogTypeLine == numLines) {
            gDialogTypeLine = 0;
            if (++dlg->page >= dlg->numPages) {
                if (dlg->numChoices <= 0) {
                    state = 2;
                    cur = -1;
                    if (dlg->next != -1) {
                        state = 1;
                        cur = dlg->next;
                        Dialog_Rearm(ChainDialog(cur));
                    } else {
                        Dialog_Rearm(dlg);
                    }
                }
                if (dlg->page >= dlg->numPages) {
                    dlg->page = 0;
                    for (i = 0; i < dlg->numVarOps; i++) {
                        op = &dlg->varOps[i];
                        if (IN_RANGE(op->idx, 0, DIALOG_VAR_COUNT)) {
                            if (op->mul >= -998) {
                                DIALOG_VARS[op->idx] = DIALOG_VARS[op->idx] * op->mul + op->add;
                                op->mul -= 5000;
                            }
                        } else {
                            fatal_error("dialogtrigger out of range:%d\n", op->idx);
                        }
                    }
                    for (i = 0; i < dlg->numItemOps; i++) {
                        op = &dlg->itemOps[i];
                        if (IN_RANGE(op->idx, 0, ITEM_COUNT)) {
                            if (op->mul != 99) {
                                if (op->idx == 2) {
                                    D_800BD2D0->unk_B4 += op->add;
                                } else {
                                    old = gItems[op->idx][0];
                                    if (gItems[op->idx][2] != 0) {
                                        gItems[op->idx][0] = old * op->mul + op->add;
                                    }
                                    op->mul = 99;
                                    if (old < gItems[op->idx][0] && gItems[op->idx][1] != 0) {
                                        func_8000D78C();
                                    }
                                    if (gItems[op->idx][0] < old && gItems[op->idx][0] == -1 &&
                                        gDialogVars.unk_C8 == op->idx) {
                                        D_800BCEBC = 0;
                                        gDialogVars.unk_C8 = 0;
                                    }
                                }
                            }
                        } else {
                            fatal_error("dialoginventory out of range:%d\n", op->idx);
                        }
                    }
                }
            }
        }
    } else if (dlg->numChoices > 0) {
        gDialogBoxShown = 1;
        func_80021470(rsc_get_data(D_800BCF24), 153, 208, 0, 0, 0, 0);
        if (Obj_TickTimer(obj)) {
            obj->unk_20 = 0;
            if (gContStickY >= 31 || (gContPressed[0] & 0x800)) {
                if (--dlg->choice < 0) {
                    dlg->choice = 0;
                }
                obj->unk_20 = 18;
            } else if (gContStickY < -30 || (gContPressed[0] & 0x400)) {
                if (++dlg->choice >= dlg->numChoices) {
                    dlg->choice = dlg->numChoices - 1;
                }
                obj->unk_20 = 18;
            }
        }
        numLines = Dialog_LayoutText(dlg->question, textX, 2, gDialogLines, 10);
        buttons = gContPressed;
        if (*buttons & 0x8000) {
            if (gDialogTypeLine != numLines) {
                *buttons ^= 0x8000;
            }
            gDialogTypeLine = numLines;
        }
        func_8001F1D4(30, 30, 30, 255);
        for (i = 0, y = 145; i < numLines; i++, y += 10) {
            func_8001F3E4(gDialogLines[i].x + 2, y + 2);
            if (i < gDialogTypeLine) {
                Text_Puts(gDialogLines[i].text);
            } else if (i == gDialogTypeLine) {
                strncpy(buf, gDialogLines[i].text, gDialogTypeChars);
                Text_Puts(buf);
            }
        }
        func_8001F1D4(50, 220, 120, 255);
        for (i = 0, y = 145; i < numLines; i++, y += 10) {
            func_8001F3E4(gDialogLines[i].x, y);
            if (i < gDialogTypeLine) {
                Text_Puts(gDialogLines[i].text);
            } else if (i == gDialogTypeLine) {
                gDialogTypeChars++;
                strncpy(buf, gDialogLines[i].text, gDialogTypeChars);
                Text_Puts(buf);
                if (gDialogTypeChars >= (u32)strlen(gDialogLines[i].text)) {
                    gDialogTypeChars = 1;
                    gDialogTypeLine++;
                }
            }
        }
        if (gDialogTypeLine == numLines) {
            showChoices = TRUE;
            y = 145 + (i + 1) * 10;
            numLines = Dialog_LayoutChoices(dlg, choiceX, 2, gDialogLines, 10);
            func_8001F1D4(30, 30, 30, 255);
            for (i = 0; i < numLines; i++) {
                func_8001F3E4(gDialogLines[i].x + 2, y + i * 10 + 2);
                Text_Puts(gDialogLines[i].text);
            }
            for (i = 0; i < numLines; i++) {
                if (i == dlg->choice) {
                    func_8001F1D4(200, 200, 50, 255);
                } else {
                    func_8001F1D4(90, 90, 90, 255);
                }
                func_8001F3E4(gDialogLines[i].x, y + i * 10);
                Text_Puts(gDialogLines[i].text);
            }
        }
        if (((gContPressed[0] & 0x8000) != 0) & showChoices) {
            choice = &dlg->choices[dlg->choice];
            gDialogTypeLine = 0;
            state = 2;
            cur = choice->next;
            for (i = 0; i < choice->numVarOps; i++) {
                op = &choice->varOps[i];
                if (IN_RANGE(op->idx, 0, DIALOG_VAR_COUNT)) {
                    DIALOG_VARS[op->idx] = DIALOG_VARS[op->idx] * op->mul + op->add;
                } else {
                    fatal_error("dialogtrigger out of range:%d\n", op->idx);
                }
            }
            for (i = 0; i < choice->numItemOps; i++) {
                op = &choice->itemOps[i];
                if (IN_RANGE(op->idx, 0, ITEM_COUNT)) {
                    if (op->idx == 2) {
                        D_800BD2D0->unk_B4 += op->add;
                    } else {
                        old = gItems[op->idx][0];
                        if (gItems[op->idx][2] != 0) {
                            gItems[op->idx][0] = old * op->mul + op->add;
                        }
                        if (old < gItems[op->idx][0] && gItems[op->idx][1] != 0) {
                            func_8000D78C();
                        }
                        if (gItems[op->idx][0] < old && gItems[op->idx][0] == -1 &&
                            gDialogVars.unk_C8 == op->idx) {
                            D_800BCEBC = 0;
                            gDialogVars.unk_C8 = 0;
                        }
                    }
                } else {
                    fatal_error("dialoginventory out of range:%d\n", op->idx);
                }
            }
            for (i = 0; i < choice->numConds; i++) {
                next = Dialog_EvalIf(&choice->conds[i]);
                if (next != -1) {
                    cur = next;
                    break;
                }
            }
            if (cur != -1) {
                state = 1;
                Dialog_Rearm(ChainDialog(cur));
            } else {
                Dialog_Rearm(dlg);
            }
            dlg->page = 0;
            dlg->choice = 0;
        }
    } else {
        state = 2;
        cur = -1;
    }
    if (state == 2) {
        Dialog_End();
    }
    obj->unk_2C = state;
    obj->unk_30 = cur;
}
#else
INCLUDE_ASM("src/game/dialog", Dialog_Update);

INCLUDE_RODATA("src/game/dialog", D_80004DCC);

INCLUDE_RODATA("src/game/dialog", D_80004DEC);

INCLUDE_RODATA("src/game/dialog", D_80004E10);

INCLUDE_RODATA("src/game/dialog", jtbl_80004E18);
#endif

INCLUDE_RODATA("src/game/dialog", D_80004E2C);

/* Expands the %CURRINV% / %CURRNAME% tokens of `str` and word-wraps it into `lines` of at most
 * 26 characters, aligned on `x` by `align` (1 right, 2 centre, 4 left). Returns the line count.
 * Differs from the ROM only in the prologue: one register copy of gDialogText is missing. */
#ifdef NON_MATCHING
s32 Dialog_LayoutText(char *str, s32 x, s32 align, DialogLine *lines, s32 maxLines) {
    char token[16];
    char *tok = token;
    char *out = gDialogText;
    char *tmp = D_80150240;
    s32 numLines = 0;
    s32 expanded = FALSE;
    char *src = str;
    char *pct;
    char *end;
    char *text;
    char *start;
    char *textEnd;
    char *search;
    char *cut;
    s32 fits;

    out[0] = D_80004E2C[0];
    while ((pct = strchr(src, '%')) != NULL) {
        expanded = TRUE;
        memset(token, 0, sizeof(token));
        memset(tmp, 0, 0x100);
        memcpy(tmp, src, pct - src);
        strcat(out, tmp);
        end = strchr(pct + 1, '%');
        memcpy(tok, pct, end - pct);
        if (strcmp(tok, "%CURRINV") == 0) {
            strcat(out, gItemTable[gDialogVars.unk_C8][0]);
        } else if (strcmp(tok, "%CURRNAME") == 0) {
            strcat(out, D_800B5F98[gLanguage * 5 + D_800BD2D0->unk_10]);
        } else {
            fatal_error("Bad token:(%s)\n", tok);
        }
        src = end + 1;
    }
    text = str;
    if (expanded) {
        strcat(gDialogText, src);
        text = gDialogText;
    }
    start = text;
    textEnd = start + strlen(start);
    cut = start;
    while (start < textEnd) {
        fits = textEnd - start < 27;
        do {
            search = cut;
            if ((cut = strchr(search, ' ')) == NULL || cut > textEnd) {
                if (search == text && (u32)strlen(text) >= 28) {
                    fatal_error("Bad dialog string:%s\n", text);
                } else if (fits) {
                    search = textEnd;
                }
                break;
            }
            cut++;
        } while (cut - start < 27);
        cut = search;
        strncpy(lines[numLines].text, start, cut - start);
        start = cut;
        switch (align) {
            case 1:
                lines[numLines].x = x - func_8001F2C4(lines[numLines].text);
                break;
            case 4:
                lines[numLines].x = x;
                break;
            case 2:
                lines[numLines].x = x - (func_8001F2C4(lines[numLines].text) >> 1);
                break;
        }
        numLines++;
        if (numLines >= maxLines) {
            fatal_error("Must shorten text:%s\n", text);
        }
        cut = start;
    }
    return numLines;
}
#else
INCLUDE_ASM("src/game/dialog", Dialog_LayoutText);
#endif

/* Lays out the choices of `dlg` into `lines` like Dialog_LayoutText; returns their count. */
s32 Dialog_LayoutChoices(Dialog *dlg, s32 x, s32 align, DialogLine *lines, s32 maxLines) {
    s32 count = dlg->numChoices;
    s32 i;

    if (count >= maxLines) {
        fatal_error("Too many choices:%s\n", dlg->name);
    }
    for (i = 0; i < count; i++) {
        strncpy(lines[i].text, ((DialogChoice *)((u8 *)dlg->choices + (i << 5)))->text, 27);
        switch (align) {
            case 1:
                lines[i].x = x - func_8001F2C4(lines[i].text);
                break;
            case 2:
                lines[i].x = x - (func_8001F2C4(lines[i].text) >> 1);
                break;
            case 4:
                lines[i].x = x;
                break;
        }
    }
    return count;
}

/* Tests `cond`; returns the dialog to go to, or -1. */
s32 Dialog_EvalIf(DialogCond *cond) {
    s32 result = FALSE;
    s32 next = -1;
    s32 left;
    s32 right;

    if (cond->kind == 0) {
        if (!IN_RANGE(cond->idx, 0, DIALOG_VAR_COUNT)) {
            fatal_error("dialogif trigger out of range:%d\n", cond->idx);
        }
        left = DIALOG_VARS[cond->idx];
    } else if (cond->kind == 1) {
        if (!IN_RANGE(cond->idx, 0, ITEM_COUNT)) {
            fatal_error("dialogif inventory out of range:%d\n", cond->idx);
        }
        left = gItems[cond->idx][0];
    } else {
        fatal_error("Unknown dialogif itemtype:%d\n", cond->kind);
    }
    if (!IN_RANGE(cond->op, 0, 10)) {
        fatal_error("dialogif operation out of range:%d\n", cond->op);
    }
    if (cond->ref == -1) {
        right = cond->value;
    } else if (cond->ref & 0x4000) {
        right = cond->ref & 0x4000; /* the flag itself, so always out of range */
        if (!IN_RANGE(right, 0, DIALOG_VAR_COUNT)) {
            fatal_error("dialogif trigger idx out of range:%d\n", right);
        }
        right = DIALOG_VARS[right];
    } else {
        right = cond->ref;
        if (!IN_RANGE(right, 0, ITEM_COUNT)) {
            fatal_error("dialogif inventory idx out of range:%d\n", right);
        }
    }
    switch (cond->op) {
        case 0:
            if (left == right) {
                result = TRUE;
            }
            break;
        case 1:
            if (left < right) {
                result = TRUE;
            }
            break;
        case 2:
            if (left <= right) {
                result = TRUE;
            }
            break;
        case 3:
            if (left > right) {
                result = TRUE;
            }
            break;
        case 4:
            if (left >= right) {
                result = TRUE;
            }
            break;
        case 5:
            if (left & right) {
                result = TRUE;
            }
            break;
        case 6:
            if (left && right) {
                result = TRUE;
            }
            break;
        case 7:
            if (left | right) {
                result = TRUE;
            }
            break;
        case 8:
            if (left || right) {
                result = TRUE;
            }
            break;
        case 9:
            if (left != right) {
                result = TRUE;
            }
            break;
    }
    if (result) {
        next = cond->next;
    }
    return next;
}

/* Re-arms the one-shot parts of `dlg` (animations, sound, camera, variable changes). */
void Dialog_Rearm(Dialog *dlg) {
    DialogAnim *anims;
    DialogCam *cams;
    DialogOp *op;
    s32 i;

    if (dlg->numAnims > 0) {
        anims = dlg->anims;
        for (i = 0; i < dlg->numAnims; i++) {
            D_800BCA38[anims[i].obj]->unk_A0 = 0;
            anims[i].speed = ABS(anims[i].speed);
            anims[i].count = anims[i].loops;
        }
    }
    dlg->sfx = ABS(dlg->sfx);
    if (dlg->numCams > 0) {
        cams = dlg->cams;
        for (i = 0; i < dlg->numCams; i++) {
            cams[i].mode = ABS(cams[i].mode);
        }
    }
    for (i = 0; i < dlg->numVarOps; i++) {
        op = &dlg->varOps[i];
        if (op->mul < -998) {
            op->mul += 5000;
        }
    }
}

#define RELOCATE(ptr, base) ((ptr) = (void *)((u32)(ptr) + (base)))

/* Turns the offsets in a loaded dialog file into addresses. */
void Dialog_Relocate(DialogFile *file) {
    u32 base = (u32)file;
    Dialog *dialogs;
    char **pages;
    DialogChoice *choices;
    s32 i;
    s32 j;

    dialogs = (Dialog *)((u32)file->dialogs + base);
    file->dialogs = dialogs;
    for (i = 0; i < file->count; i++) {
        RELOCATE(dialogs[i].name, base);
        if (dialogs[i].numVarOps > 0) {
            RELOCATE(dialogs[i].varOps, base);
        }
        if (dialogs[i].numItemOps > 0) {
            RELOCATE(dialogs[i].itemOps, base);
        }
        if (dialogs[i].numConds > 0) {
            RELOCATE(dialogs[i].conds, base);
        }
        if (dialogs[i].numAnims > 0) {
            RELOCATE(dialogs[i].anims, base);
        }
        if (dialogs[i].numCams > 0) {
            RELOCATE(dialogs[i].cams, base);
        }
        if (dialogs[i].numPages > 0) {
            RELOCATE(dialogs[i].pages, base);
            pages = dialogs[i].pages;
            for (j = 0; j < dialogs[i].numPages; j++) {
                RELOCATE(pages[j], base);
            }
        } else {
            dialogs[i].pages = NULL;
        }
        if (dialogs[i].numChoices > 0) {
            RELOCATE(dialogs[i].question, base);
            choices = (DialogChoice *)((u32)dialogs[i].choices + base);
            dialogs[i].choices = choices;
            for (j = 0; j < dialogs[i].numChoices; j++) {
                RELOCATE(choices[j].text, base);
                if (choices[j].numVarOps > 0) {
                    RELOCATE(choices[j].varOps, base);
                } else {
                    choices[j].varOps = NULL;
                }
                if (choices[j].numItemOps > 0) {
                    RELOCATE(choices[j].itemOps, base);
                }
                if (choices[j].numConds > 0) {
                    RELOCATE(choices[j].conds, base);
                }
            }
        } else {
            dialogs[i].question = NULL;
            dialogs[i].choices = NULL;
        }
    }
}

/* Clears the item counts, then gives one of item 0 and 100 of item 1. */
void Items_Reset(void) {
    s32 i;

    for (i = 0; i < ITEM_COUNT; i++) {
        gItems[i][0] = 0;
    }
    gItems[0][0] = 1;
    gItems[1][0] = 100;
}

/* Whether a dialog may start: none is loaded, and a second has passed since the last one closed. */
#if defined(VERSION_PAL)
s32 Dialog_CanStart(s32 delay) {
    s32 waited = 60 / D_800A9554 < D_800BDE08 - gDialogObj->unk_7C - delay;
#else
s32 Dialog_CanStart(void) {
    s32 waited = 60 / D_800A9554 < D_800BDE08 - gDialogObj->unk_7C;
#endif
    s32 none = gDialogFileRsc >> 31; /* -1 when no dialog file is loaded */

    return waited & none;
}
