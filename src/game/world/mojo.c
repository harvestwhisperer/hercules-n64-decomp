#include "common.h"
#include "ultra64.h"
#include "types/object.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static s32 sMojoModelMode; /* mode passed to ModelSlot_LoadWithGeom for the template's model */
static Object **gMojoObjectSlot; /* where the next object created is stored */
static s32 D_8014FFD8[2];
static s32 gActorTypeLoaded[53]; /* actor types whose resources are loaded */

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
#include "src/game/actors/wolf.h"
#include "src/game/actors/satyr.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"
#include "src/game/actors/witch.h"
#include "src/game/ui/dialog.h"

/* MOJO level loader. A level resource is a list of chunks (types/mojo.h). Objects are built in a
 * template Object: chunk 0x01 resets it, 0x04 sets its draw class, 0x03 sets properties and
 * 0x11/0x21/0x22 load its model; every position chunk (0x12, 0x24) then creates one object as a
 * copy of the template. Chunks 0x31/0x33 load and place actors (enemies, bosses, NPCs). */

extern Object *gSwitchObjects[];
extern s32 gSpawnAsDialogTarget;

static s32 sMojoStoreNextObject = 0; /* the next object created is stored through gMojoObjectSlot */
static s32 sMojoChestModelSlot = -1; /* model slot of the next object (ModelActor_Create), -1 = none */
static s32 D_800B5CF8 = 0;
static s32 D_800B5CFC = 0;
static s32 D_800B5D00 = 0;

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
        obj->type = OBJ_TYPE_NONE;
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
                case MOJO_KIND_THROWABLE: /* BARREL, MILKCAN, STONE* */
                    Throwable_Init(tmpl);
                    tmpl->health = tmpl->maxHealth = 200;
                    tmpl->vars.throwable.weight = 500;
                    tmpl->collision = 1;
                    break;
                case MOJO_KIND_VINECLIM:
                    tmpl->type = OBJ_TYPE_CLIMBABLE;
                    tmpl->health = tmpl->maxHealth = 100;
                    tmpl->vars.actor.throwHeading = 0;
                    tmpl->vars.actor.hold.w = 0;
                    tmpl->attachMtx = NULL;
                    tmpl->collision = 1;
                    break;
                case MOJO_KIND_PUSH_BLOCK: /* CRATE, OLBLOCK, OLSTATUE */
                    PushBlock_Init(tmpl);
                    break;
                case MOJO_KIND_DUMMY_THROW: /* FADUMMY */
                    Dummy_Init(tmpl);
                    tmpl->vars.dummy.knockState = -5;
                    tmpl->vars.dummy.slideFrames = 70;
                    tmpl->vars.dummy.group = value;
                    break;
                case MOJO_KIND_DUMMY_RUN:
                case MOJO_KIND_UNK_96: /* FADUMMY */
                    Dummy_Init(tmpl);
                    tmpl->vars.dummy.group = value;
                    break;
                case MOJO_KIND_SPAWNER: /* FOTENT*: spawns the actor type in p9 */
                    tmpl->update = Spawner_Update;
                    tmpl->collision = 1;
                    tmpl->type = OBJ_TYPE_BREAKABLE;
                    break;
                case MOJO_KIND_BREAKABLE_0:
                case MOJO_KIND_BREAKABLE_1: /* CRCKWAL* */
                    tmpl->type = OBJ_TYPE_BREAKABLE;
                    tmpl->collision = 1;
                    break;
                case MOJO_KIND_SCRIPT_OBJECT: /* GOSPDSTL, GRSTATUE, OLKEY1, ...: object named for the story scripts */
                    sMojoStoreNextObject = 1;
                    switch (gCurrentArea) {
                        case AREA_CHASM:
                            gMojoObjectSlot = (Object **)&gChasmTiltObject;
                            break;
                        case AREA_OLYMPUS:
                        case AREA_ASTRLAIR:
                        case AREA_GRYPLAIR:
                            tmpl->type = OBJ_TYPE_UNK_65;
                            break;
                    }
                    break;
                case MOJO_KIND_UNK_89:
                    gSpawnAsDialogTarget = 1;
                    break;
                case MOJO_KIND_CAMERA:
                    tmpl->type = OBJ_TYPE_GENOBJ_CAMERA;
                    tmpl->update = tmpl->draw = Obj_NoOp;
                    break;
                case MOJO_KIND_FALLING_BLOCK:
                    tmpl->update = FallingBlock_Update;
                    break;
                case MOJO_KIND_UNK_85:
                    if (gCurrentArea == AREA_SEAPATH) {
                        sMojoStoreNextObject = 1;
                    }
                    break;
                case MOJO_KIND_WARP_IN: /* WARP: warp-in point */
                    tmpl->type = OBJ_TYPE_WARP_IN;
                    tmpl->draw = Obj_NoOp;
                    tmpl->collision = 0;
                    break;
                case MOJO_KIND_WARP:
                    tmpl->type = OBJ_TYPE_WARP;
                    tmpl->update = Warp_Update;
                    tmpl->draw = Obj_NoOp;
                    tmpl->collision = 0;
                    tmpl->vars.mojo.notCopied[0] = 0;
                    tmpl->vars.mojo.notCopied[1] = 0;
                    tmpl->vars.warp.unk_84 = 5;
                    break;
                case MOJO_KIND_CHEST_0: /* CHEST */
                    sMojoChestModelSlot = MSLOT_CHEST_0;
                    tmpl->type = OBJ_TYPE_CHEST;
                    tmpl->update = Chest_Update;
                    tmpl->draw = ModelActor_Draw;
                    break;
                case MOJO_KIND_FIRE:
                    tmpl->type = OBJ_TYPE_NONE;
                    tmpl->update = (void *)Fire_Create;
                    break;
                case MOJO_KIND_MOVING_TRAP: /* LBBLADE*, LBSLAB*, LBSPIK* */
                    tmpl->update = MovingTrap_Update;
                    break;
                case MOJO_KIND_CHEST_1: /* CHEST */
                    sMojoChestModelSlot = MSLOT_CHEST_1;
                    tmpl->type = OBJ_TYPE_CHEST;
                    tmpl->update = Chest_Update;
                    tmpl->draw = ModelActor_Draw;
                    break;
                case MOJO_KIND_UNK_78:
                    tmpl->update = (void *)ParticleGen_Create;
                    tmpl->type = OBJ_TYPE_NONE;
                    tmpl->vars.mojo.particleKind = MOJO_KIND_UNK_78;
                    break;
                case MOJO_KIND_UNK_77:
                    tmpl->update = (void *)ParticleGen_Create;
                    tmpl->type = OBJ_TYPE_NONE;
                    tmpl->vars.mojo.particleKind = MOJO_KIND_UNK_77;
                    break;
                case MOJO_KIND_UNK_76:
                    tmpl->update = (void *)ParticleGen_Create;
                    tmpl->type = OBJ_TYPE_NONE;
                    tmpl->vars.mojo.particleKind = MOJO_KIND_UNK_76;
                    break;
                case MOJO_KIND_MIST:
                    tmpl->update = (void *)ParticleGen_Create;
                    tmpl->type = OBJ_TYPE_NONE;
                    tmpl->vars.mojo.particleKind = MOJO_KIND_MIST;
                    break;
                case MOJO_KIND_MNEM_TARGET: /* MNTARGT* */
                    tmpl->type = OBJ_TYPE_MNEM_TARGET;
                    tmpl->update = MnemTarget_Update;
                    tmpl->draw = (void *)Obj_DrawModelF;
                    tmpl->vars.mojo.notCopied[0] = 149;
                    tmpl->health = 149;
                    tmpl->maxHealth = 149;
                    tmpl->height = 0.0f;
                    tmpl->vars.mojo.p[1] = 0;
                    break;
                case MOJO_KIND_MNEM_SPOUT: /* MNSPOUT* */
                    tmpl->type = OBJ_TYPE_MNEM_SPOUT;
                    tmpl->update = MnemSpout_Update;
                    tmpl->draw = (void *)Obj_DrawModelF;
                    tmpl->vars.mojo.notCopied[0] = 149;
                    tmpl->health = 149;
                    tmpl->maxHealth = 149;
                    tmpl->height = 0.0f;
                    tmpl->vars.mojo.p[1] = 0;
                    break;
                case MOJO_KIND_MNEM_DOOR: /* MNDOOR* */
                    tmpl->type = OBJ_TYPE_MNEM_DOOR;
                    tmpl->update = MnemDoor_Update;
                    tmpl->draw = (void *)Obj_DrawModelF;
                    tmpl->vars.mojo.p[1] = 0;
                    sfx = SoundEmitter_Create(SFX2_UNK_29, 2, 5000);
                    tmpl->sound = sfx;
                    sfx->vars.soundEmitter.enabled = 0;
                    break;
                case MOJO_KIND_MNEM_WATER: /* MNGWATR* */
                    tmpl->type = OBJ_TYPE_MNEM_WATER;
                    tmpl->update = MnemWater_Update;
                    tmpl->draw = (void *)Obj_DrawModelF;
                    tmpl->vars.mojo.p[1] = 0;
                    tmpl->vars.mojo.p[2] = 0;
                    break;
                case MOJO_KIND_CRITTER:
                    tmpl->type = OBJ_TYPE_CRITTER;
                    break;
                case MOJO_KIND_BEFORE_CYCLOPS: /* removed while the cyclops state is set */
                    if (gDialogVars.cyclopsState != 0) {
                        tmpl->type = OBJ_TYPE_NONE;
                    }
                    break;
                case MOJO_KIND_AFTER_CYCLOPS: /* removed until the cyclops state is set */
                    if (gDialogVars.cyclopsState == 0) {
                        tmpl->type = OBJ_TYPE_NONE;
                    }
                    break;
                case MOJO_KIND_SWITCH: /* BUTTNOUT, RDLEVRUP */
                    tmpl->update = (void *)SwitchObj_RemovePressed;
                    break;
                case MOJO_KIND_UNK_65: /* sound emitter once the cyclops state is set */
                    if (gDialogVars.cyclopsState == 0) {
                        tmpl->type = OBJ_TYPE_NONE;
                        break;
                    }
                    /* fallthrough */
                case MOJO_KIND_SOUND: /* SOUND: sound emitter */
                    tmpl->update = (void *)SoundEmitter_Create;
                    tmpl->type = OBJ_TYPE_NONE;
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
            if (tmpl->type == OBJ_TYPE_THROWABLE) {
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
                    tmpl->vars.mojo.dropItem = 83;
                    tmpl->vars.mojo.dropAmount = 5;
                    break;
                case 1:
                    tmpl->vars.mojo.dropItem = 84;
                    break;
                case 2:
                    tmpl->vars.mojo.dropItem = 87;
                    break;
                case 3:
                    tmpl->vars.mojo.dropItem = 85;
                    break;
                case 4:
                    tmpl->vars.mojo.dropItem = 86;
                    break;
                case 15:
                    tmpl->vars.mojo.dropItem = 89;
                    break;
                case 16:
                    tmpl->vars.mojo.dropItem = 90;
                    break;
                case 17:
                    tmpl->vars.mojo.dropItem = 91;
                    break;
                case 18:
                    tmpl->vars.mojo.dropItem = 92;
                    break;
                case 5:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 18;
                    break;
                case 6:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 19;
                    break;
                case 7:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 20;
                    break;
                case 8:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 21;
                    break;
                case 9:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 22;
                    break;
                case 10:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 23;
                    break;
                case 11:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 24;
                    break;
                case 12:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 25;
                    break;
                case 13:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 26;
                    break;
                case 14:
                    tmpl->vars.mojo.dropItem = 88;
                    tmpl->vars.mojo.dropAmount = 27;
                    break;
                case 19:
                    tmpl->vars.mojo.dropItem = 83;
                    tmpl->vars.mojo.dropAmount = 10;
                    break;
                case 20:
                    tmpl->vars.mojo.dropItem = 83;
                    tmpl->vars.mojo.dropAmount = 20;
                    break;
            }
            break;
        case 7:
            tmpl->unk_C8 = value;
            break;
    }
}

