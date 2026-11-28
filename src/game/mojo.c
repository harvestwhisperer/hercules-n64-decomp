#include "common.h"
#include "src/game/ares.h"
#include "src/game/audio.h"
#include "src/game/braxis.h"
#include "src/game/cyclops.h"
#include "src/game/harpy.h"
#include "src/game/level.h"
#include "src/game/main.h"
#include "src/game/minotaur.h"
#include "src/game/mnem.h"
#include "src/game/mojo.h"
#include "src/game/npc.h"
#include "src/game/object.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/thief.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/model.h"
#include "src/game/tu_54760.h"
#include "src/game/tu_56610.h"
#include "src/game/tu_66480.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/witch.h"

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

extern s32 D_800B5CF0;       /* the next object created is stored through gMojoObjectSlot */
extern s32 D_800B5CF4;       /* model slot of the next object (ModelActor_Create), -1 = none */
extern s32 D_800B5CF8;
extern s32 D_800B5CFC;
extern s32 D_800B5D00;
extern s32 D_8014FFD0;       /* mode passed to func_8001B068 for the template's model */
extern Object **gMojoObjectSlot;  /* where the next object created is stored */
extern s32 gActorTypeLoaded[0x35]; /* actor types whose resources are loaded */

extern s32 D_800BCC8C;          /* entries in D_800BDCF0 */
extern s32 D_800BCCAC;          /* shared ska slots 0xB9/0xBF loaded */
extern s32 D_800BCCB4;          /* ska slots 0x117..0x123 loaded */
extern char gChestDialogNames[][0x18]; /* dialog names, by object unk_48 */
extern s32 D_800BD2D8;
extern s32 D_800BD2EC;          /* ska slots 0xDD..0xE0 loaded */
extern s32 D_800BD364;          /* ska slots 0x2C..0x2E loaded */
extern s32 gWarpInCount;          /* entries in gWarpInPoints */
extern Object *gWarpInPoints[20];  /* warp-in points */
extern s32 D_800BDB30;          /* default draw range */
extern Object *D_800BDCF0[];
extern s32 D_800BDD58;
extern Object *gGenObjCameras[10];  /* GENOBJ cameras */
extern s32 gGenObjCameraCount;          /* entries in gGenObjCameras */
extern Object *gShadowObjects[50];  /* objects with a shadow */
extern s32 D_8015075C;
extern Object *D_80151804;
extern Object *D_8015182C;
extern Object *D_80151840;
extern Object *D_80151844;
extern Object *D_80151848;
extern Object *D_8015184C;
extern Object *D_80151850;
extern Object *D_80151854;
extern Object *D_80151864;
extern s32 D_80151870;
extern s32 D_80151874;
extern Object *D_80151E54;
extern Object *D_80151E64;
extern Object *D_80151E74;
extern Object *D_80151E78;
extern Object *D_80151EA4;
extern Object *D_80151EE0;
extern Object *D_80151F38;
extern s32 D_8017A858;

/* Sets the template's draw class (chunk 0x04, also property 3): update (draw) function, render
 * state, priority. Render-state modes: 0 opaque, 1 translucent, 2 cut-out, 4 cloud. */
void Mojo_SetDrawClass(Object *tmpl, s32 kind) {
    tmpl->priority = 2;
    tmpl->unk_18 = 0xFF;
    tmpl->unk_C0 = 1;
    D_8014FFD0 = 0;
    tmpl->unk_34 = 0;
    tmpl->unk_38 = 0;
    tmpl->unk_3C = 0;
    tmpl->unk_40 = 0;
    tmpl->unk_58 = D_800BDB30;
    switch (kind) {
        case 0: /* opaque model */
            tmpl->update = (void *)func_80014044;
            tmpl->unk_14 = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
            tmpl->priority = 2;
            tmpl->unk_18 = 0xFF;
            break;
        case 1: /* not drawn */
            tmpl->update = Obj_NoOp;
            tmpl->priority = -1;
            break;
        case 3: /* translucent, pulsing grey */
            tmpl->unk_14 = RenderState_Pack(0, 1, 1, 3, gFogEnabled, 0, 2, 0);
            tmpl->update = (void *)func_800143B4;
            tmpl->priority = 7;
            tmpl->unk_18 = 0x20;
            break;
        case 2: /* translucent */
            tmpl->unk_14 = RenderState_Pack(0, 1, 1, 3, gFogEnabled, 0, 1, 0);
            tmpl->priority = 7;
            tmpl->update = (void *)func_80014044;
            tmpl->unk_C8 = -1;
            break;
        case 7: /* cut-out (names with ')') */
            tmpl->unk_14 = RenderState_Pack(0, 1, 2, 2, gFogEnabled, 0, 1, 0);
            break;
        case 11: /* cloud, drawn with a 32x32 tile */
            D_8014FFD0 = 2;
            tmpl->unk_14 = RenderState_Pack(0, 1, 4, 6, 0, 0, 1, 0);
            tmpl->update = (void *)func_80014044;
            tmpl->priority = 7;
            tmpl->update = (void *)func_80015450;
            tmpl->unk_18 = 0xFF;
            tmpl->unk_58 = D_800BDB30;
            break;
        case 4:
        case 5:
        case 6:
        case 12:
            /* scrolling texture (func_80015190: t scrolls by unk_38, negative = every n frames) */
            D_8014FFD0 = 2;
            tmpl->unk_14 = RenderState_Pack(0, 1, 4, 6, 0, 0, 2, 0);
            tmpl->unk_18 = 0x80;
            switch (kind) {
                case 6:
                    tmpl->unk_38 = -2;
                    tmpl->unk_34 = 0;
                    tmpl->priority = 5;
                    break;
                case 4:
                    tmpl->unk_38 = 4;
                    tmpl->unk_34 = 0;
                    tmpl->priority = 6;
                    break;
                case 5:
                    tmpl->unk_38 = 1;
                    tmpl->unk_34 = 0;
                    tmpl->priority = 5;
                    break;
                case 12:
                    tmpl->unk_38 = -2;
                    tmpl->unk_34 = 0;
                    tmpl->priority = 2;
                    tmpl->unk_14 = RenderState_Pack(0, 1, 0, 6, 0, 0, 1, 0);
                    tmpl->unk_18 = 0xFF;
                    break;
            }
            tmpl->update = (void *)func_80015190;
            tmpl->unk_3C = 0;
            tmpl->unk_40 = 0;
            tmpl->unk_C0 = -1;
            tmpl->unk_58 = D_800BDB30;
            break;
    }
}

