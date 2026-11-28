#ifndef SRC_GAME_WORLD_TRIGGER_H
#define SRC_GAME_WORLD_TRIGGER_H

#include "ultra64.h"
#include "types/object.h"
#include "types/dialog.h"

/* Event triggers. */
extern s32 gTriggerCount;                /* triggers in use */
extern Trigger gTriggers[25];

/* Story-script objects: Mojo_LoadLevel stores the objects of kind 0x5A (and 0x55, 0x53 warps
 * with p9 0x5C..0x63) here by area and parameter; Story_ClearObjects clears most of them. Comments
 * give the area and the MOJO object name. */
extern Object *gGosPedestal0;      /* gos GOSPDSTL p1 0 */
extern Object *gMill1;      /* room3 MILL1 */
extern Object *gMill2;      /* room3 MILL2 */
extern Object *gSeapathObjects[5];   /* seapath (area 0xB) kind 0x55, by p3 */
extern Object *gForestKeyhole;      /* forest FOKEYHOL (trigger DLFORES_SWITCH1) */
extern Object *gForestLever;      /* forest RDLEVRUP (trigger DLFORES_SWITCH2) */
extern Object *gTraycusGate0;      /* traycus TRCGATE0 */
extern Object *gTraycusGate3;      /* traycus TRCGATE3 */
extern Object *gGosPedestal1;      /* gos GOSPDSTL p1 1 */
extern Object *gOlympusKey3;      /* olympus OLKEY1 p1 12 */
extern Object *gGrypStatue0;      /* gryplair GRSTATUE p1 0 */
extern Object *gOlympusPedestal3;      /* olympus OLPED1 p1 8 (gem bit 3) */
extern Object *gGrypStatue1;      /* gryplair GRSTATUE p1 1 */
extern Object *gGrypStatue2;      /* gryplair GRSTATUE p1 2 */
extern Object *gGrypStatue3;      /* gryplair GRSTATUE p1 3 */
extern Object *gGosPedestal3;      /* gos GOSPDSTL p1 3 */
extern Object *gOlympusPedWarp0;      /* olympus WARP p9 0x61, at OLPED1 p1 5 */
extern Object *gOlympusPedWarp1;      /* olympus WARP p9 0x60, at OLPED2 p1 6 */
extern Object *gOlympusPedWarp2;      /* olympus WARP p9 0x5F, at OLPED2 p1 7 */
extern Object *gOlympusPedWarp3;      /* olympus WARP p9 0x5E, at OLPED1 p1 8 */
extern Object *gOlympusKeyWarp;      /* olympus WARP p9 0x5D, at OLWARP1 */
extern Object *gOlympusBraxWarp;      /* olympus WARP p9 0x5C (to area 0x33) */
extern Object *gForestDoor1LOpen;      /* forest FODOR1LO */
extern Object *gForestDoor2LOpen;      /* forest FODOR2LO */
extern Object *gGosPedestal2;      /* gos GOSPDSTL p1 2 */
extern Object *gOlympusKey1;      /* olympus OLKEY1 p1 10 */
extern Object *gOlympusPedestal1;      /* olympus OLPED2 p1 6 (gem bit 1) */
extern Object *gChasmEndObject;      /* area 5 (no level) p1 1 */
extern Object *gForestDoor1ROpen;      /* forest FODOR1RO */
extern Object *gForestDoor2ROpen;      /* forest FODOR2RO */
extern Object *gOlympusKey2;      /* olympus OLKEY1 p1 11 */
extern Object *gGrypPlatform;      /* gryplair GRPLAT */
extern Object *gGosWarp;      /* gos WARP p9 0x62 */
extern Object *gOlympusWarp1;      /* olympus OLWARP1 */
extern Object *gGrypLava1;      /* gryplair -GRLAVA1 */
extern Object *gGrypLava2;      /* gryplair -GRLAVA2 */
extern Object *gGrypLava3;      /* gryplair -GRLAVA3 */
extern Object *gGrypLava4;      /* gryplair -GRLAVA4 */
extern Object *gGrypHurt1;      /* gryplair $GRHURT1 */
extern Object *gGrypHurt2;      /* gryplair $GRHURT2 */
extern Object *gGrypHurt3;      /* gryplair $GRHURT3 */
extern Object *gGrypHurt4;      /* gryplair $GRHURT4 */
extern Object *gChasmTiltObject;      /* area 5 (no level), any p1 */
extern Object *gAstrFire;      /* astrlair -ALFIRE */
extern Object *gOlympusPedestal2;      /* olympus OLPED2 p1 7 (gem bit 2) */
extern Object *gGrypLava;      /* gryplair -GRLAVA */
extern Object *gForestDoor1L;      /* forest FODOR1LC */
extern Object *gForestDoor2L;      /* forest FODOR2LC */
extern Object *gGosPedestal5;      /* gos GOSPDSTL p1 5 */
extern Object *gAstrGong0;      /* astrlair )ALGONG0 */
extern Object *gAstrGong1;      /* astrlair )ALGONG1 */
extern Object *gAstrGong2;      /* astrlair )ALGONG2 */
extern Object *gTraycusWheel;      /* traycus TRWHEEL */
extern Object *gOlympusKey0;      /* olympus OLKEY1 p1 9 */
extern Object *gTraycusGate1;      /* traycus TRCGATE1 */
extern Object *gOlympusBlock1;      /* olympus OLBLOCK p1 1 */
extern Object *gTraycusGate2;      /* traycus TRCGATE2 */
extern Object *gOlympusBlock2;      /* olympus OLBLOCK p1 2 */
extern Object *gOlympusBlock3;      /* olympus OLBLOCK p1 3 */
extern Object *gAresLairObjects[4];   /* areslair -OBJECT, in file order */
extern Object *gAstrDeath;      /* astrlair $ALDETH */
extern Object *gGrypDeath;      /* gryplair $GRDETH */
extern Object *gOlympusBlockWarp;      /* olympus WARP p9 0x63 */
extern Object *gForestDoor1R;      /* forest FODOR1RC */
extern Object *gForestDoor2R;      /* forest FODOR2RC */
extern Object *gGosPedestal4;      /* gos GOSPDSTL p1 4 */
extern Object *gOlympusPedestal0;      /* olympus OLPED1 p1 5 (gem bit 0) */