/* Global object pointer that the next object created is stored in (gMojoObjectSlot). */
#define SLOT(sym) ((Object **)&(sym))

/* Loads a MOJO level: resource `mojoId`, texture bank `texBankId`. Unless `noPlayerStart`,
 * chunks 0x51/0x53 place the player at the level's start. */
void Mojo_LoadLevel(s32 mojoId, s32 texBankId, s32 noPlayerStart) {
    Object tmpl;        /* the object being built */
    s32 actorType;      /* chunk 0x31 */
    f32 spawnPos[3];    /* ParticleGen_Create spawners: position (0x24), then rotation (0x02) */
    s32 spawnRot[3];
    MojoChunk *chunk;
    MojoChunk *cur;     /* the chunk of a position or model record */
    Object *obj;        /* last object created or selected */
    Object *actor;
    Object *sfx;
    s32 nextSlot = 0;   /* next level model slot, from slotBase on */
    s32 slot = 0;       /* model slot of the template */
    s32 flags = 0;      /* from the object name: 1 '%' no update, 2 '$', 4 sector, 9 '~' */
    s32 inObjects = FALSE; /* after chunk 0x20 */
    s32 loadedSlot3C = FALSE;
    s32 loadedSlot3D = FALSE;
    s32 loadedSlot3F = FALSE;
    s32 slotIndex = 0;
    s32 slotBase = MSLOT_LEVEL_MODELS; /* first level model slot */
    s32 extra;
    s32 r;
    s32 i;
    u8 unset; /* never assigned; read once below, in a value that is always 0 */

    for (i = 52; i >= 0; i--) {
        gActorTypeLoaded[i] = 0;
    }
    D_800B5CF8 = 0;
    D_800B5CFC = 0;
    D_800B5D00 = 0;
    LevelBounds_Reset();
    /* skip the "MOJO" magic */
    chunk = (MojoChunk *)((u8 *)rsc_get_data(Resource_Load(mojoId)) + 4);

    for (;;) {
        if (chunk->type == 0xFFFF) {
            return;
        }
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
                tmpl.type = OBJ_TYPE_SCENERY;
                tmpl.collision = 1;
                break;
            case 0x12:
                /* position: one more copy of the template (or a sector point list) */
                cur = chunk;
                if (flags & 4) {
                    Sector_Translate(gSectorMax, cur->u.vec[0], cur->u.vec[2]);
                    gSectorMax++;
                } else if (flags & 1) {
                    tmpl.worldPos[0] = cur->u.vec[0];
                    tmpl.worldPos[1] = cur->u.vec[1];
                    tmpl.worldPos[2] = cur->u.vec[2];
                    obj = Obj_CreateModel(slot);
                    Obj_CopyProps(obj, &tmpl);
                    obj->update = obj->draw = Obj_NoOp;
                } else if (tmpl.type != OBJ_TYPE_NONE) {
                    LevelBounds_AddModel(slot, cur->u.vec[0], cur->u.vec[1], cur->u.vec[2]);
                    tmpl.worldPos[0] = cur->u.vec[0];
                    tmpl.worldPos[1] = cur->u.vec[1];
                    tmpl.worldPos[2] = cur->u.vec[2];
                    tmpl.floorY = tmpl.worldPos[1];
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
                            Resource_LoadModel(MSLOT_UNK_63, MODEL_UNK_2067);
                            Model_SetRgba16Repeat(1);
                            Resource_LoadSka(ANIM_UNK_12, SKA_UNK_2066, 0);
                            Resource_LoadSka(ANIM_UNK_13, SKA_UNK_2063, 0);
                            Resource_LoadSka(ANIM_UNK_14, SKA_UNK_2064, 0);
                            Resource_LoadSka(ANIM_UNK_15, SKA_UNK_2065, 0);
                        }
                    }
                }
                if ((flags & 9) == 9) {
                    obj->vars.prop.floorKind = -998;
                }
                if (tmpl.update == (void *)Fire_Create) {
                    if (tmpl.vars.mojo.p[3] != 0) {
                        obj = Fire_Create(cur->u.vec[0], cur->u.vec[1], cur->u.vec[2], tmpl.vars.mojo.p[0],
                                            tmpl.vars.mojo.p[1], tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[3], tmpl.vars.mojo.p[4]);
                    } else {
                        obj = NULL;
                        Fire_Create(cur->u.vec[0], cur->u.vec[1], cur->u.vec[2], tmpl.vars.mojo.p[0], tmpl.vars.mojo.p[1],
                                      tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[3], tmpl.vars.mojo.p[4]);
                    }
                }
                if (tmpl.update == MovingTrap_Update) {
                    obj->vars.actor.sector = -1;
                    Obj_UpdateSector(obj, obj->worldPos[0], obj->worldPos[2]);
                    sfx = SoundEmitter_Create(SFX2_UNK_29, 2, 2000);
                    obj->sound = sfx;
                    sfx->vars.soundEmitter.enabled = 0;
                }
                if (tmpl.update == (void *)SwitchObj_RemovePressed) {
                    obj->update = Obj_NoOp;
                    gSwitchObjects[gSwitchObjectCount] = obj;
                    gSwitchObjectCount++;
                    Resource_LoadModelMode0(MSLOT_SWITCH_PRESSED0, MODEL_UNK_1742, 0, 0);
                    Resource_LoadModelMode0(MSLOT_SWITCH_PRESSED1, MODEL_UNK_480, 0, 0);
                }
                if (flags & 2) {
                    obj->vars.prop.floorKind = -999;
                }
                if (sMojoStoreNextObject != 0) {
                    sMojoStoreNextObject = 0;
                    if (gCurrentArea == AREA_SEAPATH) {
                        gMojoObjectSlot = SLOT(gSeapathObjects) + obj->vars.mojo.p[3];
                    }
                    *gMojoObjectSlot = obj;
                }
                flags = 0;
                break;
            case 0x20:
                /* start of the interactive objects */
                Obj_CopyProps(&tmpl, NULL);
                tmpl.draw = (void *)Obj_DrawModelProp;
                tmpl.vars.mojo.cullRange = gDefaultDrawRange;
                tmpl.renderState = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
                tmpl.type = OBJ_TYPE_UNK_3;
                tmpl.collision = 1;
                inObjects = TRUE;
                break;
            case 0x24:
                /* position: create an object of the template's kind */
                cur = chunk;
                tmpl.worldPos[0] = cur->u.vec[0];
                tmpl.worldPos[1] = cur->u.vec[1];
                tmpl.worldPos[2] = cur->u.vec[2];
                tmpl.floorY = tmpl.worldPos[1];
                if (tmpl.type == OBJ_TYPE_WARP_IN) {
                    obj = Obj_CreateGeneric();
                    gWarpInPoints[gWarpInCount] = obj;
                    gWarpInCount++;
                    if (gWarpInCount > 20) {
                        fatal_error("Too many warpin points.  Max %d.\n", 20);
                    }
                    obj->worldPos[0] = cur->u.vec[0];
                    obj->worldPos[1] = cur->u.vec[1];
                    obj->worldPos[2] = cur->u.vec[2];
                } else if (tmpl.type == OBJ_TYPE_WARP) {
                    obj = Obj_CreateGeneric();
                    obj->worldPos[0] = cur->u.vec[0];
                    obj->worldPos[1] = cur->u.vec[1];
                    obj->worldPos[2] = cur->u.vec[2];
                    if (tmpl.vars.mojo.p[9] == 99) {
                        gOlympusBlockWarp = obj;
                    } else if (tmpl.vars.mojo.p[9] == 98) {
                        gGosWarp = obj;
                    } else if (tmpl.vars.mojo.p[9] == 97) {
                        gOlympusPedWarp0 = obj;
                    } else if (tmpl.vars.mojo.p[9] == 96) {
                        gOlympusPedWarp1 = obj;
                    } else if (tmpl.vars.mojo.p[9] == 95) {
                        gOlympusPedWarp2 = obj;
                    } else if (tmpl.vars.mojo.p[9] == 94) {
                        gOlympusPedWarp3 = obj;
                    } else if (tmpl.vars.mojo.p[9] == 93) {
                        gOlympusKeyWarp = obj;
                    } else if (tmpl.vars.mojo.p[9] == 92) {
                        gOlympusBraxWarp = obj;
                    } else if (tmpl.vars.mojo.p[2] != 0) {
                        WarpFx_Create(obj->worldPos);
                    }
                } else if (tmpl.type == OBJ_TYPE_CRITTER) {
                    obj = Critter_Create(cur->u.vec[0], cur->u.vec[1], cur->u.vec[2]);
                } else if (sMojoChestModelSlot >= 0) {
                    obj = ModelActor_Create(sMojoChestModelSlot, 0, 0, 0);
                    sMojoChestModelSlot = -1;
                } else if (tmpl.type != OBJ_TYPE_NONE) {
                    obj = Obj_CreateModel(slot);
                }
                if (tmpl.type != OBJ_TYPE_NONE) {
                    Obj_CopyProps(obj, &tmpl);
                }
                if (tmpl.update == (void *)Fire_Create) {
                    if (tmpl.vars.mojo.p[3] != 0) {
                        obj = Fire_Create(cur->u.vec[0], cur->u.vec[1], cur->u.vec[2], tmpl.vars.mojo.p[0],
                                            tmpl.vars.mojo.p[1], tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[3], tmpl.vars.mojo.p[4]);
                    } else {
                        obj = NULL;
                        Fire_Create(cur->u.vec[0], cur->u.vec[1], cur->u.vec[2], tmpl.vars.mojo.p[0], tmpl.vars.mojo.p[1],
                                      tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[3], tmpl.vars.mojo.p[4]);
                    }
                }
                if (tmpl.update == (void *)SoundEmitter_Create) {
                    obj = SoundEmitter_Create(tmpl.vars.mojo.p[2], tmpl.vars.mojo.p[6], tmpl.vars.mojo.p[3]);
                    obj->worldPos[0] = cur->u.vec[0];
                    obj->worldPos[1] = cur->u.vec[1];
                    obj->worldPos[2] = cur->u.vec[2];
                    obj->vars.soundEmitter.reverbMax = tmpl.vars.mojo.p[0];
                    obj->vars.soundEmitter.repeatDelay = tmpl.vars.mojo.p[1];
                    obj->vars.soundEmitter.fx = tmpl.vars.mojo.p[2];
                    obj->vars.soundEmitter.range = tmpl.vars.mojo.p[3];
                    obj->vars.soundEmitter.randomRepeat = tmpl.vars.mojo.p[4];
                    obj->vars.soundEmitter.randomRange = tmpl.vars.mojo.p[5];
                    extra = 0;
                    if (obj->vars.soundEmitter.randomRepeat != 0 || obj->vars.soundEmitter.randomRange != 0) {
                        r = guRandom();
                        extra = r % obj->vars.soundEmitter.randomRange + 1 + (guRandom() % obj->vars.soundEmitter.randomRange + obj->vars.soundEmitter.randomRange * 2);
                    }
                    if (obj->vars.soundEmitter.repeatDelay != 0) {
                        if (tmpl.vars.mojo.p[7] != 0) {
                            obj->vars.soundEmitter.startDelay = tmpl.vars.mojo.p[7] * 100;
                        } else {
                            obj->vars.soundEmitter.startDelay = (obj->vars.soundEmitter.repeatDelay + extra) * 100;
                        }
                    } else {
                        obj->vars.soundEmitter.startDelay = 0;
                    }
                }
                if (tmpl.update == (void *)ParticleGen_Create) {
                    spawnPos[0] = cur->u.vec[0];
                    spawnPos[1] = cur->u.vec[1];
                    spawnPos[2] = cur->u.vec[2];
                }
                if (tmpl.update == MovingTrap_Update) {
                    obj->vars.actor.sector = -1;
                    Obj_UpdateSector(obj, obj->worldPos[0], obj->worldPos[2]);
                    sfx = SoundEmitter_Create(SFX2_UNK_29, 2, 2000);
                    obj->sound = sfx;
                    sfx->vars.soundEmitter.enabled = 0;
                }
                if (tmpl.update == (void *)SwitchObj_RemovePressed) {
                    obj->update = Obj_NoOp;
                    gSwitchObjects[gSwitchObjectCount] = obj;
                    gSwitchObjectCount++;
                    Resource_LoadModelMode0(MSLOT_SWITCH_PRESSED0, MODEL_UNK_1742, 0, 0);
                    Resource_LoadModelMode0(MSLOT_SWITCH_PRESSED1, MODEL_UNK_480, 0, 0);
                }
                if (tmpl.type == OBJ_TYPE_DUMMY) {
                    switch (obj->vars.dummy.group) {
                        case MOJO_KIND_DUMMY_THROW:
                            gDummyThrowCount++;
                            DazeFx_Spawn(obj);
                            break;
                        case MOJO_KIND_DUMMY_RUN:
                            gDummyRunCount++;
                            break;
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
                        Resource_LoadModel(MSLOT_UNK_63, MODEL_UNK_2067);
                        Model_SetRgba16Repeat(1);
                        Resource_LoadSka(ANIM_UNK_12, SKA_UNK_2066, 0);
                        Resource_LoadSka(ANIM_UNK_13, SKA_UNK_2063, 0);
                        Resource_LoadSka(ANIM_UNK_14, SKA_UNK_2064, 0);
                        Resource_LoadSka(ANIM_UNK_15, SKA_UNK_2065, 0);
                    }
                } else if (tmpl.type == OBJ_TYPE_BREAKABLE) {
                    obj->health = obj->maxHealth = obj->vars.breakable.health;
                    if (obj->vars.breakable.debrisKind == 1) {
                        if (!loadedSlot3C) {
                            loadedSlot3C = TRUE;
                            Model_SetRgba16Repeat(0);
                            Resource_LoadModel(MSLOT_UNK_60, MODEL_UNK_1770);
                            Model_SetRgba16Repeat(1);
                            Resource_LoadSka(ANIM_UNK_9, SKA_UNK_1771, 0);
                        }
                    } else if (obj->vars.breakable.debrisKind == 2) {
                        if (!loadedSlot3D) {
                            loadedSlot3D = TRUE;
                            Model_SetRgba16Repeat(0);
                            Resource_LoadModel(MSLOT_UNK_61, MODEL_UNK_1772);
                            Model_SetRgba16Repeat(1);
                            Resource_LoadSka(ANIM_UNK_10, SKA_UNK_1773, 0);
                        }
                    }
                }
                if (tmpl.type == OBJ_TYPE_CHEST) {
                    Trigger_Add(obj, 7, 1, obj->vars.chest.range + 100, 0, gChestDialogNames[obj->vars.chest.number], NULL);
                }
                if (tmpl.type == OBJ_TYPE_GENOBJ_CAMERA) {
                    if (gGenObjCameraCount >= 10) {
                        fatal_error("Too many GENOBJ cameras:%d\n", gGenObjCameraCount + 1);
                    }
                    gGenObjCameras[gGenObjCameraCount] = obj;
                    gGenObjCameraCount++;
                }
                if (flags & 2) {
                    obj->vars.prop.floorKind = -999;
                }
                if (sMojoStoreNextObject != 0) {
                    /* named objects of the story scripts, by area and parameter 1 */
                    switch (gCurrentArea) {
                        case AREA_CHASM:
                            if (obj->vars.mojo.p[1] == 1) {
                                gMojoObjectSlot = SLOT(gChasmEndObject);
                            }
                            break;
                        case AREA_TRAYCUS:
                            switch (obj->vars.mojo.p[1]) {
                                case 0: gMojoObjectSlot = SLOT(gTraycusGate0); break;
                                case 1: gMojoObjectSlot = SLOT(gTraycusGate1); break;
                                case 2: gMojoObjectSlot = SLOT(gTraycusGate2); break;
                                case 3: gMojoObjectSlot = SLOT(gTraycusGate3); break;
                                case 4: gMojoObjectSlot = SLOT(gTraycusWheel); break;
                            }
                            break;
                        case AREA_ROOM3:
                            switch (obj->vars.mojo.p[1]) {
                                case 5: gMojoObjectSlot = SLOT(gMill1); break;
                                case 6: gMojoObjectSlot = SLOT(gMill2); break;
                            }
                            break;
                        case AREA_FOREST:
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
                        case AREA_ASTRLAIR:
                            switch (obj->vars.mojo.p[1]) {
                                case 0: gMojoObjectSlot = SLOT(gAstrGong0); break;
                                case 1: gMojoObjectSlot = SLOT(gAstrGong1); break;
                                case 2: gMojoObjectSlot = SLOT(gAstrGong2); break;
                                case 3: gMojoObjectSlot = SLOT(gAstrDeath); break;
                                case 4: gMojoObjectSlot = SLOT(gAstrFire); break;
                            }
                            break;
                        case AREA_GRYPLAIR:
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
                        case AREA_OLYMPUS:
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
                        case AREA_GOS:
                            switch (obj->vars.mojo.p[1]) {
                                case 0: gMojoObjectSlot = SLOT(gGosPedestal0); break;
                                case 1: gMojoObjectSlot = SLOT(gGosPedestal1); break;
                                case 2: gMojoObjectSlot = SLOT(gGosPedestal2); break;
                                case 3: gMojoObjectSlot = SLOT(gGosPedestal3); break;
                                case 4: gMojoObjectSlot = SLOT(gGosPedestal4); break;
                                case 5: gMojoObjectSlot = SLOT(gGosPedestal5); break;
                            }
                            break;
                        case AREA_SEAPATH:
                            gMojoObjectSlot = SLOT(gSeapathObjects) + obj->vars.mojo.p[3];
                            break;
                        case AREA_ARESLAIR:
                            gMojoObjectSlot = SLOT(gAresLairObjects) + slotIndex++;
                            break;
                    }
                    *gMojoObjectSlot = obj;
                }
                flags = 0;
                break;
            case 0x01:
                /* new object: reset the template */
                Obj_CopyProps(&tmpl, NULL);
                tmpl.type = inObjects ? OBJ_TYPE_UNK_3 : OBJ_TYPE_SCENERY;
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
                cur = chunk;
                if (cur->u.object.name[0] == ')') {
                    Mojo_SetDrawClass(&tmpl, 7);
                }
                if (cur->u.object.name[2] == ')') {
                    Mojo_SetDrawClass(&tmpl, 7);
                }
                if (cur->u.object.name[0] == '-') {
                    tmpl.collision = 0;
                }
                if (cur->u.object.name[2] == '_') {
                    tmpl.unk_D8 = SFX0_UNK_61;
                }
                if (cur->u.object.name[2] == '{') {
                    tmpl.unk_D8 = SFX0_UNK_65;
                }
                if (cur->u.object.name[2] == '}') {
                    tmpl.unk_D8 = SFX0_UNK_71;
                }
                if (cur->u.object.name[2] == '[') {
                    tmpl.unk_D8 = SFX0_UNK_139;
                }
                if (cur->u.object.name[2] == ']') {
                    tmpl.unk_D8 = SFX0_UNK_75;
                }
                if (cur->u.object.name[0] == '%') {
                    flags = 1;
                    slot = ModelSlot_LoadWithGeom(slotBase + nextSlot, chunk->u.object.resId, 0, 0, sMojoModelMode, tmpl.collision);
                    nextSlot++;
                } else if (cur->u.object.name[0] == '~') {
                    flags = 9;
                    slot = ModelSlot_LoadWithGeom(slotBase + nextSlot, chunk->u.object.resId, 0, 0, sMojoModelMode, tmpl.collision);
                    nextSlot++;
                } else if (cur->u.object.name[0] == '$') {
                    flags = 2;
                    slot = ModelSlot_LoadWithGeom(slotBase + nextSlot, chunk->u.object.resId, 0, 0, sMojoModelMode, tmpl.collision);
                    nextSlot++;
                } else if (cur->u.object.name[0] == '#') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 0);
                } else if (cur->u.object.name[0] == '(') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 2);
                } else if (cur->u.object.name[0] == '@') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 1);
                } else if (cur->u.object.name[0] == '\'') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 3);
                } else if (cur->u.object.name[2] == '\'') {
                    flags = 4;
                    Sector_Load(gSectorMax, chunk->u.object.resId, 4);
                } else if (sMojoChestModelSlot == -1) {
                    slot = ModelSlot_LoadWithGeom(slotBase + nextSlot, chunk->u.object.resId, 0, 0, sMojoModelMode, tmpl.collision);
                    nextSlot++;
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
                obj = Obj_CreateModel(MSLOT_CUBE);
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
                    gSpawnAsDialogTarget = unset >> 8;
                    obj = actor;
                    if (gCurrentArea == AREA_PORTICUS && actor->vars.actor.variant == 1) {
                        actor->shadowSize = 0.0f;
                    } else {
                        gShadowObjects[gShadowCount] = actor;
                        gShadowCount++;
                        if (gShadowCount > 50) {
                            fatal_error("Too many shadows. Max %d\n", 50);
                        }
                    }
                }
                break;
            case 0x1F:
            case 0x2F:
            case 0x30:
            case 0x3F:
            case 0x50:
            case 0x5F:
            case 0x65:
                break;
        }
        chunk = (MojoChunk *)((u8 *)chunk + (chunk->size & ~1));
    }
}

