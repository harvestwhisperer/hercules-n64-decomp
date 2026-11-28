#include "common.h"
#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/actors/braxis.h"
#include "src/game/actors/cyclops.h"
#include "src/game/actors/harpy.h"
#include "src/game/world/level.h"
#include "src/game/core/main.h"
#include "src/game/actors/minotaur.h"
#include "src/game/actors/mnem.h"
#include "src/game/world/mojo.h"
#include "src/game/actors/npc.h"
#include "src/game/world/object.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/gfx/ska.h"
#include "src/game/actors/thief.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/actors/quadruped.h"
#include "src/game/actors/satyr.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"
#include "src/game/actors/witch.h"
#include "src/game/ui/dialog.h"

/* MOJO level loader. A level resource is a list of chunks (types/mojo.h). Objects are built in a
 * template Object: chunk 0x01 resets it, 0x04 sets its draw class, 0x03 sets properties and
 * 0x11/0x21/0x22 load its model; every position chunk (0x12, 0x24) then creates one object as a
 * copy of the template. Chunks 0x31/0x33 load and place actors (enemies, bosses, NPCs). */

/* Resource IDs: the prototypes' archive lacks two entries before ID 2006, PAL numbers its own. */
#if defined(VERSION_PAL)
#define RES(us, pal) (pal)
#elif defined(VERSION_P1999)
#define RES(us, pal) ((us) >= 2006 ? (us) - 2 : (us))
#elif defined(VERSION_P2000)
#define RES(us, pal) ((us) >= 2006 ? (us) - 2 : (us))
#else
#define RES(us, pal) (us)
#endif

extern s32 sMojoStoreNextObject;       /* the next object created is stored through gMojoObjectSlot */
extern s32 sMojoChestModelSlot;       /* model slot of the next object (ModelActor_Create), -1 = none */
extern s32 D_800B5CF8;
extern s32 D_800B5CFC;
extern s32 D_800B5D00;
extern s32 sMojoModelMode;       /* mode passed to ModelSlot_LoadWithGeom for the template's model */
extern Object **gMojoObjectSlot;  /* where the next object created is stored */
extern s32 gActorTypeLoaded[0x35]; /* actor types whose resources are loaded */

extern Object *gSwitchObjects[];
extern s32 D_800BDD58;

/* Sets the template's draw class (chunk 0x04, also property 3): update (draw) function, render
 * state, priority. Render-state modes: 0 opaque, 1 translucent, 2 cut-out, 4 cloud. */
void Mojo_SetDrawClass(Object *tmpl, s32 kind) {
    tmpl->priority = 2;
    tmpl->alpha = 0xFF;
    tmpl->collision = 1;
    sMojoModelMode = 0;
    tmpl->vars.prop.scrollS = 0;
    tmpl->vars.prop.scrollT = 0;
    tmpl->vars.prop.texS = 0;
    tmpl->vars.prop.texT = 0;
    tmpl->vars.prop.cullRange = gDefaultDrawRange;
    switch (kind) {
        case 0: /* opaque model */
            tmpl->draw = (void *)Obj_DrawModelProp;
            tmpl->renderState = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
            tmpl->priority = 2;
            tmpl->alpha = 0xFF;
            break;
        case 1: /* not drawn */
            tmpl->draw = Obj_NoOp;
            tmpl->priority = -1;
            break;
        case 3: /* translucent, pulsing grey */
            tmpl->renderState = RenderState_Pack(0, 1, 1, 3, gFogEnabled, 0, 2, 0);
            tmpl->draw = (void *)Obj_DrawModelPulse;
            tmpl->priority = 7;
            tmpl->alpha = 0x20;
            break;
        case 2: /* translucent */
            tmpl->renderState = RenderState_Pack(0, 1, 1, 3, gFogEnabled, 0, 1, 0);
            tmpl->priority = 7;
            tmpl->draw = (void *)Obj_DrawModelProp;
            tmpl->unk_C8 = -1;
            break;
        case 7: /* cut-out (names with ')') */
            tmpl->renderState = RenderState_Pack(0, 1, 2, 2, gFogEnabled, 0, 1, 0);
            break;
        case 11: /* cloud, drawn with a 32x32 tile */
            sMojoModelMode = 2;
            tmpl->renderState = RenderState_Pack(0, 1, 4, 6, 0, 0, 1, 0);
            tmpl->draw = (void *)Obj_DrawModelProp;
            tmpl->priority = 7;
            tmpl->draw = (void *)Obj_DrawModelTile32;
            tmpl->alpha = 0xFF;
            tmpl->vars.prop.cullRange = gDefaultDrawRange;
            break;
        case 4:
        case 5:
        case 6:
        case 12:
            /* scrolling texture (Obj_DrawModelScroll: t scrolls by scrollT, negative = every n frames) */
            sMojoModelMode = 2;
            tmpl->renderState = RenderState_Pack(0, 1, 4, 6, 0, 0, 2, 0);
            tmpl->alpha = 0x80;
            switch (kind) {
                case 6:
                    tmpl->vars.prop.scrollT = -2;
                    tmpl->vars.prop.scrollS = 0;
                    tmpl->priority = 5;
                    break;
                case 4:
                    tmpl->vars.prop.scrollT = 4;
                    tmpl->vars.prop.scrollS = 0;
                    tmpl->priority = 6;
                    break;
                case 5:
                    tmpl->vars.prop.scrollT = 1;
                    tmpl->vars.prop.scrollS = 0;
                    tmpl->priority = 5;
                    break;
                case 12:
                    tmpl->vars.prop.scrollT = -2;
                    tmpl->vars.prop.scrollS = 0;
                    tmpl->priority = 2;
                    tmpl->renderState = RenderState_Pack(0, 1, 0, 6, 0, 0, 1, 0);
                    tmpl->alpha = 0xFF;
                    break;
            }
            tmpl->draw = (void *)Obj_DrawModelScroll;
            tmpl->vars.prop.texS = 0;
            tmpl->vars.prop.texT = 0;
            tmpl->collision = -1;
            tmpl->vars.prop.cullRange = gDefaultDrawRange;
            break;
    }
}

/* Copies the template into a new object, or resets the template when `tmpl` is NULL. */
void Obj_CopyProps(Object *obj, Object *tmpl) {
    if (tmpl != NULL) {
        obj->worldPos[0] = tmpl->worldPos[0];
        obj->worldPos[1] = tmpl->worldPos[1];
        obj->worldPos[2] = tmpl->worldPos[2];
        obj->type = tmpl->type;
        obj->attachMtx = tmpl->attachMtx;
        obj->vars.mojo.p[0] = tmpl->vars.mojo.p[0];
        obj->vars.mojo.p[1] = tmpl->vars.mojo.p[1];
        obj->vars.mojo.p[2] = tmpl->vars.mojo.p[2];
        obj->vars.mojo.p[3] = tmpl->vars.mojo.p[3];
        obj->vars.mojo.p[4] = tmpl->vars.mojo.p[4];
        obj->vars.mojo.p[5] = tmpl->vars.mojo.p[5];
        obj->vars.mojo.p[6] = tmpl->vars.mojo.p[6];
        obj->vars.mojo.p[7] = tmpl->vars.mojo.p[7];
        obj->vars.mojo.p[8] = tmpl->vars.mojo.p[8];
        obj->vars.mojo.p[9] = tmpl->vars.mojo.p[9];
        obj->vars.mojo.p[10] = tmpl->vars.mojo.p[10];
        obj->vars.mojo.cullRange = tmpl->vars.mojo.cullRange;
        obj->vars.mojo.particleKind = tmpl->vars.mojo.particleKind;
        obj->vars.mojo.extra[0] = tmpl->vars.mojo.extra[0];
        obj->vars.mojo.extra[1] = tmpl->vars.mojo.extra[1];
        obj->vars.mojo.extra[2] = tmpl->vars.mojo.extra[2];
        obj->vars.mojo.extra[3] = tmpl->vars.mojo.extra[3];
        obj->vars.mojo.dropItem = tmpl->vars.mojo.dropItem;
        obj->vars.mojo.extra88 = tmpl->vars.mojo.extra88;
        obj->vars.mojo.floorKind = tmpl->vars.mojo.floorKind;
        obj->vars.mojo.dropAmount = tmpl->vars.mojo.dropAmount;
        obj->update = tmpl->update;
        obj->draw = tmpl->draw;
        obj->renderState = tmpl->renderState;
        obj->priority = tmpl->priority;
        obj->alpha = tmpl->alpha;
        obj->unk_28 = tmpl->unk_28;
        obj->health = obj->maxHealth = tmpl->health;
        obj->collision = tmpl->collision;
        obj->height = tmpl->height;
        obj->radius = tmpl->radius;
        obj->shadowSize = tmpl->shadowSize;
        obj->unk_C8 = tmpl->unk_C8;
        obj->unk_D8 = tmpl->unk_D8;
        obj->sound = tmpl->sound;
        obj->floorY = tmpl->floorY;
    } else {
        obj->alpha = 0xFF;
        obj->priority = 2;
        obj->type = 0;
        obj->rotY = 0;
        obj->rotX = 0;
        obj->rotZ = 0;
        obj->unk_E4 = 0;
        obj->unk_E8 = 0;
        obj->unk_EC = 0;
        obj->vid = 0;
        obj->renderState = 0;
        obj->image = 0;
        obj->timer = 0;
        obj->attachMtx = NULL;
        obj->unk_28 = 0;
        obj->worldPos[0] = obj->worldPos[1] = obj->worldPos[2] = 0.0f;
        obj->viewPos[0] = 0.0f;
        obj->viewPos[1] = 0.0f;
        obj->viewPos[2] = 0.0f;
        obj->scale[0] = 0.0f;
        obj->scale[1] = 0.0f;
        obj->scale[2] = 0.0f;
        obj->prevPos[0] = 0.0f;
        obj->prevPos[1] = 0.0f;
        obj->prevPos[2] = 0.0f;
        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
        obj->accel[0] = obj->accel[1] = obj->accel[2] = 0.0f;
        obj->vars.mojo.p[0] = 0;
        obj->update = obj->draw = Obj_NoOp;
        obj->health = obj->maxHealth = 100;
        obj->vars.mojo.p[1] = 0;
        obj->vars.mojo.p[2] = 0;
        obj->vars.mojo.p[3] = 0;
        obj->vars.mojo.p[4] = 0;
        obj->vars.mojo.p[5] = 0;
        obj->vars.mojo.p[6] = 0;
        obj->vars.mojo.p[7] = 0;
        obj->vars.mojo.p[8] = 0;
        obj->vars.mojo.p[9] = 0;
        obj->vars.mojo.p[10] = 0;
        obj->vars.mojo.cullRange = 0;
        obj->vars.mojo.particleKind = 0;
        obj->vars.mojo.extra[0] = 0;
        obj->vars.mojo.extra[1] = 0;
        obj->vars.mojo.extra[2] = 0;
        obj->vars.mojo.extra[3] = 0;
        obj->vars.mojo.dropItem = 0;
        obj->vars.mojo.extra88 = 0;
        obj->vars.mojo.floorKind = 0;
        obj->vars.mojo.dropAmount = 0;
        obj->collision = 0;
        obj->unk_C8 = 0;
        obj->radius = 0.0f;
        obj->height = 0.0f;
        obj->unk_D8 = -1;
        obj->sound = NULL;
        obj->shadowSize = 125.0f;
    }
}

