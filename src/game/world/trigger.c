#include "common.h"
#include "src/game/ui/dialog.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/core/cont.h"
#include "src/game/world/actor.h"
#include "src/game/world/trigger.h"

extern char D_80004FB0[];

/* Tests the triggers of the given kind (0 = all) that have not fired; for each that fires,
 * starts its dialog and calls its callback. Kinds 3-7 never fire for player characters 1/2
 * while it carries an object (hold.carried) or is busy. */
void Trigger_Update(s32 kind) {
    s32 i;
    s32 fire;
    s32 dist;
    char *dialog;

    for (i = 0; i < gTriggerCount; i++) {
        fire = FALSE;
        if ((gTriggers[i].kind == kind || kind == 0) && !gTriggers[i].done) {
            if (gTriggers[i].kind == 1) {
                fire = gTriggers[i].activated != 0;
            }
            if (gTriggers[i].kind == 3) {
                if (Obj_Distance(gPlayer, gTriggers[i].obj, 1, 1) <= gTriggers[i].range &&
                    Obj_InView(gPlayer, gTriggers[i].obj, 0x5000, 0)) {
                    fire = TRUE;
                }
                if ((gPlayer->vid == 1 || gPlayer->vid == 2) &&
                    (gPlayer->vars.player.hold.carried != NULL || gPlayer->vars.player.busy != 0)) {
                    fire = FALSE;
                }
            }
            if (gTriggers[i].kind == 4) {
                if (Obj_DistanceXZ(gPlayer, gTriggers[i].x, gTriggers[i].z) <=
                    gTriggers[i].range) {
                    fire = TRUE;
                }
                if ((gPlayer->vid == 1 || gPlayer->vid == 2) &&
                    (gPlayer->vars.player.hold.carried != NULL || gPlayer->vars.player.busy != 0)) {
                    fire = FALSE;
                }
            }
            if (gTriggers[i].kind == 5) {
                if (Obj_DistanceTo(gPlayer, gTriggers[i].x, gTriggers[i].y,
                                  gTriggers[i].z) <= gTriggers[i].range) {
                    fire = TRUE;
                }
                if ((gPlayer->vid == 1 || gPlayer->vid == 2) &&
                    (gPlayer->vars.player.hold.carried != NULL || gPlayer->vars.player.busy != 0)) {
                    fire = FALSE;
                }
            }
            if (gTriggers[i].kind == 2 && gInteractPressed != 0) {
                fire = TRUE;
            }
            if (gTriggers[i].kind == 6) {
                if (gInteractPressed != 0 && Obj_InView(gPlayer, gTriggers[i].obj, 0x5000, 0)) {
                    if (gTriggers[i].obj->type == OBJ_TYPE_WARRIOR && gTriggers[i].obj->shadowSize == 0.0f) {
                        dist = Obj_Distance(gPlayer, gTriggers[i].obj, 0, 1);
                    } else {
                        dist = Obj_Distance(gPlayer, gTriggers[i].obj, 1, 1);
                    }
                    if (dist <= gTriggers[i].range) {
                        gTriggers[i].activated = 1;
                        fire = TRUE;
                    }
                }
                if ((gPlayer->vid == 1 || gPlayer->vid == 2) &&
                    (gPlayer->vars.player.hold.carried != NULL || gPlayer->vars.player.busy != 0)) {
                    fire = FALSE;
                }
            }
            if (gTriggers[i].kind == 7) {
                if (gInteractPressed != 0 &&
                    Obj_Distance(gPlayer, gTriggers[i].obj, 1, 1) <= gTriggers[i].range &&
                    Obj_FacingEachOther(gPlayer, gTriggers[i].obj, 0x5000)) {
                    gTriggers[i].activated = 1;
                    fire = TRUE;
                }
                if ((gPlayer->vid == 1 || gPlayer->vid == 2) &&
                    (gPlayer->vars.player.hold.carried != NULL || gPlayer->vars.player.busy != 0)) {
                    fire = FALSE;
                }
            }
        }
        if (fire) {
            dialog = gTriggers[i].dialog;
            if (strlen(dialog) != 0 && Dialog_LoadByName(dialog) != 0) {
                s32 *buttons = gContPressed;

                *buttons &= ~A_BUTTON;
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
    gTriggers[gTriggerCount].activated = 0;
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

void Story_ClearObjects(void) {
    gTraycusGate1 = NULL;
    gTraycusGate2 = NULL;
    gTraycusGate0 = NULL;
    gTraycusGate3 = NULL;
    gTraycusWheel = NULL;
    gMill1 = NULL;
    gMill2 = NULL;
    gForestKeyhole = NULL;
    gForestLever = NULL;
    gForestDoor1L = NULL;
    gForestDoor1R = NULL;
    gForestDoor1LOpen = NULL;
    gForestDoor1ROpen = NULL;
    gForestDoor2L = NULL;
    gForestDoor2R = NULL;
    gForestDoor2LOpen = NULL;
    gForestDoor2ROpen = NULL;
    gChasmTiltObject = NULL;
    gChasmEndObject = NULL;
    gSeapathObjects[0] = NULL;
    gSeapathObjects[1] = NULL;
    gSeapathObjects[2] = NULL;
    gSeapathObjects[3] = NULL;
    gSeapathObjects[4] = NULL;
    gAstrGong0 = NULL;
    gAstrGong1 = NULL;
    gAstrGong2 = NULL;
    gAstrFire = NULL;
    gAstrDeath = NULL;
    gGrypStatue0 = NULL;
    gGrypStatue1 = NULL;
    gGrypStatue2 = NULL;
    gGrypStatue3 = NULL;
    gGrypLava1 = NULL;
    gGrypLava2 = NULL;
    gGrypLava3 = NULL;
    gGrypLava4 = NULL;
    gGrypLava = NULL;
    gGrypDeath = NULL;
    gGrypPlatform = NULL;
    gGrypHurt1 = NULL;
    gGrypHurt2 = NULL;
    gGrypHurt3 = NULL;
    gGrypHurt4 = NULL;
    gOlympusBlock1 = NULL;
    gOlympusBlock2 = NULL;
    gOlympusBlock3 = NULL;
    gOlympusBlockWarp = NULL;
    gGosPedestal0 = NULL;
    gGosPedestal1 = NULL;
    gGosPedestal2 = NULL;
    gGosPedestal3 = NULL;
    gGosPedestal4 = NULL;
    gGosPedestal5 = NULL;
    gAresLairObjects[0] = NULL;
    gAresLairObjects[1] = NULL;
    gAresLairObjects[2] = NULL;
    gAresLairObjects[3] = NULL;
}

INCLUDE_RODATA("src/game/world/trigger", D_80004FB0);