/* Loads the models and animations of an actor type once per level (chunk 0x31). Each type has
 * a model slot and a range of animation slots; some animation sets are shared between types.
 * Types without a comment are created by Warrior_Create (2, 7, 15, 19, 28-30, 32-34, 39, 42-45,
 * 50-52) or Wolf_Create (3, 17, 46); see actor_spawn. */
void actor_type_load(s32 type) {
    s32 needsExtra = FALSE;

    if (gActorTypeLoaded[type] != 0) {
        return;
    }
    gActorTypeLoaded[type] = 1;
    switch (type) {
        case ACTOR_GIGANTUS:
        case ACTOR_ASTERIUS:
        case ACTOR_GRYPHUS: /* Minotaur */
            Model_SetRgba16Repeat(0);
            switch (type) {
                case ACTOR_GIGANTUS:
                    Resource_LoadModel(MSLOT_GIGANTUS, MODEL_UNK_1552);
                    break;
                case ACTOR_ASTERIUS:
                    Resource_LoadModel(MSLOT_ASTERIUS, MODEL_UNK_1553);
                    break;
                case ACTOR_GRYPHUS:
                    Resource_LoadModel(MSLOT_GRYPHUS, MODEL_UNK_1554);
                    break;
            }
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_MINOTAUR_WALK, SKA_UNK_1612, 0);
            Resource_LoadSka(ANIM_MINOTAUR_STAND, SKA_UNK_1604, 0);
            Resource_LoadSka(ANIM_MINOTAUR_SWING, SKA_UNK_1512, 0);
            Resource_LoadSka(ANIM_MINOTAUR_RUN, SKA_UNK_1602, 0);
            Resource_LoadSka(ANIM_MINOTAUR_LUNGE, SKA_UNK_1511, 0);
            Resource_LoadSka(ANIM_MINOTAUR_DEATH, SKA_UNK_1526, 0);
            Resource_LoadSka(ANIM_MINOTAUR_VICTORY, SKA_UNK_1607, 0);
            Resource_LoadSka(ANIM_UNK_155, SKA_UNK_1543, 0);
            Resource_LoadSka(ANIM_MINOTAUR_HURT1, SKA_UNK_1544, 0);
            Resource_LoadSka(ANIM_MINOTAUR_HURT2, SKA_UNK_1545, 0);
            Resource_LoadSka(ANIM_MINOTAUR_KNOCKED_DOWN, SKA_UNK_1605, 0);
            Resource_LoadSka(ANIM_UNK_159, SKA_UNK_1606, 0);
            Resource_LoadSka(ANIM_UNK_160, SKA_UNK_1546, 0);
            Resource_LoadSka(ANIM_MINOTAUR_RUSH, SKA_UNK_1525, 0);
            Resource_LoadSka(ANIM_MINOTAUR_BLOCK_END, SKA_UNK_1523, 0);
            Resource_LoadSka(ANIM_UNK_163, SKA_UNK_1603, 0);
            Resource_LoadSka(ANIM_MINOTAUR_BLOCK, SKA_UNK_1524, 0);
            break;
        case ACTOR_CYCLOPS:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_CYCLOPS, MODEL_UNK_552);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_CYCLOPS_WALK, SKA_UNK_551, 0);
            Resource_LoadSka(ANIM_CYCLOPS_STAND, SKA_UNK_544, 0);
            Resource_LoadSka(ANIM_CYCLOPS_ATTACK1, SKA_UNK_498, 0);
            Resource_LoadSka(ANIM_CYCLOPS_RUN, SKA_UNK_540, 0);
            Resource_LoadSka(ANIM_CYCLOPS_DEATH, SKA_UNK_505, 0);
            Resource_LoadSka(ANIM_CYCLOPS_VICTORY, SKA_UNK_549, 0);
            Resource_LoadSka(ANIM_CYCLOPS_HURT, SKA_UNK_507, 0);
            Resource_LoadSka(ANIM_CYCLOPS_KNOCKED_BACK, SKA_UNK_546, 0);
            Resource_LoadSka(ANIM_CYCLOPS_TURN, SKA_UNK_523, 0);
            Resource_LoadSka(ANIM_CYCLOPS_FALL, SKA_UNK_506, 0);
            Resource_LoadSka(ANIM_CYCLOPS_WAKE_UP2, SKA_UNK_508, 0);
            Resource_LoadSka(ANIM_UNK_176, SKA_UNK_547, 0);
            Resource_LoadSka(ANIM_CYCLOPS_ASLEEP, SKA_UNK_542, 0);
            Resource_LoadSka(ANIM_CYCLOPS_WAKE_UP1, SKA_UNK_550, 0);
            Resource_LoadSka(ANIM_CYCLOPS_GET_UP, SKA_UNK_509, 0);
            Resource_LoadSka(ANIM_UNK_180, SKA_UNK_543, 0);
            Resource_LoadSka(ANIM_UNK_181, SKA_UNK_541, 0);
            Resource_LoadSka(ANIM_UNK_182, SKA_UNK_510, 0);
            Resource_LoadSka(ANIM_CYCLOPS_ATTACK2, SKA_UNK_524, 0);
            Resource_LoadSka(ANIM_CYCLOPS_BLOCK, SKA_UNK_504, 0);
            Resource_LoadModelMode0(MSLOT_UNK_108, MODEL_UNK_796, 0, 0);
            gCyclopsShockwaveImage = Resource_Load(IMAGE_UNK_797);
            break;
        case ACTOR_UNK_2:
        case ACTOR_UNK_7:
        case ACTOR_SKELETON:
        case ACTOR_UNK_32:
        case ACTOR_UNK_33:
        case ACTOR_UNK_34:
        case ACTOR_UNK_39:
        case ACTOR_UNK_50:
            needsExtra = TRUE;
            /* fallthrough */
        case ACTOR_UNK_28:
        case ACTOR_UNK_29:
        case ACTOR_UNK_30:
        case ACTOR_UNK_42:
            Model_SetRgba16Repeat(0);
            switch (type) {
                case ACTOR_UNK_2:
                    Resource_LoadModel(MSLOT_UNK_14, MODEL_UNK_1071);
                    break;
                case ACTOR_UNK_32:
                    Resource_LoadModel(MSLOT_UNK_15, MODEL_UNK_1072);
                    break;
                case ACTOR_UNK_33:
                    Resource_LoadModel(MSLOT_UNK_16, MODEL_UNK_1073);
                    break;
                case ACTOR_UNK_34:
                    Resource_LoadModel(MSLOT_UNK_17, MODEL_UNK_1074);
                    break;
                case ACTOR_UNK_50:
                    Resource_LoadModel(MSLOT_UNK_18, MODEL_UNK_1075);
                    break;
                case ACTOR_UNK_7:
                    Resource_LoadModel(MSLOT_UNK_20, MODEL_UNK_1987);
                    break;
                case ACTOR_SKELETON:
                    Resource_LoadModel(MSLOT_SKELETON, MODEL_SKELETON);
                    break;
                case ACTOR_UNK_28:
                    Resource_LoadModel(MSLOT_UNK_29, MODEL_UNK_1608);
                    break;
                case ACTOR_UNK_29:
                    Resource_LoadModel(MSLOT_UNK_30, MODEL_UNK_1609);
                    break;
                case ACTOR_UNK_30:
                    Resource_LoadModel(MSLOT_UNK_31, MODEL_UNK_1610);
                    break;
                case ACTOR_UNK_42:
                    Resource_LoadModel(MSLOT_UNK_32, MODEL_UNK_1611);
                    break;
                case ACTOR_UNK_39:
                    Resource_LoadModel(MSLOT_ARES, MODEL_UNK_409);
                    break;
            }
            Model_SetRgba16Repeat(1);
            if (type >= 28 && type < 43 && D_800BD2EC == 0) {
                Resource_LoadSka(ANIM_UNK_221, SKA_UNK_1110, 0);
                Resource_LoadSka(ANIM_UNK_222, SKA_UNK_1113, 0);
                Resource_LoadSka(ANIM_UNK_223, SKA_UNK_1115, 0);
                Resource_LoadSka(ANIM_UNK_224, SKA_UNK_1114, 0);
                D_800BD2EC = 1;
            }
            if (gWarriorBaseAnimsLoaded == 0) {
                Resource_LoadSka(ANIM_WARRIOR_WALK, SKA_UNK_1119, 0);
                Resource_LoadSka(ANIM_WARRIOR_STAND, SKA_UNK_1109, 0);
                gWarriorBaseAnimsLoaded = 1;
            }
            if (needsExtra && gWarriorAnimSet1Loaded == 0) {
                Warrior_LoadAnimSet1();
            }
            break;
        case ACTOR_THIEF:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_THIEF, MODEL_UNK_424);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_THIEF_WALK, SKA_UNK_485, 0);
            Resource_LoadSka(ANIM_THIEF_STAND, SKA_UNK_446, 0);
            Resource_LoadSka(ANIM_THIEF_ATTACK, SKA_UNK_429, 0);
            Resource_LoadSka(ANIM_THIEF_RUN, SKA_UNK_470, 0);
            Resource_LoadSka(ANIM_THIEF_LUNGE, SKA_UNK_428, 0);
            Resource_LoadSka(ANIM_THIEF_VICTORY, SKA_UNK_484, 0);
            Resource_LoadSka(ANIM_THIEF_KNOCKED_BACK, SKA_UNK_437, 0);
            Resource_LoadSka(ANIM_THIEF_HURT, SKA_UNK_442, 0);
            Resource_LoadSka(ANIM_THIEF_DAZED, SKA_UNK_430, 0);
            Resource_LoadSka(ANIM_THIEF_KNOCKED_FORWARD, SKA_UNK_475, 0);
            Resource_LoadSka(ANIM_THIEF_FALL1, SKA_UNK_435, 0);
            Resource_LoadSka(ANIM_THIEF_FALL2, SKA_UNK_436, 0);
            Resource_LoadSka(ANIM_THIEF_GET_UP1, SKA_UNK_443, 0);
            Resource_LoadSka(ANIM_THIEF_GET_UP2, SKA_UNK_444, 0);
            Resource_LoadSka(ANIM_THIEF_TURN, SKA_UNK_463, 0);
            Resource_LoadSka(ANIM_THIEF_FLEE, SKA_UNK_471, 0);
            Resource_LoadSka(ANIM_THIEF_STEAL, SKA_UNK_474, 0);
            Resource_LoadSka(ANIM_UNK_277, SKA_UNK_445, 0);
            Resource_LoadSka(ANIM_UNK_278, SKA_UNK_453, 0);
            break;
        case ACTOR_WITCH:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_WITCH, MODEL_UNK_1941);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_WITCH_MOVE, SKA_UNK_1962, 0);
            Resource_LoadSka(ANIM_WITCH_ATTACK, SKA_UNK_1953, 0);
            Resource_LoadSka(ANIM_WITCH_HURT, SKA_UNK_1961, 0);
            break;
        case ACTOR_UNK_3:
        case ACTOR_UNK_17:
        case ACTOR_UNK_46:
            Model_SetRgba16Repeat(0);
            switch (type) {
                case ACTOR_UNK_3:
                    Resource_LoadModel(MSLOT_WOLF_BROWN, MODEL_UNK_2184);
                    break;
                case ACTOR_UNK_17:
                    Resource_LoadModel(MSLOT_WOLF_SKELETON, MODEL_UNK_2056);
                    break;
                case ACTOR_UNK_46:
                    Resource_LoadModel(MSLOT_WOLF_GREY, MODEL_UNK_1986);
                    break;
            }
            Model_SetRgba16Repeat(1);
            if (gWolfAnimsLoaded == 0) {
                Resource_LoadSka(ANIM_WOLF_WALK1, SKA_UNK_2186, 0);
                Resource_LoadSka(ANIM_WOLF_STAND, SKA_UNK_2183, 0);
                Resource_LoadSka(ANIM_WOLF_LEAP, SKA_UNK_2176, 0);
                Resource_LoadSka(ANIM_WOLF_RUN, SKA_UNK_2185, 0);
                Resource_LoadSka(ANIM_WOLF_WALK2, SKA_UNK_2187, 0);
                Resource_LoadSka(ANIM_WOLF_WALK3, SKA_UNK_2188, 0);
                Resource_LoadSka(ANIM_WOLF_DEATH, SKA_UNK_2177, 0);
                Resource_LoadSka(ANIM_WOLF_VICTORY, SKA_UNK_2182, 0);
                Resource_LoadSka(ANIM_WOLF_KNOCKED_BACK, SKA_UNK_2177, 0);
                Resource_LoadSka(ANIM_WOLF_RECOVER, SKA_UNK_2180, 0);
                Resource_LoadSka(ANIM_WOLF_HURT1, SKA_UNK_2178, 0);
                Resource_LoadSka(ANIM_WOLF_HURT2, SKA_UNK_2179, 0);
                gWolfAnimsLoaded = 1;
            }
            break;
        case ACTOR_SATYR:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_SATYR, MODEL_UNK_1882);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_SATYR_DEATH, SKA_UNK_1865, 0);
            Resource_LoadSka(ANIM_SATYR_LYING, SKA_UNK_1866, 0);
            Resource_LoadSka(ANIM_SATYR_DRAW, SKA_UNK_1867, 0);
            Resource_LoadSka(ANIM_SATYR_SHOOT, SKA_UNK_1870, 0);
            Resource_LoadSka(ANIM_SATYR_HURT, SKA_UNK_1871, 0);
            Resource_LoadSka(ANIM_SATYR_GET_UP1, SKA_UNK_1878, 0);
            Resource_LoadSka(ANIM_SATYR_GET_UP2, SKA_UNK_1879, 0);
            Resource_LoadSka(ANIM_SATYR_STAND, SKA_UNK_1872, 0);
            Resource_LoadSka(ANIM_UNK_300, SKA_UNK_1873, 0);
            Resource_LoadSka(ANIM_SATYR_FALL1, SKA_UNK_1868, 0);
            Resource_LoadSka(ANIM_SATYR_FALL2, SKA_UNK_1869, 0);
            Resource_LoadSka(ANIM_SATYR_KNOCKED_BACK, SKA_UNK_1874, 0);
            Resource_LoadSka(ANIM_UNK_304, SKA_UNK_1875, 0);
            Resource_LoadSka(ANIM_SATYR_RUN, SKA_UNK_1876, 0);
            Resource_LoadSka(ANIM_SATYR_KNOCKED_FORWARD, SKA_UNK_1877, 0);
            Resource_LoadSka(ANIM_UNK_307, SKA_UNK_1880, 0);
            Resource_LoadSka(ANIM_SATYR_WALK, SKA_UNK_1881, 0);
            break;
        case ACTOR_CHIRON:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_CHIRON, MODEL_UNK_514);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_309, SKA_UNK_519, 0);
            Resource_LoadSka(ANIM_CHIRON_WALK, SKA_UNK_520, 0);
            break;
        case ACTOR_SALMONEUS:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_SALMONEUS, MODEL_UNK_1859);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_311, SKA_UNK_1860, 0);
            Resource_LoadSka(ANIM_UNK_312, SKA_UNK_1863, 0);
            Resource_LoadSka(ANIM_UNK_313, SKA_UNK_1861, 0);
            Resource_LoadSka(ANIM_UNK_314, SKA_UNK_1862, 0);
            break;
        case ACTOR_APHRODITE:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_APHRODITE, MODEL_UNK_404);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_88, SKA_UNK_375, 0);
            Resource_LoadSka(ANIM_UNK_89, SKA_UNK_422, 0);
            Resource_LoadSka(ANIM_UNK_90, SKA_UNK_420, 0);
            Resource_LoadSka(ANIM_UNK_91, SKA_UNK_421, 0);
            break;
        case ACTOR_SCRIBE:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_SCRIBE, MODEL_UNK_1937);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_92, SKA_UNK_1938, 0);
            Resource_LoadSka(ANIM_UNK_93, SKA_UNK_1939, 0);
            Resource_LoadSka(ANIM_UNK_94, SKA_UNK_1940, 0);
            break;
        case ACTOR_UNK_11: /* func_800597B4 */
            Model_SetRgba16Repeat(0);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_85, SKA_UNK_512, 0);
            Resource_LoadSka(ANIM_UNK_87, SKA_UNK_513, 0);
            Resource_LoadSka(ANIM_UNK_86, SKA_UNK_511, 0);
            break;
        case ACTOR_CAT:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_CAT, MODEL_UNK_495);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_83, SKA_UNK_496, 0);
            Resource_LoadSka(ANIM_UNK_84, SKA_UNK_497, 0);
            break;
        case ACTOR_UNK_14: /* func_8005A608 */
            Model_SetRgba16Repeat(0);
            Model_SetRgba16Repeat(1);
            break;
        case ACTOR_LITTLE_GIRL:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_LITTLE_GIRL, MODEL_UNK_1492);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_79, SKA_UNK_1491, 0);
            Resource_LoadSka(ANIM_UNK_80, SKA_UNK_1494, 0);
            Resource_LoadSka(ANIM_UNK_81, SKA_UNK_1493, 0);
            Resource_LoadSka(ANIM_UNK_82, SKA_UNK_1490, 0);
            break;
        case ACTOR_MAYOR:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_MAYOR, MODEL_UNK_1521);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_70, SKA_UNK_1515, 0);
            Resource_LoadSka(ANIM_UNK_71, SKA_UNK_1522, 0);
            Resource_LoadSka(ANIM_UNK_72, SKA_UNK_1514, 0);
            Resource_LoadSka(ANIM_UNK_73, SKA_UNK_1520, 0);
            Resource_LoadSka(ANIM_UNK_74, SKA_UNK_1519, 0);
            Resource_LoadSka(ANIM_UNK_75, SKA_UNK_1516, 0);
            Resource_LoadSka(ANIM_UNK_76, SKA_UNK_1517, 0);
            Resource_LoadSka(ANIM_UNK_77, SKA_UNK_1513, 0);
            Resource_LoadSka(ANIM_UNK_78, SKA_UNK_1518, 0);
            break;
        case ACTOR_HEPHAESTUS:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_HEPHAESTUS, MODEL_UNK_1181);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_62, SKA_UNK_1182, 0);
            Resource_LoadSka(ANIM_UNK_63, SKA_UNK_1186, 0);
            Resource_LoadSka(ANIM_UNK_64, SKA_UNK_1187, 0);
            Resource_LoadSka(ANIM_UNK_65, SKA_UNK_1188, 0);
            Resource_LoadSka(ANIM_HEPHAESTUS_IDLE, SKA_UNK_1189, 0);
            Resource_LoadSka(ANIM_UNK_67, SKA_UNK_1183, 0);
            Resource_LoadSka(ANIM_HEPHAESTUS_STRIKE, SKA_UNK_1184, 0);
            Resource_LoadSka(ANIM_UNK_69, SKA_UNK_1185, 0);
            break;
        case ACTOR_UNK_19:
        case ACTOR_UNK_43:
        case ACTOR_MORRIGAN:
        case ACTOR_UNK_45:
        case ACTOR_UNK_51:
        case ACTOR_UNK_52:
            Model_SetRgba16Repeat(0);
            switch (type) {
                case ACTOR_UNK_19:
                    Resource_LoadModel(MSLOT_UNK_23, MODEL_UNK_1007);
                    break;
                case ACTOR_UNK_43:
                    Resource_LoadModel(MSLOT_UNK_24, MODEL_UNK_1008);
                    break;
                case ACTOR_UNK_52:
                    Resource_LoadModel(MSLOT_UNK_25, MODEL_UNK_1009);
                    break;
                case ACTOR_MORRIGAN:
                    Resource_LoadModel(MSLOT_MORRIGAN, MODEL_MORRIGAN);
                    break;
                case ACTOR_UNK_45:
                    Resource_LoadModel(MSLOT_UNK_27, MODEL_UNK_1613);
                    break;
                case ACTOR_UNK_51:
                    Resource_LoadModel(MSLOT_UNK_28, MODEL_UNK_1070);
                    break;
            }
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_231, SKA_UNK_1015, 0);
            Resource_LoadSka(ANIM_UNK_225, SKA_UNK_1025, 0);
            Resource_LoadSka(ANIM_UNK_257, SKA_UNK_1016, 0);
            Resource_LoadSka(ANIM_UNK_258, SKA_UNK_1020, 0);
            Resource_LoadSka(ANIM_UNK_259, SKA_UNK_1021, 0);
            if (type == ACTOR_UNK_51) {
                Warrior_LoadAnimSet2();
            }
            break;
        case ACTOR_COLLAPSING_HUT:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_COLLAPSING_HUT, MODEL_UNK_1247);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_2, SKA_UNK_1248, 0);
            break;
        case ACTOR_BRAXIS:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_BRAXIS, MODEL_UNK_464);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_BRAXIS_IDLE, SKA_UNK_493, 0);
            Resource_LoadSka(ANIM_UNK_55, SKA_UNK_491, 0);
            Resource_LoadSka(ANIM_UNK_56, SKA_UNK_492, 0);
            Resource_LoadSka(ANIM_BRAXIS_ATTACK, SKA_UNK_487, 0);
            Resource_LoadSka(ANIM_UNK_58, SKA_UNK_490, 0);
            Resource_LoadSka(ANIM_BRAXIS_HURT, SKA_UNK_489, 0);
            Resource_LoadSka(ANIM_BRAXIS_DEATH, SKA_UNK_486, 0);
            Resource_LoadSka(ANIM_UNK_61, SKA_UNK_488, 0);
            break;
        case ACTOR_UNK_25:
        case ACTOR_UNK_26:
        case ACTOR_UNK_27: /* Mnem */
            Model_SetRgba16Repeat(0);
            switch (type) {
                case ACTOR_UNK_25:
                    Resource_LoadModel(MSLOT_MNEM, MODEL_UNK_2100);
                    Model_SetRgba16Repeat(1);
                    Resource_LoadSka(ANIM_MNEM_DEATH, SKA_UNK_2101, 0);
                    Resource_LoadSka(ANIM_MNEM_HEAD_ATTACK, SKA_UNK_2102, 0);
                    Resource_LoadSka(ANIM_MNEM_PALM_ATTACK, SKA_UNK_2103, 0);
                    Resource_LoadSka(ANIM_MNEM_THROW, SKA_UNK_2104, 0);
                    break;
                case ACTOR_UNK_26:
                    break;
                case ACTOR_UNK_27:
                    break;
            }
            if (gMnemAnimsLoaded == 0) {
                Resource_LoadSka(ANIM_UNK_44, SKA_UNK_2106, 0);
                Resource_LoadSka(ANIM_MNEM_HURT, SKA_UNK_2105, 0);
                Resource_LoadSka(ANIM_MNEM_RISE, SKA_UNK_2115, 0);
                gMnemAnimsLoaded = 1;
            }
            break;
        case ACTOR_HARPY:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_HARPY, MODEL_UNK_1135);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_HARPY_HOVER, SKA_UNK_1134, 0);
            Resource_LoadSka(ANIM_HARPY_DEAD, SKA_UNK_1127, 0);
            Resource_LoadSka(ANIM_HARPY_ATTACK, SKA_UNK_1126, 0);
            Resource_LoadSka(ANIM_HARPY_SWOOP_START, SKA_UNK_1129, 0);
            Resource_LoadSka(ANIM_HARPY_SWOOP, SKA_UNK_1128, 0);
            Resource_LoadSka(ANIM_HARPY_DEATH, SKA_UNK_1130, 0);
            Resource_LoadSka(ANIM_HARPY_FALL, SKA_UNK_1131, 0);
            Resource_LoadSka(ANIM_HARPY_FLY_BACK, SKA_UNK_1132, 0);
            Resource_LoadSka(ANIM_HARPY_HURT, SKA_UNK_1133, 0);
            break;
        case ACTOR_BAKER:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_BAKER, MODEL_UNK_423);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_26, SKA_UNK_452, 0);
            Resource_LoadSka(ANIM_UNK_27, SKA_UNK_455, 0);
            Resource_LoadSka(ANIM_UNK_29, SKA_UNK_454, 0);
            Resource_LoadSka(ANIM_UNK_28, SKA_UNK_451, 0);
            break;
        case ACTOR_ZEUS:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_ZEUS, MODEL_UNK_2190);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_24, SKA_UNK_2191, 0);
            Resource_LoadSka(ANIM_UNK_25, SKA_UNK_2192, 0);
            break;
        case ACTOR_FARMER:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_FARMER, MODEL_UNK_871);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_16, SKA_UNK_901, 0);
            Resource_LoadSka(ANIM_UNK_17, SKA_UNK_988, 0);
            Resource_LoadSka(ANIM_UNK_18, SKA_UNK_989, 0);
            Resource_LoadSka(ANIM_UNK_19, SKA_UNK_886, 0);
            break;
        case ACTOR_TAILOR:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_TAILOR, MODEL_UNK_2057);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_20, SKA_UNK_2099, 0);
            Resource_LoadSka(ANIM_UNK_21, SKA_UNK_2154, 0);
            Resource_LoadSka(ANIM_UNK_22, SKA_UNK_2153, 0);
            Resource_LoadSka(ANIM_UNK_23, SKA_UNK_2068, 0);
            break;
        case ACTOR_BIRD:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_BIRD, MODEL_UNK_447);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_31, SKA_UNK_448, 0);
            break;
        case ACTOR_FROG:
            Model_SetRgba16Repeat(0);
            Resource_LoadModel(MSLOT_FROG, MODEL_UNK_986);
            Model_SetRgba16Repeat(1);
            Resource_LoadSka(ANIM_UNK_30, SKA_UNK_987, 0);
            break;
    }
}