/* Applies a property (chunk 0x03: key, value) to the template. Key 4 is the object kind; keys
 * 11..21 are the parameters p0..p10 (a value of 0 keeps the current one). */
void Mojo_SetProperty(Object *tmpl, MojoChunk *chunk) {
    s32 value = chunk->u.prop.value;
    Object *sfx;

    switch (chunk->u.prop.key) {
        case 0:
        case 3: /* draw class, also given by chunk 0x04 */
            break;
        case 4:
            if (value == 0) {
                break;
            }
            switch (value) {
                case 0x63: /* BARREL, MILKCAN, STONE* */
                    Throwable_Init(tmpl);
                    tmpl->health = tmpl->maxHealth = 200;
                    tmpl->vars.throwable.weight = 500;
                    tmpl->collision = 1;
                    break;
                case 0x62: /* VINECLIM */
                    tmpl->type = 0x22;
                    tmpl->health = tmpl->maxHealth = 100;
                    tmpl->vars.actor.throwHeading = 0;
                    tmpl->vars.actor.hold.w = 0;
                    tmpl->attachMtx = NULL;
                    tmpl->collision = 1;
                    break;
                case 0x61: /* CRATE, OLBLOCK, OLSTATUE */
                    PushBlock_Init(tmpl);
                    break;
                case 0x5F: /* FADUMMY */
                    Dummy_Init(tmpl);
                    tmpl->vars.dummy.knockState = -5;
                    tmpl->vars.dummy.slideFrames = 70;
                    tmpl->vars.dummy.group = value;
                    break;
                case 0x5E:
                case 0x60: /* FADUMMY */
                    Dummy_Init(tmpl);
                    tmpl->vars.dummy.group = value;
                    break;
                case 0x5D: /* FOTENT*: spawns the actor type in p9 */
                    tmpl->update = Spawner_Update;
                    tmpl->collision = 1;
                    tmpl->type = 0x40;
                    break;
                case 0x5B:
                case 0x5C: /* CRCKWAL* */
                    tmpl->type = 0x40;
                    tmpl->collision = 1;
                    break;
                case 0x5A: /* GOSPDSTL, GRSTATUE, OLKEY1, ...: object named for the story scripts */
                    sMojoStoreNextObject = 1;
                    switch (gCurrentArea) {
                        case 5:
                            gMojoObjectSlot = (Object **)&D_80151E9C;
                            break;
                        case 0x12:
                        case 0x17:
                        case 0x36:
                            tmpl->type = 0x41;
                            break;
                    }
                    break;
                case 0x59:
                    D_800BDD58 = 1;
                    break;
                case 0x57: /* CAMERA: GENOBJ camera */
                    tmpl->type = 0x3F;
                    tmpl->update = tmpl->draw = Obj_NoOp;
                    break;
                case 0x56:
                    tmpl->update = FallingBlock_Update;
                    break;
                case 0x55:
                    if (gCurrentArea == 0xB) {
                        sMojoStoreNextObject = 1;
                    }
                    break;
                case 0x54: /* WARP: warp-in point */
                    tmpl->type = 0x4B;
                    tmpl->draw = Obj_NoOp;
                    tmpl->collision = 0;
                    break;
                case 0x53: /* WARP */
                    tmpl->type = 0x4C;
                    tmpl->update = Warp_Update;
                    tmpl->draw = Obj_NoOp;
                    tmpl->collision = 0;
                    tmpl->vars.mojo.notCopied[0] = 0;
                    tmpl->vars.mojo.notCopied[1] = 0;
                    tmpl->vars.warp.unk_84 = 5;
                    break;
                case 0x52: /* CHEST */
                    sMojoChestModelSlot = 0x3A;
                    tmpl->type = 0x39;
                    tmpl->update = Chest_Update;
                    tmpl->draw = ModelActor_Draw;
                    break;
                case 0x51: /* FIRE */
                    tmpl->type = 0;
                    tmpl->update = (void *)Fire_Create;
                    break;
                case 0x50: /* LBBLADE*, LBSLAB*, LBSPIK* */
                    tmpl->update = MovingTrap_Update;
                    break;
                case 0x4F: /* CHEST */
                    sMojoChestModelSlot = 0x3B;
                    tmpl->type = 0x39;
                    tmpl->update = Chest_Update;
                    tmpl->draw = ModelActor_Draw;
                    break;
                case 0x4E:
                    tmpl->update = (void *)ParticleGen_Create;
                    tmpl->type = 0;
                    tmpl->vars.mojo.particleKind = 0x4E;
                    break;
                case 0x4D:
                    tmpl->update = (void *)ParticleGen_Create;
                    tmpl->type = 0;
                    tmpl->vars.mojo.particleKind = 0x4D;
                    break;
                case 0x4C:
                    tmpl->update = (void *)ParticleGen_Create;
                    tmpl->type = 0;
                    tmpl->vars.mojo.particleKind = 0x4C;
                    break;
                case 0x4B: /* MIST */
                    tmpl->update = (void *)ParticleGen_Create;
                    tmpl->type = 0;
                    tmpl->vars.mojo.particleKind = 0x4B;
                    break;
                case 0x4A: /* MNTARGT* */
                    tmpl->type = 0x1C;
                    tmpl->update = MnemTarget_Update;
                    tmpl->draw = (void *)Obj_DrawModelF;
                    tmpl->vars.mojo.notCopied[0] = 0x95;
                    tmpl->health = 0x95;
                    tmpl->maxHealth = 0x95;
                    tmpl->height = 0.0f;
                    tmpl->vars.mojo.p[1] = 0;
                    break;
                case 0x49: /* MNSPOUT* */
                    tmpl->type = 0x1D;
                    tmpl->update = MnemSpout_Update;
                    tmpl->draw = (void *)Obj_DrawModelF;
                    tmpl->vars.mojo.notCopied[0] = 0x95;
                    tmpl->health = 0x95;
                    tmpl->maxHealth = 0x95;
                    tmpl->height = 0.0f;
                    tmpl->vars.mojo.p[1] = 0;
                    break;
                case 0x48: /* MNDOOR* */
                    tmpl->type = 0x59;
                    tmpl->update = MnemDoor_Update;
                    tmpl->draw = (void *)Obj_DrawModelF;
                    tmpl->vars.mojo.p[1] = 0;
                    sfx = SoundEmitter_Create(0x1D, 2, 5000);
                    tmpl->sound = sfx;
                    sfx->vars.soundEmitter.enabled = 0;
                    break;
                case 0x47: /* MNGWATR* */
                    tmpl->type = 0x5A;
                    tmpl->update = MnemWater_Update;
                    tmpl->draw = (void *)Obj_DrawModelF;
                    tmpl->vars.mojo.p[1] = 0;
                    tmpl->vars.mojo.p[2] = 0;
                    break;
                case 0x45:
                    tmpl->type = 0x3C;
                    break;
                case 0x44: /* removed while the cyclops state is set */
                    if (gDialogVars.cyclopsState != 0) {
                        tmpl->type = 0;
                    }
                    break;
                case 0x43: /* removed until the cyclops state is set */
                    if (gDialogVars.cyclopsState == 0) {
                        tmpl->type = 0;
                    }
                    break;
                case 0x42: /* BUTTNOUT, RDLEVRUP */
                    tmpl->update = (void *)SwitchObj_RemovePressed;
                    break;
                case 0x41: /* sound emitter once the cyclops state is set */
                    if (gDialogVars.cyclopsState == 0) {
                        tmpl->type = 0;
                        break;
                    }
                    /* fallthrough */
                case 0x46: /* SOUND: sound emitter */
                    tmpl->update = (void *)SoundEmitter_Create;
                    tmpl->type = 0;
                    tmpl->collision = 1;
                    break;
                default:
                    fatal_error("Undefined type in mojo!\n");
                    break;
            }
            break;
        case 11:
            if (value != 0) {
                tmpl->vars.mojo.p[0] = value;
            }
            break;
        case 12:
            if (value != 0) {
                tmpl->vars.mojo.p[1] = value;
            }
            if (tmpl->type == 0x20) {
                switch (tmpl->vars.throwable.kind) {
                    case 1:
                        tmpl->radius = 200.0f;
                        tmpl->height = 300.0f;
                        break;
                    case 2:
                        tmpl->radius = 300.0f;
                        tmpl->height = 350.0f;
                        break;
                    case 3:
                        tmpl->radius = 120.0f;
                        tmpl->height = 300.0f;
                        break;
                    case 4:
                        tmpl->radius = 120.0f;
                        tmpl->height = 300.0f;
                        break;
                    case 5:
                        tmpl->radius = 120.0f;
                        tmpl->height = 500.0f;
                        break;
                    case 0:
                    case 6:
                    case 7:
                        tmpl->radius = 150.0f;
                        tmpl->height = 300.0f;
                        break;
                }
            }
            break;
        case 13:
            if (value != 0) {
                tmpl->vars.mojo.p[2] = value;
            }
            break;
        case 14:
            if (value != 0) {
                tmpl->vars.mojo.p[3] = value;
            }
            break;
        case 15:
            if (value != 0) {
                tmpl->vars.mojo.p[4] = value;
            }
            break;
        case 16:
            if (value != 0) {
                tmpl->vars.mojo.p[5] = value;
            }
            break;
        case 17:
            if (value != 0) {
                tmpl->vars.mojo.p[6] = value;
            }
            break;
        case 18:
            if (value != 0) {
                tmpl->vars.mojo.p[7] = value;
            }
            break;
        case 19:
            if (value != 0) {
                tmpl->vars.mojo.p[8] = value;
            }
            break;
        case 20:
            if (value != 0) {
                tmpl->vars.mojo.p[9] = value;
            }
            break;
        case 21:
            if (value != 0) {
                tmpl->vars.mojo.p[10] = value;
            }
            break;
        case 6:
            switch (value) {
                case 0:
                    tmpl->vars.mojo.dropItem = 0x53;
                    tmpl->vars.mojo.dropAmount = 5;
                    break;
                case 1:
                    tmpl->vars.mojo.dropItem = 0x54;
                    break;
                case 2:
                    tmpl->vars.mojo.dropItem = 0x57;
                    break;
                case 3:
                    tmpl->vars.mojo.dropItem = 0x55;
                    break;
                case 4:
                    tmpl->vars.mojo.dropItem = 0x56;
                    break;
                case 15:
                    tmpl->vars.mojo.dropItem = 0x59;
                    break;
                case 16:
                    tmpl->vars.mojo.dropItem = 0x5A;
                    break;
                case 17:
                    tmpl->vars.mojo.dropItem = 0x5B;
                    break;
                case 18:
                    tmpl->vars.mojo.dropItem = 0x5C;
                    break;
                case 5:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x12;
                    break;
                case 6:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x13;
                    break;
                case 7:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x14;
                    break;
                case 8:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x15;
                    break;
                case 9:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x16;
                    break;
                case 10:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x17;
                    break;
                case 11:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x18;
                    break;
                case 12:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x19;
                    break;
                case 13:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x1A;
                    break;
                case 14:
                    tmpl->vars.mojo.dropItem = 0x58;
                    tmpl->vars.mojo.dropAmount = 0x1B;
                    break;
                case 19:
                    tmpl->vars.mojo.dropItem = 0x53;
                    tmpl->vars.mojo.dropAmount = 10;
                    break;
                case 20:
                    tmpl->vars.mojo.dropItem = 0x53;
                    tmpl->vars.mojo.dropAmount = 0x14;
                    break;
            }
            break;
        case 7:
            tmpl->unk_C8 = value;
            break;
    }
}