/* Trigger indices (gTriggers) of the level scripts, by dialog. */
extern s32 gTrigChironThrow;          /* DLCHER_THROW */
extern s32 gTrigChironDummyThrow;          /* DLCHER_DUMMY_THROW */
extern s32 gTrigChironDummy1;          /* DLCHER_DUMMY1 */
extern s32 gTrigChironDummy2;          /* DLCHER_DUMMY2 */
extern s32 gTrigChironPoint5;          /* DLCHER_POINT5 */
extern s32 gTrigChironPoint6;          /* DLCHER_POINT6 */
extern s32 gTrigChironPoint8;          /* DLCHER_POINT8: starts the timed run */
extern s32 gTrigChironFail;          /* DLCHER_FAIL */
extern s32 gTrigChironLadder;          /* DLCHER_LADDER */
extern s32 gTrigMnemLair;          /* mnemlair: callback MnemLair_TriggerUpdate */
extern s32 gTrigChasm;          /* area 5: callback Chasm_TriggerUpdate */
extern s32 gTrigChironSucceed;          /* DLCHER_SUCCEED */
extern s32 gTrigChironGrab;          /* DLCHER_GRAB */
extern s32 gTrigChironDummyGrab;          /* DLCHER_DUMMY_GRAB */
extern s32 gTrigChironSmallRock;          /* DLCHER_SMALL_ROCK */
extern s32 gTrigChironRocksDone;          /* DLCHER_ROCKS_DONE */
extern s32 gTrigChironLift;          /* DLCHER_LIFT */
extern s32 gTrigChironDropRock;          /* DLCHER_DROP_ROCK */
extern s32 gTrigMnemLairRead;          /* DLHIND_MNEMLAIR_READ */
extern s32 gTrigChironDummyThrowDone;          /* DLCHER_DUMMY_THROW_DONE */
extern s32 gTrigChironMeter;          /* DLCHER_METER */
extern s32 gTrigChironKick;          /* DLCHER_KICK */

/* Chiron's training dummies (FADUMMY): counts per group and the timed run. */
extern s32 gDummyThrowCount;          /* dummies of group 0x5F (Mojo_LoadLevel) */
extern s32 gDummyRunCount;          /* dummies of group 0x5E */
extern s32 gDummyThrowDown;          /* group 0x5F dummies knocked over; all fire DLCHER_DUMMY_THROW_DONE */
extern s32 gDummyRunDown;          /* group 0x5E dummies knocked over; all in time fire DLCHER_SUCCEED */
extern s32 gDummyRunTimer;          /* frames left of the timed run ("Time Left"), 400 at the start */

void Trigger_Update(s32 kind);
s32 Trigger_Add(Object *obj, s32 kind, s32 repeat, s32 range, s32 arg4, char *dialog,
                  void (*callback)(Object *obj));
void Story_ClearObjects(void);

#endif