/* Creates an actor of `type` (chunk 0x33) at (x, y, z); bosses are also stored in gBoss.
 * Returns NULL for an unknown type. */
Object *actor_spawn(s32 type, s32 x, s32 y, s32 z) {
    Object *obj;

    switch (type) {
        case ACTOR_GIGANTUS:
            obj = Minotaur_Create(x, y, z, MSLOT_GIGANTUS);
            gBoss = obj;
            break;
        case ACTOR_ASTERIUS:
            obj = Minotaur_Create(x, y, z, MSLOT_ASTERIUS);
            gBoss = obj;
            break;
        case ACTOR_GRYPHUS:
            obj = Minotaur_Create(x, y, z, MSLOT_GRYPHUS);
            gBoss = obj;
            break;
        case ACTOR_CYCLOPS:
            obj = Cyclops_Create(x, y, z);
            gBoss = obj;
            break;
        case ACTOR_UNK_2:
            obj = Warrior_Create(x, y, z, MSLOT_WARRIOR_WEAPON_1, MSLOT_UNK_14);
            break;
        case ACTOR_UNK_32:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_15);
            break;
        case ACTOR_UNK_33:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_16);
            break;
        case ACTOR_UNK_34:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_17);
            break;
        case ACTOR_UNK_50:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_18);
            break;
        case ACTOR_UNK_7:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_20);
            break;
        case ACTOR_SKELETON:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + MSLOT_WARRIOR_WEAPON_0, MSLOT_SKELETON);
            break;
        case ACTOR_UNK_39:
            obj = Warrior_Create(x, y, z, MSLOT_WARRIOR_WEAPON_0, MSLOT_ARES);
            gBoss = obj;
            break;
        case ACTOR_THIEF:
            obj = Thief_Create(x, y, z);
            break;
        case ACTOR_WITCH:
            obj = Witch_Create(x, y, z);
            break;
        case ACTOR_UNK_3:
            obj = Wolf_Create(x, y, z, MSLOT_WOLF_BROWN);
            break;
        case ACTOR_UNK_17:
            obj = Wolf_Create(x, y, z, MSLOT_WOLF_SKELETON);
            break;
        case ACTOR_UNK_46:
            obj = Wolf_Create(x, y, z, MSLOT_WOLF_GREY);
            break;
        case ACTOR_SATYR:
            obj = Satyr_Create(x, y, z);
            break;
        case ACTOR_CHIRON:
            obj = Chiron_Create(x, y, z);
            break;
        case ACTOR_SALMONEUS:
            obj = Salmoneus_Create(x, y, z);
            break;
        case ACTOR_APHRODITE:
            obj = Aphrodite_Create(x, y, z);
            break;
        case ACTOR_SCRIBE:
            obj = Scribe_Create(x, y, z);
            break;
        case ACTOR_UNK_11:
            obj = func_800597B4(x, y, z);
            break;
        case ACTOR_CAT:
            obj = Cat_Create(x, y, z);
            break;
        case ACTOR_UNK_14:
            obj = func_8005A608(x, y, z);
            break;
        case ACTOR_LITTLE_GIRL:
            obj = LittleGirl_Create(x, y, z);
            break;
        case ACTOR_MAYOR:
            obj = Mayor_Create(x, y, z);
            break;
        case ACTOR_HEPHAESTUS:
            obj = Hephaestus_Create(x, y, z);
            break;
        case ACTOR_UNK_19:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_23);
            break;
        case ACTOR_UNK_43:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_24);
            break;
        case ACTOR_UNK_52:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_25);
            break;
        case ACTOR_MORRIGAN:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + MSLOT_WARRIOR_WEAPON_0, MSLOT_MORRIGAN);
            break;
        case ACTOR_UNK_45:
            obj = Warrior_Create(x, y, z, guRandom() % 3 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_27);
            break;
        case ACTOR_UNK_51:
            obj = Warrior_Create(x, y, z, MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_28);
            break;
        case ACTOR_UNK_28:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_29);
            break;
        case ACTOR_UNK_29:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_30);
            break;
        case ACTOR_UNK_30:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_31);
            break;
        case ACTOR_UNK_42:
            obj = Warrior_Create(x, y, z, guRandom() % 5 + MSLOT_WARRIOR_WEAPON_0, MSLOT_UNK_32);
            break;
        case ACTOR_COLLAPSING_HUT:
            obj = CollapsingHut_Create(x, y, z, MSLOT_COLLAPSING_HUT);
            break;
        case ACTOR_BRAXIS:
            obj = Braxis_Create(x, y, z);
            gBoss = obj;
            break;
        case ACTOR_UNK_25:
            obj = Mnem_Create(x, y, z, MSLOT_MNEM);
            gBoss = obj;
            break;
        case ACTOR_UNK_26:
            obj = Mnem_Create(x, y, z, MSLOT_UNK_7);
            gBoss = obj;
            break;
        case ACTOR_UNK_27:
            obj = Mnem_Create(x, y, z, MSLOT_UNK_8);
            gBoss = obj;
            break;
        case ACTOR_HARPY:
            obj = Harpy_Create(x, y, z);
            break;
        case ACTOR_BAKER:
            obj = Baker_Create(x, y, z);
            break;
        case ACTOR_ZEUS:
            obj = Zeus_Create(x, y, z);
            break;
        case ACTOR_FARMER:
            obj = Farmer_Create(x, y, z);
            break;
        case ACTOR_TAILOR:
            obj = Tailor_Create(x, y, z);
            break;
        case ACTOR_BIRD:
            obj = Bird_Create(x, y, z);
            break;
        case ACTOR_FROG:
            obj = Frog_Create(x, y, z);
            break;
        default:
            obj = NULL;
            break;
    }
    return obj;
}