#ifdef NON_MATCHING
/* Global object pointer that the next object created is stored in (gMojoObjectSlot). */
#define SLOT(sym) ((Object **)&(sym))

/* Loads a MOJO level: resource `mojoId`, texture bank `texBankId`. Unless `noPlayerStart`,
 * chunks 0x51/0x53 place the player at the level's start. Register allocation and block layout
 * differ from the ROM (which keeps the constant 1 and a second chunk pointer in saved registers
 * and has a larger frame). */
void Mojo_LoadLevel(s32 mojoId, s32 texBankId, s32 noPlayerStart) {
    Object tmpl;        /* the object being built */
    f32 spawnPos[3];    /* ParticleGen_Create spawners: position (0x24), then rotation (0x02) */
    s32 spawnRot[3];
    MojoChunk *chunk;
    Object *obj;        /* last object created or selected */
    Object *actor;
    Object *sfx;
    s32 flags = 0;      /* from the object name: 1 '%' no update, 2 '$', 4 sector, 9 '~' */
    s32 nextSlot = 0;   /* next level model slot, from 0x86 on */
    s32 slot = 0;       /* model slot of the template */
    s32 actorType;      /* chunk 0x31 */
    s32 inObjects = FALSE; /* after chunk 0x20 */
    s32 loadedSlot3C = FALSE;
    s32 loadedSlot3D = FALSE;
    s32 loadedSlot3F = FALSE;
    s32 slotIndex = 0;
    s32 extra;
    s32 r;
    s32 i;

    for (i = 0x34; i >= 0; i--) {
        gActorTypeLoaded[i] = 0;
    }
    D_800B5CF8 = 0;
    D_800B5CFC = 0;
    D_800B5D00 = 0;
    LevelBounds_Reset();
    /* skip the "MOJO" magic */
    chunk = (MojoChunk *)((u8 *)rsc_get_data(Resource_Load(mojoId)) + 4);

    while (chunk->type != 0xFFFF) {
        switch (chunk->type) {
            case 0x13:
                TexBank_Set(Resource_Load(texBankId));
                break;
            case 0x04:
                Mojo_SetDrawClass(&tmpl, chunk->u.value);
                break;
            case 0x10:
                /* start of the scenery objects */
                Obj_CopyProps(&tmpl, NULL);
                tmpl.draw = (void *)Obj_DrawModelProp;
                tmpl.vars.mojo.cullRange = gDefaultDrawRange;
                tmpl.renderState = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
                tmpl.type = 0x48;
                tmpl.collision = 1;
                break;
            case 0x12:
                /* position: one more copy of the template (or a sector point list) */
                if (flags & 4) {
                    Sector_Translate(gSectorMax, chunk->u.vec[0], chunk->u.vec[2]);
                    gSectorMax++;
                } else if (flags & 1) {
                    tmpl.worldPos[0] = chunk->u.vec[0];
                    tmpl.worldPos[1] = chunk->u.vec[1];
                    tmpl.worldPos[2] = chunk->u.vec[2];
                    obj = Obj_CreateModel(slot);
                    Obj_CopyProps(obj, &tmpl);
                    obj->update = obj->draw = Obj_NoOp;
                } else if (tmpl.type != 0) {
                    LevelBounds_AddModel(slot, chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2]);
                    tmpl.worldPos[0] = chunk->u.vec[0];
                    tmpl.worldPos[1] = chunk->u.vec[1];
                    tmpl.worldPos[2] = chunk->u.vec[2];
                    tmpl.floorY = chunk->u.vec[1];
                    obj = Obj_CreateModel(slot);
                    Obj_CopyProps(obj, &tmpl);
                    if (obj->update == Spawner_Update) {
                        actor_type_load(obj->vars.spawner.actorType);
                        if (obj->vars.spawner.health != 0) {
                            obj->health = obj->maxHealth = obj->vars.spawner.health;
                        }
                        if (!loadedSlot3F) {
                            loadedSlot3F = TRUE;
                            Model_SetRgba16Repeat(0);
                            Resource_LoadModel(0x3F, RES(0x813, 0x7F3));
                            Model_SetRgba16Repeat(1);
                            Resource_LoadSka(12, RES(0x812, 0x7F2), 0);
                            Resource_LoadSka(13, RES(0x80F, 0x7EF), 0);
                            Resource_LoadSka(14, RES(0x810, 0x7F0), 0);
                            Resource_LoadSka(15, RES(0x811, 0x7F1), 0);
                        }
                    }
                }
                if ((flags & 9) == 9) {
                    obj->vars.prop.floorKind = -998;
                }
                if (tmpl.update == (void *)Fire_Create) {
                    if (tmpl.vars.mojo.p[3] != 0) {
                        obj = Fire_Create(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2], tmpl.vars.mojo.p[0],
                                            tmpl.vars.mojo.p[1], tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[3], tmpl.vars.mojo.p[4]);
                    } else {
                        obj = NULL;
                        Fire_Create(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2], tmpl.vars.mojo.p[0], tmpl.vars.mojo.p[1],
                                      tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[3], tmpl.vars.mojo.p[4]);
                    }
                }
                if (tmpl.update == MovingTrap_Update) {
                    obj->vars.actor.sector = -1;
                    Obj_UpdateSector(obj, obj->worldPos[0], obj->worldPos[2]);
                    sfx = SoundEmitter_Create(0x1D, 2, 2000);
                    obj->sound = sfx;
                    sfx->vars.soundEmitter.enabled = 0;
                }
                if (tmpl.update == (void *)SwitchObj_RemovePressed) {
                    obj->update = Obj_NoOp;
                    gSwitchObjects[gSwitchObjectCount++] = obj;
                    Resource_LoadModelMode0(0x66, RES(0x6CE, 0x6AF), 0, 0);
                    Resource_LoadModelMode0(0x67, RES(0x1E0, 0x1E2), 0, 0);
                }
                if (flags & 2) {
                    obj->vars.prop.floorKind = -999;
                }
                if (sMojoStoreNextObject != 0) {
                    sMojoStoreNextObject = 0;
                    if (gCurrentArea == 0xB) {
                        gMojoObjectSlot = SLOT(D_801517D8) + obj->vars.mojo.p[3];
                    }
                    *gMojoObjectSlot = obj;
                }
                flags = 0;
                break;
            case 0x20:
                /* start of the interactive objects */
                Obj_CopyProps(&tmpl, NULL);
                inObjects = TRUE;
                tmpl.draw = (void *)Obj_DrawModelProp;
                tmpl.vars.mojo.cullRange = gDefaultDrawRange;
                tmpl.renderState = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
                tmpl.type = 3;
                tmpl.collision = 1;
                break;
            case 0x24:
                /* position: create an object of the template's kind */
                tmpl.worldPos[0] = chunk->u.vec[0];
                tmpl.worldPos[1] = chunk->u.vec[1];
                tmpl.worldPos[2] = chunk->u.vec[2];
                tmpl.floorY = chunk->u.vec[1];
                if (tmpl.type == 0x4B) {
                    obj = Obj_CreateGeneric();
                    gWarpInPoints[gWarpInCount++] = obj;
                    if (gWarpInCount > 20) {
                        fatal_error("Too many warpin points.  Max %d.\n", 20);
                    }
                    obj->worldPos[0] = chunk->u.vec[0];
                    obj->worldPos[1] = chunk->u.vec[1];
                    obj->worldPos[2] = chunk->u.vec[2];
                } else if (tmpl.type == 0x4C) {
                    obj = Obj_CreateGeneric();
                    obj->worldPos[0] = chunk->u.vec[0];
                    obj->worldPos[1] = chunk->u.vec[1];
                    obj->worldPos[2] = chunk->u.vec[2];
                    if (tmpl.vars.mojo.p[9] == 0x63) {
                        gOlympusBlockWarp = obj;
                    } else if (tmpl.vars.mojo.p[9] == 0x62) {
                        gGosWarp = obj;
                    } else if (tmpl.vars.mojo.p[9] == 0x61) {
                        gOlympusPedWarp0 = obj;
                    } else if (tmpl.vars.mojo.p[9] == 0x60) {
                        gOlympusPedWarp1 = obj;
                    } else if (tmpl.vars.mojo.p[9] == 0x5F) {
                        gOlympusPedWarp2 = obj;
                    } else if (tmpl.vars.mojo.p[9] == 0x5E) {
                        gOlympusPedWarp3 = obj;
                    } else if (tmpl.vars.mojo.p[9] == 0x5D) {
                        gOlympusKeyWarp = obj;
                    } else if (tmpl.vars.mojo.p[9] == 0x5C) {
                        gOlympusBraxWarp = obj;
                    } else if (tmpl.vars.mojo.p[2] != 0) {
                        WarpFx_Create(obj->worldPos);
                    }
                } else if (tmpl.type == 0x3C) {
                    obj = Critter_Create(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2]);
                } else if (sMojoChestModelSlot >= 0) {
                    obj = ModelActor_Create(sMojoChestModelSlot, 0, 0, 0);
                    sMojoChestModelSlot = -1;
                } else if (tmpl.type != 0) {
                    obj = Obj_CreateModel(slot);
                }
                if (tmpl.type != 0) {
                    Obj_CopyProps(obj, &tmpl);
                }
                if (tmpl.update == (void *)Fire_Create) {
                    if (tmpl.vars.mojo.p[3] != 0) {
                        obj = Fire_Create(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2], tmpl.vars.mojo.p[0],
                                            tmpl.vars.mojo.p[1], tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[3], tmpl.vars.mojo.p[4]);
                    } else {
                        obj = NULL;
                        Fire_Create(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2], tmpl.vars.mojo.p[0], tmpl.vars.mojo.p[1],
                                      tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[3], tmpl.vars.mojo.p[4]);
                    }
                }
                if (tmpl.update == (void *)SoundEmitter_Create) {
                    obj = SoundEmitter_Create(tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[6], tmpl.vars.mojo.p[3]);
                    obj->worldPos[0] = chunk->u.vec[0];
                    obj->worldPos[1] = chunk->u.vec[1];
                    obj->worldPos[2] = chunk->u.vec[2];
                    obj->vars.soundEmitter.reverbMax = tmpl.vars.mojo.p[0];
                    obj->vars.soundEmitter.repeatDelay = tmpl.vars.mojo.p[1];
                    obj->vars.soundEmitter.fx = tmpl.vars.mojo.p[2];
                    obj->vars.soundEmitter.range = tmpl.vars.mojo.p[3];
                    obj->vars.soundEmitter.randomRepeat = tmpl.vars.mojo.p[4];
                    obj->vars.soundEmitter.randomRange = tmpl.vars.mojo.p[5];
                    extra = 0;
                    if (obj->vars.soundEmitter.randomRepeat != 0 || obj->vars.soundEmitter.randomRange != 0) {
                        r = guRandom();
                        extra = r % obj->vars.soundEmitter.randomRange + (guRandom() % obj->vars.soundEmitter.randomRange + obj->vars.soundEmitter.randomRange * 2 + 1);
                    }
                    if (obj->vars.soundEmitter.repeatDelay == 0) {
                        obj->vars.soundEmitter.startDelay = 0;
                    } else if (tmpl.vars.mojo.p[7] != 0) {
                        obj->vars.soundEmitter.startDelay = tmpl.vars.mojo.p[7] * 100;
                    } else {
                        obj->vars.soundEmitter.startDelay = (obj->vars.soundEmitter.repeatDelay + extra) * 100;
                    }
                }
                if (tmpl.update == (void *)ParticleGen_Create) {
                    spawnPos[0] = chunk->u.vec[0];
                    spawnPos[1] = chunk->u.vec[1];
                    spawnPos[2] = chunk->u.vec[2];
                }
                if (tmpl.update == MovingTrap_Update) {
                    obj->vars.actor.sector = -1;
                    Obj_UpdateSector(obj, obj->worldPos[0], obj->worldPos[2]);
                    sfx = SoundEmitter_Create(0x1D, 2, 2000);
                    obj->sound = sfx;
                    sfx->vars.soundEmitter.enabled = 0;
                }
                if (tmpl.update == (void *)SwitchObj_RemovePressed) {
                    obj->update = Obj_NoOp;
                    gSwitchObjects[gSwitchObjectCount++] = obj;
                    Resource_LoadModelMode0(0x66, RES(0x6CE, 0x6AF), 0, 0);
                    Resource_LoadModelMode0(0x67, RES(0x1E0, 0x1E2), 0, 0);
                }
                if (tmpl.type == 0x1E) {
                    if (obj->vars.dummy.group == 0x5E) {
                        gDummyRunCount++;
                    } else if (obj->vars.dummy.group == 0x5F) {
                        gDummyThrowCount++;
                        DazeFx_Spawn(obj);
                    }
                }
                if (tmpl.update == Spawner_Update) {
                    actor_type_load(obj->vars.spawner.actorType);
                    if (obj->vars.spawner.health != 0) {
                        obj->health = obj->maxHealth = obj->vars.spawner.health;
                    }
                    if (!loadedSlot3F) {
                        loadedSlot3F = TRUE;
                        Model_SetRgba16Repeat(0);
                        Resource_LoadModel(0x3F, RES(0x813, 0x7F3));
                        Model_SetRgba16Repeat(1);
                        Resource_LoadSka(12, RES(0x812, 0x7F2), 0);
                        Resource_LoadSka(13, RES(0x80F, 0x7EF), 0);
                        Resource_LoadSka(14, RES(0x810, 0x7F0), 0);
                        Resource_LoadSka(15, RES(0x811, 0x7F1), 0);
                    }
                } else if (tmpl.type == 0x40) {
                    obj->health = obj->maxHealth = obj->vars.breakable.health;
                    if (obj->vars.breakable.debrisKind == 1) {
                        if (!loadedSlot3C) {
                            loadedSlot3C = TRUE;
                            Model_SetRgba16Repeat(0);
                            Resource_LoadModel(0x3C, RES(0x6EA, 0x6CB));
                            Model_SetRgba16Repeat(1);
                            Resource_LoadSka(9, RES(0x6EB, 0x6CC), 0);
                        }
                    } else if (obj->vars.breakable.debrisKind == 2 && !loadedSlot3D) {
                        loadedSlot3D = TRUE;
                        Model_SetRgba16Repeat(0);
                        Resource_LoadModel(0x3D, RES(0x6EC, 0x6CD));
                        Model_SetRgba16Repeat(1);
                        Resource_LoadSka(10, RES(0x6ED, 0x6CE), 0);
                    }
                }
                if (tmpl.type == 0x39) {
                    Trigger_Add(obj, 7, 1, obj->vars.chest.range + 100, 0, gChestDialogNames[obj->vars.chest.number], NULL);
                }
                if (tmpl.type == 0x3F) {
                    if (gGenObjCameraCount >= 10) {
                        fatal_error("Too many GENOBJ cameras:%d\n", gGenObjCameraCount + 1);
                    }
                    gGenObjCameras[gGenObjCameraCount++] = obj;
                }
                if (flags & 2) {
                    obj->vars.prop.floorKind = -999;
                }
                flags = 0;
                if (sMojoStoreNextObject != 0) {
                    /* named objects of the story scripts, by area and parameter 1 */
                    switch (gCurrentArea) {
                        case 5:
                            if (obj->vars.mojo.p[1] == 1) {
                                gMojoObjectSlot = SLOT(D_80151E58);
                            }
                            break;
                        case 2:
                            switch (obj->vars.mojo.p[1]) {
                                case 0: gMojoObjectSlot = SLOT(gTraycusGate0); break;
                                case 1: gMojoObjectSlot = SLOT(gTraycusGate1); break;
                                case 2: gMojoObjectSlot = SLOT(gTraycusGate2); break;
                                case 3: gMojoObjectSlot = SLOT(gTraycusGate3); break;
                                case 4: gMojoObjectSlot = SLOT(gTraycusWheel); break;
                            }
                            break;
                        case 0x1A:
                            switch (obj->vars.mojo.p[1]) {
                                case 5: gMojoObjectSlot = SLOT(gMill1); break;
                                case 6: gMojoObjectSlot = SLOT(gMill2); break;
                            }
                            break;
                        case 1:
                            switch (obj->vars.mojo.p[1]) {
                                case 0: gMojoObjectSlot = SLOT(gForestKeyhole); break;
                                case 1: gMojoObjectSlot = SLOT(gForestDoor1L); break;
                                case 2: gMojoObjectSlot = SLOT(gForestDoor1R); break;
                                case 3: gMojoObjectSlot = SLOT(gForestDoor1LOpen); break;
                                case 4: gMojoObjectSlot = SLOT(gForestDoor1ROpen); break;
                                case 5: gMojoObjectSlot = SLOT(gForestLever); break;
                                case 6: gMojoObjectSlot = SLOT(gForestDoor2L); break;
                                case 7: gMojoObjectSlot = SLOT(gForestDoor2R); break;
                                case 8: gMojoObjectSlot = SLOT(gForestDoor2LOpen); break;
                                case 9: gMojoObjectSlot = SLOT(gForestDoor2ROpen); break;
                            }
                            break;
                        case 0x17:
                            switch (obj->vars.mojo.p[1]) {
                                case 0: gMojoObjectSlot = SLOT(gAstrGong0); break;
                                case 1: gMojoObjectSlot = SLOT(gAstrGong1); break;
                                case 2: gMojoObjectSlot = SLOT(gAstrGong2); break;
                                case 3: gMojoObjectSlot = SLOT(gAstrDeath); break;
                                case 4: gMojoObjectSlot = SLOT(gAstrFire); break;
                            }
                            break;
                        case 0x36:
                            switch (obj->vars.mojo.p[1]) {
                                case 0: gMojoObjectSlot = SLOT(gGrypStatue0); break;
                                case 1: gMojoObjectSlot = SLOT(gGrypStatue1); break;
                                case 2: gMojoObjectSlot = SLOT(gGrypStatue2); break;
                                case 3: gMojoObjectSlot = SLOT(gGrypStatue3); break;
                                case 4: gMojoObjectSlot = SLOT(gGrypLava1); break;
                                case 5: gMojoObjectSlot = SLOT(gGrypLava2); break;
                                case 6: gMojoObjectSlot = SLOT(gGrypLava3); break;
                                case 7: gMojoObjectSlot = SLOT(gGrypLava4); break;
                                case 8: gMojoObjectSlot = SLOT(gGrypLava); break;
                                case 9: gMojoObjectSlot = SLOT(gGrypDeath); break;
                                case 10: gMojoObjectSlot = SLOT(gGrypPlatform); break;
                                case 11: gMojoObjectSlot = SLOT(gGrypHurt1); break;
                                case 12: gMojoObjectSlot = SLOT(gGrypHurt2); break;
                                case 13: gMojoObjectSlot = SLOT(gGrypHurt3); break;
                                case 14: gMojoObjectSlot = SLOT(gGrypHurt4); break;
                            }
                            break;
                        case 0x12:
                            switch (obj->vars.mojo.p[1]) {
                                case 1: gMojoObjectSlot = SLOT(gOlympusBlock1); break;
                                case 2: gMojoObjectSlot = SLOT(gOlympusBlock2); break;
                                case 3: gMojoObjectSlot = SLOT(gOlympusBlock3); break;
                                case 5: gMojoObjectSlot = SLOT(gOlympusPedestal0); break;
                                case 6: gMojoObjectSlot = SLOT(gOlympusPedestal1); break;
                                case 7: gMojoObjectSlot = SLOT(gOlympusPedestal2); break;
                                case 8: gMojoObjectSlot = SLOT(gOlympusPedestal3); break;
                                case 9: gMojoObjectSlot = SLOT(gOlympusKey0); break;
                                case 10: gMojoObjectSlot = SLOT(gOlympusKey1); break;
                                case 11: gMojoObjectSlot = SLOT(gOlympusKey2); break;
                                case 12: gMojoObjectSlot = SLOT(gOlympusKey3); break;
                                case 13: gMojoObjectSlot = SLOT(gOlympusWarp1); break;
                            }
                            break;
                        case 0x32:
                            switch (obj->vars.mojo.p[1]) {
                                case 0: gMojoObjectSlot = SLOT(gGosPedestal0); break;
                                case 1: gMojoObjectSlot = SLOT(gGosPedestal1); break;
                                case 2: gMojoObjectSlot = SLOT(gGosPedestal2); break;
                                case 3: gMojoObjectSlot = SLOT(gGosPedestal3); break;
                                case 4: gMojoObjectSlot = SLOT(gGosPedestal4); break;
                                case 5: gMojoObjectSlot = SLOT(gGosPedestal5); break;
                            }
                            break;
                        case 0x2D:
                            gMojoObjectSlot = SLOT(gAresLairObjects) + slotIndex++;
                            break;
                        case 0xB:
                            gMojoObjectSlot = SLOT(D_801517D8) + obj->vars.mojo.p[3];
                            break;
                    }
                    *gMojoObjectSlot = obj;
                }
                break;
            case 0x01:
                /* new object: reset the template */
                Obj_CopyProps(&tmpl, NULL);
                tmpl.type = inObjects ? 3 : 0x48;
                Mojo_SetDrawClass(&tmpl, 0);
                obj = NULL;
                sMojoStoreNextObject = 0;
                tmpl.collision = 1;
                break;
            case 0x02:
                /* rotation in degrees, x and y negated, to 16-bit angles */
                if (tmpl.update == (void *)ParticleGen_Create) {
                    spawnRot[0] = chunk->u.vec[0] * -0xFFFF / 360;
                    spawnRot[1] = chunk->u.vec[1] * -0xFFFF / 360;
                    spawnRot[2] = chunk->u.vec[2] * 0xFFFF / 360;
                    ParticleGen_Create(tmpl.vars.mojo.particleKind, spawnPos, spawnRot, tmpl.vars.mojo.p[0], tmpl.vars.mojo.p[1],
                                  tmpl.vars.mojo.p[2], (Object *)tmpl.vars.mojo.p[3], (Object *)tmpl.vars.mojo.p[4], tmpl.vars.mojo.p[5],
                                  tmpl.vars.mojo.p[6], tmpl.vars.mojo.p[7], (void *)tmpl.vars.mojo.p[8], tmpl.vars.mojo.p[9]);
                } else if (obj != NULL) {
                    obj->rotX = chunk->u.vec[0] * -0xFFFF / 360;
                    obj->rotY = chunk->u.vec[1] * -0xFFFF / 360;
                    obj->rotZ = chunk->u.vec[2] * 0xFFFF / 360;
                }
                break;
            case 0x11:
            case 0x21:
            case 0x22:
                /* object model: the name's first and third characters choose the handling */
                if (chunk->u.object.name[0] == ')') {
                    Mojo_SetDrawClass(&tmpl, 7);
                }
                if (chunk->u.object.name[2] == ')') {
                    Mojo_SetDrawClass(&tmpl, 7);
                }
                if (chunk->u.object.name[0] == '-') {
                    tmpl.collision = 0;
                }
                if (chunk->u.object.name[2] == '_') {
                    tmpl.unk_D8 = 0x3D;
                }
                if (chunk->u.object.name[2] == '{') {
                    tmpl.unk_D8 = 0x41;
                }
                if (chunk->u.object.name[2] == '}') {
                    tmpl.unk_D8 = 0x47;
                }
                if (chunk->u.object.name[2] == '[') {
                    tmpl.unk_D8 = 0x8B;
                }
                if (chunk->u.object.name[2] == ']') {
                    tmpl.unk_D8 = 0x4B;
                }
                if (chunk->u.object.name[0] == '%') {
                    flags = 1;
                    slot = ModelSlot_LoadWithGeom(0x86 + nextSlot++, chunk->u.object.resId, 0, 0, sMojoModelMode, tmpl.collision);
                } else if (chunk->u.object.name[0] == '~') {
                    flags = 9;
                    slot = ModelSlot_LoadWithGeom(0x86 + nextSlot++, chunk->u.object.resId, 0, 0, sMojoModelMode, tmpl.collision);
                } else if (chunk->u.object.name[0] == '$') {
                    flags = 2;
                    slot = ModelSlot_LoadWithGeom(0x86 + nextSlot++, chunk->u.object.resId, 0, 0, sMojoModelMode, tmpl.collision);
                } else if (chunk->u.object.name[0] == '#') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 0);
                } else if (chunk->u.object.name[0] == '(') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 2);
                } else if (chunk->u.object.name[0] == '@') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 1);
                } else if (chunk->u.object.name[0] == '\'') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 3);
                } else if (chunk->u.object.name[2] == '\'') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 4);
                } else if (sMojoChestModelSlot == -1) {
                    slot = ModelSlot_LoadWithGeom(0x86 + nextSlot++, chunk->u.object.resId, 0, 0, sMojoModelMode, tmpl.collision);
                }
                break;
            case 0x51:
                /* the player */
                if (!noPlayerStart) {
                    obj = gPlayer;
                }
                break;
            case 0x53:
                /* player start position */
                if (!noPlayerStart) {
                    obj->worldPos[0] = chunk->u.vec[0];
                    obj->worldPos[1] = chunk->u.vec[1];
                    obj->floorY = obj->worldPos[1] - 50.0f;
                    obj->worldPos[2] = chunk->u.vec[2];
                }
                break;
            case 0x52:
                obj = Obj_CreateModel(0x4D);
                obj->update = AreaExit_Update;
                obj->vars.soundEmitter.range = chunk->u.value;
                break;
            case 0x03:
                Mojo_SetProperty(&tmpl, chunk);
                break;
            case 0x31:
                actorType = chunk->u.value;
                actor_type_load(actorType);
                break;
            case 0x33:
                actor = actor_spawn(actorType, chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2]);
                if (actor != NULL) {
                    Actor_SetParams(actor, &tmpl, actorType);
                    actor->vars.actor.sector = -1;
                    Obj_UpdateSector(actor, chunk->u.vec[0], chunk->u.vec[2]);
                    D_800BDD58 = 0;
                    obj = actor;
                    if (gCurrentArea == 0xC && actor->vars.actor.variant == 1) {
                        actor->shadowSize = 0.0f;
                    } else {
                        gShadowObjects[gShadowCount++] = actor;
                        if (gShadowCount > 50) {
                            fatal_error("Too many shadows. Max %d\n", 50);
                        }
                    }
                }
                break;
        }
        chunk = (MojoChunk *)((u8 *)chunk + (chunk->size & ~1));
    }
}
#else
INCLUDE_ASM("src/game/world/mojo", Mojo_LoadLevel);
#endif