/* Copies the template into a new object, or resets the template when `tmpl` is NULL. */
void Obj_CopyProps(Object *obj, Object *tmpl) {
    if (tmpl != NULL) {
        obj->unk_FC[0] = tmpl->unk_FC[0];
        obj->unk_FC[1] = tmpl->unk_FC[1];
        obj->unk_FC[2] = tmpl->unk_FC[2];
        obj->type = tmpl->type;
        obj->unk_AC = tmpl->unk_AC;
        obj->unk_2C = tmpl->unk_2C;
        obj->unk_30 = tmpl->unk_30;
        obj->unk_34 = tmpl->unk_34;
        obj->unk_38 = tmpl->unk_38;
        obj->unk_3C = tmpl->unk_3C;
        obj->unk_40 = tmpl->unk_40;
        obj->unk_44 = tmpl->unk_44;
        obj->unk_48 = tmpl->unk_48;
        obj->unk_4C = tmpl->unk_4C;
        obj->unk_50 = tmpl->unk_50;
        obj->unk_54 = tmpl->unk_54;
        obj->unk_58 = tmpl->unk_58;
        obj->unk_5C = tmpl->unk_5C;
        obj->unk_60 = tmpl->unk_60;
        obj->unk_64 = tmpl->unk_64;
        obj->unk_68 = tmpl->unk_68;
        obj->unk_6C = tmpl->unk_6C;
        obj->unk_84 = tmpl->unk_84;
        obj->unk_88 = tmpl->unk_88;
        obj->unk_8C = tmpl->unk_8C;
        obj->unk_94 = tmpl->unk_94;
        obj->unk_170 = tmpl->unk_170;
        obj->update = tmpl->update;
        obj->unk_14 = tmpl->unk_14;
        obj->priority = tmpl->priority;
        obj->unk_18 = tmpl->unk_18;
        obj->unk_28 = tmpl->unk_28;
        obj->unk_B4 = obj->unk_B8 = tmpl->unk_B4;
        obj->unk_C0 = tmpl->unk_C0;
        obj->unk_12C = tmpl->unk_12C;
        obj->unk_128 = tmpl->unk_128;
        obj->unk_130 = tmpl->unk_130;
        obj->unk_C8 = tmpl->unk_C8;
        obj->unk_D8 = tmpl->unk_D8;
        obj->unk_190 = tmpl->unk_190;
        obj->unk_138 = tmpl->unk_138;
    } else {
        obj->unk_18 = 0xFF;
        obj->priority = 2;
        obj->type = 0;
        obj->unk_8 = 0;
        obj->unk_4 = 0;
        obj->unk_C = 0;
        obj->unk_E4 = 0;
        obj->unk_E8 = 0;
        obj->unk_EC = 0;
        obj->unk_10 = 0;
        obj->unk_14 = 0;
        obj->unk_1C = 0;
        obj->unk_20 = 0;
        obj->unk_AC = NULL;
        obj->unk_28 = 0;
        obj->unk_FC[0] = obj->unk_FC[1] = obj->unk_FC[2] = 0.0f;
        obj->pos[0] = 0.0f;
        obj->pos[1] = 0.0f;
        obj->pos[2] = 0.0f;
        obj->scale[0] = 0.0f;
        obj->scale[1] = 0.0f;
        obj->scale[2] = 0.0f;
        obj->unk_160[0] = 0.0f;
        obj->unk_160[1] = 0.0f;
        obj->unk_160[2] = 0.0f;
        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
        obj->accel[0] = obj->accel[1] = obj->accel[2] = 0.0f;
        obj->unk_2C = 0;
        obj->unk_170 = obj->update = Obj_NoOp;
        obj->unk_B4 = obj->unk_B8 = 100;
        obj->unk_30 = 0;
        obj->unk_34 = 0;
        obj->unk_38 = 0;
        obj->unk_3C = 0;
        obj->unk_40 = 0;
        obj->unk_44 = 0;
        obj->unk_48 = 0;
        obj->unk_4C.w = 0;
        obj->unk_50 = 0;
        obj->unk_54 = 0;
        obj->unk_58 = 0;
        obj->unk_5C = 0;
        obj->unk_60 = 0;
        obj->unk_64 = 0;
        obj->unk_68 = 0;
        obj->unk_6C = 0;
        obj->unk_84 = 0;
        obj->unk_88 = 0;
        obj->unk_8C = 0;
        obj->unk_94 = 0;
        obj->unk_C0 = 0;
        obj->unk_C8 = 0;
        obj->unk_128 = 0.0f;
        obj->unk_12C = 0.0f;
        obj->unk_D8 = -1;
        obj->unk_190 = 0;
        obj->unk_130 = 125.0f;
    }
}