/* Sets an actor's parameters (chunk 0x33): each one from the template if it is set (> 0), else
 * the actor type's default. ACTOR_FROG and ACTOR_BIRD copy all eleven parameters. */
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
        case ACTOR_THIEF:
            p2C = 100, health = 200, p34 = 0, p38 = 50, p40 = 300, p44 = 0, p54 = 300;
            break;
        case ACTOR_UNK_2:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 130, p54 = 300;
            break;
        case ACTOR_UNK_32:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 100, p54 = 300;
            break;
        case ACTOR_UNK_33:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 120, p54 = 300;
            break;
        case ACTOR_UNK_34:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 140, p54 = 300;
            break;
        case ACTOR_UNK_50:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 110, p54 = 300;
            break;
        case ACTOR_UNK_28:
        case ACTOR_UNK_29:
        case ACTOR_UNK_30:
        case ACTOR_UNK_42:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 100, p54 = 300;
            break;
        case ACTOR_UNK_19:
        case ACTOR_UNK_43:
        case ACTOR_MORRIGAN:
        case ACTOR_UNK_45:
        case ACTOR_UNK_52:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 120, p54 = 300;
            break;
        case ACTOR_UNK_51:
            p2C = 200, health = 300, p34 = 0, p38 = 100, p40 = 300, p44 = 150, p54 = 300;
            break;
        case ACTOR_UNK_7:
            p2C = 300, health = 500, p34 = 0, p38 = 150, p40 = 300, p44 = 135, p54 = 300;
            break;
        case ACTOR_SKELETON:
        case ACTOR_UNK_39:
            p2C = 250, health = 600, p34 = 0, p38 = 200, p40 = 300, p44 = 150, p54 = 300;
            break;
        case ACTOR_GIGANTUS:
            p2C = 1000, health = 2000, p34 = 0, p38 = 300, p40 = 50, p44 = 0, p54 = 300;
            break;
        case ACTOR_UNK_3:
            p2C = 200, health = 100, p34 = 0, p38 = 100, p40 = 300, p44 = 0, p54 = 1;
            break;
        case ACTOR_UNK_17:
            p2C = 200, health = 300, p34 = 0, p38 = 200, p40 = 300, p44 = 0, p54 = 1;
            break;
        case ACTOR_UNK_46:
            p2C = 200, health = 200, p34 = 0, p38 = 150, p40 = 300, p44 = 0, p54 = 1;
            break;
        case ACTOR_SATYR:
            p2C = 200, health = 200, p34 = 0, p38 = 50, p40 = 1, p44 = 1, p54 = 300;
            break;
        case ACTOR_COLLAPSING_HUT:
            p2C = 0, health = 0, p34 = 0, p38 = 0, p40 = 0, p44 = 0, p54 = 0;
            break;
        case ACTOR_BRAXIS:
            p2C = 0, health = 1000, p34 = 0, p38 = 0, p40 = 0, p44 = 0, p54 = 0;
            break;
        case ACTOR_FROG:
        case ACTOR_BIRD:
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
        if (type == ACTOR_UNK_19 || type == ACTOR_UNK_43 || type == ACTOR_UNK_52 || type == ACTOR_MORRIGAN || type == ACTOR_UNK_45 ||
            type == ACTOR_UNK_51 || type == ACTOR_UNK_28 || type == ACTOR_UNK_29 || type == ACTOR_UNK_30 || type == ACTOR_UNK_42) {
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