/* Loads the models and animations of an actor type once per level (chunk 0x31). Each type has
 * a model slot and a range of animation slots; some animation sets are shared between types.
 * Types without a comment are created by Warrior_Create (2, 7, 0xF, 0x13, 0x1C-0x1E, 0x20-0x22,
 * 0x27, 0x2A-0x2D, 0x32-0x34) or Quadruped_Create (3, 0x11, 0x2E); see actor_spawn. */
void actor_type_load(s32 type) {
    s32 needsExtra = FALSE;

    if (gActorTypeLoaded[type] != 0) {
        return;
    }
    gActorTypeLoaded[type] = 1;
    switch (type) {
        case 0x00:
        case 0x2F:
        case 0x30: /* Minotaur */
            Model_SetRgba16Repeat(0);
            switch (type) {
                case 0x00:
                    Resource_LoadModel(10, RES(0x610, 0x5F1));
                    break;
                case 0x2F:
                    Resource_LoadModel(11, RES(0x611, 0x5F2));
                    break;
                case 0x30:
                    Resource_LoadModel(12, RES(0x612, 0x5F3));
                    break;
            }
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x94, RES(0x64C, 0x62D), 0);
            Resource_LoadSka(0x95, RES(0x644, 0x625), 0);
            Resource_LoadSka(0x96, RES(0x5E8, 0x5C9), 0);
            Resource_LoadSka(0x97, RES(0x642, 0x623), 0);
            Resource_LoadSka(0x98, RES(0x5E7, 0x5C8), 0);
            Resource_LoadSka(0x99, RES(0x5F6, 0x5D7), 0);
            Resource_LoadSka(0x9A, RES(0x647, 0x628), 0);
            Resource_LoadSka(0x9B, RES(0x607, 0x5E8), 0);
            Resource_LoadSka(0x9C, RES(0x608, 0x5E9), 0);
            Resource_LoadSka(0x9D, RES(0x609, 0x5EA), 0);
            Resource_LoadSka(0x9E, RES(0x645, 0x626), 0);
            Resource_LoadSka(0x9F, RES(0x646, 0x627), 0);
            Resource_LoadSka(0xA0, RES(0x60A, 0x5EB), 0);
            Resource_LoadSka(0xA1, RES(0x5F5, 0x5D6), 0);
            Resource_LoadSka(0xA2, RES(0x5F3, 0x5D4), 0);
            Resource_LoadSka(0xA3, RES(0x643, 0x624), 0);
            Resource_LoadSka(0xA4, RES(0x5F4, 0x5D5), 0);
            break;
        case 0x01: /* Cyclops */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(13, RES(0x228, 0x229));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0xA5, RES(0x227, 0x228), 0);
            Resource_LoadSka(0xA6, RES(0x220, 0x221), 0);
            Resource_LoadSka(0xA7, RES(0x1F2, 0x1F4), 0);
            Resource_LoadSka(0xA8, RES(0x21C, 0x21D), 0);
            Resource_LoadSka(0xA9, RES(0x1F9, 0x1FB), 0);
            Resource_LoadSka(0xAA, RES(0x225, 0x226), 0);
            Resource_LoadSka(0xAB, RES(0x1FB, 0x1FD), 0);
            Resource_LoadSka(0xAC, RES(0x222, 0x223), 0);
            Resource_LoadSka(0xAD, RES(0x20B, 0x20D), 0);
            Resource_LoadSka(0xAE, RES(0x1FA, 0x1FC), 0);
            Resource_LoadSka(0xAF, RES(0x1FC, 0x1FE), 0);
            Resource_LoadSka(0xB0, RES(0x223, 0x224), 0);
            Resource_LoadSka(0xB1, RES(0x21E, 0x21F), 0);
            Resource_LoadSka(0xB2, RES(0x226, 0x227), 0);
            Resource_LoadSka(0xB3, RES(0x1FD, 0x1FF), 0);
            Resource_LoadSka(0xB4, RES(0x21F, 0x220), 0);
            Resource_LoadSka(0xB5, RES(0x21D, 0x21E), 0);
            Resource_LoadSka(0xB6, RES(0x1FE, 0x200), 0);
            Resource_LoadSka(0xB7, RES(0x20C, 0x20E), 0);
            Resource_LoadSka(0xB8, RES(0x1F8, 0x1FA), 0);
            Resource_LoadModelMode0(0x6C, RES(0x31C, 0x2FC), 0, 0);
            gCyclopsShockwaveImage = Resource_Load(RES(0x31D, 0x2FD));
            break;
        case 0x02:
        case 0x07:
        case 0x0F:
        case 0x20:
        case 0x21:
        case 0x22:
        case 0x27:
        case 0x32:
            needsExtra = TRUE;
            /* fallthrough */
        case 0x1C:
        case 0x1D:
        case 0x1E:
        case 0x2A:
            Model_SetRgba16Repeat(0);
            switch (type) {
                case 0x02:
                    Resource_LoadModel(14, RES(0x42F, 0x411));
                    break;
                case 0x20:
                    Resource_LoadModel(15, RES(0x430, 0x412));
                    break;
                case 0x21:
                    Resource_LoadModel(16, RES(0x431, 0x413));
                    break;
                case 0x22:
                    Resource_LoadModel(17, RES(0x432, 0x414));
                    break;
                case 0x32:
                    Resource_LoadModel(18, RES(0x433, 0x415));
                    break;
                case 0x07:
                    Resource_LoadModel(20, RES(0x7C3, 0x7A3));
                    break;
                case 0x0F:
                    Resource_LoadModel(21, RES(0x7AB, 0x78B));
                    break;
                case 0x1C:
                    Resource_LoadModel(29, RES(0x648, 0x629));
                    break;
                case 0x1D:
                    Resource_LoadModel(30, RES(0x649, 0x62A));
                    break;
                case 0x1E:
                    Resource_LoadModel(31, RES(0x64A, 0x62B));
                    break;
                case 0x2A:
                    Resource_LoadModel(32, RES(0x64B, 0x62C));
                    break;
                case 0x27:
                    Resource_LoadModel(22, RES(0x199, 0x19B));
                    break;
            }
            Model_SetRgba16Repeat(1);
            if (type >= 0x1C && type < 0x2B && D_800BD2EC == 0) {
                Resource_LoadSka(0xDD, RES(0x456, 0x438), 0);
                Resource_LoadSka(0xDE, RES(0x459, 0x43B), 0);
                Resource_LoadSka(0xDF, RES(0x45B, 0x43D), 0);
                Resource_LoadSka(0xE0, RES(0x45A, 0x43C), 0);
                D_800BD2EC = 1;
            }
            if (D_800BCCAC == 0) {
                Resource_LoadSka(0xB9, RES(0x45F, 0x441), 0);
                Resource_LoadSka(0xBF, RES(0x455, 0x437), 0);
                D_800BCCAC = 1;
            }
            if (needsExtra && gWarriorAnimSet1Loaded == 0) {
                Warrior_LoadAnimSet1();
            }
            break;
        case 0x08: /* Thief */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(19, RES(0x1A8, 0x1AA));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x104, RES(0x1E5, 0x1E7), 0);
            Resource_LoadSka(0x105, RES(0x1BE, 0x1C0), 0);
            Resource_LoadSka(0x106, RES(0x1AD, 0x1AF), 0);
            Resource_LoadSka(0x107, RES(0x1D6, 0x1D8), 0);
            Resource_LoadSka(0x108, RES(0x1AC, 0x1AE), 0);
            Resource_LoadSka(0x109, RES(0x1E4, 0x1E6), 0);
            Resource_LoadSka(0x10A, RES(0x1B5, 0x1B7), 0);
            Resource_LoadSka(0x10B, RES(0x1BA, 0x1BC), 0);
            Resource_LoadSka(0x10C, RES(0x1AE, 0x1B0), 0);
            Resource_LoadSka(0x10D, RES(0x1DB, 0x1DD), 0);
            Resource_LoadSka(0x10E, RES(0x1B3, 0x1B5), 0);
            Resource_LoadSka(0x10F, RES(0x1B4, 0x1B6), 0);
            Resource_LoadSka(0x110, RES(0x1BB, 0x1BD), 0);
            Resource_LoadSka(0x111, RES(0x1BC, 0x1BE), 0);
            Resource_LoadSka(0x112, RES(0x1CF, 0x1D1), 0);
            Resource_LoadSka(0x113, RES(0x1D7, 0x1D9), 0);
            Resource_LoadSka(0x114, RES(0x1DA, 0x1DC), 0);
            Resource_LoadSka(0x115, RES(0x1BD, 0x1BF), 0);
            Resource_LoadSka(0x116, RES(0x1C5, 0x1C7), 0);
            break;
        case 0x1F: /* Witch */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(33, RES(0x795, 0x776));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x20, RES(0x7AA, 0x78A), 0);
            Resource_LoadSka(0x21, RES(0x7A1, 0x782), 0);
            Resource_LoadSka(0x22, RES(0x7A9, 0x789), 0);
            break;
        case 0x03:
        case 0x11:
        case 0x2E:
            Model_SetRgba16Repeat(0);
            switch (type) {
                case 0x03:
                    Resource_LoadModel(35, RES(0x888, 0x868));
                    break;
                case 0x11:
                    Resource_LoadModel(36, RES(0x808, 0x7E8));
                    break;
                case 0x2E:
                    Resource_LoadModel(37, RES(0x7C2, 0x7A2));
                    break;
            }
            Model_SetRgba16Repeat(1);
            if (D_800BCCB4 == 0) {
                Resource_LoadSka(0x117, RES(0x88A, 0x86A), 0);
                Resource_LoadSka(0x118, RES(0x887, 0x867), 0);
                Resource_LoadSka(0x119, RES(0x880, 0x860), 0);
                Resource_LoadSka(0x11A, RES(0x889, 0x869), 0);
                Resource_LoadSka(0x120, RES(0x88B, 0x86B), 0);
                Resource_LoadSka(0x121, RES(0x88C, 0x86C), 0);
                Resource_LoadSka(0x11B, RES(0x881, 0x861), 0);
                Resource_LoadSka(0x11C, RES(0x886, 0x866), 0);
                Resource_LoadSka(0x11D, RES(0x881, 0x861), 0);
                Resource_LoadSka(0x11E, RES(0x884, 0x864), 0);
                Resource_LoadSka(0x122, RES(0x882, 0x862), 0);
                Resource_LoadSka(0x123, RES(0x883, 0x863), 0);
                D_800BCCB4 = 1;
            }
            break;
        case 0x0D: /* Satyr_Create */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(38, RES(0x75A, 0x73B));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x124, RES(0x749, 0x72A), 0);
            Resource_LoadSka(0x125, RES(0x74A, 0x72B), 0);
            Resource_LoadSka(0x126, RES(0x74B, 0x72C), 0);
            Resource_LoadSka(0x127, RES(0x74E, 0x72F), 0);
            Resource_LoadSka(0x128, RES(0x74F, 0x730), 0);
            Resource_LoadSka(0x129, RES(0x756, 0x737), 0);
            Resource_LoadSka(0x12A, RES(0x757, 0x738), 0);
            Resource_LoadSka(0x12B, RES(0x750, 0x731), 0);
            Resource_LoadSka(0x12C, RES(0x751, 0x732), 0);
            Resource_LoadSka(0x12D, RES(0x74C, 0x72D), 0);
            Resource_LoadSka(0x12E, RES(0x74D, 0x72E), 0);
            Resource_LoadSka(0x12F, RES(0x752, 0x733), 0);
            Resource_LoadSka(0x130, RES(0x753, 0x734), 0);
            Resource_LoadSka(0x131, RES(0x754, 0x735), 0);
            Resource_LoadSka(0x132, RES(0x755, 0x736), 0);
            Resource_LoadSka(0x133, RES(0x758, 0x739), 0);
            Resource_LoadSka(0x134, RES(0x759, 0x73A), 0);
            break;
        case 0x04: /* Chiron */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(39, RES(0x202, 0x204));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x135, RES(0x207, 0x209), 0);
            Resource_LoadSka(0x136, RES(0x208, 0x20A), 0);
            break;
        case 0x05: /* Salmoneus */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(40, RES(0x743, 0x724));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x137, RES(0x744, 0x725), 0);
            Resource_LoadSka(0x138, RES(0x747, 0x728), 0);
            Resource_LoadSka(0x139, RES(0x745, 0x726), 0);
            Resource_LoadSka(0x13A, RES(0x746, 0x727), 0);
            break;
        case 0x09: /* Aphrodite */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(41, RES(0x194, 0x196));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x58, RES(0x177, 0x179), 0);
            Resource_LoadSka(0x59, RES(0x1A6, 0x1A8), 0);
            Resource_LoadSka(0x5A, RES(0x1A4, 0x1A6), 0);
            Resource_LoadSka(0x5B, RES(0x1A5, 0x1A7), 0);
            break;
        case 0x0A: /* Scribe */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(42, RES(0x791, 0x772));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x5C, RES(0x792, 0x773), 0);
            Resource_LoadSka(0x5D, RES(0x793, 0x774), 0);
            Resource_LoadSka(0x5E, RES(0x794, 0x775), 0);
            break;
        case 0x0B: /* func_800597B4 */
            Model_SetRgba16Repeat(0);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x55, RES(0x200, 0x202), 0);
            Resource_LoadSka(0x57, RES(0x201, 0x203), 0);
            Resource_LoadSka(0x56, RES(0x1FF, 0x201), 0);
            break;
        case 0x0C: /* Cat */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(44, RES(0x1EF, 0x1F1));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x53, RES(0x1F0, 0x1F2), 0);
            Resource_LoadSka(0x54, RES(0x1F1, 0x1F3), 0);
            break;
        case 0x0E: /* func_8005A608 */
            Model_SetRgba16Repeat(0);
            Model_SetRgba16Repeat(1);
            break;
        case 0x10: /* LittleGirl_Create */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(46, RES(0x5D4, 0x5B5));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x4F, RES(0x5D3, 0x5B4), 0);
            Resource_LoadSka(0x50, RES(0x5D6, 0x5B7), 0);
            Resource_LoadSka(0x51, RES(0x5D5, 0x5B6), 0);
            Resource_LoadSka(0x52, RES(0x5D2, 0x5B3), 0);
            break;
        case 0x15: /* Mayor */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(47, RES(0x5F1, 0x5D2));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x46, RES(0x5EB, 0x5CC), 0);
            Resource_LoadSka(0x47, RES(0x5F2, 0x5D3), 0);
            Resource_LoadSka(0x48, RES(0x5EA, 0x5CB), 0);
            Resource_LoadSka(0x49, RES(0x5F0, 0x5D1), 0);
            Resource_LoadSka(0x4A, RES(0x5EF, 0x5D0), 0);
            Resource_LoadSka(0x4B, RES(0x5EC, 0x5CD), 0);
            Resource_LoadSka(0x4C, RES(0x5ED, 0x5CE), 0);
            Resource_LoadSka(0x4D, RES(0x5E9, 0x5CA), 0);
            Resource_LoadSka(0x4E, RES(0x5EE, 0x5CF), 0);
            break;
        case 0x17: /* Hephaestus */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(48, RES(0x49D, 0x47F));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x3E, RES(0x49E, 0x480), 0);
            Resource_LoadSka(0x3F, RES(0x4A2, 0x484), 0);
            Resource_LoadSka(0x40, RES(0x4A3, 0x485), 0);
            Resource_LoadSka(0x41, RES(0x4A4, 0x486), 0);
            Resource_LoadSka(0x42, RES(0x4A5, 0x487), 0);
            Resource_LoadSka(0x43, RES(0x49F, 0x481), 0);
            Resource_LoadSka(0x44, RES(0x4A0, 0x482), 0);
            Resource_LoadSka(0x45, RES(0x4A1, 0x483), 0);
            break;
        case 0x13:
        case 0x2B:
        case 0x2C:
        case 0x2D:
        case 0x33:
        case 0x34:
            Model_SetRgba16Repeat(0);
            switch (type) {
                case 0x13:
                    Resource_LoadModel(23, RES(0x3EF, 0x3D1));
                    break;
                case 0x2B:
                    Resource_LoadModel(24, RES(0x3F0, 0x3D2));
                    break;
                case 0x34:
                    Resource_LoadModel(25, RES(0x3F1, 0x3D3));
                    break;
                case 0x2C:
                    Resource_LoadModel(26, RES(0x641, 0x622));
                    break;
                case 0x2D:
                    Resource_LoadModel(27, RES(0x64D, 0x62E));
                    break;
                case 0x33:
                    Resource_LoadModel(28, RES(0x42E, 0x410));
                    break;
            }
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0xE7, RES(0x3F7, 0x3D9), 0);
            Resource_LoadSka(0xE1, RES(0x401, 0x3E3), 0);
            Resource_LoadSka(0x101, RES(0x3F8, 0x3DA), 0);
            Resource_LoadSka(0x102, RES(0x3FC, 0x3DE), 0);
            Resource_LoadSka(0x103, RES(0x3FD, 0x3DF), 0);
            if (type == 0x33) {
                Warrior_LoadAnimSet2();
            }
            break;
        case 0x16: /* CollapsingHut_Create */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(56, RES(0x4DF, 0x4C1));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(2, RES(0x4E0, 0x4C2), 0);
            break;
        case 0x18: /* Braxis */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(9, RES(0x1D0, 0x1D2));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x36, RES(0x1ED, 0x1EF), 0);
            Resource_LoadSka(0x37, RES(0x1EB, 0x1ED), 0);
            Resource_LoadSka(0x38, RES(0x1EC, 0x1EE), 0);
            Resource_LoadSka(0x39, RES(0x1E7, 0x1E9), 0);
            Resource_LoadSka(0x3A, RES(0x1EA, 0x1EC), 0);
            Resource_LoadSka(0x3B, RES(0x1E9, 0x1EB), 0);
            Resource_LoadSka(0x3C, RES(0x1E6, 0x1E8), 0);
            Resource_LoadSka(0x3D, RES(0x1E8, 0x1EA), 0);
            break;
        case 0x19:
        case 0x1A:
        case 0x1B: /* Mnem */
            Model_SetRgba16Repeat(0);
            switch (type) {
                case 0x19:
                    Resource_LoadModel(6, RES(0x834, 0x814));
                    Model_SetRgba16Repeat(1);
                    Resource_LoadSka(0x31, RES(0x835, 0x815), 0);
                    Resource_LoadSka(0x32, RES(0x836, 0x816), 0);
                    Resource_LoadSka(0x2F, RES(0x837, 0x817), 0);
                    Resource_LoadSka(0x30, RES(0x838, 0x818), 0);
                    break;
                case 0x1A:
                    break;
                case 0x1B:
                    break;
            }
            if (D_800BD364 == 0) {
                Resource_LoadSka(0x2C, RES(0x83A, 0x81A), 0);
                Resource_LoadSka(0x2D, RES(0x839, 0x819), 0);
                Resource_LoadSka(0x2E, RES(0x843, 0x823), 0);
                D_800BD364 = 1;
            }
            break;
        case 0x23: /* Harpy */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(34, RES(0x46F, 0x451));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x23, RES(0x46E, 0x450), 0);
            Resource_LoadSka(0x24, RES(0x467, 0x449), 0);
            Resource_LoadSka(0x25, RES(0x466, 0x448), 0);
            Resource_LoadSka(0x26, RES(0x469, 0x44B), 0);
            Resource_LoadSka(0x27, RES(0x468, 0x44A), 0);
            Resource_LoadSka(0x28, RES(0x46A, 0x44C), 0);
            Resource_LoadSka(0x29, RES(0x46B, 0x44D), 0);
            Resource_LoadSka(0x2A, RES(0x46C, 0x44E), 0);
            Resource_LoadSka(0x2B, RES(0x46D, 0x44F), 0);
            break;
        case 0x24: /* Baker */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(49, RES(0x1A7, 0x1A9));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x1A, RES(0x1C4, 0x1C6), 0);
            Resource_LoadSka(0x1B, RES(0x1C7, 0x1C9), 0);
            Resource_LoadSka(0x1D, RES(0x1C6, 0x1C8), 0);
            Resource_LoadSka(0x1C, RES(0x1C3, 0x1C5), 0);
            break;
        case 0x28: /* Zeus */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(53, RES(0x88E, 0x86E));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x18, RES(0x88F, 0x86F), 0);
            Resource_LoadSka(0x19, RES(0x890, 0x870), 0);
            break;
        case 0x29: /* Farmer */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(54, RES(0x367, 0x349));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x10, RES(0x385, 0x367), 0);
            Resource_LoadSka(0x11, RES(0x3DC, 0x3BE), 0);
            Resource_LoadSka(0x12, RES(0x3DD, 0x3BF), 0);
            Resource_LoadSka(0x13, RES(0x376, 0x358), 0);
            break;
        case 0x31: /* Tailor_Create */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(55, RES(0x809, 0x7E9));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x14, RES(0x833, 0x813), 0);
            Resource_LoadSka(0x15, RES(0x86A, 0x84A), 0);
            Resource_LoadSka(0x16, RES(0x869, 0x849), 0);
            Resource_LoadSka(0x17, RES(0x814, 0x7F4), 0);
            break;
        case 0x26: /* Bird_Create */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(51, RES(0x1BF, 0x1C1));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x1F, RES(0x1C0, 0x1C2), 0);
            break;
        case 0x25: /* Frog_Create */
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(50, RES(0x3DA, 0x3BC));
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(0x1E, RES(0x3DB, 0x3BD), 0);
            break;
    }
}

