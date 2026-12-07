#include "common.h"
#include "ultra64.h"
#include "types/object.h"
#include "types/dialog.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static s32 D_801517C0;
s32 gTrigChironThrow; /* DLCHER_THROW */
Object *gGosPedestal0; /* gos GOSPDSTL p1 0 */
Object *gMill1; /* room3 MILL1 */
Object *gMill2; /* room3 MILL2 */
s32 gTrigChironDummyThrow; /* DLCHER_DUMMY_THROW */
Object *gSeapathObjects[5]; /* seapath (area 0xB) kind 0x55, by p3 */
Object *gForestKeyhole; /* forest FOKEYHOL (trigger DLFORES_SWITCH1) */
Object *gForestLever; /* forest RDLEVRUP (trigger DLFORES_SWITCH2) */
Object *gTraycusGate0; /* traycus TRCGATE0 */
Object *gTraycusGate3; /* traycus TRCGATE3 */
Object *gGosPedestal1; /* gos GOSPDSTL p1 1 */
s32 gTriggerCount; /* triggers in use */
Object *gOlympusKey3; /* olympus OLKEY1 p1 12 */
s32 gTrigChironDummy1; /* DLCHER_DUMMY1 */
s32 gTrigChironDummy2; /* DLCHER_DUMMY2 */
s32 gTrigChironPoint5; /* DLCHER_POINT5 */
s32 gTrigChironPoint6; /* DLCHER_POINT6 */
s32 gTrigChironPoint8; /* DLCHER_POINT8: starts the timed run */
s32 gTrigChironFail; /* DLCHER_FAIL */
s32 gTrigChironLadder; /* DLCHER_LADDER */
s32 gTrigMnemLair; /* mnemlair: callback MnemLair_TriggerUpdate */
Object *gGrypStatue0; /* gryplair GRSTATUE p1 0 */
Object *gOlympusPedestal3; /* olympus OLPED1 p1 8 (gem bit 3) */
Object *gGrypStatue1; /* gryplair GRSTATUE p1 1 */
Object *gGrypStatue2; /* gryplair GRSTATUE p1 2 */
Object *gGrypStatue3; /* gryplair GRSTATUE p1 3 */
Object *gGosPedestal3; /* gos GOSPDSTL p1 3 */
Object *gOlympusPedWarp0; /* olympus WARP p9 0x61, at OLPED1 p1 5 */
Object *gOlympusPedWarp1; /* olympus WARP p9 0x60, at OLPED2 p1 6 */
Object *gOlympusPedWarp2; /* olympus WARP p9 0x5F, at OLPED2 p1 7 */
Object *gOlympusPedWarp3; /* olympus WARP p9 0x5E, at OLPED1 p1 8 */
Object *gOlympusKeyWarp; /* olympus WARP p9 0x5D, at OLWARP1 */
Object *gOlympusBraxWarp; /* olympus WARP p9 0x5C (to area 0x33) */
Object *gForestDoor1LOpen; /* forest FODOR1LO */
Object *gForestDoor2LOpen; /* forest FODOR2LO */
Object *gGosPedestal2; /* gos GOSPDSTL p1 2 */
Object *gOlympusKey1; /* olympus OLKEY1 p1 10 */
s32 gTrigChasm; /* area 5: callback Chasm_TriggerUpdate */
s32 gTrigChironSucceed; /* DLCHER_SUCCEED */
s32 gDummyThrowCount; /* dummies of group 0x5F (Mojo_LoadLevel) */
s32 gDummyRunCount; /* dummies of group 0x5E */
Trigger gTriggers[25];
Object *gOlympusPedestal1; /* olympus OLPED2 p1 6 (gem bit 1) */
Object *gChasmEndObject; /* area 5 (no level) p1 1 */
Object *gForestDoor1ROpen; /* forest FODOR1RO */
Object *gForestDoor2ROpen; /* forest FODOR2RO */
Object *gOlympusKey2; /* olympus OLKEY1 p1 11 */
s32 gDummyThrowDown; /* group 0x5F dummies knocked over; all fire DLCHER_DUMMY_THROW_DONE */
Object *gGrypPlatform; /* gryplair GRPLAT */
s32 gDummyRunDown; /* group 0x5E dummies knocked over; all in time fire DLCHER_SUCCEED */
Object *gGosWarp; /* gos WARP p9 0x62 */
Object *gOlympusWarp1; /* olympus OLWARP1 */
Object *gGrypLava1; /* gryplair -GRLAVA1 */
Object *gGrypLava2; /* gryplair -GRLAVA2 */
Object *gGrypLava3; /* gryplair -GRLAVA3 */
Object *gGrypLava4; /* gryplair -GRLAVA4 */
Object *gGrypHurt1; /* gryplair $GRHURT1 */
Object *gGrypHurt2; /* gryplair $GRHURT2 */
Object *gGrypHurt3; /* gryplair $GRHURT3 */
Object *gGrypHurt4; /* gryplair $GRHURT4 */
Object *gChasmTiltObject; /* area 5 (no level), any p1 */
Object *gAstrFire; /* astrlair -ALFIRE */
Object *gOlympusPedestal2; /* olympus OLPED2 p1 7 (gem bit 2) */
Object *gGrypLava; /* gryplair -GRLAVA */
Object *gForestDoor1L; /* forest FODOR1LC */
Object *gForestDoor2L; /* forest FODOR2LC */
Object *gGosPedestal5; /* gos GOSPDSTL p1 5 */
s32 gTrigChironGrab; /* DLCHER_GRAB */
s32 gTrigChironDummyGrab; /* DLCHER_DUMMY_GRAB */
s32 gTrigChironSmallRock; /* DLCHER_SMALL_ROCK */
s32 gTrigChironRocksDone; /* DLCHER_ROCKS_DONE */
s32 gTrigChironLift; /* DLCHER_LIFT */
s32 gTrigChironDropRock; /* DLCHER_DROP_ROCK */
Object *gAstrGong0; /* astrlair )ALGONG0 */
Object *gAstrGong1; /* astrlair )ALGONG1 */
Object *gAstrGong2; /* astrlair )ALGONG2 */
Object *gTraycusWheel; /* traycus TRWHEEL */
Object *gOlympusKey0; /* olympus OLKEY1 p1 9 */
s32 gTrigMnemLairRead; /* DLHIND_MNEMLAIR_READ */
s32 gTrigChironDummyThrowDone; /* DLCHER_DUMMY_THROW_DONE */
Object *gTraycusGate1; /* traycus TRCGATE1 */
Object *gOlympusBlock1; /* olympus OLBLOCK p1 1 */
Object *gTraycusGate2; /* traycus TRCGATE2 */
Object *gOlympusBlock2; /* olympus OLBLOCK p1 2 */
Object *gOlympusBlock3; /* olympus OLBLOCK p1 3 */
s32 gDummyRunTimer; /* frames left of the timed run ("Time Left"), 400 at the start */
Object *gAresLairObjects[4]; /* areslair -OBJECT, in file order */
Object *gAstrDeath; /* astrlair $ALDETH */
Object *gGrypDeath; /* gryplair $GRDETH */
Object *gOlympusBlockWarp; /* olympus WARP p9 0x63 */
Object *gForestDoor1R; /* forest FODOR1RC */
Object *gForestDoor2R; /* forest FODOR2RC */
s32 gTrigChironMeter; /* DLCHER_METER */
Object *gGosPedestal4; /* gos GOSPDSTL p1 4 */
s32 gTrigChironKick; /* DLCHER_KICK */
Object *gOlympusPedestal0; /* olympus OLPED1 p1 5 (gem bit 0) */
s32 gAresWaveKills; /* enemies of the current wave defeated */

#include "src/game/ui/dialog.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/core/cont.h"
#include "src/game/world/actor.h"
#include "src/game/world/trigger.h"

static const char D_80004FB0[16];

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

static const char D_80004FB0[16] = "";