/* Applies a property (chunk 0x03: key, value) to the template. Key 4 is the object kind; keys
 * 11..21 are the parameters unk_2C..unk_54 (a value of 0 keeps the current one). */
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
                    tmpl->unk_B4 = tmpl->unk_B8 = 200;
                    tmpl->unk_2C = 500;
                    tmpl->unk_C0 = 1;
                    break;
                case 0x62: /* VINECLIM */
                    tmpl->type = 0x22;
                    tmpl->unk_B4 = tmpl->unk_B8 = 100;
                    tmpl->unk_50 = 0;
                    tmpl->unk_4C.w = 0;
                    tmpl->unk_AC = NULL;
                    tmpl->unk_C0 = 1;
                    break;
                case 0x61: /* CRATE, OLBLOCK, OLSTATUE */
                    PushBlock_Init(tmpl);
                    break;
                case 0x5F: /* FADUMMY */
                    func_80059EBC(tmpl);
                    tmpl->unk_60 = -5;
                    tmpl->unk_68 = 70;
                    tmpl->unk_6C = value;
                    break;
                case 0x5E:
                case 0x60: /* FADUMMY */
                    func_80059EBC(tmpl);
                    tmpl->unk_6C = value;
                    break;
                case 0x5D: /* FOTENT*: spawns the actor type in unk_50 */
                    tmpl->unk_170 = Spawner_Update;
                    tmpl->unk_C0 = 1;
                    tmpl->type = 0x40;
                    break;
                case 0x5B:
                case 0x5C: /* CRCKWAL* */
                    tmpl->type = 0x40;
                    tmpl->unk_C0 = 1;
                    break;
                case 0x5A: /* GOSPDSTL, GRSTATUE, OLKEY1, ...: object named for the story scripts */
                    D_800B5CF0 = 1;
                    switch (D_800BCC58) {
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
                    tmpl->unk_170 = tmpl->update = Obj_NoOp;
                    break;
                case 0x56:
                    tmpl->unk_170 = func_8000D170;
                    break;
                case 0x55:
                    if (D_800BCC58 == 0xB) {
                        D_800B5CF0 = 1;
                    }
                    break;
                case 0x54: /* WARP: warp-in point */
                    tmpl->type = 0x4B;
                    tmpl->update = Obj_NoOp;
                    tmpl->unk_C0 = 0;
                    break;
                case 0x53: /* WARP */
                    tmpl->type = 0x4C;
                    tmpl->unk_170 = Warp_Update;
                    tmpl->update = Obj_NoOp;
                    tmpl->unk_C0 = 0;
                    tmpl->unk_7C = 0;
                    tmpl->unk_80 = 0;
                    tmpl->unk_84 = 5;
                    break;
                case 0x52: /* CHEST */
                    D_800B5CF4 = 0x3A;
                    tmpl->type = 0x39;
                    tmpl->unk_170 = Chest_Update;
                    tmpl->update = ModelActor_Draw;
                    break;
                case 0x51: /* FIRE */
                    tmpl->type = 0;
                    tmpl->unk_170 = (void *)func_8007D2B8;
                    break;
                case 0x50: /* LBBLADE*, LBSLAB*, LBSPIK* */
                    tmpl->unk_170 = MovingTrap_Update;
                    break;
                case 0x4F: /* CHEST */
                    D_800B5CF4 = 0x3B;
                    tmpl->type = 0x39;
                    tmpl->unk_170 = Chest_Update;
                    tmpl->update = ModelActor_Draw;
                    break;
                case 0x4E:
                    tmpl->unk_170 = (void *)ParticleGen_Create;
                    tmpl->type = 0;
                    tmpl->unk_5C = 0x4E;
                    break;
                case 0x4D:
                    tmpl->unk_170 = (void *)ParticleGen_Create;
                    tmpl->type = 0;
                    tmpl->unk_5C = 0x4D;
                    break;
                case 0x4C:
                    tmpl->unk_170 = (void *)ParticleGen_Create;
                    tmpl->type = 0;
                    tmpl->unk_5C = 0x4C;
                    break;
                case 0x4B: /* MIST */
                    tmpl->unk_170 = (void *)ParticleGen_Create;
                    tmpl->type = 0;
                    tmpl->unk_5C = 0x4B;
                    break;
                case 0x4A: /* MNTARGT* */
                    tmpl->type = 0x1C;
                    tmpl->unk_170 = MnemTarget_Update;
                    tmpl->update = (void *)func_80012E64;
                    tmpl->unk_7C = 0x95;
                    tmpl->unk_B4 = 0x95;
                    tmpl->unk_B8 = 0x95;
                    tmpl->unk_12C = 0.0f;
                    tmpl->unk_30 = 0;
                    break;
                case 0x49: /* MNSPOUT* */
                    tmpl->type = 0x1D;
                    tmpl->unk_170 = MnemSpout_Update;
                    tmpl->update = (void *)func_80012E64;
                    tmpl->unk_7C = 0x95;
                    tmpl->unk_B4 = 0x95;
                    tmpl->unk_B8 = 0x95;
                    tmpl->unk_12C = 0.0f;
                    tmpl->unk_30 = 0;
                    break;
                case 0x48: /* MNDOOR* */
                    tmpl->type = 0x59;
                    tmpl->unk_170 = MnemDoor_Update;
                    tmpl->update = (void *)func_80012E64;
                    tmpl->unk_30 = 0;
                    sfx = SoundEmitter_Create(0x1D, 2, 5000);
                    tmpl->unk_190 = (s32)sfx;
                    sfx->unk_90 = 0;
                    break;
                case 0x47: /* MNGWATR* */
                    tmpl->type = 0x5A;
                    tmpl->unk_170 = MnemWater_Update;
                    tmpl->update = (void *)func_80012E64;
                    tmpl->unk_30 = 0;
                    tmpl->unk_34 = 0;
                    break;
                case 0x45:
                    tmpl->type = 0x3C;
                    break;
                case 0x44: /* removed while D_8015075C is set */
                    if (D_8015075C != 0) {
                        tmpl->type = 0;
                    }
                    break;
                case 0x43: /* removed until D_8015075C is set */
                    if (D_8015075C == 0) {
                        tmpl->type = 0;
                    }
                    break;
                case 0x42: /* BUTTNOUT, RDLEVRUP */
                    tmpl->unk_170 = (void *)func_8003D4CC;
                    break;
                case 0x41: /* sound emitter once D_8015075C is set */
                    if (D_8015075C == 0) {
                        tmpl->type = 0;
                        break;
                    }
                    /* fallthrough */
                case 0x46: /* SOUND: sound emitter */
                    tmpl->unk_170 = (void *)SoundEmitter_Create;
                    tmpl->type = 0;
                    tmpl->unk_C0 = 1;
                    break;
                default:
                    fatal_error("Undefined type in mojo!\n");
                    break;
            }
            break;
        case 11:
            if (value != 0) {
                tmpl->unk_2C = value;
            }
            break;
        case 12:
            if (value != 0) {
                tmpl->unk_30 = value;
            }
            if (tmpl->type == 0x20) {
                switch (tmpl->unk_30) {
                    case 1:
                        tmpl->unk_128 = 200.0f;
                        tmpl->unk_12C = 300.0f;
                        break;
                    case 2:
                        tmpl->unk_128 = 300.0f;
                        tmpl->unk_12C = 350.0f;
                        break;
                    case 3:
                        tmpl->unk_128 = 120.0f;
                        tmpl->unk_12C = 300.0f;
                        break;
                    case 4:
                        tmpl->unk_128 = 120.0f;
                        tmpl->unk_12C = 300.0f;
                        break;
                    case 5:
                        tmpl->unk_128 = 120.0f;
                        tmpl->unk_12C = 500.0f;
                        break;
                    case 0:
                    case 6:
                    case 7:
                        tmpl->unk_128 = 150.0f;
                        tmpl->unk_12C = 300.0f;
                        break;
                }
            }
            break;
        case 13:
            if (value != 0) {
                tmpl->unk_34 = value;
            }
            break;
        case 14:
            if (value != 0) {
                tmpl->unk_38 = value;
            }
            break;
        case 15:
            if (value != 0) {
                tmpl->unk_3C = value;
            }
            break;
        case 16:
            if (value != 0) {
                tmpl->unk_40 = value;
            }
            break;
        case 17:
            if (value != 0) {
                tmpl->unk_44 = value;
            }
            break;
        case 18:
            if (value != 0) {
                tmpl->unk_48 = value;
            }
            break;
        case 19:
            if (value != 0) {
                tmpl->unk_4C.w = value;
            }
            break;
        case 20:
            if (value != 0) {
                tmpl->unk_50 = value;
            }
            break;
        case 21:
            if (value != 0) {
                tmpl->unk_54 = value;
            }
            break;
        case 6:
            switch (value) {
                case 0:
                    tmpl->unk_84 = 0x53;
                    tmpl->unk_94 = 5;
                    break;
                case 1:
                    tmpl->unk_84 = 0x54;
                    break;
                case 2:
                    tmpl->unk_84 = 0x57;
                    break;
                case 3:
                    tmpl->unk_84 = 0x55;
                    break;
                case 4:
                    tmpl->unk_84 = 0x56;
                    break;
                case 15:
                    tmpl->unk_84 = 0x59;
                    break;
                case 16:
                    tmpl->unk_84 = 0x5A;
                    break;
                case 17:
                    tmpl->unk_84 = 0x5B;
                    break;
                case 18:
                    tmpl->unk_84 = 0x5C;
                    break;
                case 5:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x12;
                    break;
                case 6:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x13;
                    break;
                case 7:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x14;
                    break;
                case 8:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x15;
                    break;
                case 9:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x16;
                    break;
                case 10:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x17;
                    break;
                case 11:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x18;
                    break;
                case 12:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x19;
                    break;
                case 13:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x1A;
                    break;
                case 14:
                    tmpl->unk_84 = 0x58;
                    tmpl->unk_94 = 0x1B;
                    break;
                case 19:
                    tmpl->unk_84 = 0x53;
                    tmpl->unk_94 = 10;
                    break;
                case 20:
                    tmpl->unk_84 = 0x53;
                    tmpl->unk_94 = 0x14;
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
    func_8000C058();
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
                tmpl.update = (void *)func_80014044;
                tmpl.unk_58 = D_800BDB30;
                tmpl.unk_14 = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
                tmpl.type = 0x48;
                tmpl.unk_C0 = 1;
                break;
            case 0x12:
                /* position: one more copy of the template (or a sector point list) */
                if (flags & 4) {
                    Sector_Translate(gSectorMax, chunk->u.vec[0], chunk->u.vec[2]);
                    gSectorMax++;
                } else if (flags & 1) {
                    tmpl.unk_FC[0] = chunk->u.vec[0];
                    tmpl.unk_FC[1] = chunk->u.vec[1];
                    tmpl.unk_FC[2] = chunk->u.vec[2];
                    obj = func_80026748(slot);
                    Obj_CopyProps(obj, &tmpl);
                    obj->unk_170 = obj->update = Obj_NoOp;
                } else if (tmpl.type != 0) {
                    func_8000C0A0(slot, chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2]);
                    tmpl.unk_FC[0] = chunk->u.vec[0];
                    tmpl.unk_FC[1] = chunk->u.vec[1];
                    tmpl.unk_FC[2] = chunk->u.vec[2];
                    tmpl.unk_138 = chunk->u.vec[1];
                    obj = func_80026748(slot);
                    Obj_CopyProps(obj, &tmpl);
                    if (obj->unk_170 == Spawner_Update) {
                        actor_type_load(obj->unk_50);
                        if (obj->unk_40 != 0) {
                            obj->unk_B4 = obj->unk_B8 = obj->unk_40;
                        }
                        if (!loadedSlot3F) {
                            loadedSlot3F = TRUE;
                            func_8003F874(0);
                            Resource_LoadModel(0x3F, RES(0x813, 0x7F3));
                            func_8003F874(1);
                            Resource_LoadSka(12, RES(0x812, 0x7F2), 0);
                            Resource_LoadSka(13, RES(0x80F, 0x7EF), 0);
                            Resource_LoadSka(14, RES(0x810, 0x7F0), 0);
                            Resource_LoadSka(15, RES(0x811, 0x7F1), 0);
                        }
                    }
                }
                if ((flags & 9) == 9) {
                    obj->unk_8C = -998;
                }
                if (tmpl.unk_170 == (void *)func_8007D2B8) {
                    if (tmpl.unk_38 != 0) {
                        obj = func_8007D2B8(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2], tmpl.unk_2C,
                                            tmpl.unk_30, tmpl.unk_34, tmpl.unk_38, tmpl.unk_3C);
                    } else {
                        obj = NULL;
                        func_8007D2B8(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2], tmpl.unk_2C, tmpl.unk_30,
                                      tmpl.unk_34, tmpl.unk_38, tmpl.unk_3C);
                    }
                }
                if (tmpl.unk_170 == MovingTrap_Update) {
                    obj->unk_80 = -1;
                    Obj_UpdateSector(obj, obj->unk_FC[0], obj->unk_FC[2]);
                    sfx = SoundEmitter_Create(0x1D, 2, 2000);
                    obj->unk_190 = (s32)sfx;
                    sfx->unk_90 = 0;
                }
                if (tmpl.unk_170 == (void *)func_8003D4CC) {
                    obj->unk_170 = Obj_NoOp;
                    D_800BDCF0[D_800BCC8C++] = obj;
                    func_8001B018(0x66, RES(0x6CE, 0x6AF), 0, 0);
                    func_8001B018(0x67, RES(0x1E0, 0x1E2), 0, 0);
                }
                if (flags & 2) {
                    obj->unk_8C = -999;
                }
                if (D_800B5CF0 != 0) {
                    D_800B5CF0 = 0;
                    if (D_800BCC58 == 0xB) {
                        gMojoObjectSlot = SLOT(D_801517D8) + obj->unk_38;
                    }
                    *gMojoObjectSlot = obj;
                }
                flags = 0;
                break;
            case 0x20:
                /* start of the interactive objects */
                Obj_CopyProps(&tmpl, NULL);
                inObjects = TRUE;
                tmpl.update = (void *)func_80014044;
                tmpl.unk_58 = D_800BDB30;
                tmpl.unk_14 = RenderState_Pack(0, 1, 0, 3, gFogEnabled, 0, 1, 0);
                tmpl.type = 3;
                tmpl.unk_C0 = 1;
                break;
            case 0x24:
                /* position: create an object of the template's kind */
                tmpl.unk_FC[0] = chunk->u.vec[0];
                tmpl.unk_FC[1] = chunk->u.vec[1];
                tmpl.unk_FC[2] = chunk->u.vec[2];
                tmpl.unk_138 = chunk->u.vec[1];
                if (tmpl.type == 0x4B) {
                    obj = func_800267EC();
                    gWarpInPoints[gWarpInCount++] = obj;
                    if (gWarpInCount > 20) {
                        fatal_error("Too many warpin points.  Max %d.\n", 20);
                    }
                    obj->unk_FC[0] = chunk->u.vec[0];
                    obj->unk_FC[1] = chunk->u.vec[1];
                    obj->unk_FC[2] = chunk->u.vec[2];
                } else if (tmpl.type == 0x4C) {
                    obj = func_800267EC();
                    obj->unk_FC[0] = chunk->u.vec[0];
                    obj->unk_FC[1] = chunk->u.vec[1];
                    obj->unk_FC[2] = chunk->u.vec[2];
                    if (tmpl.unk_50 == 0x63) {
                        D_80151F20 = (s32)obj;
                    } else if (tmpl.unk_50 == 0x62) {
                        D_80151E74 = obj;
                    } else if (tmpl.unk_50 == 0x61) {
                        D_80151840 = obj;
                    } else if (tmpl.unk_50 == 0x60) {
                        D_80151844 = obj;
                    } else if (tmpl.unk_50 == 0x5F) {
                        D_80151848 = obj;
                    } else if (tmpl.unk_50 == 0x5E) {
                        D_8015184C = obj;
                    } else if (tmpl.unk_50 == 0x5D) {
                        D_80151850 = obj;
                    } else if (tmpl.unk_50 == 0x5C) {
                        D_80151854 = obj;
                    } else if (tmpl.unk_34 != 0) {
                        func_8007CFC8(obj->unk_FC);
                    }
                } else if (tmpl.type == 0x3C) {
                    obj = func_8005C028(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2]);
                } else if (D_800B5CF4 >= 0) {
                    obj = ModelActor_Create(D_800B5CF4, 0, 0, 0);
                    D_800B5CF4 = -1;
                } else if (tmpl.type != 0) {
                    obj = func_80026748(slot);
                }
                if (tmpl.type != 0) {
                    Obj_CopyProps(obj, &tmpl);
                }
                if (tmpl.unk_170 == (void *)func_8007D2B8) {
                    if (tmpl.unk_38 != 0) {
                        obj = func_8007D2B8(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2], tmpl.unk_2C,
                                            tmpl.unk_30, tmpl.unk_34, tmpl.unk_38, tmpl.unk_3C);
                    } else {
                        obj = NULL;
                        func_8007D2B8(chunk->u.vec[0], chunk->u.vec[1], chunk->u.vec[2], tmpl.unk_2C, tmpl.unk_30,
                                      tmpl.unk_34, tmpl.unk_38, tmpl.unk_3C);
                    }
                }
                if (tmpl.unk_170 == (void *)SoundEmitter_Create) {
                    obj = SoundEmitter_Create(tmpl.unk_34, tmpl.unk_44, tmpl.unk_38);
                    obj->unk_FC[0] = chunk->u.vec[0];
                    obj->unk_FC[1] = chunk->u.vec[1];
                    obj->unk_FC[2] = chunk->u.vec[2];
                    obj->unk_2C = tmpl.unk_2C;
                    obj->unk_30 = tmpl.unk_30;
                    obj->unk_34 = tmpl.unk_34;
                    obj->unk_38 = tmpl.unk_38;
                    obj->unk_5C = tmpl.unk_3C;
                    obj->unk_60 = tmpl.unk_40;
                    extra = 0;
                    if (obj->unk_5C != 0 || obj->unk_60 != 0) {
                        r = guRandom();
                        extra = r % obj->unk_60 + (guRandom() % obj->unk_60 + obj->unk_60 * 2 + 1);
                    }
                    if (obj->unk_30 == 0) {
                        obj->unk_8C = 0;
                    } else if (tmpl.unk_48 != 0) {
                        obj->unk_8C = tmpl.unk_48 * 100;
                    } else {
                        obj->unk_8C = (obj->unk_30 + extra) * 100;
                    }
                }
                if (tmpl.unk_170 == (void *)ParticleGen_Create) {
                    spawnPos[0] = chunk->u.vec[0];
                    spawnPos[1] = chunk->u.vec[1];
                    spawnPos[2] = chunk->u.vec[2];
                }
                if (tmpl.unk_170 == MovingTrap_Update) {
                    obj->unk_80 = -1;
                    Obj_UpdateSector(obj, obj->unk_FC[0], obj->unk_FC[2]);
                    sfx = SoundEmitter_Create(0x1D, 2, 2000);
                    obj->unk_190 = (s32)sfx;
                    sfx->unk_90 = 0;
                }
                if (tmpl.unk_170 == (void *)func_8003D4CC) {
                    obj->unk_170 = Obj_NoOp;
                    D_800BDCF0[D_800BCC8C++] = obj;
                    func_8001B018(0x66, RES(0x6CE, 0x6AF), 0, 0);
                    func_8001B018(0x67, RES(0x1E0, 0x1E2), 0, 0);
                }
                if (tmpl.type == 0x1E) {
                    if (obj->unk_6C == 0x5E) {
                        D_80151874++;
                    } else if (obj->unk_6C == 0x5F) {
                        D_80151870++;
                        DazeFx_Spawn(obj);
                    }
                }
                if (tmpl.unk_170 == Spawner_Update) {
                    actor_type_load(obj->unk_50);
                    if (obj->unk_40 != 0) {
                        obj->unk_B4 = obj->unk_B8 = obj->unk_40;
                    }
                    if (!loadedSlot3F) {
                        loadedSlot3F = TRUE;
                        func_8003F874(0);
                        Resource_LoadModel(0x3F, RES(0x813, 0x7F3));
                        func_8003F874(1);
                        Resource_LoadSka(12, RES(0x812, 0x7F2), 0);
                        Resource_LoadSka(13, RES(0x80F, 0x7EF), 0);
                        Resource_LoadSka(14, RES(0x810, 0x7F0), 0);
                        Resource_LoadSka(15, RES(0x811, 0x7F1), 0);
                    }
                } else if (tmpl.type == 0x40) {
                    obj->unk_B4 = obj->unk_B8 = obj->unk_40;
                    if (obj->unk_44 == 1) {
                        if (!loadedSlot3C) {
                            loadedSlot3C = TRUE;
                            func_8003F874(0);
                            Resource_LoadModel(0x3C, RES(0x6EA, 0x6CB));
                            func_8003F874(1);
                            Resource_LoadSka(9, RES(0x6EB, 0x6CC), 0);
                        }
                    } else if (obj->unk_44 == 2 && !loadedSlot3D) {
                        loadedSlot3D = TRUE;
                        func_8003F874(0);
                        Resource_LoadModel(0x3D, RES(0x6EC, 0x6CD));
                        func_8003F874(1);
                        Resource_LoadSka(10, RES(0x6ED, 0x6CE), 0);
                    }
                }
                if (tmpl.type == 0x39) {
                    Trigger_Add(obj, 7, 1, obj->unk_54 + 100, 0, gChestDialogNames[obj->unk_48], NULL);
                }
                if (tmpl.type == 0x3F) {
                    if (gGenObjCameraCount >= 10) {
                        fatal_error("Too many GENOBJ cameras:%d\n", gGenObjCameraCount + 1);
                    }
                    gGenObjCameras[gGenObjCameraCount++] = obj;
                }
                if (flags & 2) {
                    obj->unk_8C = -999;
                }
                flags = 0;
                if (D_800B5CF0 != 0) {
                    /* named objects of the story scripts, by area and parameter 1 */
                    switch (D_800BCC58) {
                        case 5:
                            if (obj->unk_30 == 1) {
                                gMojoObjectSlot = SLOT(D_80151E58);
                            }
                            break;
                        case 2:
                            switch (obj->unk_30) {
                                case 0: gMojoObjectSlot = SLOT(D_801517F4); break;
                                case 1: gMojoObjectSlot = SLOT(D_80151EEC); break;
                                case 2: gMojoObjectSlot = SLOT(D_80151EF4); break;
                                case 3: gMojoObjectSlot = SLOT(D_801517F8); break;
                                case 4: gMojoObjectSlot = SLOT(D_80151EDC); break;
                            }
                            break;
                        case 0x1A:
                            switch (obj->unk_30) {
                                case 5: gMojoObjectSlot = SLOT(D_801517CC); break;
                                case 6: gMojoObjectSlot = SLOT(D_801517D0); break;
                            }
                            break;
                        case 1:
                            switch (obj->unk_30) {
                                case 0: gMojoObjectSlot = SLOT(D_801517EC); break;
                                case 1: gMojoObjectSlot = SLOT(D_80151EAC); break;
                                case 2: gMojoObjectSlot = SLOT(D_80151F24); break;
                                case 3: gMojoObjectSlot = SLOT(D_80151858); break;
                                case 4: gMojoObjectSlot = SLOT(D_80151E5C); break;
                                case 5: gMojoObjectSlot = SLOT(D_801517F0); break;
                                case 6: gMojoObjectSlot = SLOT(D_80151EB0); break;
                                case 7: gMojoObjectSlot = SLOT(D_80151F28); break;
                                case 8: gMojoObjectSlot = SLOT(D_8015185C); break;
                                case 9: gMojoObjectSlot = SLOT(D_80151E60); break;
                            }
                            break;
                        case 0x17:
                            switch (obj->unk_30) {
                                case 0: gMojoObjectSlot = SLOT(D_80151ED0); break;
                                case 1: gMojoObjectSlot = SLOT(D_80151ED4); break;
                                case 2: gMojoObjectSlot = SLOT(D_80151ED8); break;
                                case 3: gMojoObjectSlot = SLOT(D_80151F18); break;
                                case 4: gMojoObjectSlot = SLOT(D_80151EA0); break;
                            }
                            break;
                        case 0x36:
                            switch (obj->unk_30) {
                                case 0: gMojoObjectSlot = SLOT(D_80151828); break;
                                case 1: gMojoObjectSlot = SLOT(D_80151830); break;
                                case 2: gMojoObjectSlot = SLOT(D_80151834); break;
                                case 3: gMojoObjectSlot = SLOT(D_80151838); break;
                                case 4: gMojoObjectSlot = SLOT(D_80151E7C); break;
                                case 5: gMojoObjectSlot = SLOT(D_80151E80); break;
                                case 6: gMojoObjectSlot = SLOT(D_80151E84); break;
                                case 7: gMojoObjectSlot = SLOT(D_80151E88); break;
                                case 8: gMojoObjectSlot = SLOT(D_80151EA8); break;
                                case 9: gMojoObjectSlot = SLOT(D_80151F1C); break;
                                case 10: gMojoObjectSlot = SLOT(D_80151E6C); break;
                                case 11: gMojoObjectSlot = SLOT(D_80151E8C); break;
                                case 12: gMojoObjectSlot = SLOT(D_80151E90); break;
                                case 13: gMojoObjectSlot = SLOT(D_80151E94); break;
                                case 14: gMojoObjectSlot = SLOT(D_80151E98); break;
                            }
                            break;
                        case 0x12:
                            switch (obj->unk_30) {
                                case 1: gMojoObjectSlot = SLOT(D_80151EF0); break;
                                case 2: gMojoObjectSlot = SLOT(D_80151EF8); break;
                                case 3: gMojoObjectSlot = SLOT(D_80151EFC); break;
                                case 5: gMojoObjectSlot = SLOT(D_80151F38); break;
                                case 6: gMojoObjectSlot = SLOT(D_80151E54); break;
                                case 7: gMojoObjectSlot = SLOT(D_80151EA4); break;
                                case 8: gMojoObjectSlot = SLOT(D_8015182C); break;
                                case 9: gMojoObjectSlot = SLOT(D_80151EE0); break;
                                case 10: gMojoObjectSlot = SLOT(D_80151864); break;
                                case 11: gMojoObjectSlot = SLOT(D_80151E64); break;
                                case 12: gMojoObjectSlot = SLOT(D_80151804); break;
                                case 13: gMojoObjectSlot = SLOT(D_80151E78); break;
                            }
                            break;
                        case 0x32:
                            switch (obj->unk_30) {
                                case 0: gMojoObjectSlot = SLOT(D_801517C8); break;
                                case 1: gMojoObjectSlot = SLOT(D_801517FC); break;
                                case 2: gMojoObjectSlot = SLOT(D_80151860); break;
                                case 3: gMojoObjectSlot = SLOT(D_8015183C); break;
                                case 4: gMojoObjectSlot = SLOT(D_80151F30); break;
                                case 5: gMojoObjectSlot = SLOT(D_80151EB4); break;
                            }
                            break;
                        case 0x2D:
                            gMojoObjectSlot = SLOT(D_80151F08) + slotIndex++;
                            break;
                        case 0xB:
                            gMojoObjectSlot = SLOT(D_801517D8) + obj->unk_38;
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
                D_800B5CF0 = 0;
                tmpl.unk_C0 = 1;
                break;
            case 0x02:
                /* rotation in degrees, x and y negated, to 16-bit angles */
                if (tmpl.unk_170 == (void *)ParticleGen_Create) {
                    spawnRot[0] = chunk->u.vec[0] * -0xFFFF / 360;
                    spawnRot[1] = chunk->u.vec[1] * -0xFFFF / 360;
                    spawnRot[2] = chunk->u.vec[2] * 0xFFFF / 360;
                    ParticleGen_Create(tmpl.unk_5C, (s32)spawnPos, (s32)spawnRot, tmpl.unk_2C, tmpl.unk_30,
                                  tmpl.unk_34, (Object *)tmpl.unk_38, (Object *)tmpl.unk_3C, tmpl.unk_40,
                                  tmpl.unk_44, tmpl.unk_48, (void *)tmpl.unk_4C.w, tmpl.unk_50);
                } else if (obj != NULL) {
                    obj->unk_4 = chunk->u.vec[0] * -0xFFFF / 360;
                    obj->unk_8 = chunk->u.vec[1] * -0xFFFF / 360;
                    obj->unk_C = chunk->u.vec[2] * 0xFFFF / 360;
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
                    tmpl.unk_C0 = 0;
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
                    slot = func_8001B068(0x86 + nextSlot++, chunk->u.object.resId, 0, 0, D_8014FFD0, tmpl.unk_C0);
                } else if (chunk->u.object.name[0] == '~') {
                    flags = 9;
                    slot = func_8001B068(0x86 + nextSlot++, chunk->u.object.resId, 0, 0, D_8014FFD0, tmpl.unk_C0);
                } else if (chunk->u.object.name[0] == '$') {
                    flags = 2;
                    slot = func_8001B068(0x86 + nextSlot++, chunk->u.object.resId, 0, 0, D_8014FFD0, tmpl.unk_C0);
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
                } else if (D_800B5CF4 == -1) {
                    slot = func_8001B068(0x86 + nextSlot++, chunk->u.object.resId, 0, 0, D_8014FFD0, tmpl.unk_C0);
                }
                break;
            case 0x51:
                /* the player */
                if (!noPlayerStart) {
                    obj = D_800BD2D0;
                }
                break;
            case 0x53:
                /* player start position */
                if (!noPlayerStart) {
                    obj->unk_FC[0] = chunk->u.vec[0];
                    obj->unk_FC[1] = chunk->u.vec[1];
                    obj->unk_138 = obj->unk_FC[1] - 50.0f;
                    obj->unk_FC[2] = chunk->u.vec[2];
                }
                break;
            case 0x52:
                obj = func_80026748(0x4D);
                obj->unk_170 = AreaExit_Update;
                obj->unk_38 = chunk->u.value;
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
                    actor->unk_80 = -1;
                    Obj_UpdateSector(actor, chunk->u.vec[0], chunk->u.vec[2]);
                    D_800BDD58 = 0;
                    obj = actor;
                    if (D_800BCC58 == 0xC && actor->unk_48 == 1) {
                        actor->unk_130 = 0.0f;
                    } else {
                        gShadowObjects[D_800BD2E4++] = actor;
                        if (D_800BD2E4 > 50) {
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
INCLUDE_ASM("src/game/mojo", Mojo_LoadLevel);
#endif

/* Loads the models and animations of an actor type once per level (chunk 0x31). Each type has
 * a model slot and a range of animation slots; some animation sets are shared between types.
 * Types without a comment are created by func_8004B80C (2, 7, 0xF, 0x13, 0x1C-0x1E, 0x20-0x22,
 * 0x27, 0x2A-0x2D, 0x32-0x34) or func_80053B60 (3, 0x11, 0x2E); see actor_spawn. */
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
            func_8003F874(0);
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
            func_8003F874(1);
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
            func_8003F874(0);
            Resource_LoadModel(13, RES(0x228, 0x229));
            func_8003F874(1);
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
            func_8001B018(0x6C, RES(0x31C, 0x2FC), 0, 0);
            D_8017A858 = Resource_Load(RES(0x31D, 0x2FD));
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
            func_8003F874(0);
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
            func_8003F874(1);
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
            if (needsExtra && D_800BD2D8 == 0) {
                func_8005175C();
            }
            break;
        case 0x08: /* Thief */
            func_8003F874(0);
            Resource_LoadModel(19, RES(0x1A8, 0x1AA));
            func_8003F874(1);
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
            func_8003F874(0);
            Resource_LoadModel(33, RES(0x795, 0x776));
            func_8003F874(1);
            Resource_LoadSka(0x20, RES(0x7AA, 0x78A), 0);
            Resource_LoadSka(0x21, RES(0x7A1, 0x782), 0);
            Resource_LoadSka(0x22, RES(0x7A9, 0x789), 0);
            break;
        case 0x03:
        case 0x11:
        case 0x2E:
            func_8003F874(0);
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
            func_8003F874(1);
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
        case 0x0D: /* func_8005676C */
            func_8003F874(0);
            Resource_LoadModel(38, RES(0x75A, 0x73B));
            func_8003F874(1);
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
            func_8003F874(0);
            Resource_LoadModel(39, RES(0x202, 0x204));
            func_8003F874(1);
            Resource_LoadSka(0x135, RES(0x207, 0x209), 0);
            Resource_LoadSka(0x136, RES(0x208, 0x20A), 0);
            break;
        case 0x05: /* Salmoneus */
            func_8003F874(0);
            Resource_LoadModel(40, RES(0x743, 0x724));
            func_8003F874(1);
            Resource_LoadSka(0x137, RES(0x744, 0x725), 0);
            Resource_LoadSka(0x138, RES(0x747, 0x728), 0);
            Resource_LoadSka(0x139, RES(0x745, 0x726), 0);
            Resource_LoadSka(0x13A, RES(0x746, 0x727), 0);
            break;
        case 0x09: /* Aphrodite */
            func_8003F874(0);
            Resource_LoadModel(41, RES(0x194, 0x196));
            func_8003F874(1);
            Resource_LoadSka(0x58, RES(0x177, 0x179), 0);
            Resource_LoadSka(0x59, RES(0x1A6, 0x1A8), 0);
            Resource_LoadSka(0x5A, RES(0x1A4, 0x1A6), 0);
            Resource_LoadSka(0x5B, RES(0x1A5, 0x1A7), 0);
            break;
        case 0x0A: /* Scribe */
            func_8003F874(0);
            Resource_LoadModel(42, RES(0x791, 0x772));
            func_8003F874(1);
            Resource_LoadSka(0x5C, RES(0x792, 0x773), 0);
            Resource_LoadSka(0x5D, RES(0x793, 0x774), 0);
            Resource_LoadSka(0x5E, RES(0x794, 0x775), 0);
            break;
        case 0x0B: /* func_800597B4 */
            func_8003F874(0);
            func_8003F874(1);
            Resource_LoadSka(0x55, RES(0x200, 0x202), 0);
            Resource_LoadSka(0x57, RES(0x201, 0x203), 0);
            Resource_LoadSka(0x56, RES(0x1FF, 0x201), 0);
            break;
        case 0x0C: /* Cat */
            func_8003F874(0);
            Resource_LoadModel(44, RES(0x1EF, 0x1F1));
            func_8003F874(1);
            Resource_LoadSka(0x53, RES(0x1F0, 0x1F2), 0);
            Resource_LoadSka(0x54, RES(0x1F1, 0x1F3), 0);
            break;
        case 0x0E: /* func_8005A608 */
            func_8003F874(0);
            func_8003F874(1);
            break;
        case 0x10: /* func_8005A724 */
            func_8003F874(0);
            Resource_LoadModel(46, RES(0x5D4, 0x5B5));
            func_8003F874(1);
            Resource_LoadSka(0x4F, RES(0x5D3, 0x5B4), 0);
            Resource_LoadSka(0x50, RES(0x5D6, 0x5B7), 0);
            Resource_LoadSka(0x51, RES(0x5D5, 0x5B6), 0);
            Resource_LoadSka(0x52, RES(0x5D2, 0x5B3), 0);
            break;
        case 0x15: /* Mayor */
            func_8003F874(0);
            Resource_LoadModel(47, RES(0x5F1, 0x5D2));
            func_8003F874(1);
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
            func_8003F874(0);
            Resource_LoadModel(48, RES(0x49D, 0x47F));
            func_8003F874(1);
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
            func_8003F874(0);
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
            func_8003F874(1);
            Resource_LoadSka(0xE7, RES(0x3F7, 0x3D9), 0);
            Resource_LoadSka(0xE1, RES(0x401, 0x3E3), 0);
            Resource_LoadSka(0x101, RES(0x3F8, 0x3DA), 0);
            Resource_LoadSka(0x102, RES(0x3FC, 0x3DE), 0);
            Resource_LoadSka(0x103, RES(0x3FD, 0x3DF), 0);
            if (type == 0x33) {
                func_8005154C();
            }
            break;
        case 0x16: /* func_8000D298 */
            func_8003F874(0);
            Resource_LoadModel(56, RES(0x4DF, 0x4C1));
            func_8003F874(1);
            Resource_LoadSka(2, RES(0x4E0, 0x4C2), 0);
            break;
        case 0x18: /* Braxis */
            func_8003F874(0);
            Resource_LoadModel(9, RES(0x1D0, 0x1D2));
            func_8003F874(1);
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
            func_8003F874(0);
            switch (type) {
                case 0x19:
                    Resource_LoadModel(6, RES(0x834, 0x814));
                    func_8003F874(1);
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
            func_8003F874(0);
            Resource_LoadModel(34, RES(0x46F, 0x451));
            func_8003F874(1);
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
            func_8003F874(0);
            Resource_LoadModel(49, RES(0x1A7, 0x1A9));
            func_8003F874(1);
            Resource_LoadSka(0x1A, RES(0x1C4, 0x1C6), 0);
            Resource_LoadSka(0x1B, RES(0x1C7, 0x1C9), 0);
            Resource_LoadSka(0x1D, RES(0x1C6, 0x1C8), 0);
            Resource_LoadSka(0x1C, RES(0x1C3, 0x1C5), 0);
            break;
        case 0x28: /* Zeus */
            func_8003F874(0);
            Resource_LoadModel(53, RES(0x88E, 0x86E));
            func_8003F874(1);
            Resource_LoadSka(0x18, RES(0x88F, 0x86F), 0);
            Resource_LoadSka(0x19, RES(0x890, 0x870), 0);
            break;
        case 0x29: /* Farmer */
            func_8003F874(0);
            Resource_LoadModel(54, RES(0x367, 0x349));
            func_8003F874(1);
            Resource_LoadSka(0x10, RES(0x385, 0x367), 0);
            Resource_LoadSka(0x11, RES(0x3DC, 0x3BE), 0);
            Resource_LoadSka(0x12, RES(0x3DD, 0x3BF), 0);
            Resource_LoadSka(0x13, RES(0x376, 0x358), 0);
            break;
        case 0x31: /* func_8005B854 */
            func_8003F874(0);
            Resource_LoadModel(55, RES(0x809, 0x7E9));
            func_8003F874(1);
            Resource_LoadSka(0x14, RES(0x833, 0x813), 0);
            Resource_LoadSka(0x15, RES(0x86A, 0x84A), 0);
            Resource_LoadSka(0x16, RES(0x869, 0x849), 0);
            Resource_LoadSka(0x17, RES(0x814, 0x7F4), 0);
            break;
        case 0x26: /* func_8005B994 */
            func_8003F874(0);
            Resource_LoadModel(51, RES(0x1BF, 0x1C1));
            func_8003F874(1);
            Resource_LoadSka(0x1F, RES(0x1C0, 0x1C2), 0);
            break;
        case 0x25: /* func_8005BC8C */
            func_8003F874(0);
            Resource_LoadModel(50, RES(0x3DA, 0x3BC));
            func_8003F874(1);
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
            obj = func_8004B80C(x, y, z, 0x5E, 14);
            break;
        case 0x20:
            obj = func_8004B80C(x, y, z, guRandom() % 3 + 0x5D, 15);
            break;
        case 0x21:
            obj = func_8004B80C(x, y, z, guRandom() % 3 + 0x5D, 16);
            break;
        case 0x22:
            obj = func_8004B80C(x, y, z, guRandom() % 3 + 0x5D, 17);
            break;
        case 0x32:
            obj = func_8004B80C(x, y, z, guRandom() % 3 + 0x5D, 18);
            break;
        case 0x07:
            obj = func_8004B80C(x, y, z, guRandom() % 3 + 0x5D, 20);
            break;
        case 0x0F:
            obj = func_8004B80C(x, y, z, guRandom() % 3 + 0x5D, 21);
            break;
        case 0x27:
            obj = func_8004B80C(x, y, z, 0x5D, 22);
            gBoss = obj;
            break;
        case 0x08:
            obj = Thief_Create(x, y, z);
            break;
        case 0x1F:
            obj = Witch_Create(x, y, z);
            break;
        case 0x03:
            obj = func_80053B60(x, y, z, 0x23);
            break;
        case 0x11:
            obj = func_80053B60(x, y, z, 0x24);
            break;
        case 0x2E:
            obj = func_80053B60(x, y, z, 0x25);
            break;
        case 0x0D:
            obj = func_8005676C(x, y, z);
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
            obj = func_8005A724(x, y, z);
            break;
        case 0x15:
            obj = Mayor_Create(x, y, z);
            break;
        case 0x17:
            obj = Hephaestus_Create(x, y, z);
            break;
        case 0x13:
            obj = func_8004B80C(x, y, z, guRandom() % 5 + 0x5D, 23);
            break;
        case 0x2B:
            obj = func_8004B80C(x, y, z, guRandom() % 5 + 0x5D, 24);
            break;
        case 0x34:
            obj = func_8004B80C(x, y, z, guRandom() % 5 + 0x5D, 25);
            break;
        case 0x2C:
            obj = func_8004B80C(x, y, z, guRandom() % 3 + 0x5D, 26);
            break;
        case 0x2D:
            obj = func_8004B80C(x, y, z, guRandom() % 3 + 0x5D, 27);
            break;
        case 0x33:
            obj = func_8004B80C(x, y, z, 0x5D, 28);
            break;
        case 0x1C:
            obj = func_8004B80C(x, y, z, guRandom() % 5 + 0x5D, 29);
            break;
        case 0x1D:
            obj = func_8004B80C(x, y, z, guRandom() % 5 + 0x5D, 30);
            break;
        case 0x1E:
            obj = func_8004B80C(x, y, z, guRandom() % 5 + 0x5D, 31);
            break;
        case 0x2A:
            obj = func_8004B80C(x, y, z, guRandom() % 5 + 0x5D, 32);
            break;
        case 0x16:
            obj = func_8000D298(x, y, z, 0x38);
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
            obj = func_8005B854(x, y, z);
            break;
        case 0x26:
            obj = func_8005B994(x, y, z);
            break;
        case 0x25:
            obj = func_8005BC8C(x, y, z);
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

    obj->unk_C0 = 0;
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
            *(MojoParams *)&obj->unk_2C = *(MojoParams *)&tmpl->unk_2C;
            return;
        default:
            p2C = 100, health = 100, p34 = 0, p38 = 100, p40 = 1, p44 = 0, p54 = 300;
            break;
    }
    if (tmpl != NULL) {
        if (tmpl->unk_2C > 0) {
            obj->unk_2C = tmpl->unk_2C;
        } else {
            obj->unk_2C = p2C;
        }
        if (tmpl->unk_30 > 0) {
            obj->unk_B4 = tmpl->unk_30;
            obj->unk_B8 = tmpl->unk_30;
        } else {
            obj->unk_B4 = health;
            obj->unk_B8 = health;
        }
        obj->unk_34 = tmpl->unk_34;
        if (tmpl->unk_38 > 0) {
            obj->unk_38 = tmpl->unk_38;
        } else {
            obj->unk_38 = p38;
        }
        if ((s32)tmpl->unk_40 > 0) {
            obj->unk_40 = tmpl->unk_40;
        } else {
            obj->unk_40 = p40;
        }
        if (tmpl->unk_44 > 0) {
            obj->unk_44 = tmpl->unk_44;
        } else {
            obj->unk_44 = p44;
        }
        if (type == 0x13 || type == 0x2B || type == 0x34 || type == 0x2C || type == 0x2D ||
            type == 0x33 || type == 0x1C || type == 0x1D || type == 0x1E || type == 0x2A) {
            obj->unk_48 = tmpl->unk_48;
        }
        if (tmpl->unk_54 > 0) {
            obj->unk_54 = tmpl->unk_54;
        } else {
            obj->unk_54 = p54;
        }
        v = tmpl->unk_84;
        if (v <= 0) {
            v = -1;
        }
        obj->unk_84 = v;
        if (tmpl->unk_94 > 0) {
            obj->unk_94 = tmpl->unk_94;
        } else {
            obj->unk_94 = 0;
        }
        obj->unk_C8 = tmpl->unk_C8;
    } else {
        obj->unk_34 = p34;
        obj->unk_2C = p2C;
        obj->unk_B4 = health;
        obj->unk_B8 = health;
        obj->unk_38 = p38;
        obj->unk_40 = p40;
        obj->unk_44 = p44;
        obj->unk_54 = p54;
        obj->unk_84 = -1;
        obj->unk_C8 = 0;
    }
}