/* Creates an actor of `type` (chunk 0x33) at (x, y, z); bosses are also stored in gBoss.
 * Returns NULL for an unknown type. */
Object *actor_spawn(s32 type, s32 x, s32 y, s32 z) {
    Object *obj;

    switch (type) {
        case 0x00:
            obj = Minotaur_Create(x, y, z, 10);
            gBoss = obj;
            break;
        case 0x2F:
            obj = Minotaur_Create(x, y, z, 11);
            gBoss = obj;
            break;
        case 0x30:
            obj = Minotaur_Create(x, y, z, 12);
            gBoss = obj;
            break;
        case 0x01:
            obj = Cyclops_Create(x, y, z);
            gBoss = obj;
            break;
        case 0x02:
            obj = Warrior_Create(x, y, z, 0x5E, 14);
            break;
        case 0x20:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + 0x5D, 15);
            break;
        case 0x21:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + 0x5D, 16);
            break;
        case 0x22:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + 0x5D, 17);
            break;
        case 0x32:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + 0x5D, 18);
            break;
        case 0x07:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + 0x5D, 20);
            break;
        case 0x0F:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + 0x5D, 21);
            break;
        case 0x27:
            obj = Warrior_Create(x, y, z, 0x5D, 22);
            gBoss = obj;
            break;
        case 0x08:
            obj = Thief_Create(x, y, z);
            break;
        case 0x1F:
            obj = Witch_Create(x, y, z);
            break;
        case 0x03:
            obj = Quadruped_Create(x, y, z, 0x23);
            break;
        case 0x11:
            obj = Quadruped_Create(x, y, z, 0x24);
            break;
        case 0x2E:
            obj = Quadruped_Create(x, y, z, 0x25);
            break;
        case 0x0D:
            obj = Satyr_Create(x, y, z);
            break;
        case 0x04:
            obj = Chiron_Create(x, y, z);
            break;
        case 0x05:
            obj = Salmoneus_Create(x, y, z);
            break;
        case 0x09:
            obj = Aphrodite_Create(x, y, z);
            break;
        case 0x0A:
            obj = Scribe_Create(x, y, z);
            break;
        case 0x0B:
            obj = func_800597B4(x, y, z);
            break;
        case 0x0C:
            obj = Cat_Create(x, y, z);
            break;
        case 0x0E:
            obj = func_8005A608(x, y, z);
            break;
        case 0x10:
            obj = LittleGirl_Create(x, y, z);
            break;
        case 0x15:
            obj = Mayor_Create(x, y, z);
            break;
        case 0x17:
            obj = Hephaestus_Create(x, y, z);
            break;
        case 0x13:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + 0x5D, 23);
            break;
        case 0x2B:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + 0x5D, 24);
            break;
        case 0x34:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + 0x5D, 25);
            break;
        case 0x2C:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + 0x5D, 26);
            break;
        case 0x2D:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + 0x5D, 27);
            break;
        case 0x33:
            obj = Warrior_Create(x, y, z, 0x5D, 28);
            break;
        case 0x1C:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + 0x5D, 29);
            break;
        case 0x1D:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + 0x5D, 30);
            break;
        case 0x1E:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + 0x5D, 31);
            break;
        case 0x2A:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + 0x5D, 32);
            break;
        case 0x16:
            obj = CollapsingHut_Create(x, y, z, 0x38);
            break;
        case 0x18:
            obj = Braxis_Create(x, y, z);
            gBoss = obj;
            break;
        case 0x19:
            obj = Mnem_Create(x, y, z, 6);
            gBoss = obj;
            break;
        case 0x1A:
            obj = Mnem_Create(x, y, z, 7);
            gBoss = obj;
            break;
        case 0x1B:
            obj = Mnem_Create(x, y, z, 8);
            gBoss = obj;
            break;
        case 0x23:
            obj = Harpy_Create(x, y, z);
            break;
        case 0x24:
            obj = Baker_Create(x, y, z);
            break;
        case 0x28:
            obj = Zeus_Create(x, y, z);
            break;
        case 0x29:
            obj = Farmer_Create(x, y, z);
            break;
        case 0x31:
            obj = Tailor_Create(x, y, z);
            break;
        case 0x26:
            obj = Bird_Create(x, y, z);
            break;
        case 0x25:
            obj = Frog_Create(x, y, z);
            break;
        default:
            obj = NULL;
            break;
    }
    return obj;
}

/* Sets an actor's parameters (chunk 0x33): each one from the template if it is set (> 0), else
 * the actor type's default. Types 0x25 and 0x26 copy all eleven parameters. */
void Actor_SetParams(Object *obj, Object *tmpl, s32 type) {
    s32 p2C;
    s32 health;
    s32 p34;
    s32 p38;
    s32 p40;
    s32 p44;
    s32 p54;
    s32 v;

    obj->collision = 0;
    switch (type) {
        case 0x08:
            p2C = 100, health = 200, p34 = 0, p38 = 50, p40 = 300, p44 = 0, p54 = 300;
            break;
        case 0x02:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 130, p54 = 300;
            break;
        case 0x20:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 100, p54 = 300;
            break;
        case 0x21:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 120, p54 = 300;
            break;
        case 0x22:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 140, p54 = 300;
            break;
        case 0x32:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 110, p54 = 300;
            break;
        case 0x1C:
        case 0x1D:
        case 0x1E:
        case 0x2A:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 100, p54 = 300;
            break;
        case 0x13:
        case 0x2B:
        case 0x2C:
        case 0x2D:
        case 0x34:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 120, p54 = 300;
            break;
        case 0x33:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 150, p54 = 300;
            break;
        case 0x07:
            p2C = 300, health = 500, p34 = 0, p38 = 150, p40 = 300, p44 = 135, p54 = 300;
            break;
        case 0x0F:
        case 0x27:
            p2C = 250, health = 600, p34 = 0, p38 = 200, p40 = 300, p44 = 150, p54 = 300;
            break;
        case 0x00:
            p2C = 1000, health = 2000, p34 = 0, p38 = 300, p40 = 50, p44 = 0, p54 = 300;
            break;
        case 0x03:
            p2C = 200, health = 100, p34 = 0, p38 = 100, p40 = 300, p44 = 0, p54 = 1;
            break;
        case 0x11:
            p2C = 200, health = 300, p34 = 0, p38 = 200, p40 = 300, p44 = 0, p54 = 1;
            break;
        case 0x2E:
            p2C = 200, health = 200, p34 = 0, p38 = 150, p40 = 300, p44 = 0, p54 = 1;
            break;
        case 0x0D:
            p2C = 200, health = 200, p34 = 0, p38 = 50, p40 = 1, p44 = 1, p54 = 300;
            break;
        case 0x16:
            p2C = 0, health = 0, p34 = 0, p38 = 0, p40 = 0, p44 = 0, p54 = 0;
            break;
        case 0x18:
            p2C = 0, health = 1000, p34 = 0, p38 = 0, p40 = 0, p44 = 0, p54 = 0;
            break;
        case 0x25:
        case 0x26:
            *(MojoParams *)obj->vars.mojo.p = *(MojoParams *)tmpl->vars.mojo.p;
            return;
        default:
            p2C = 100, health = 100, p34 = 0, p38 = 100, p40 = 1, p44 = 0, p54 = 300;
            break;
    }
    if (tmpl != NULL) {
        if (tmpl->vars.mojo.p[0] > 0) {
            obj->vars.actor.weight = tmpl->vars.mojo.p[0];
        } else {
            obj->vars.actor.weight = p2C;
        }
        if (tmpl->vars.mojo.p[1] > 0) {
            obj->health = tmpl->vars.mojo.p[1];
            obj->maxHealth = tmpl->vars.mojo.p[1];
        } else {
            obj->health = health;
            obj->maxHealth = health;
        }
        obj->vars.actor.spawnGroup = tmpl->vars.mojo.p[2];
        if (tmpl->vars.mojo.p[3] > 0) {
            obj->vars.actor.knockdownDamage = tmpl->vars.mojo.p[3];
        } else {
            obj->vars.actor.knockdownDamage = p38;
        }
        if (tmpl->vars.mojo.p[5] > 0) {
            obj->vars.actor.wanderRadius = tmpl->vars.mojo.p[5];
        } else {
            obj->vars.actor.wanderRadius = p40;
        }
        if (tmpl->vars.mojo.p[6] > 0) {
            obj->vars.actor.speed = tmpl->vars.mojo.p[6];
        } else {
            obj->vars.actor.speed = p44;
        }
        if (type == 0x13 || type == 0x2B || type == 0x34 || type == 0x2C || type == 0x2D ||
            type == 0x33 || type == 0x1C || type == 0x1D || type == 0x1E || type == 0x2A) {
            obj->vars.actor.variant = tmpl->vars.mojo.p[7];
        }
        if (tmpl->vars.mojo.p[10] > 0) {
            obj->vars.actor.range = tmpl->vars.mojo.p[10];
        } else {
            obj->vars.actor.range = p54;
        }
        v = tmpl->vars.mojo.dropItem;
        if (v <= 0) {
            v = -1;
        }
        obj->vars.actor.dropItem = v;
        if (tmpl->vars.mojo.dropAmount > 0) {
            obj->vars.actor.dropAmount = tmpl->vars.mojo.dropAmount;
        } else {
            obj->vars.actor.dropAmount = 0;
        }
        obj->unk_C8 = tmpl->unk_C8;
    } else {
        obj->vars.actor.spawnGroup = p34;
        obj->vars.actor.weight = p2C;
        obj->health = health;
        obj->maxHealth = health;
        obj->vars.actor.knockdownDamage = p38;
        obj->vars.actor.wanderRadius = p40;
        obj->vars.actor.speed = p44;
        obj->vars.actor.range = p54;
        obj->vars.actor.dropItem = -1;
        obj->unk_C8 = 0;
    }
}
