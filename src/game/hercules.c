#include "common.h"
#include "src/game/ares.h"
#include "src/game/audio.h"
#include "src/game/braxis.h"
#include "src/game/camera.h"
#include "src/game/cont.h"
#include "src/game/cyclops.h"
#include "src/game/dialog.h"
#include "src/game/draw2d.h"
#include "src/game/harpy.h"
#include "src/game/main.h"
#include "src/game/minotaur.h"
#include "src/game/model.h"
#include "src/game/npc.h"
#include "src/game/object.h"
#include "src/game/pause.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/rsc.h"
#include "src/game/rumble.h"
#include "src/game/string.h"
#include "src/game/thief.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/tu_54760.h"
#include "src/game/tu_56610.h"
#include "src/game/tu_66480.h"
#include "src/game/hercules.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/vecmath.h"
#include "src/game/witch.h"
#include "types/unknown.h"

/* Hercules (model slots 1-2): the player character of player types 1-2 (object type 0xD, a
 * melee fighter) and his idle form when another character is played (object type 0x27). */

/* Resource IDs: the PAL archive numbers them differently. */
#if defined(VERSION_PAL)
#define RES(us, pal) (pal)
#else
#define RES(us, pal) (us)
#endif

/* Owned by other objects */
extern Object *D_800BCA38[];        /* object of each model slot */
extern Object *D_80145F70[];        /* dialog camera targets */
extern Object *gGenObjCameras[];    /* camera objects of the area */
extern s32 gGenObjCameraCount;      /* entries in gGenObjCameras */
extern Object *D_800BCCA4;          /* camera object (gGenObjCameras) of the sector the player is in */
extern Object *D_800BDD20;
extern s32 D_800BD2D4;
extern s32 D_800BDB24;
extern s32 D_800BCE94;              /* HUD images loaded by Hercules_LoadPlayer */
extern s32 D_800BCE98;
extern s32 D_800BCE9C;
extern s32 D_800BCEA0;
extern s32 D_800BCEA4;
extern s32 D_800BCEA8;
extern s32 D_800BCEAC;
extern s32 D_800BCEB0;
extern s32 D_800BCEB4;
extern s32 D_800BCEB8;
extern s32 D_800BD9DC;
extern s32 D_800C817C;
extern s32 D_80146068;              /* climbing animation speed */
extern s32 D_80146070;              /* stick angle */
extern s32 D_80146074;              /* stick angle in the world */
extern s32 D_801460C8;
extern Object *D_800BCA34;          /* its unk_54 gets the lock-on candidate */
extern s32 D_801460D8;
extern s32 D_801460DC;              /* jump requested */
extern s32 D_801460EC;              /* Z pressed this frame */
extern s32 D_801460F0;              /* frames B has been held */
extern s32 D_801460F8;
extern s32 D_801460FC;
extern s32 D_80146104;
extern Unk_800B549C gLevelTable[64];
extern s32 D_800BC9E4;              /* frames the stick has been idle (-1: off) */
extern Object *gTargetMarker;
extern u16 D_800BD9C8;
extern Object *gSkyObject;          /* HUD object: unk_90 = spell being cast (0 none) */
extern char D_800BD9E8[];           /* dialog name buffer */
extern s32 D_800BDA08;
extern Object *D_800BDA10;          /* wall object touched in Obj_CollideWalls (rumble) */
extern Object *D_800BDA54;          /* object of pushable type 0x20 with unk_30 7 */
extern Object *D_800BDA58[3];       /* objects of pushable type 0x20 with unk_30 0..2 */
extern u16 D_800BDAC4;
extern s32 D_800BDB2C;              /* fall timer; -50 after the fall scream */
extern s32 D_800BDD44;              /* A pressed this frame */
extern Object *D_800BDE50;          /* floor object found by Obj_MoveAndLand */
extern f32 gFloorNormal[3];         /* normal of the floor found by Obj_MoveAndLand */
extern s32 D_80146064;
extern Object *D_801460CC;          /* readable object in front of the player */
extern s32 D_801460D0;              /* frames Z has been held */
extern s32 D_801460D4;              /* spell cast: 1 C-right, 2 C-left, 4 C-down, 8 C-up */
extern s32 D_801460E8;              /* frames unk_90 has been 2 */
extern s32 D_80151818;              /* trigger indices (gTriggers) of area 0 events */
extern s32 D_80151820;
extern s32 D_80151EB8;
extern s32 D_80151EBC;
extern s32 D_80151EC0;
extern s32 D_80151EC8;
extern s32 D_80151F2C;              /* trigger fired by lifting (area 0) */
extern s32 D_80151F34;

/* This object's .data and .bss */
extern char *gHerculesDialogs[];          /* dialog of the idle form's trigger, per area */
extern s32 D_800B6AD0;              /* spell: wind-up frames left */
extern s32 D_800B6AD4;              /* spell: started */
extern s32 D_800B6AD8;              /* spell: damage */
extern s32 D_800B6AE0;              /* spell: duration (unk_8C frames) */
extern s32 D_800B6AE4;              /* spell: range around the player */
extern s32 D_800B6AE8;              /* spell: hits every enemy in range each frame (else those in view, once) */
extern s32 D_800B6AEC;              /* spell: func_80034EFC state instead of a hit */
extern s32 D_800B6AF0;              /* spell: value stored in the enemy's unk_30 (unk_88 for type 0x40) */
extern s32 D_800B6AF8;              /* footsteps: first step played */
extern s32 D_800B6AFC;              /* footsteps: second step played */
extern Unk_801465C0 gHerculesPaths[8];  /* scripted walk paths */

/* Loads the model of player type `type` (1: slot 1, else slot 2) and the idle animation. */
void Hercules_LoadModel(s32 type) {
    SetAllocTag(1);
    func_8003F874(0);
    if (type == 1) {
        Resource_LoadModel(1, RES(0x49A, 0x47C));
    } else {
        Resource_LoadModel(2, RES(0x49B, 0x47D));
    }
    func_8003F874(1);
    Resource_LoadSka(0x156, RES(0x4D8, 0x4BA), 0);
}

/* Loads the player form's animations, effects and HUD images, then the model (as
 * Hercules_LoadModel). */
void Hercules_LoadPlayer(s32 type) {
    SetAllocTag(5);
    Resource_LoadSka(0x13B, RES(0x487, 0x469), 0);
    Resource_LoadSka(0x14A, RES(0x4AA, 0x48C), 0);
    Resource_LoadSka(0x14B, RES(0x4AB, 0x48D), 0);
    Resource_LoadSka(0x13C, RES(0x4BE, 0x4A0), 0);
    Resource_LoadSka(0x13D, RES(0x4A6, 0x488), 0);
    Resource_LoadSka(0x13E, RES(0x4A8, 0x48A), 0);
    Resource_LoadSka(0x13F, RES(0x4A7, 0x489), 0);
    Resource_LoadSka(0x140, RES(0x4AD, 0x48F), 0);
    Resource_LoadSka(0x141, RES(0x4AC, 0x48E), 0);
    Resource_LoadSka(0x142, RES(0x4C4, 0x4A6), 0);
    Resource_LoadSka(0x150, RES(0x4D9, 0x4BB), 0);
    Resource_LoadSka(0x146, RES(0x4C3, 0x4A5), 0);
    Resource_LoadSka(0x147, RES(0x4C2, 0x4A4), 0);
    Resource_LoadSka(0x148, RES(0x4C0, 0x4A2), 0);
    Resource_LoadSka(0x149, RES(0x4C1, 0x4A3), 0);
    Resource_LoadSka(0x157, RES(0x4E4, 0x4C6), 0);
    Resource_LoadSka(0x176, RES(0x4E5, 0x4C7), 0);
    Resource_LoadSka(0x158, RES(0x4BD, 0x49F), 0);
    Resource_LoadSka(0x159, RES(0x4D1, 0x4B3), 0);
    Resource_LoadSka(0x151, RES(0x4D4, 0x4B6), 0);
    Resource_LoadSka(0x14C, RES(0x47D, 0x45F), 0);
    Resource_LoadSka(0x14D, RES(0x47E, 0x460), 0);
    Resource_LoadSka(0x14E, RES(0x47F, 0x461), 0);
    Resource_LoadSka(0x14F, RES(0x480, 0x462), 0);
    Resource_LoadSka(0x153, RES(0x4CE, 0x4B0), 0);
    Resource_LoadSka(0x154, RES(0x4CF, 0x4B1), 0);
    Resource_LoadSka(0x155, RES(0x4D0, 0x4B2), 0);
    Resource_LoadSka(0x16C, RES(0x4C9, 0x4AB), 0);
    Resource_LoadSka(0x16D, RES(0x4CB, 0x4AD), 0);
    Resource_LoadSka(0x16E, RES(0x4CA, 0x4AC), 0);
    Resource_LoadSka(0x16F, RES(0x4CC, 0x4AE), 0);
    Resource_LoadSka(0x170, RES(0x471, 0x453), 0);
    Resource_LoadSka(0x171, RES(0x465, 0x447), 0);
    Resource_LoadSka(0x172, RES(0x4DA, 0x4BC), 0);
    Resource_LoadSka(0x173, RES(0x4E2, 0x4C4), 0);
    Resource_LoadSka(0x174, RES(0x4BF, 0x4A1), 0);
    Resource_LoadSka(0x175, RES(0x4B2, 0x494), 0);
    Resource_LoadSka(0x177, RES(0x472, 0x454), 0);
    Resource_LoadSka(0x17B, RES(0x474, 0x456), 0);
    Resource_LoadSka(0x178, RES(0x473, 0x455), 0);
    Resource_LoadSka(0x179, RES(0x475, 0x457), 0);
    Resource_LoadSka(0x17A, RES(0x476, 0x458), 0);
    Resource_LoadSka(0x15A, RES(0x4DC, 0x4BE), 0);
    Resource_LoadSka(0x15B, RES(0x4AE, 0x490), 0);
    Resource_LoadSka(0x15C, RES(0x4AF, 0x491), 0);
    Resource_LoadSka(0x15D, RES(0x4C5, 0x4A7), 0);
    Resource_LoadSka(0x15E, RES(0x477, 0x459), 0);
    Resource_LoadSka(0x15F, RES(0x478, 0x45A), 0);
    Resource_LoadSka(0x160, RES(0x4DD, 0x4BF), 0);
    Resource_LoadSka(0x161, RES(0x4B3, 0x495), 0);
    Resource_LoadSka(0x162, RES(0x4B0, 0x492), 0);
    Resource_LoadSka(0x163, RES(0x4C6, 0x4A8), 0);
    Resource_LoadSka(0x164, RES(0x47B, 0x45D), 0);
    Resource_LoadSka(0x165, RES(0x479, 0x45B), 0);
    Resource_LoadSka(0x166, RES(0x4DE, 0x4C0), 0);
    Resource_LoadSka(0x167, RES(0x4B4, 0x496), 0);
    Resource_LoadSka(0x168, RES(0x4B1, 0x493), 0);
    Resource_LoadSka(0x169, RES(0x4C7, 0x4A9), 0);
    Resource_LoadSka(0x16A, RES(0x47C, 0x45E), 0);
    Resource_LoadSka(0x16B, RES(0x47A, 0x45C), 0);
    func_8001B018(0x59, RES(0x690, 0x671), 0, 0);
    func_8001B018(0x5A, RES(0x691, 0x672), 0, 0);
    func_8001B018(0x5B, RES(0x692, 0x673), 0, 0);
    func_8001B018(0x5C, RES(0x68F, 0x670), 0, 0);
    D_800BCE94 = Resource_Load(RES(0x1E3, 0x1E5));
    D_800BCE98 = Resource_Load(RES(0x1E2, 0x1E4));
    Tlut_ClearAlphaAt(rsc_get_data(D_800BCE98), 0x6C);
    D_800BCE9C = Resource_Load(RES(0x38A, 0x36C));
    D_800BCEA0 = Resource_Load(RES(0x389, 0x36B));
    Tlut_ClearAlphaAt(rsc_get_data(D_800BCEA0), 0);
    D_800BCEA4 = Resource_Load(RES(0x5D8, 0x5B9));
    D_800BCEA8 = Resource_Load(RES(0x5D7, 0x5B8));
    Tlut_ClearAlphaAt(rsc_get_data(D_800BCEA8), 0);
    D_800BCEAC = Resource_Load(RES(0x4EC, 0x4CE));
    D_800BCEB0 = Resource_Load(RES(0x4EB, 0x4CD));
    Tlut_ClearAlphaAt(rsc_get_data(D_800BCEB0), 0);
    D_800BCEB4 = Resource_Load(RES(0x31B, 0x2FB));
    D_800BCEB8 = Resource_Load(RES(0x31A, 0x2FA));
    Tlut_ClearAlphaAt(rsc_get_data(D_800BCEB8), 0);
    SetAllocTag(1);
    func_8003F874(0);
    if (type == 1) {
        Resource_LoadModel(1, RES(0x49A, 0x47C));
    } else {
        Resource_LoadModel(2, RES(0x49B, 0x47D));
    }
    func_8003F874(1);
    Resource_LoadSka(0x156, RES(0x4D8, 0x4BA), 0);
}

INCLUDE_RODATA("src/game/hercules", D_800056E0);

INCLUDE_RODATA("src/game/hercules", D_80005760);

/* Creates the idle form in model slot `slot` at (x, y, z), with the area's dialog trigger. */
#ifdef NON_MATCHING
/* NON_MATCHING: the int-to-float conversion of y and the register of 16.0f are scheduled
 * differently (as in the other actor creators). */
Object *Hercules_CreateNpc(s32 slot, s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(slot, x, y, z);

    D_800BCA38[slot] = obj;
    D_80145F70[0] = obj;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_FC[0] = x;
    obj->unk_FC[1] = y;
    obj->unk_FC[2] = z;
    obj->unk_A4 = -1;
    obj->unk_170 = Hercules_NpcUpdate;
    obj->type = 0x27;
    obj->unk_18 = 0xFF;
    obj->unk_138 = y;
    obj->unk_8C = 0;
    obj->unk_38 = 0;
    obj->unk_3C = 0;
    obj->unk_4C.w = 0;
    obj->unk_70 = 0;
    obj->unk_7C = 0;
    obj->priority = 1;
    obj->unk_B8 = 2000;
    obj->unk_B4 = 2000;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_6C = Trigger_Add(obj, 6, 1, 400, 0, gHerculesDialogs[D_800BCC58], NULL);
    obj->unk_54 = 300;
    obj->unk_128 = 100.0f;
    obj->unk_12C = 300.0f;
    obj->unk_130 = 125.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/hercules", Hercules_CreateNpc);
#endif

/* Turns `obj` (created elsewhere in model slot obj->unk_10) into the idle form at (x, y, z). */
Object *Hercules_InitNpc(Object *obj, s32 x, s32 y, s32 z) {
    D_800BCA38[obj->unk_10] = obj;
    D_80145F70[0] = obj;
    obj->update = ModelActor_Draw;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_FC[0] = x;
    obj->unk_FC[1] = y;
    obj->unk_FC[2] = z;
    obj->unk_170 = Hercules_NpcUpdate;
    obj->type = 0x27;
    obj->unk_18 = 0xFF;
    obj->unk_138 = y;
    obj->unk_8C = 0;
    obj->unk_38 = 0;
    obj->unk_3C = 0;
    obj->unk_4C.w = 0;
    obj->unk_70 = 0;
    obj->unk_7C = 0;
    obj->priority = 1;
    obj->unk_B8 = 2000;
    obj->unk_B4 = 2000;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_6C = Trigger_Add(obj, 6, 1, 400, 0, gHerculesDialogs[D_800BCC58], NULL);
    obj->unk_54 = 300;
    obj->unk_128 = 100.0f;
    obj->unk_12C = 300.0f;
    obj->unk_130 = 125.0f;
    return obj;
}

/* Idle form, per frame, unless culled by distance (Actor_OutOfRange, range 3000): lands once on the
 * floor, faces the player and plays animation 0x156 unless a dialog animates it. */
void Hercules_NpcUpdate(Object *obj) {
    f32 vy;

    if (Actor_OutOfRange(obj, Obj_Distance(obj, D_800BD2D0, 1, 1), 3000) == 0) {
        Obj_SavePos(obj);
        if (obj->unk_80 == 0) {
            vy = obj->vel[1] - gDeltaTime * 11500.0f;
            gFloorY = obj->unk_138;
            obj->vel[1] = vy;
            obj->unk_FC[1] += vy * gDeltaTime;
            Obj_MoveAndLand(obj, 1);
            obj->unk_80 = 1;
            obj->unk_138 = gFloorY;
            obj->unk_FC[1] = gFloorY;
        }
        Obj_TurnToward(obj, D_800BD2D0, 6);
        if (obj->unk_A0 == 1) {
            obj->unk_A0 = 0;
        } else {
            ModelActor_AnimLoop(obj);
            ModelActor_SetAnim(obj, 0x156, 0x100);
        }
    }
}

/* Creates the player form in model slot `slot` (object type 0xD, update Hercules_Update). */
#ifdef NON_MATCHING
/* NON_MATCHING: the -1 constant and the slot stores are scheduled differently (as in
 * Serena_Create). */
Object *Hercules_Create(s32 slot) {
    s32 unused[2];
    Object *obj = ModelActor_Create(slot, 0, 1551, 0);

    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    D_800BCA38[slot] = obj;
    D_80145F70[0] = obj;
    obj->unk_170 = Hercules_Update;
    obj->type = 0xD;
    obj->unk_18 = 0xFF;
    obj->unk_B8 = 2000;
    obj->unk_B4 = 2000;
    obj->unk_90 = 2;
    obj->priority = 1;
    obj->unk_A4 = -1;
    obj->unk_48 = 0;
    obj->unk_4C.w = 0;
    obj->unk_3C = 0;
    obj->unk_40 = 0;
    obj->unk_2C = 0;
    obj->unk_58 = -1;
    obj->unk_34 = -1;
    obj->unk_138 = 0.0f;
    obj->unk_7C = 0;
    obj->unk_80 = -1;
    obj->unk_84 = 0;
    obj->unk_70 = 0;
    obj->unk_38 = 0;
    obj->unk_54 = 0;
    D_80146068 = 0x131;
    D_801460D8 = -1;
    D_80146104 = 0;
    D_801460EC = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_128 = 100.0f;
    obj->unk_12C = 300.0f;
    obj->unk_130 = 125.0f;
    Hercules_InitPaths(obj);
    return obj;
}
#else
INCLUDE_ASM("src/game/hercules", Hercules_Create);
#endif

/* Turns `obj` (created elsewhere in model slot obj->unk_10) into the player form. */
Object *Hercules_Init(Object *obj) {
    s32 unused[2];

    obj->update = ModelActor_Draw;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    D_80146068 = 0x131;
    D_801460D8 = -1;
    D_80146104 = 0;
    D_801460EC = 0;
    D_800BCA38[obj->unk_10] = obj;
    D_80145F70[0] = obj;
    obj->unk_170 = Hercules_Update;
    obj->type = 0xD;
    obj->unk_18 = 0xFF;
    obj->unk_B8 = 2000;
    obj->unk_B4 = 2000;
    obj->priority = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_48 = 0;
    obj->unk_4C.w = 0;
    obj->unk_3C = 0;
    obj->unk_40 = 0;
    obj->unk_2C = 0;
    obj->unk_58 = -1;
    obj->unk_34 = -1;
    obj->unk_138 = 0.0f;
    obj->unk_7C = 0;
    obj->unk_80 = -1;
    obj->unk_84 = 0;
    obj->unk_70 = 0;
    obj->unk_38 = 0;
    obj->unk_54 = 0;
    obj->unk_90 = 2;
    obj->unk_128 = 100.0f;
    obj->unk_12C = 300.0f;
    obj->unk_130 = 125.0f;
    Hercules_InitPaths(obj);
    return obj;
}

/* Player death (update after health reaches 0): on the first call drops a held object, screams,
 * plays the death animation (0x13B on its back, else 0x13F) and fades the music; then falls to
 * the floor and fades sound and the model; at the end frees the character's resources and calls
 * GameOver_Update. */
void Hercules_Die(Object *obj) {
    s32 animDone;
    f32 vy;
    f32 y;
    f32 floor;

    if (obj->unk_170 != Hercules_Die) {
        if (obj->unk_38 != 0) {
            Actor_Release(obj);
        }
        if (gCamera->unk_28 != 0xC) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x26, 1, 4000.0f, obj->unk_FC, 0);
        }
        Camera_SetMode(gCamera, 0xC, 0);
        if (Obj_CanMoveForward(obj)) {
            ModelActor_RestartAnim(obj, 0x13B, 0x80);
        } else {
            ModelActor_SetAnim(obj, 0x13F, 0x100);
        }
        obj->unk_40 = 7;
        obj->unk_170 = Hercules_Die;
        obj->unk_18 = 0xFF;
        obj->unk_8C = 0;
        D_800B6AD0 = 0;
        D_800B6AD4 = 1;
        Audio_SetMusicFade(-(D_800BD464 / 23));
    }
    if (obj->unk_18 == 0) {
        obj->priority = 8;
        Resource_FreeTag(5);
        DelayLoop();
        obj->update = Obj_NoOp;
        GameOver_Update(obj);
        return;
    }
    animDone = ModelActor_AnimOnce(obj);
    vy = obj->vel[1] - gDeltaTime * 11500.0f;
    y = obj->unk_FC[1] + vy * gDeltaTime;
    floor = obj->unk_138;
    obj->vel[1] = vy;
    obj->unk_FC[1] = y;
    if (y < floor) {
        obj->unk_FC[1] = floor;
        obj->vel[1] = 0.0f;
    }
    if (animDone || obj->unk_124 > 80.0f) {
        Audio_SetSfxFade(-(D_800C7FA0 / 23));
        obj->unk_18 -= 12;
        if (obj->unk_18 < 0) {
            obj->unk_18 = 0;
        }
        obj->priority = 8;
    }
    Obj_SavePos(obj);
}

/* Movement driven by the current animation: turning during the attacks 0x153-0x155, their lunges
 * (forward speed by frame, a hop in 0x155 outside areas 0x18-0x2B/0x37-0x3B) and swing sounds,
 * the climbing animations 0x146-0x149 (up/down along unk_5C, climbing over the top), 0x14D/0x14E
 * (moved by the stick), the 0x14F/0x150 lunges (none while D_800BCC74 is set) and the dodges
 * 0x178-0x17A; any other animation stops horizontal movement. */
void Hercules_AnimMove(Object *obj) {
    s32 turn;

    if (D_801460C8 == 0 && (obj->unk_A4 < 0x156 ? obj->unk_A4 >= 0x153 : FALSE) && obj->unk_44 >= 6) {
        if (obj->unk_44 >= 31) {
            obj->unk_8 = AngleApproach(D_80146074, obj->unk_8, 3);
        } else {
            obj->unk_8 = AngleApproach(D_80146074, obj->unk_8, 5);
        }
    }
    switch (obj->unk_A4) {
        case 0x150:
            if (D_800BCC74 != 0) {
                obj->vel[0] = obj->vel[2] = 0.0f;
                break;
            }
            if (!(obj->unk_124 < 8.0f) && obj->unk_124 < 27.0f) {
                Obj_SetForwardSpeed(obj, 0x8E8);
            }
            break;
        case 0x155:
            if (!(obj->unk_124 < 23.0f) && obj->unk_124 < 32.0f) {
                Obj_SetForwardSpeed(obj, 0x14A);
                if (obj->unk_124 < 29.0f && !IN_RANGE(D_800BCC58, 0x18, 0x2C) &&
                    !IN_RANGE(D_800BCC58, 0x37, 0x3C)) {
                    obj->vel[1] = 950.0f;
                }
            }
            if (!(obj->unk_124 < 21.0f) && obj->unk_124 < 22.0f) {
                Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->unk_FC, 0);
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->unk_FC, 0);
            }
            /* fallthrough */
        case 0x154:
            if (!(obj->unk_124 < 8.0f) && obj->unk_124 < 13.0f) {
                Obj_SetForwardSpeed(obj, 0x23A);
            }
            if (!(obj->unk_124 < 12.0f) && obj->unk_124 < 13.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->unk_FC, 0);
            }
            /* fallthrough */
        case 0x153:
            if (obj->unk_124 < 4.0f) {
                Obj_SetForwardSpeed(obj, 0x14A);
            }
            if (!(obj->unk_124 < 4.0f) && obj->unk_124 < 6.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->unk_FC, 0);
            }
            break;
        case 0x171:
            if (!(obj->unk_124 < 17.0f) && obj->unk_124 < 21.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->unk_FC, 0);
            }
            break;
        case 0x170:
            if (!(obj->unk_124 < 4.0f) && obj->unk_124 < 10.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->unk_FC, 0);
            }
            break;
        case 0x149:
            if (!(obj->unk_124 < 26.0f) && obj->unk_124 < 45.0f) {
                obj->unk_FC[1] += gDeltaTime * 405.0f;
            } else if (obj->unk_124 < 96.0f) {
                obj->unk_FC[1] += gDeltaTime * 208.0f;
                Obj_SetForwardSpeed(obj, 0x1E);
            } else if (obj->unk_124 > 106.0f) {
                Obj_SetForwardSpeed(obj, 0x14A);
            }
            break;
        case 0x146:
        case 0x147:
        case 0x148:
            if (D_801460F8 == 0) {
                if (obj->unk_A4 == 0x147) {
                    D_80146068 = 0x131;
                    obj->unk_5C += gDeltaTime * 128.0f;
                    obj->unk_FC[1] += gDeltaTime * 128.0f;
                    break;
                }
                if (obj->unk_A4 == 0x148) {
                    D_80146068 = 0x131;
                    obj->unk_5C -= gDeltaTime * 128.0f;
                    obj->unk_FC[1] -= gDeltaTime * 128.0f;
                    break;
                }
            }
            if (obj->unk_44 >= 6) {
                if (D_801460F8 != 1) {
                    break;
                }
                turn = WrapAngleS16(D_80146070 + gCamera->unk_8 - D_800BD2D0->unk_8);
                turn = ABS(turn);
                if (turn < 0x2000) {
                    obj->unk_5C += gDeltaTime * 128.0f;
                    obj->unk_FC[1] += gDeltaTime * 128.0f;
                    ModelActor_RestartAnim(obj, 0x147, D_80146068);
                } else if (turn > 0x6000) {
                    obj->unk_5C -= gDeltaTime * 128.0f;
                    obj->unk_FC[1] -= gDeltaTime * 128.0f;
                    ModelActor_RestartAnim(obj, 0x148, D_80146068);
                }
                D_801460F8 = 0;
            } else {
                D_80146068 = 0x13A;
                ModelActor_SetAnim(obj, 0x146, 0x13A);
            }
            break;
        case 0x14D:
        case 0x14E:
            if (obj->unk_44 >= 6) {
                if (obj->unk_44 >= 31) {
                    obj->unk_44 = 15;
                }
                ModelActor_SetAnim(obj, 0x14E, obj->unk_44 * 15);
                obj->unk_8 = AngleApproach(D_80146074, obj->unk_8, 6);
                obj->unk_FC[0] += func_8001C724(obj->unk_44 >> 1, obj->unk_8);
                obj->unk_FC[2] += func_8001C6E4(obj->unk_44 >> 1, obj->unk_8);
                obj->vel[0] = func_8001C724(obj->unk_44, obj->unk_8);
                obj->vel[2] = func_8001C6E4(obj->unk_44, obj->unk_8);
            } else {
                obj->unk_44 = 0;
                obj->vel[0] = obj->vel[2] = 0.0f;
                ModelActor_SetAnim(obj, 0x14D, 0x100);
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 2);
            Rumble_SendCmd(4, 0);
            break;
        case 0x14F:
            if (D_800BCC74 == 0) {
                if (obj->unk_124 < 4.0f) {
                    Obj_SetForwardSpeed(obj, 0x474);
                }
            } else {
                obj->vel[0] = obj->vel[2] = 0.0f;
            }
            if (!(obj->unk_124 < 4.0f) && obj->unk_124 < 7.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->unk_FC, 0);
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 3);
            Rumble_SendCmd(4, 0);
            break;
        case 0x178:
            if (!(obj->unk_124 < 9.0f) && obj->unk_124 < 24.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = func_8001C724(0x438, WrapAngleS16(obj->unk_8 + 0x8000));
                obj->vel[2] = func_8001C6E4(0x438, WrapAngleS16(obj->unk_8 + 0x8000));
            }
            break;
        case 0x179:
            if (obj->unk_124 < 14.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = func_8001C724(600, WrapAngleS16(obj->unk_8 - 0x4000));
                obj->vel[2] = func_8001C6E4(600, WrapAngleS16(obj->unk_8 - 0x4000));
            } else if (obj->unk_124 < 20.0f) {
                obj->vel[1] = 237.0f;
                obj->vel[0] = func_8001C724(600, WrapAngleS16(obj->unk_8 - 0x4000));
                obj->vel[2] = func_8001C6E4(600, WrapAngleS16(obj->unk_8 - 0x4000));
            }
            break;
        case 0x17A:
            if (obj->unk_124 < 14.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = func_8001C724(600, WrapAngleS16(obj->unk_8 + 0x4000));
                obj->vel[2] = func_8001C6E4(600, WrapAngleS16(obj->unk_8 + 0x4000));
            } else if (obj->unk_124 < 20.0f) {
                obj->vel[1] = 237.0f;
                obj->vel[0] = func_8001C724(600, WrapAngleS16(obj->unk_8 + 0x4000));
                obj->vel[2] = func_8001C6E4(600, WrapAngleS16(obj->unk_8 + 0x4000));
            }
            break;
        default:
            obj->vel[0] = obj->vel[2] = 0.0f;
            break;
    }
}

/* Ends a lift (unk_40 2: animation 0x154, 4: 0x155) at the current frame; with D_801460C8 set,
 * turns to the nearest enemy in range. Returns 1 if a lift was ended. */
s32 func_8006C794(Object *obj) {
    Object *target;

    if (obj->unk_40 == 2) {
        func_800400D8(obj, 0x154, 200, obj->unk_124, 3.0f);
        obj->unk_40 = 3;
        if (D_801460C8 != 0) {
            target = func_80031238(obj, 0xE, 0x1F, 800, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        return 1;
    }
    if (obj->unk_40 == 4) {
        func_800400D8(obj, 0x155, 200, obj->unk_124, 3.0f);
        obj->unk_40 = 7;
        if (D_801460C8 != 0) {
            target = func_80031238(obj, 0xE, 0x1F, 800, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        return 1;
    }
    return 0;
}

/* Attack input: with an object in hand (unk_38) a throw (0x174, Actor_HeldHit) when D_801460FC is
 * set; on the ground (unk_48 0, -3, -4) C-left does 0x170, B held 5+ frames (unk_2C 0) starts
 * 0x14C then 0x14D, and with D_801460FC set B attacks: with R (D_801460DC) by unk_2C (0: 0x171
 * costing 175 health; 1: 0x150 at the nearest enemy), else 0x153 (or 0x175 seizing a type
 * 0x17-0x19 enemy when unk_2C is 2). Returns 1 when an action started. */
s32 Hercules_Attack(Object *obj) {
    Object *target;

    if (obj->unk_50 == 1 || obj->unk_4C.w != 0) {
        return 0;
    }
    if (obj->unk_38 != 0) {
        if (D_801460FC == 0) {
            return 0;
        }
        Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->unk_FC, 0);
        ModelActor_RestartAnim(obj, 0x174, 0x100);
        obj->unk_40 = 7;
        Actor_HeldHit(obj);
        return 1;
    }
    if (obj->unk_48 == 0 || obj->unk_48 == -3 || obj->unk_48 == -4) {
        if ((gContPressed[0] & 2) && obj->unk_3C == 0 && obj->unk_A4 != 0x170) {
            Audio_PlaySfxAt(0x2E, 1, 4000.0f, obj->unk_FC, 0);
            func_8003FD98(obj, 0x170, 0x140);
            obj->unk_40 = 7;
            return 1;
        }
        if (!(gContHeld & 0x4000)) {
            return 0;
        }
        if (obj->unk_2C == 0 && D_801460F0 >= 5) {
            D_801460F0 = 4;
            switch (obj->unk_A4) {
                case 0x14D:
                case 0x14E:
                    return 1;
                case 0x14C:
                    ModelActor_SetAnim(obj, 0x14D, 0x100);
                    obj->unk_40 = 9;
                    return 1;
                default:
                    ModelActor_SetAnim(obj, 0x14C, 0x100);
                    obj->unk_40 = 7;
                    return 1;
            }
        }
        if (D_801460FC == 0) {
            return 0;
        }
        switch (obj->unk_2C) {
            case 0:
                if (D_801460DC != 0 && obj->unk_B4 >= 0xB0) {
                    Obj_TakeDamage(NULL, obj, 0xAF);
                    func_8003FD98(obj, 0x171, 0x168);
                    obj->unk_40 = 7;
                    D_800C818C = 15;
                    D_800BD9DC = 0;
                    return 1;
                }
                break;
            case 1:
                if (D_801460DC != 0 && obj->unk_48 != -4) {
                    Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->unk_FC, 0);
                    func_8003FD98(obj, 0x150, 0x100);
                    obj->unk_40 = 9;
                    target = func_80031238(obj, 0xE, 0x25, 800, 0x6000, 0);
                    if (target != NULL) {
                        Obj_TurnToward(obj, target, 1);
                    }
                    return 1;
                }
                break;
        }
        if (obj->unk_40 != 0) {
            return 0;
        }
        target = func_80031238(obj, 0xE, 0x25, 800, 0x7000, 0);
        if (target != NULL) {
            if (obj->unk_44 >= 6 && IN_RANGE(target->type, 0x17, 0x1A)) {
                Player_ChooseAttack(obj, target);
                if (obj->unk_2C == 2 && target->unk_4C.h[1] == 0 && target->update != Obj_NoOp &&
                    target->unk_68 > 0 && Obj_FacingEachOther(obj, target, 0x5000)) {
                    ModelActor_SetAnim(obj, 0x175, 0x180);
                    obj->unk_40 = 7;
                    Actor_Grabbed(target, obj);
                    return 1;
                }
            }
            if (D_801460C8 != 0) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        func_8003FD98(obj, 0x153, 0x100);
        obj->unk_40 = 1;
        obj->unk_70 = 0;
        return 1;
    } else if (obj->unk_48 == 1) {
        return 0;
    }
    /* other ground states return no value (as in the ROM) */
}

/* Actions after the animation step (`animDone`: it ended): C-down dodges (0x178-0x17B), the attack
 * input (Hercules_Attack), dropping a held object, A to grab an enemy, pick up a type 0x20 object,
 * climb a type 0x22 object or push a type 0x23 block, lift and throw what is held (0x15A-0x16B in
 * three sets by object size), the lock-on candidate and the movement animation (walk 0x157/0x176,
 * run 0x158, sprint 0x159, idle 0x156). */
#ifdef NON_MATCHING
/* NON_MATCHING: register allocation ($v1/$a0 swapped from the first switch on) and scheduling. */
void Hercules_Actions(Object *obj, s32 animDone) {
    s32 holding;
    s32 step;
    s32 carrying;
    s32 starting;
    s32 anim;
    s32 turn;
    s32 blocked;
    s32 sfx;
    Object *target;
    Object *found;

    holding = FALSE;
    if (obj->unk_8C != 0) {
        return;
    }
    carrying = FALSE;
    step = 0;
    switch (obj->unk_A4) {
        case 0x164:
        case 0x165:
            carrying = TRUE;
            step = 6;
            break;
        case 0x15E:
        case 0x15F:
        case 0x16A:
        case 0x16B:
            carrying = TRUE;
            step = 12;
            break;
    }
    if (obj->unk_4C.w != 0 && carrying) {
        if (obj->unk_50 >= 2) {
            obj->unk_50--;
        }
    } else {
        obj->unk_50 = 0;
    }
    Player_ChooseAttack(obj, NULL);

    /* C-down: dodge (back flip, side rolls) */
    if ((gContHeld & 4) && obj->unk_4C.w == 0 && obj->unk_48 != -2 && obj->unk_48 != 1 && obj->unk_3C == 0 &&
        obj->unk_38 == 0) {
        obj->unk_7C = 1;
        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
        if (obj->unk_44 >= 31 && gCamera->unk_28 != 3) {
            turn = WrapAngleS16(D_80146074 - D_800BD2D0->unk_8);
            obj->unk_40 = 9;
            if (ABS(turn) > 0x6000) {
                ModelActor_RestartAnim(obj, 0x178, 0x180);
            } else if (turn < -0x2000) {
                ModelActor_RestartAnim(obj, 0x179, 0x180);
            } else if (turn > 0x2000) {
                ModelActor_RestartAnim(obj, 0x17A, 0x180);
            } else {
                ModelActor_SetAnim(obj, 0x17B, 0x180);
                obj->unk_40 = 0;
            }
            if (!(guRandom() & 1) && obj->unk_A4 != 0x17B) {
                Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->unk_FC, 0);
            }
            return;
        }
        if (IN_RANGE(obj->unk_A4, 0x178, 0x17C)) {
            ModelActor_SetAnim(obj, 0x17B, 0x180);
            obj->unk_40 = 0;
            return;
        }
        func_8003FD98(obj, 0x177, 0x180);
        obj->unk_40 = 7;
        return;
    }
    obj->unk_7C = 0;

    if (Hercules_Attack(obj)) {
        D_8017A8E0 = NULL;
        return;
    }
    if (obj->unk_38 != 0) {
        if (D_800BDD44 != 0) {
            Actor_Release(obj);
        }
        return;
    }
    if (obj->unk_48 == 1) {
        if (animDone) {
            func_8003FD98(obj, 0x13D, 0x100);
        }
        return;
    }
    if (obj->unk_48 == -2) {
        return;
    }
    if (D_80146104 != 0) {
        D_80146104--;
    } else {
        D_801460D8 = -1;
    }
    if (obj->unk_4C.w != 0 && ((Object *)obj->unk_4C.w)->unk_3C != -99) {
        holding = TRUE;
    }
    starting = FALSE;
    switch (D_801460D8) {
        case 0x15B:
            starting = TRUE;
            break;
        case 0x161:
            starting = TRUE;
        case 0x162:
        case 0x163:
            step = 6;
            break;
        case 0x167:
            starting = TRUE;
        case 0x168:
        case 0x169:
            step = 12;
            break;
    }

    /* A: grab, lift and throw */
    if ((gContHeld & 0x8000) || starting || holding) {
        if (D_800BDD44 != 0 && obj->unk_50 == 1) {
            /* throw */
            ModelActor_SetAnim(obj, step + 0x15A, 0x200);
            target = (Object *)obj->unk_4C.w;
            obj->unk_40 = 7;
            sfx = 0x37;
            if (target != NULL && target->unk_2C > 1000) {
                sfx = 0x38;
            }
            Audio_PlaySfxAt(sfx, 1, 4000.0f, obj->unk_FC, 0);
            return;
        }
        if (obj->unk_50 == 0) {
            target = NULL;
            if (obj->unk_4C.w != 0) {
                target = (Object *)obj->unk_4C.w;
            }
            switch (D_801460D8) {
                case 0x15B:
                case 0x161:
                case 0x167:
                    if (target == NULL) {
                        break;
                    }
                    if (IN_RANGE(target->type, 0x14, 0x1F)) {
                        if (target->unk_68 > 0) {
                            ModelActor_SetAnim(obj, 0x15C, 0x200);
                            obj->unk_40 = 7;
                            Obj_PickUp(target, obj);
                            D_801460D8 = 0x15C;
                            D_80146104 = 4;
                            return;
                        }
                        if (target->type == 0x20) {
                            if (target->unk_30 == 2) {
                                Obj_PutDown(obj, 0);
                            } else {
                                Obj_PutDown(obj, 1);
                            }
                        } else {
                            Obj_PutDown(obj, 1);
                        }
                        D_80146104 = 0;
                        D_801460D8 = -1;
                        break;
                    }
                    anim = step + 0x15C;
                    ModelActor_SetAnim(obj, anim, 0x200);
                    obj->unk_40 = 7;
                    Obj_PickUp(target, obj);
                    D_801460D8 = anim;
                    D_80146104 = 4;
                    return;
                case 0x15C:
                case 0x162:
                case 0x168:
                    if (target == NULL) {
                        break;
                    }
                    Obj_PickUp(target, obj);
                    anim = step + 0x15D;
                    func_8003FD98(obj, anim, 0x300);
                    obj->unk_40 = 11;
                    D_800C817C = 25000;
                    D_801460D8 = anim;
                    D_80146104 = 4;
                    if (target->unk_2C > 1000) {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x31, 1, 4000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x2F, 1, 4000.0f, obj->unk_FC, 0);
                    }
                    return;
                case 0x15D:
                case 0x163:
                case 0x169:
                    D_801460D8 = step + 0x15D;
                    D_80146104 = 2;
                    break;
                default:
                    if (obj->unk_4C.w != 0) {
                        Obj_PutDown(obj, 1);
                        D_80146104 = 0;
                        D_801460D8 = -1;
                    }
                    target = func_80031238(obj, 0xE, 0x38, 1400, 0x5000, 1);
                    Player_ChooseAttack(obj, target);
                    if (target == NULL) {
                        break;
                    }
                    if (D_800BDD44 != 0 && target->type == 0x22 && obj->unk_2C == 2 && obj->unk_48 != 1 &&
                        obj->unk_48 != -1 && target->unk_30 == 0) {
                        /* grab a ledge and hang from it */
                        ModelActor_SetAnim(obj, 0x146, D_80146068);
                        obj->unk_40 = 9;
                        obj->unk_FC[0] = target->unk_FC[0];
                        obj->unk_FC[1] = target->unk_FC[1];
                        obj->unk_FC[2] = target->unk_FC[2];
                        obj->unk_8 = target->unk_8;
                        obj->unk_FC[0] += func_8001C724(50, (obj->unk_8 + 0x8000) & 0xFFFF);
                        obj->unk_FC[2] += func_8001C6E4(50, (obj->unk_8 + 0x8000) & 0xFFFF);
                        obj->vel[0] = 0.0f;
                        obj->vel[1] = 0.0f;
                        obj->vel[2] = 0.0f;
                        obj->unk_5C = gDeltaTime * 128.0f;
                        obj->unk_FC[1] += gDeltaTime * 128.0f;
                        obj->unk_48 = -1;
                        obj->unk_60 = target->unk_38 - 150;
                        D_801460F8 = 0;
                        obj->unk_9C = target->unk_30;
                        Obj_SavePos(obj);
                        func_8002D430();
                        return;
                    }
                    if (IN_RANGE(target->type, 0x14, 0x21) && obj->unk_2C == 2) {
                        if (target->unk_4C.h[1] != 0 || D_800BDD44 == 0 || target->update == Obj_NoOp) {
                            break;
                        }
                        if (target->type < 0x1F) {
                            /* grab an enemy */
                            if (target->unk_68 <= 0) {
                                break;
                            }
                            func_8003FF54(obj, 0x15B, 300);
                            obj->unk_40 = 7;
                            D_801460D8 = 0x15B;
                            obj->unk_4C.w = (s32)target;
                            D_80146104 = 4;
                            return;
                        }
                        /* pick up a liftable object (type 0x20, size by unk_30) */
                        blocked = FALSE;
                        if (target->type == 0x20 && (target->unk_30 < 3 || target->unk_30 == 7) &&
                            gThrownObject != NULL && gThrownObject->type == target->type) {
                            if ((target->unk_30 < 3 && gThrownObject->unk_30 < 3) ||
                                (target->unk_30 == 7 && gThrownObject->unk_30 == target->unk_30)) {
                                blocked = TRUE;
                            }
                        }
                        if (blocked) {
                            break;
                        }
                        step = 0;
                        if (target->type == 0x20 && target->unk_30 >= 0) {
                            if (target->unk_30 < 3) {
                                step = 6;
                            } else if (target->unk_30 < 6) {
                                step = 12;
                            }
                        }
                        anim = step + 0x15B;
                        func_8003FF54(obj, anim, 300);
                        obj->unk_40 = 7;
                        obj->unk_4C.w = (s32)target;
                        D_801460D8 = anim;
                        D_80146104 = 4;
                        return;
                    }
                    if (target->type == 0x23 && obj->unk_2C == 2) {
                        /* push a block */
                        target->unk_30 = 1;
                        target->unk_60 = 5;
                        target->unk_9C = obj->unk_8;
                        func_8003FD98(obj, 0x151, 0x100);
                        obj->unk_40 = 7;
                        return;
                    }
                    break;
            }
        }
    }

    if (obj->unk_4C.w != 0 && obj->unk_50 == 0 && D_80146104 <= 0) {
        if (D_801460D8 < 0) {
            Obj_PutDown(obj, 1);
        } else {
            Obj_PutDown(obj, 0);
        }
    }
    if (!(D_800BDE08 & 7)) {
        found = Obj_FindNearest(obj, 0xE, 0x38, 1400, 1, 0);
        if (found != NULL) {
            D_800BCA34->unk_54 = (s32)found;
        }
    }
    if (obj->unk_54 == 0 && (gCamera->unk_28 == 1 || gCamera->unk_28 == 6)) {
        Camera_SetMode(gCamera, 2, 0);
    }

    /* movement animation */
    if (obj->unk_44 >= 6) {
        if (obj->unk_50 != 0) {
            target = (Object *)obj->unk_4C.w;
            step = 0;
            if (target->type == 0x20 && target->unk_30 >= 0) {
                if (target->unk_30 < 3) {
                    step = 6;
                } else if (target->unk_30 < 6) {
                    step = 12;
                }
            }
            ModelActor_SetAnim(obj, step + 0x15E, obj->unk_44 * 13);
            obj->unk_40 = 0;
            return;
        }
        if (step != 0 && obj->unk_4C.w != 0) {
            return;
        }
        if (obj->unk_44 >= 61) {
            func_8003FF54(obj, 0x159, obj->unk_44 * 4);
        } else if (obj->unk_44 >= 31) {
            if (obj->unk_A8 == 0x157 || obj->unk_A8 == 0x176) {
                func_80040014(obj, 0x158, obj->unk_44 * 8, 2, 1.0f);
                obj->unk_40 = 0;
                return;
            }
            func_8003FF54(obj, 0x158, obj->unk_44 * 8);
        } else {
            s32 walk;

            if (obj->unk_A8 == 0x156) {
                if (obj->unk_48 == -4) {
                    ModelActor_RestartAnim(obj, 0x176, obj->unk_44 * 13);
                } else {
                    ModelActor_RestartAnim(obj, 0x157, obj->unk_44 * 13);
                }
                obj->unk_40 = 0;
                return;
            }
            /* walk: 0x176 (bank-2 splash steps) while unk_48 is -4 */
            if (obj->unk_48 == -4) {
                walk = 0x176;
            } else {
                walk = 0x157;
            }
            func_8003FF54(obj, walk, obj->unk_44 * 13);
        }
    } else {
        if (obj->unk_50 != 0) {
            target = (Object *)obj->unk_4C.w;
            step = 0;
            if (target->type == 0x20 && target->unk_30 >= 0) {
                if (target->unk_30 < 3) {
                    step = 6;
                } else if (target->unk_30 < 6) {
                    step = 12;
                }
            }
            ModelActor_SetAnim(obj, step + 0x15F, 0x100);
            obj->unk_40 = 0;
            return;
        }
        if (step != 0 && obj->unk_4C.w != 0) {
            return;
        }
        if (obj->unk_54 == 0) {
            func_8003FF54(obj, 0x156, 0x100);
        }
    }
    obj->unk_40 = 0;
}
#else
INCLUDE_ASM("src/game/hercules", Hercules_Actions);
#endif

/* Jump: R (outside areas 0x18-0x2B and 0x37-0x3B, holding nothing and not dodging) starts a jump
 * from the ground (unk_48 0 or -3) with animation 0x13C and sound 0x2D, unless lifting or holding
 * a grabbed object; then applies gravity, weaker while the jump (unk_48 = 1) lasts and none
 * while climbing (unk_48 = -1). */
void Hercules_Jump(Object *obj) {
    D_801460DC = 0;
    if (!IN_RANGE(D_800BCC58, 0x18, 0x2C) && !IN_RANGE(D_800BCC58, 0x37, 0x3C) && obj->unk_38 == 0 &&
        obj->unk_7C == 0 && (gContPressed[0] & 0x10)) {
        D_801460DC = 1;
    }
#if defined(VERSION_P2000)
    /* L: high jump */
    if (obj->unk_3C == 0 && (gContPressed[0] & 0x20)) {
        gContPressed[0] &= ~0x20;
        D_801460DC = 2;
    }
#endif
    if (obj->unk_40 != 0) {
        D_801460DC = 0;
    }
    if (D_801460DC != 0 && (obj->unk_48 == 0 || obj->unk_48 == -3) && D_801460FC == 0 && obj->unk_50 == 0 &&
        obj->unk_4C.w == 0) {
#if defined(VERSION_P2000)
        if (D_801460DC == 2) {
            D_801460DC = 1;
            obj->vel[1] = 7600.0f;
        } else {
            obj->vel[1] = 3800.0f;
        }
        obj->unk_48 = 1;
        obj->unk_FC[1] += 1.0f;
#else
        obj->unk_48 = 1;
        obj->vel[1] = 3800.0f;
        obj->unk_FC[1] += 1.0f;
#endif
        func_8003FD98(obj, 0x13C, 0x100);
        obj->unk_40 = 0;
        Audio_PlaySfxAt(0x2D, 1, 4000.0f, obj->unk_FC, 0);
    }
    if (obj->unk_48 == 1) {
        obj->vel[1] += gDeltaTime * 475.0f;
    }
    if (obj->unk_48 != -1) {
        obj->vel[1] -= gDeltaTime * 11500.0f;
    }
}

/* Player update (unk_170) while in control: buttons (C-up toggles unk_3C, A: D_8014606C, B and Z
 * held counters; releasing a charged B swing plays 0x14F), stick speed unk_44 (0-82, capped
 * while carrying, in water or on coloured ground; the stick shakes by func_8001AB84), the
 * per-state movement step (Hercules_AnimMove), the collision scan, the jump, turning towards the
 * stick, the animation step (climbing 0x146-0x149), then combo windows, lifting (A mashed,
 * D_800C817C up to 100000), getting up and the actions (Hercules_Actions); floor handling: deadly
 * floors, water (unk_48 = -2), coloured ground (-3/-4, D_800BDCE0) with footprints and dust,
 * steep slopes, landing (0x142) and falls (scream from 4000), death, triggers, sectors and the
 * A-button dialog of a readable object ("DLOBJ_<area>_<n>"). */
void Hercules_Update(Object *obj) {
    Object *target;
    Object *held;
    s32 busy;
    s32 animDone;
    s32 landed;
    s32 stickX;
    s32 stickY;
    s32 tmp;
    s32 turn;
    s32 offset;
    f32 mag;
    f32 height;
    s32 unused1[16];
    u8 color[3];
    s32 unused2[7];

    if (gPauseScreen != 0) {
        return;
    }
    Obj_SavePos(obj);
    if (obj->unk_90 == 2) {
        D_801460E8++;
    } else {
        if (D_801460E8 > 300) {
            Audio_PlaySfxAt(0x90, 0, 0.0f, NULL, 0);
        }
        D_801460E8 = 0;
    }
    if ((gContHeld & 0xC000) && obj->unk_8C == 0) {
        obj->unk_3C = 0;
    } else if (obj->unk_3C == 0 && (gContPressed[0] & 8)) {
        obj->unk_3C = 1;
        gContPressed[0] &= ~8;
    }
    if (gContPressed[0] & 0x8000) {
        D_800BDD44 = 1;
        D_8014606C = 1;
    } else {
        D_800BDD44 = 0;
        D_8014606C = 0;
    }
    if ((gContHeld & 0x4000) && obj->unk_50 == 0 && obj->unk_7C == 0) {
        D_801460F0++;
    } else {
        D_801460F0 = 0;
        if (obj->unk_A4 == 0x14D || obj->unk_A4 == 0x14E) {
            /* B released while charging: swing */
            Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->unk_FC, 0);
            ModelActor_SetAnim(obj, 0x14F, 300);
            obj->unk_40 = 9;
            target = func_80031238(obj, 0xE, 0x25, 800, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
    }
    if (D_80146064 != 0) {
        D_801460EC = 1;
        D_80146064 = 0;
        D_800BDAC4 = D_800BD9C8;
        D_800BD9C8 = D_800BDE08;
    } else {
        D_801460EC = 0;
    }
    if (gContHeld & 0x2000) {
        D_801460D0++;
    } else {
        D_801460D0 = 0;
    }

    stickX = gContStickX[0];
    stickY = gContStickY[0];
    /* stick shake (func_8001AB84) */
    tmp = func_8001AB84();
    if (tmp != 0 && obj->unk_8C == 0) {
        stickX += RandRange(-tmp, tmp);
        stickY += RandRange(-tmp, tmp);
    }
    mag = sqrtf(stickX * stickX + stickY * stickY) * 0.925f;
    if (mag > 82.0f) {
        mag = 82.0f;
    }
    obj->unk_88 = mag;
    if (mag < 5.0f) {
        obj->unk_44 = 0;
    } else {
        if (mag > 5.0f && obj->unk_44 < 6) {
            obj->unk_44 = 5;
        }
        obj->unk_44 = obj->unk_44 + (mag - obj->unk_44) * gDeltaTime / 0.34f;
        if (obj->unk_44 > 82) {
            obj->unk_44 = 82;
        }
        if (obj->unk_44 < 0) {
            obj->unk_44 = 0;
        }
    }
    if (obj->unk_4C.w != 0) {
        if (obj->unk_44 > 30) {
            obj->unk_44 = 30;
        }
    } else {
        if (obj->unk_48 == -2) {
            if (obj->unk_44 > 30) {
                obj->unk_44 = 30;
            }
        } else if (obj->unk_48 == -3) {
            if (obj->unk_44 > 30) {
                obj->unk_44 = 45;
            }
        } else if (obj->unk_48 == -4) {
            if (obj->unk_44 > 22) {
                obj->unk_44 = 22;
            }
        }
    }
    if (obj->unk_44 >= 6) {
        D_800BC9E4 = 0;
    } else {
        if (D_800BC9E4 >= 0) {
            D_800BC9E4++;
        }
        obj->unk_44 = 0;
    }
    D_80146070 = iatan2(stickX, stickY);
    D_80146074 = gCamera->unk_8 + D_80146070;
    if (obj->unk_68 > 0) {
        obj->unk_68 -= 2;
        if (obj->unk_68 < 0) {
            obj->unk_68 = 0;
        }
    }
    switch (obj->unk_40) {
        case 7:
        case 11:
            obj->vel[0] = 0.0f;
            obj->vel[2] = 0.0f;
            Hercules_AnimMove(obj);
            busy = TRUE;
            D_8014606C = 0;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 9:
            Hercules_AnimMove(obj);
            busy = TRUE;
            D_8014606C = 0;
            break;
        case 0:
        default:
            busy = FALSE;
            break;
    }
    if (obj->unk_4C.w != 0 && (D_801460D8 == 0x163 || D_801460D8 == 0x169)) {
        busy = TRUE;
    }
    if (obj->unk_7C != 0 && (obj->unk_A4 == 0x177 || obj->unk_A4 == 0x17B)) {
        busy = TRUE;
    }
    Hercules_Spells(obj);
    if (obj->unk_8C != 0) {
        busy = TRUE;
    }
    D_801460FC = 0;
    if (gContPressed[0] & 0x4000) {
        D_801460FC = 1;
    }
    Hercules_Jump(obj);
    if (!busy) {
        if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
            if (obj->unk_44 >= 6) {
                if (obj->unk_48 == 0 || obj->unk_48 == -2 || obj->unk_48 == -4 || obj->unk_48 == -3) {
                    if (obj->unk_44 >= 31) {
                        obj->unk_8 = AngleApproach(D_80146074, obj->unk_8, 3);
                    } else if (obj->unk_44 >= 24) {
                        obj->unk_8 = AngleApproach(D_80146074, obj->unk_8, 6);
                    } else {
                        obj->unk_8 = AngleApproach(D_80146074, obj->unk_8, 2);
                    }
                } else {
                    turn = WrapAngleS16(D_80146074 - obj->unk_8);
                    if (turn < 0) {
                        turn = -turn;
                    }
                    if (turn < 0x4000) {
                        obj->unk_8 = AngleApproach(D_80146074, obj->unk_8, 12);
                    } else {
                        obj->unk_44 = 0;
                    }
                }
            }
        } else {
            obj->unk_44 = 0;
        }
        Obj_SetForwardSpeed(obj, obj->unk_44 * 16 + obj->unk_44 * 3);
    }
    func_80025A6C(obj);

    switch (obj->unk_40) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 7:
        case 8:
        case 9:
        case 10:
            if (obj->unk_A4 == 0x147) {
                /* climbing up */
                if (obj->unk_9C != 0) {
                    Hercules_Footsteps(obj, 0x31, 0);
                } else if (obj->unk_DC == 0) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x24, 1, 4000.0f, obj->unk_FC, 0);
                    obj->unk_DC = guRandom() % 32 + 40;
                }
                D_801460F8 = ModelActor_AnimOnce(obj);
                animDone = FALSE;
                if (D_800BDD44 == 0) {
                    if (obj->unk_5C >= obj->unk_60) {
                        ModelActor_SetAnim(obj, 0x149, 0x200);
                    }
                } else {
                    animDone = TRUE;
                    D_800BDD44 = 0;
                    gContPressed[0] ^= 0x8000;
                    obj->unk_48 = 0;
                }
            } else if (obj->unk_A4 == 0x148) {
                /* climbing down */
                if (obj->unk_9C != 0) {
                    Hercules_Footsteps(obj, 0x31, 0);
                } else if (obj->unk_DC == 0) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x24, 1, 4000.0f, obj->unk_FC, 0);
                    obj->unk_DC = guRandom() % 32 + 40;
                }
                D_801460F8 = ModelActor_AnimOnce(obj);
                animDone = FALSE;
                if (D_800BDD44 == 0) {
                    if (obj->unk_5C < 251) {
                        obj->unk_48 = 0;
                        animDone = TRUE;
                    }
                } else {
                    animDone = TRUE;
                    D_800BDD44 = 0;
                    gContPressed[0] ^= 0x8000;
                    obj->unk_48 = 0;
                }
            } else if (obj->unk_A4 == 0x146) {
                /* holding on */
                ModelActor_AnimLoop(obj);
                D_801460F8 = 1;
                animDone = FALSE;
                if (D_800BDD44 != 0) {
                    animDone = TRUE;
                    D_800BDD44 = 0;
                    gContPressed[0] ^= 0x8000;
                    obj->unk_48 = 0;
                }
            } else if (obj->unk_A4 == 0x149) {
                /* climbing over the top */
                if (obj->unk_9C != 0) {
                    Hercules_Footsteps(obj, 0x31, 0);
                } else if (obj->unk_DC == 0) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x24, 1, 4000.0f, obj->unk_FC, 0);
                    obj->unk_DC = guRandom() % 32 + 40;
                }
                animDone = ModelActor_AnimOnce(obj);
                if (animDone == 1) {
                    obj->unk_48 = 0;
                }
            } else if (obj->unk_A4 == 0x14D || obj->unk_A4 == 0x14E) {
                animDone = ModelActor_AnimLoop(obj);
            } else {
                if ((obj->unk_A4 == 0x14A || obj->unk_A4 == 0x14B) && obj->unk_4C.w != 0) {
                    Obj_PutDown(obj, 1);
                    D_80146104 = 0;
                    D_801460D8 = -1;
                }
                animDone = ModelActor_AnimOnce(obj);
            }
            break;
        case 11:
            animDone = FALSE;
            break;
        case 0:
        default:
            if (obj->unk_A4 == 0x13C) {
                animDone = ModelActor_AnimOnce(obj);
            } else {
                animDone = ModelActor_AnimLoop(obj);
            }
            break;
    }

    if (!animDone) {
        if ((obj->unk_A4 == 0x15A || obj->unk_A4 == 0x160 || obj->unk_A4 == 0x166) && obj->unk_124 >= 27.0f &&
            obj->unk_50 != 0) {
            /* throw what is carried */
            target = func_80031238(obj, 0xE, 0x1F, 800, 0x5000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
            Obj_Throw(obj);
            D_800C817C = 0;
            obj->unk_50 = 0;
        }
        switch (obj->unk_40) {
            case 1:
                if ((gContPressed[0] & 0x4000) && obj->unk_70 == 0 && obj->unk_124 >= 6.0f) {
                    obj->unk_40 = 2;
                }
                break;
            case 3:
                if ((gContPressed[0] & 0x4000) && obj->unk_70 == 0 && obj->unk_124 >= 14.0f) {
                    obj->unk_40 = 4;
                }
                break;
            case 2:
            case 4:
                func_8006C794(obj);
                break;
            case 11:
                /* lifting: A mashed fills D_800C817C up to 100000 */
                held = (Object *)obj->unk_4C.w;
                if (held->unk_3C != -99 && ModelActor_AnimOnce(obj) == 1) {
                    D_800C817C = 100000;
                }
                if (D_800C817C >= 100000) {
                    obj->unk_50 = 10;
                    obj->unk_54 = 0;
                    gTargetMarker->unk_54 = 0;
                    offset = 0;
                    if (held->type == 0x20) {
                        if (held->unk_30 >= 0) {
                            if (held->unk_30 < 3) {
                                offset = 6;
                            } else if (held->unk_30 < 6) {
                                offset = 12;
                            }
                        }
                    }
                    ModelActor_SetAnim(obj, offset + 0x15F, 0x100);
                    obj->unk_40 = 0;
                } else if (held->unk_3C == -99) {
                    D_800C817C = func_8000BF78(0, 0x8000, D_800C817C, held->unk_2C);
                    func_8003FB64(obj, D_800C817C / 100000.0f);
                }
                if (D_800C817C == 0) {
                    if (obj->unk_4C.w != 0) {
                        if (held->type == 0x20) {
                            if (held->unk_30 == 2) {
                                Obj_PutDown(obj, 0);
                            } else {
                                Obj_PutDown(obj, 1);
                            }
                        } else {
                            Obj_PutDown(obj, 1);
                        }
                    }
                    D_800C817C = 0;
                    obj->unk_50 = 0;
                    Hercules_Actions(obj, animDone);
                }
                break;
            case 10:
                if (obj->unk_48 == 0) {
                    if (obj->unk_44 >= 6) {
                        Hercules_Actions(obj, animDone);
                    } else {
                        /* hold the pose at frame 32 */
                        if (obj->unk_124 < 32.0f) {
                            func_800400D8(obj, obj->unk_A4, 0x180, 32.0f, 1.0f);
                        }
                        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
                        obj->unk_FC[0] = obj->unk_160[0];
                        obj->unk_FC[1] = obj->unk_160[1];
                        obj->unk_FC[2] = obj->unk_160[2];
                    }
                }
                break;
            case 7:
            case 9:
                break;
            case 0:
            default:
                Hercules_Actions(obj, animDone);
                break;
        }
    } else {
        if (obj->unk_A4 == 0x13F) {
            ModelActor_SetAnim(obj, 0x141, 0x100);
            return;
        }
        if (obj->unk_A4 == 0x13E) {
            ModelActor_SetAnim(obj, 0x140, 0x100);
            return;
        }
        if (obj->unk_A4 == 0x15B || obj->unk_A4 == 0x161 || obj->unk_A4 == 0x167) {
            /* lifted in area 0: fires the trigger D_80151F2C once gDialogVars.unk_4 is 1 */
            if (D_800BCC58 == 0 && ((Object *)obj->unk_4C.w)->unk_3C == -99 &&
                gTriggers[D_80151F2C].unk_C == 0 && gDialogVars.unk_4 == 1) {
                gTriggers[D_80151F2C].unk_C = gDialogVars.unk_4;
            }
        } else if (obj->unk_A4 == 0x140 || obj->unk_A4 == 0x141) {
            /* got up */
            D_800C818C = 30;
            D_800BD9DC = 1;
            obj->unk_84 = 0;
        }
        Hercules_Actions(obj, animDone);
    }

    if (obj->unk_50 != 0) {
        held = (Object *)obj->unk_4C.w;
        if (held != NULL && held->type == 0x20 && held->unk_30 == 2) {
            obj->unk_128 = 350.0f;
        } else {
            obj->unk_128 = 200.0f;
        }
        obj->unk_12C = 400.0f;
    } else {
        obj->unk_128 = 100.0f;
        obj->unk_12C = 300.0f;
    }
    gFloorY = obj->unk_138;
    landed = Obj_MoveAndLand(obj, 0);
    obj->unk_138 = gFloorY;
    obj->unk_13C[0] = gFloorNormal[0];
    obj->unk_13C[1] = gFloorNormal[1];
    obj->unk_13C[2] = gFloorNormal[2];
    if (D_800BDA10 != NULL) {
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 3);
        Rumble_SendCmd(4, 0);
    }
    D_800BCC74 = (Object *)gWallObject;
    if (gWallObject != 0 && ((Object *)gWallObject)->unk_8C == -999) {
        Obj_TakeDamage(NULL, obj, 99999);
    }
    if (landed && obj->unk_48 == 1) {
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 4);
        Rumble_SendCmd(4, 0);
        func_8003FD98(obj, 0x142, 0x100);
        obj->unk_40 = 7;
        if (D_800BDB2C != -50) {
            if (obj->unk_9C != 0) {
                obj->unk_9C = 0;
                Audio_PlaySfxAt(0x29, 1, 4000.0f, obj->unk_FC, 0);
            }
            if (D_800BDCE0 != NULL) {
                Actor_PlayFootstep(obj, 0x4D);
            } else if (gFloorObject != NULL) {
                Actor_PlayFootstep(obj, gFloorObject->unk_D8);
            } else {
                Actor_PlayFootstep(obj, D_800BCCCC);
            }
        }
    }
    obj->unk_130 = 125.0f;
    color[2] = 0;
    color[1] = 0;
    color[0] = 0;
    if (D_800BDCE0 != NULL) {
        color[0] = D_800BDCE0->unk_48;
        color[1] = D_800BDCE0->unk_4C.w;
        color[2] = D_800BDCE0->unk_50;
    }
    if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
        color[0] = 0xFF;
        color[1] = 0xFF;
        color[2] = 0xFF;
    } else {
        obj->unk_130 = 0.0f;
    }
    if (gFloorObject != NULL) {
        if (gFloorObject->unk_8C == -999) {
            obj->unk_48 = 0;
            Obj_TakeDamage(NULL, obj, 99999);
        } else if (gFloorObject->unk_8C == -998) {
            if (obj->unk_48 != -2 && obj->unk_48 == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Audio_PlaySfxAt(0x80, 0, 6000.0f, obj->unk_FC, 0);
                func_8007DF00(obj, color, 1);
                func_8007DA5C(obj, color);
            }
            obj->unk_40 = 0;
            obj->unk_48 = -2;
        } else if (D_800BDCE0 != NULL) {
            if (obj->unk_48 != -4 && obj->unk_48 != -3 && obj->unk_48 == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                func_8007DF00(obj, color, 1);
                func_8007DA5C(obj, color);
            }
            obj->unk_48 = -3;
        } else if (obj->unk_48 == -3 || obj->unk_48 == -2 || obj->unk_48 == -4) {
            obj->unk_48 = 0;
        }
        if (obj->unk_13C[1] < 0.8) {
            /* too steep: slide */
            if (obj->unk_4C.w != 0) {
                tmp = obj->unk_8;

                obj->unk_8 = (tmp + 0x8000) & 0xFFFF;
                Obj_PutDown(obj, 1);
                obj->unk_8 = tmp;
                D_80146104 = 0;
                D_801460D8 = -1;
            }
            obj->unk_48 = 1;
            ModelActor_SetAnim(obj, 0x13D, 0x100);
            Player_Slide(obj);
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
        }
        if (gFloorObject != NULL && obj->unk_B4 > 0) {
            D_800BDB2C = 0;
        }
    }
    if (obj->unk_48 == -2) {
        obj->unk_130 = 0.0f;
        if (obj->unk_44 >= 6) {
            Obj_PutDown(obj, 1);
            func_8003FF54(obj, 0x172, obj->unk_44 * 9);
        } else {
            func_8003FF54(obj, 0x173, 0x100);
        }
    }
    if (D_800BDCE0 != NULL && (color[0] != 0xFF || color[1] != color[0] || color[2] != color[1]) &&
        gFloorObject != NULL) {
        obj->unk_48 = -4;
    }
    if (obj->unk_48 == -3 || obj->unk_48 == -2 || obj->unk_48 == -4) {
        if (obj->unk_44 >= 6 && (obj->unk_48 != -4 || obj->unk_7C == 0)) {
            func_8007DBB8();
            if (obj->unk_44 >= 36) {
                if (!(D_800BDE08 & 1)) {
                    func_8007DA5C(obj, color);
                }
                if (obj->unk_48 != -4 && !(D_800BDE08 & 3)) {
                    func_8007DF00(obj, color, 0);
                }
            } else if (obj->unk_44 >= 11) {
                if (!(D_800BDE08 & 3)) {
                    func_8007DA5C(obj, color);
                }
                if (obj->unk_48 != -4 && !(D_800BDE08 & 7)) {
                    func_8007DF00(obj, color, 0);
                }
            } else {
                if (!(D_800BDE08 & 7)) {
                    func_8007DA5C(obj, color);
                }
                if (obj->unk_48 != -4 && !(D_800BDE08 & 0xF)) {
                    func_8007DF00(obj, color, 0);
                }
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 2);
            Rumble_SendCmd(4, 0);
        } else {
            func_8007DBE4(obj, color);
            if (!(D_800BDE08 & 0x1F)) {
                func_8007DA5C(obj, color);
            }
        }
        Hercules_Footsteps(obj, 0x4D, 0);
    } else {
        func_8007DBB8();
        if (gFloorObject != NULL) {
            Hercules_Footsteps(obj, gFloorObject->unk_D8, 0);
        }
    }
    if (obj->unk_48 >= 0 || obj->unk_48 == -3 || obj->unk_48 == -4) {
        if (landed) {
            if (obj->unk_48 == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                func_8003FD98(obj, 0x142, 0x100);
                obj->unk_40 = 7;
            }
            func_8000BF04(obj, obj->unk_138);
        } else if ((obj->unk_40 == 0 || obj->unk_7C != 0) && obj->unk_FC[1] - obj->unk_138 > 500.0f) {
            if (obj->unk_48 == 0) {
                obj->unk_48 = 1;
                func_8003FD98(obj, 0x13D, 0x100);
                if (obj->unk_7C != 0) {
                    obj->unk_40 = 0;
                }
            }
            height = obj->unk_FC[1] - obj->unk_138;
            if (height > 4000.0f) {
                obj->unk_9C = 1;
                if (D_800BDB2C > 50) {
                    if (D_800BDE50 != NULL && D_800BDE50->unk_8C == -999) {
                        Camera_SetMode(gCamera, 0xC, 0);
                    }
                    Audio_PlaySfxAt(0x28, 1, 7000.0f, obj->unk_FC, 0);
                    D_800BDB2C = -50;
                }
                if (D_800BDB2C != -50) {
                    D_800BDB2C += D_800A9528;
                }
            } else if (height > 700.0f) {
                obj->unk_9C = 1;
            }
        }
        Hercules_ScanContacts(obj);
    } else if (obj->unk_48 == -2 && D_800BCC58 == 0xC) {
        Hercules_ScanContacts(obj);
    }
    if (obj->unk_B4 <= 0) {
        obj->unk_B4 = 0;
        Obj_SavePos(obj);
        Hercules_Die(obj);
        if (gSkyObject != NULL) {
            gSkyObject->unk_90 = 0;
        }
        obj->unk_28 = 0;
        if (obj->unk_4C.w != 0) {
            Obj_PutDown(obj, 1);
        } else {
            Obj_Release(obj);
        }
        D_800C817C = 0;
        return;
    }
    if (obj->unk_4C.w != 0) {
        D_800BDD44 = 0;
    }
    Trigger_Update(0);
    Hercules_UpdateSector(obj);
    if (D_8014606C != 0 && D_801460CC != NULL && obj->unk_B4 != 0) {
        obj->vel[0] = obj->vel[2] = 0.0f;
        sprintf(D_800BD9E8, "DLOBJ_%s_%d", strupr(gLevelTable[D_800BCC58].name), D_801460CC->unk_40);
        Dialog_LoadByName(D_800BD9E8);
        D_801460CC = NULL;
    }
}

/* Sector change: finds the sector the character stands in (unk_80); entering a camera sector
 * (kind 1) starts its camera path (unk_30 0: walk the path unk_60 under Hercules_WalkPath) or fixed
 * camera (unk_30 1); kind 3 sets D_800BD2D4; leaving all sectors restores the follow camera. */
void Hercules_UpdateSector(Object *obj) {
    s32 prev = obj->unk_80;
    s32 i;
    Object *cam;

    Obj_UpdateSector(obj, obj->unk_FC[0], obj->unk_FC[2]);
    if (prev == obj->unk_80) {
        return;
    }
    if (obj->unk_80 >= 0) {
        if (gSectors[obj->unk_80].unk_08 == 1) {
            for (i = 0; i < gGenObjCameraCount; i++) {
                cam = gGenObjCameras[i];
                if (cam->unk_2C == gSectors[obj->unk_80].id) {
                    switch (cam->unk_30) {
                        case 0:
                            Camera_SetMode(gCamera, 0xC, 0);
                            obj->unk_5C = 0;
                            obj->unk_60 = gSectors[obj->unk_80].id - 1;
                            if (obj->unk_60 < 0) {
                                fatal_error("Camera index: %d referes to invalid path.\n",
                                            gSectors[obj->unk_80].id);
                            }
                            obj->unk_170 = Hercules_WalkPath;
                            break;
                        case 1:
                            D_800BCCA4 = cam;
                            D_800BDD20 = D_800BD2D0;
                            gCamera->unk_2C = (s32)D_800BD2D0;
                            gCamera->unk_80 = (s32)cam;
                            gCamera->unk_34 = 0;
                            Camera_SetMode(gCamera, 0xA, 0);
                            break;
                    }
                    break;
                }
            }
        }
        if (gSectors[obj->unk_80].unk_08 == 3) {
            D_800BD2D4 = gSectors[obj->unk_80].unk_0C;
        }
        Camera_SetSectorPreset(gSectors[obj->unk_80].id);
    } else {
        D_800BCCA4 = NULL;
        if (gCamera->unk_28 != 9) {
            gCamera->unk_28 = -1;
            ModifyCamera(0);
            Camera_SetMode(gCamera, 2, 0);
        }
    }
}

/* Collision scan of the player against every object, with the attack of the current animation
 * (frames of the punches 0x153-0x155, kicks 0x14F/0x150, 0x170/0x171, the swing of a held object
 * 0x174): enemy contact handlers (hit sound, hit taken: Hercules_TakeHit, or a guarded hit while
 * unk_7C), then the nearest object to interact with in front and its icon in unk_34. */
#ifdef NON_MATCHING
/* NON_MATCHING: register allocation: `sel` is spilled to the stack instead of `reach` (code
 * otherwise the same). */
s32 Hercules_ScanContacts(Object *obj) {
    s32 range[3];
    Object *first;
    Object *end;
    s32 reach;
    s32 best;
    s32 health;
    s32 knockDown;
    s32 flag;
    s32 canBlock;
    Object *o;
    Object *sel;
    s32 damage;
    s32 force;
    s32 push;
    s32 hit;
    s32 sfx;
    s32 dist;

    best = 9999;
    knockDown = 0;
    flag = 0;
    D_801460CC = NULL;
    first = Obj_First(0);
    end = Obj_End(0);
    damage = 0;
    reach = 50;
    canBlock = 1;
    range[0] = 0;
    range[1] = 0;
    range[2] = 0;
    force = 0;
    push = 0;
    switch (obj->unk_A4) {
        case 0x13E:
        case 0x13F:
        case 0x140:
        case 0x141:
            /* knocked down */
            return 0;
        case 0x155:
            if (!(obj->unk_124 < 23.0) && obj->unk_124 < 30.0) {
                damage = 21;
                force = 35;
                reach = 300;
                range[0] = 300;
                range[1] = 525;
                range[2] = 300;
                func_80081BA8(obj, D_800BCC74);
            }
            /* fallthrough */
        case 0x154:
            if (!(obj->unk_124 < 14.0) && obj->unk_124 < 18.0) {
                damage = 14;
                force = 35;
                reach = 300;
                range[0] = 300;
                range[1] = 500;
                range[2] = 300;
                if (D_800BCC74 != NULL) {
                    if (D_8017A8E0 != NULL && D_8017A8E0->unk_90 != 0x154) {
                        D_8017A8E0 = NULL;
                    }
                    func_80081BA8(obj, D_800BCC74);
                }
            }
            /* fallthrough */
        case 0x153:
            if (!(obj->unk_124 < 6.0) && obj->unk_124 < 10.0) {
                damage = 14;
                force = 35;
                reach = 300;
                range[0] = 300;
                range[1] = 500;
                range[2] = 300;
                func_80081BA8(obj, D_800BCC74);
            }
            push = 1;
            break;
        case 0x150:
            if (!(obj->unk_124 < 9.0) && obj->unk_124 < 25.0) {
                damage = 50;
                force = 25;
                reach = 325;
                range[0] = 325;
                range[1] = 500;
                range[2] = 325;
                func_80081BA8(obj, D_800BCC74);
            }
            push = 1;
            knockDown = 1;
            break;
        case 0x14F:
            if (!(obj->unk_124 < 4.0) && obj->unk_124 < 12.0) {
                damage = 100;
                force = 25;
                reach = 325;
                range[0] = 325;
                range[1] = 500;
                range[2] = 325;
                func_80081BA8(obj, D_800BCC74);
            }
            push = 1;
            knockDown = 1;
            break;
        case 0x171:
            if (!(obj->unk_124 < 20.0) && obj->unk_124 < 71.0) {
                damage = 75;
                force = 35;
                reach = 375;
                range[0] = 375;
                range[1] = 500;
                range[2] = 375;
                func_80081BA8(obj, D_800BCC74);
            }
            push = 1;
            knockDown = 1;
            flag = 1;
            canBlock = 0;
            break;
        case 0x170:
            if (!(obj->unk_124 < 4.0) && obj->unk_124 < 16.0) {
                damage = 18;
                force = 20;
                reach = 375;
                range[0] = 375;
                range[1] = 500;
                range[2] = 375;
                func_80081BA8(obj, D_800BCC74);
            }
            push = 1;
            knockDown = 0;
            flag = -1;
            break;
        case 0x174:
            /* hitting with the held object breaks it */
            if (obj->unk_38 != 0 && !(obj->unk_124 < 1.0) && obj->unk_124 < 7.0 &&
                Obj_TakeDamage(obj, (Object *)obj->unk_38, 15)) {
                ((Object *)obj->unk_38)->unk_4C.w = 5;
                Actor_Release(obj);
            }
            break;
    }

    sel = NULL;
    obj->unk_120 = reach;
    if (obj->unk_7C != 0) {
        push = 1;
    }
    for (o = first; o <= end; o++) {
        hit = 0;
        sfx = -1;
        health = obj->unk_B4;
        switch (o->type) {
            case 0x15:
                hit = Minotaur_Collide(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x16:
                hit = Cyclops_Collide(o, obj, range, reach, damage, force, push, knockDown, flag);
                break;
            case 0x18:
                hit = func_8004E72C(o, obj, range, reach, damage, force, push, knockDown, flag, canBlock);
                break;
            case 0x19:
                hit = Thief_Contact(o, obj, range, reach, damage, force, push, knockDown, flag);
                break;
            case 0xF:
                hit = func_80055308(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x1E:
                hit = Townsperson_Hit(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x1B:
                hit = func_80057144(o, obj, range, reach, damage, force, push, knockDown, flag);
                break;
            case 0x40:
                if (obj->unk_A4 == 0x14F) {
                    /* a kick stops a pushed block */
                    if ((Object *)gWallObject == o && o->unk_C0 != 0 && o->update != Obj_NoOp) {
                        o->unk_78 = 0;
                        o->unk_28 = 0;
                        o->unk_30 = 0;
                        if (o->unk_50 != 0) {
                            o->unk_170 = Spawner_Update;
                        }
                    }
                    hit = Spawner_Contact(o, obj, damage, force, flag);
                    sfx = 0x75;
                }
                break;
            case 0x41:
                hit = func_8003266C(o, obj, damage, force, flag);
                break;
            case 0x46:
                hit = Pickup_Contact(o, obj);
                break;
            case 0x39:
                hit = func_80033938(o, obj);
                sfx = 0x78;
                break;
            case 0x3E:
                hit = func_80033A1C(o, obj);
                break;
            case 0x10:
                hit = Witch_Contact(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x11:
                hit = Harpy_Contact(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x20:
                hit = func_800349A0(o, obj, range, reach, 0);
                sfx = 0x75;
                break;
            default:
                if (o->type >= 0x26 && o->type < 0x3D) {
                    Npc_PushOut(o, obj);
                }
                break;
        }
        if (hit & 1) {
            if ((obj->unk_DC == 0) & (sfx != -1)) {
                Audio_PlaySfxAt(sfx, 0, 4000.0f, obj->unk_FC, 0);
                obj->unk_DC = 9;
            }
            if (obj->unk_40 == 9) {
                obj->unk_40 = 7;
            }
        }
        if (obj->unk_7C != 0) {
            /* guarding: chip damage only */
            obj->unk_28 = 0;
            obj->unk_30 = 0;
            if ((hit & 2) && obj->unk_DC == 0) {
                obj->unk_7C = 0;
                Obj_TakeDamage(NULL, obj, 10);
                obj->unk_7C = 1;
                func_8007D724(obj->unk_FC[0], obj->unk_FC[1] + obj->unk_12C - 50.0f, obj->unk_FC[2]);
                Audio_PlaySfxAt(guRandom() % 2 + 0x86, 0, 4000.0f, obj->unk_FC, 0);
                obj->unk_DC = 6;
            }
        } else if ((hit & 2) && obj->unk_8C == 0) {
            if (obj->unk_DC == 0) {
                Audio_PlaySfxAt(guRandom() % 3 + 0x2A, 1, 4000.0f, obj->unk_FC, 0);
                obj->unk_DC = 6;
            }
            Hercules_TakeHit(o, obj, health);
        }
        if (obj->unk_50 != 0) {
            continue;
        }
        if (o->type >= 0x14 && o->type < 0x3A) {
            if (o->type == 0x39) {
                dist = Obj_Distance(obj, o, 1, 1);
                if ((dist <= o->unk_54 + 100) & (dist < best)) {
                    if (Obj_FacingEachOther(obj, o, 0x5000)) {
                        best = dist;
                        sel = o;
                    }
                }
            } else if (o->type == 0x22) {
                if (o->unk_30 == 0) {
                    dist = Obj_Distance(obj, o, 1, 1);
                    if ((dist <= o->unk_54) & (dist < best)) {
                        if (Obj_InView(obj, o, 0x5000, 0)) {
                            best = dist;
                            sel = o;
                        }
                    }
                }
            } else {
                if (o->type == 0x18 && o->unk_130 == 0.0f) {
                    dist = Obj_Distance(obj, o, 0, 1);
                } else {
                    dist = Obj_Distance(obj, o, 1, 1);
                }
                if ((dist <= o->unk_54) & (dist < best)) {
                    if (Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            }
        } else if (o->type == 0x48 || o->type == 3) {
            if (o->unk_40 > 0 && o->unk_50 > 0) {
                dist = Vec3_Distance(obj->unk_FC, o->unk_FC);
                if ((dist <= o->unk_50) & (dist <= best)) {
                    if (o->unk_4C.w != 0 || Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            } else if (o == (Object *)D_801517EC || o == (Object *)D_801517F0) {
                dist = Obj_Distance(obj, o, 1, 1);
                if ((dist <= o->unk_54) & (dist <= best)) {
                    if (Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            }
        }
    }

    if (obj->unk_50 != 0) {
        sel = (Object *)obj->unk_4C.w;
    }
    obj->unk_34 = -1;
    if (sel == NULL) {
        return 0;
    }
    switch (sel->type) {
        case 0x18:
            if (sel->unk_170 == func_8004F9DC) {
                obj->unk_34 = 0x10;
                break;
            }
            /* fallthrough */
        case 0x15:
        case 0x19:
        case 0x1B:
            if (sel->unk_58 == -5) {
                if (obj->unk_50 != 0) {
                    obj->unk_34 = 0x14;
                } else {
                    obj->unk_34 = 0xF;
                }
            }
            break;
        case 0x1E:
            if (sel->unk_60 == -5) {
                if (obj->unk_50 != 0) {
                    obj->unk_34 = 0x14;
                    break;
                }
                obj->unk_34 = 0xF;
                if (D_800BCC58 == 0 && gTriggers[D_80151EBC].done == 0 && gTriggers[D_80151818].done == 0) {
                    gTriggers[D_80151EBC].unk_C = 1;
                }
            }
            break;
        case 0x16:
            if (sel->unk_A4 == 0xB1 || sel->unk_A4 == 0xA9) {
                obj->unk_34 = 0x10;
            }
            break;
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x2A:
        case 0x2B:
        case 0x2C:
        case 0x2D:
        case 0x2F:
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x34:
        case 0x35:
        case 0x36:
        case 0x37:
            obj->unk_34 = 0x10;
            break;
        case 0x20:
            if (obj->unk_50 != 0) {
                obj->unk_34 = 0x14;
                if (D_800BCC58 == 0 && sel->unk_3C == -1 && gTriggers[D_80151EC8].unk_C == 0 &&
                    gDialogVars.unk_4 == 1) {
                    gTriggers[D_80151EC8].unk_C = gDialogVars.unk_4;
                }
                break;
            }
            if (D_800BCC58 == 0) {
                if (sel->unk_3C == -99) {
                    if (gTriggers[D_80151EB8].unk_C == 0) {
                        gTriggers[D_80151EB8].unk_C = 1;
                    }
                } else if (sel->unk_3C == -1) {
                    if (gTriggers[D_80151EC0].unk_C == 0) {
                        gTriggers[D_80151EC0].unk_C = 1;
                    }
                }
            }
#if defined(VERSION_PAL)
            if (sel->unk_30 < 3) {
                if (gThrownObject == NULL || gThrownObject->type != 0x20 || gThrownObject->unk_30 >= 3) {
                    obj->unk_34 = 0xF;
                }
            } else if (sel->unk_30 != 7 || gThrownObject == NULL || gThrownObject->type != 0x20 ||
                       gThrownObject->unk_30 != sel->unk_30) {
                obj->unk_34 = 0xF;
            }
#else
            if (sel->unk_30 < 3) {
                if (D_800BDA58[sel->unk_30]->update == Obj_NoOp) {
                    obj->unk_34 = 0xF;
                }
            } else if (sel->unk_30 != 7 || D_800BDA54->update == Obj_NoOp) {
                obj->unk_34 = 0xF;
            }
#endif
            break;
        case 0x22:
            obj->unk_34 = 0x11;
            if (D_800BCC58 == 0 && gTriggers[D_80151820].unk_C == 0) {
                gTriggers[D_80151820].unk_C = 1;
            }
            break;
        case 0x23:
            obj->unk_34 = 0x12;
            if (D_800BCC58 == 0 && gTriggers[D_80151F34].unk_C == 0) {
                gTriggers[D_80151F34].unk_C = 1;
            }
            break;
        case 0x39:
            obj->unk_34 = 0x15;
            break;
        case 0x3:
        case 0x48:
            obj->unk_34 = 0x15;
            D_801460CC = sel;
            break;
    }
    return 0;
}
#else
INCLUDE_ASM("src/game/hercules", Hercules_ScanContacts);
#endif

/* Update of a falling piece (func_8007059C): falls; on landing either turns into a model actor
 * (slot unk_30 * 2 + 0x41, animation unk_30 + 3, update func_8000E438) or rests (func_8000D5E0). */
void func_80070424(Object *obj) {
    Object *actor;
    s32 landed;

    Obj_SavePos(obj);
    obj->vel[1] -= gDeltaTime * 11500.0f;
    func_80025A6C(obj);
    gFloorY = obj->unk_138;
    landed = Obj_MoveAndLand(obj, 1);
    obj->unk_138 = gFloorY;
    if (landed) {
        obj->unk_FC[1] = gFloorY;
        if (guRandom() & 1) {
            obj->update = Obj_NoOp;
            obj->unk_170 = Obj_NoOp;
            actor = ModelActor_Create(obj->unk_30 * 2 + 0x41, obj->unk_FC[0], obj->unk_FC[1], obj->unk_FC[2]);
            actor->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            actor->unk_8 = obj->unk_8;
            actor->unk_C = obj->unk_C;
            actor->unk_4 = obj->unk_4;
            ModelActor_RestartAnim(actor, obj->unk_30 + 3, 0x100);
            actor->update = ModelActor_Draw;
            actor->unk_18 = 0xFF;
            actor->unk_170 = func_8000E438;
            actor->unk_2C = 0;
            obj->destroy(obj);
        } else {
            func_8000D5E0(obj, 30, 10);
        }
    }
}

/* Drops 6 pieces of model slot 0x64 and 8 of slot 0x63 (object type 0x45, update
 * func_80070424) from above the camera around `obj`, with func_8007B4B8's effect and sound 0x17. */
#ifdef NON_MATCHING
/* NON_MATCHING: store scheduling of the piece fields (13 instructions). */
void func_8007059C(Object *obj) {
    Object *piece;
    s32 i;

    func_8007B4B8(obj);
    for (i = 0; i < 6; i++) {
        piece = func_80026748(0x64);
        piece->unk_C0 = 0;
        piece->unk_8 = RandRange(0, 0x8000);
        piece->unk_FC[0] = obj->unk_FC[0] + RandRange(-900, 900);
        piece->unk_FC[1] = gCamera->unk_FC[1] + RandRange(10, 2300);
        piece->unk_FC[2] = obj->unk_FC[2] + RandRange(-900, 900);
        piece->priority = 2;
        piece->unk_30 = 1;
        piece->unk_18 = 0xFF;
        piece->unk_170 = func_80070424;
        piece->unk_138 = piece->unk_FC[1];
        piece->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
        piece->type = 0x45;
        piece->vel[0] = RandRange(0, 50);
        piece->vel[1] = 0.0f;
        piece->vel[2] = RandRange(0, 50);
    }
    for (i = 0; i < 8; i++) {
        piece = func_80026748(0x63);
        piece->unk_C0 = 0;
        piece->unk_8 = RandRange(0, 0x8000);
        piece->unk_FC[0] = obj->unk_FC[0] + RandRange(-900, 900);
        piece->unk_FC[1] = gCamera->unk_FC[1] + RandRange(10, 2300);
        piece->unk_FC[2] = obj->unk_FC[2] + RandRange(-900, 900);
        piece->priority = 2;
        piece->unk_170 = func_80070424;
        piece->unk_30 = 0;
        piece->unk_18 = 0xFF;
        piece->unk_138 = piece->unk_FC[1];
        piece->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
        piece->type = 0x45;
        piece->vel[0] = RandRange(0, 120);
        piece->vel[1] = 0.0f;
        piece->vel[2] = RandRange(0, 120);
    }
    Audio_PlaySfxAt(0x17, 2, 7000.0f, obj->unk_FC, 0);
}
#else
INCLUDE_ASM("src/game/hercules", func_8007059C);
#endif

/* Magic items on the C buttons (in magic mode unk_3C, standing, not carrying): C-up item 60,
 * C-down 62, C-left 59, C-right 61 (counts in gItems) play the casting animation 0x16E/0x16F/
 * 0x16C/0x16D and arm a spell (D_800B6AD0 frames of wind-up, then D_800B6ADC is called and the
 * spell lasts unk_8C = D_800B6AE0 frames): while it lasts, enemies within D_800B6AE4 of the
 * player (D_800B6AE8 set) or the enemies in view D_800BCC60 (once) take D_800B6AD8 damage, or
 * are put in the state of func_80034EFC (D_800B6AEC set). No charge left: sound 0x80. */
void Hercules_Spells(Object *obj) {
    Object *o;
    s32 i;

    if (obj->unk_8C != 0) {
        obj->unk_8C--;
        if (D_800B6AE8 == 0) {
            return;
        }
        for (o = gObjPoolStart; o < gObjPoolEnd; o++) {
            if (IN_RANGE(o->type, 0xE, 0x1F)) {
                if (o->unk_B4 > 0 && (o->unk_4C.w & 0xFFFF) < 2 && o->unk_E0 == 0 &&
                    Obj_Distance(o, obj, 0, 1) < D_800B6AE4) {
                    switch (o->type) {
                        case 0x15:
                            o->unk_E0 = 1;
                            o->unk_30 = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Minotaur_Collide(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                            } else {
                                func_80034EFC(o, D_800B6AD8);
                            }
                            break;
                        case 0x16:
                            o->unk_E0 = 1;
                            o->unk_30 = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Cyclops_Collide(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1, 1);
                            } else {
                                func_80034EFC(o, D_800B6AD8);
                            }
                            break;
                        case 0x18:
                            if (o->unk_170 != func_8004F9DC) {
                                o->unk_E0 = 1;
                                func_8005075C(o, D_800B6AD8, D_800B6AEC, D_800B6AF0);
                            }
                            break;
                        case 0x19:
                            o->unk_E0 = 1;
                            o->unk_30 = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Thief_Contact(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1, 1);
                            } else {
                                func_80034EFC(o, D_800B6AD8);
                            }
                            break;
                        case 0xF:
                            o->unk_E0 = 1;
                            o->unk_30 = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                o->unk_58 = D_800B6AE0;
                                func_80055308(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                            } else {
                                func_80034EFC(o, D_800B6AD8);
                            }
                            break;
                        case 0x1E:
                            o->unk_E0 = 1;
                            Townsperson_Hit(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                            break;
                        case 0x1B:
                            o->unk_E0 = 1;
                            o->unk_30 = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                func_80057144(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1, 1);
                            } else {
                                func_80034EFC(o, D_800B6AD8);
                            }
                            break;
                        case 0x10:
                            o->unk_E0 = 1;
                            o->unk_30 = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Witch_Contact(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                            } else {
                                func_80034EFC(o, D_800B6AD8);
                            }
                            break;
                        case 0x11:
                            o->unk_E0 = 1;
                            o->unk_30 = D_800B6AF0;
                            if (D_800B6AEC != 0) {
                                func_80034EFC(o, D_800B6AD8);
                            } else {
                                Harpy_Contact(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                            }
                            break;
                        case 0x40:
                            o->unk_E0 = 1;
                            o->unk_88 = D_800B6AF0;
                            if (D_800B6AEC != 0) {
                                func_80034F30(o, D_800B6AD8);
                            } else {
                                Spawner_Contact(o, NULL, D_800B6AD8, 35, 1);
                            }
                            break;
                    }
                }
            } else if (o->type == 0x40 && o->unk_B4 > 0 && o->unk_E0 == 0 &&
                       Obj_Distance(o, obj, 0, 1) < D_800B6AE4) {
                o->unk_E0 = 1;
                Spawner_Contact(o, NULL, D_800B6AD8, 35, 1);
            }
        }
        return;
    }
    if (D_800B6AD0 != 0) {
        /* wind-up */
        D_800B6AD0--;
        return;
    }
    if (D_800B6AD4 == 0) {
        /* cast */
        D_800B6AD4 = 1;
        if (D_800B6ADC != NULL) {
            D_800B6ADC(obj);
        }
        D_800B6ADC = NULL;
        obj->unk_8C = D_800B6AE0;
        if (D_800B6AE8 != 0) {
            return;
        }
        for (i = 0; i < D_800BDA08; i++) {
            o = D_800BCC60[i];
            switch (o->type) {
                case 0x15:
                    o->unk_E0 = 1;
                    o->unk_30 = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Minotaur_Collide(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                    } else {
                        func_80034EFC(o, D_800B6AD8);
                    }
                    break;
                case 0x16:
                    o->unk_30 = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Cyclops_Collide(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1, 1);
                    } else {
                        func_80034EFC(o, D_800B6AD8);
                    }
                    break;
                case 0x18:
                    o->unk_30 = D_800B6AF0;
                    if (o->unk_170 != func_8004F9DC) {
                        func_8005075C(o, D_800B6AD8, D_800B6AEC, D_800B6AF0);
                    }
                    break;
                case 0x19:
                    o->unk_30 = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Thief_Contact(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1, 1);
                    } else {
                        func_80034EFC(o, D_800B6AD8);
                    }
                    break;
                case 0xF:
                    o->unk_30 = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        o->unk_58 = D_800B6AE0;
                        func_80055308(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                    } else {
                        func_80034EFC(o, D_800B6AD8);
                    }
                    break;
                case 0x1E:
                    Townsperson_Hit(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                    break;
                case 0x1B:
                    o->unk_30 = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        func_80057144(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1, 1);
                    } else {
                        func_80034EFC(o, D_800B6AD8);
                    }
                    break;
                case 0x10:
                    o->unk_30 = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Witch_Contact(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                    } else {
                        func_80034EFC(o, D_800B6AD8);
                    }
                    break;
                case 0x11:
                    o->unk_30 = D_800B6AF0;
                    if (D_800B6AEC != 0) {
                        func_80034EFC(o, D_800B6AD8);
                    } else {
                        Harpy_Contact(o, NULL, NULL, 0, D_800B6AD8, 35, 0, 1);
                    }
                    break;
                case 0x40:
                    o->unk_88 = D_800B6AF0;
                    if (D_800B6AEC != 0) {
                        func_80034F30(o, D_800B6AD8);
                    } else {
                        Spawner_Contact(o, NULL, D_800B6AD8, 35, 1);
                    }
                    break;
            }
        }
        return;
    }
    if (Obj_TickTimer(obj) && obj->unk_38 == 0 && (obj->unk_48 == 0 || obj->unk_48 == -3 || obj->unk_48 == -4) &&
        obj->unk_4C.w == 0 && obj->unk_3C != 0 && obj->unk_A4 != 0x171) {
        if (gContPressed[0] & 8) {
            if (gItems[60][0] > 0) {
                D_801460D4 = 8;
                gItems[60][0]--;
                D_800B6AE0 = 100;
                D_800B6AD8 = 45;
                D_800B6AD0 = 15;
                D_800B6AE4 = 1500;
                D_800B6AEC = 0;
                D_800B6AF0 = 0;
                D_800B6AE8 = 1;
                D_800B6AD4 = 0;
                D_800B6ADC = (void (*)(Object *))func_8007B848;
                ModelActor_SetAnim(obj, 0x16E, 0xC4);
                obj->unk_40 = 7;
                obj->unk_20 = 300;
                if (gSkyObject != NULL) {
                    gSkyObject->unk_90 = 2;
                }
                Audio_PlaySfxAt(0x90, 1, 6000.0f, obj->unk_FC, 0);
                D_800B53F8 = 1;
                D_800B5050 = *(Vec3f *)D_800BD2D0->unk_FC;
                D_800B5074 = 80;
                return;
            }
            Audio_PlaySfxAt(0x80, 1, 0.0f, NULL, 0);
        } else if (gContPressed[0] & 4) {
            if (gItems[62][0] > 0) {
                D_801460D4 = 4;
                gItems[62][0]--;
                D_800B6AE0 = 25;
                D_800B6AD8 = 120;
                D_800B6AD0 = 6;
                D_800B6AE4 = 1800;
                D_800B6AEC = 1;
                D_800B6AF0 = -1;
                D_800B6AE8 = 0;
                D_800B6AD4 = 0;
                D_800B6ADC = (void (*)(Object *))func_8007ABB8;
                ModelActor_SetAnim(obj, 0x16F, 0xC4);
                obj->unk_40 = 7;
                obj->unk_20 = 300;
                if (gSkyObject != NULL) {
                    gSkyObject->unk_90 = 1;
                }
                Audio_PlaySfxAt(0x8F, 1, 6000.0f, obj->unk_FC, 0);
                D_800B53F8 = 1;
                D_800B5050 = *(Vec3f *)D_800BD2D0->unk_FC;
                D_800B5074 = 80;
                return;
            }
            Audio_PlaySfxAt(0x80, 1, 0.0f, NULL, 0);
        } else if (gContPressed[0] & 2) {
            if (gItems[59][0] > 0) {
                D_801460D4 = 2;
                gItems[59][0]--;
                D_800B6AE0 = 45;
                D_800B6AD8 = 90;
                D_800B6AD0 = 9;
                D_800B6AE4 = 1500;
                D_800B6AEC = 0;
                D_800B6AF0 = 0;
                D_800B6AE8 = 1;
                D_800B6AD4 = 0;
                D_800B6ADC = func_8007059C;
                ModelActor_SetAnim(obj, 0x16C, 0xC4);
                obj->unk_40 = 7;
                obj->unk_20 = 300;
                if (gSkyObject != NULL) {
                    gSkyObject->unk_90 = 1;
                }
                Audio_PlaySfxAt(0x90, 1, 6000.0f, obj->unk_FC, 0);
                D_800B53F8 = 1;
                D_800B5050 = *(Vec3f *)D_800BD2D0->unk_FC;
                D_800B5074 = 80;
                return;
            }
            Audio_PlaySfxAt(0x80, 1, 0.0f, NULL, 0);
        } else if (gContPressed[0] & 1) {
            if (gItems[61][0] > 0) {
                D_801460D4 = 1;
                gItems[61][0]--;
                D_800B6AE0 = 32;
                D_800B6AD8 = 300;
                D_800B6AD0 = 4;
                D_800B6AE4 = 1800;
                D_800B6AEC = 1;
                D_800B6AF0 = 0;
                D_800B6AE8 = 0;
                D_800B6AD4 = 0;
                D_800B6ADC = (void (*)(Object *))func_80079CB0;
                ModelActor_SetAnim(obj, 0x16D, 0xC4);
                obj->unk_40 = 7;
                obj->unk_20 = 300;
                if (gSkyObject != NULL) {
                    gSkyObject->unk_90 = 3;
                }
                D_800B53F8 = 1;
                D_800B5050 = *(Vec3f *)D_800BD2D0->unk_FC;
                D_800B5074 = 80;
                return;
            }
            Audio_PlaySfxAt(0x80, 1, 0.0f, NULL, 0);
        }
    }
    if (gSkyObject != NULL) {
        gSkyObject->unk_90 = 0;
    }
}

/* Hit taken from `attacker` (health before the hit `health`): drops a held object and releases a
 * grabbed one; staggers (animation 0x14A or 0x14B) adding the damage to unk_68; from 200
 * accumulated, knocked down (0x13E or 0x13F by the direction of the hit). Returns 1 when knocked
 * down or already down. */
#ifdef NON_MATCHING
/* NON_MATCHING: the ROM keeps a separate constant 1 for the unk_84 store (as in
 * Serena_TakeHit). */
s32 Hercules_TakeHit(Object *attacker, Object *obj, s32 health) {
    s32 ret;

    if (obj->unk_38 != 0) {
        Actor_Release(obj);
    }
    ret = 1;
    if (obj->unk_84 == 0) {
        if (obj->unk_4C.w != 0) {
            Obj_PutDown(obj, 1);
        }
        if (obj->unk_68 >= 200) {
            if (Obj_InView(obj, attacker, 0x8000, 0) ? !Obj_CanMoveBack(obj) : Obj_CanMoveForward(obj)) {
                ModelActor_SetAnim(obj, 0x13E, 0x100);
            } else {
                ModelActor_SetAnim(obj, 0x13F, 0x100);
            }
            ret = 1;
            obj->unk_68 = 0;
            obj->unk_84 = 1;
        } else {
            obj->unk_68 += health - obj->unk_B4;
            if (guRandom() & 1) {
                ModelActor_SetAnim(obj, 0x14A, 0x100);
            } else {
                ModelActor_SetAnim(obj, 0x14B, 0x100);
            }
            ret = 0;
        }
        obj->unk_40 = 7;
    }
    return ret;
}
#else
INCLUDE_ASM("src/game/hercules", Hercules_TakeHit);
#endif

/* Update with the controls locked: unless lifting, holding a grabbed object or climbing, plays
 * animation 0x156 (not in water), stays on the floor and updates the triggers. */
void func_80071684(Object *obj) {
    if (obj->unk_50 == 0 && obj->unk_4C.w == 0 && obj->unk_48 != -1) {
        ModelActor_AnimLoop(obj);
        if (obj->unk_48 != -2) {
            ModelActor_SetAnim(obj, 0x156, 0x100);
        }
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 1);
        obj->unk_138 = gFloorY;
        obj->unk_FC[1] = gFloorY;
        Trigger_Update(1);
    }
}

/* Walks the scripted path unk_60 (gHerculesPaths), point unk_5C, with the controls locked; after its
 * last point (one earlier during a demo, which then sets D_800BDB24) gives control back. */
#ifdef NON_MATCHING
/* NON_MATCHING: float registers of dx/dz and the order of the camera call arguments (as in
 * Serena_WalkPath). */
void Hercules_WalkPath(Object *obj) {
    f32 dx;
    f32 dz;
    s32 demo;
    s32 skip;

    Obj_SavePos(obj);
    if (obj->unk_4C.w != 0) {
        Obj_PutDown(obj, 1);
    }
    dx = obj->unk_FC[0] - gHerculesPaths[obj->unk_60].pts[obj->unk_5C].x;
    dz = obj->unk_FC[2] - gHerculesPaths[obj->unk_60].pts[obj->unk_5C].z;
    if (sqrtf(dx * dx + dz * dz) < 100.0f) {
        obj->unk_5C++;
        demo = D_800BDDD0;
        skip = demo != 0;
        if (obj->unk_5C >= gHerculesPaths[obj->unk_60].count - skip) {
            if (demo != 0) {
                D_800BDB24 = 1;
            } else {
                obj->unk_170 = Hercules_Update;
                D_800BCCA4 = NULL;
                obj->unk_5C = 0;
                gCamera->unk_28 = -1;
                Camera_SetMode(gCamera, 2, 0);
            }
            return;
        }
    }
    obj->unk_8 = AngleApproach(((atan2s(dx, dz) & 0xFFFF) + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 4);
    func_8003FF54(obj, 0x159, 0x148);
    ModelActor_AnimLoop(obj);
    Obj_SetForwardSpeed(obj, 0x616);
    func_80025A6C(obj);
    gFloorY = obj->unk_138;
    Obj_MoveAndLand(obj, 1);
    obj->unk_138 = gFloorY;
    obj->unk_FC[1] = gFloorY;
    if (gFloorObject != NULL) {
        Hercules_Footsteps(obj, gFloorObject->unk_D8, 0);
    } else {
        Hercules_Footsteps(obj, D_800BCCCC, 0);
    }
}
#else
INCLUDE_ASM("src/game/hercules", Hercules_WalkPath);
#endif

/* Scripted walk paths. */
static const Vec3f D_8000602C = { 5205.0f, 0.0f, -4845.0f };
static const Vec3f D_80006038 = { 4485.0f, 0.0f, -4420.0f };
static const Vec3f D_80006044 = { 3340.0f, 0.0f, -3105.0f };
static const Vec3f D_80006050 = { 5955.0f, 0.0f, -4870.0f };
static const Vec3f D_8000605C = { 6635.0f, 0.0f, -4595.0f };
static const Vec3f D_80006068 = { -3445.0f, 0.0f, -1965.0f };
static const Vec3f D_80006074 = { 595.0f, 0.0f, 2790.0f };
static const Vec3f D_80006080 = { 685.0f, 0.0f, 915.0f };
static const Vec3f D_8000608C = { -745.0f, 0.0f, 3490.0f };
static const Vec3f D_80006098 = { -1895.0f, 0.0f, 3570.0f };
static const Vec3f D_800060A4 = { 6004.0f, 0.0f, 14636.0f };
static const Vec3f D_800060B0 = { 5794.0f, 0.0f, 15481.0f };
static const Vec3f D_800060BC = { 5234.0f, 0.0f, 16131.0f };
static const Vec3f D_800060C8 = { 4514.0f, 0.0f, 16536.0f };
static const Vec3f D_800060D4 = { -9280.0f, 0.0f, 14277.0f };
static const Vec3f D_800060E0 = { -9120.0f, 0.0f, 15287.0f };
static const Vec3f D_800060EC = { -8570.0f, 0.0f, 16192.0f };
static const Vec3f D_800060F8 = { -7690.0f, 0.0f, 16637.0f };
static const Vec3f D_80006104 = { -425.0f, 0.0f, -27360.0f };
static const Vec3f D_80006110 = { -1785.0f, 0.0f, -26110.0f };
static const Vec3f D_8000611C = { -1910.0f, 0.0f, -23620.0f };
static const Vec3f D_80006128 = { -16871.0f, 0.0f, 15343.0f };
static const Vec3f D_80006134 = { -8970.0f, 0.0f, 20187.0f };
static const Vec3f D_80006140 = { 1325.0f, 0.0f, -27940.0f };
static const Vec3f D_8000614C = { 2940.0f, 0.0f, -28025.0f };
static const Vec3f D_80006158 = { -20076.0f, 0.0f, 13058.0f };
static const Vec3f D_80006164 = { -10325.0f, 0.0f, 23272.0f };
static const Vec3f D_80006170 = { -2610.0f, 0.0f, -7915.0f };
static const Vec3f D_8000617C = { -2600.0f, 0.0f, -10965.0f };
static const Vec3f D_80006188 = { -1260.0f, 0.0f, -26770.0f };
static const Vec3f D_80006194 = { -1910.0f, 0.0f, -23660.0f };
static const Vec3f D_800061A0 = { -1240.0f, 0.0f, -19220.0f };
static const Vec3f D_800061AC = { -2180.0f, 0.0f, -17410.0f };
static const Vec3f D_800061B8 = { -8950.0f, 0.0f, -15480.0f };
static const Vec3f D_800061C4 = { -10770.0f, 0.0f, -14040.0f };
static const Vec3f D_800061D0 = { -10390.0f, 0.0f, -4290.0f };
static const Vec3f D_800061DC = { -4060.0f, 0.0f, -1190.0f };
static const Vec3f D_800061E8 = { 5250.0f, 0.0f, 5540.0f };

/* Sets up the area's scripted walk paths; in area 0x30 the character starts walking path 0. */
void Hercules_InitPaths(Object *obj) {
    switch (D_800BCC58) {
        case 0x0:
            gHerculesPaths[0].count = 3;
            gHerculesPaths[0].pts[0] = D_8000602C;
            gHerculesPaths[0].pts[1] = D_80006038;
            gHerculesPaths[0].pts[2] = D_80006044;
            gHerculesPaths[1].count = 4;
            gHerculesPaths[1].pts[0] = D_80006038;
            gHerculesPaths[1].pts[1] = D_8000602C;
            gHerculesPaths[1].pts[2] = D_80006050;
            gHerculesPaths[1].pts[3] = D_8000605C;
            break;
        case 0x2E:
            gHerculesPaths[0].count = 1;
            gHerculesPaths[0].pts[0] = D_80006068;
            gHerculesPaths[1].count = 2;
            gHerculesPaths[1].pts[0] = D_80006074;
            gHerculesPaths[1].pts[1] = D_80006080;
            gHerculesPaths[2].count = 3;
            gHerculesPaths[2].pts[0] = D_80006074;
            gHerculesPaths[2].pts[1] = D_8000608C;
            gHerculesPaths[2].pts[2] = D_80006098;
            break;
        case 0xC:
            gHerculesPaths[0].count = 4;
            gHerculesPaths[0].pts[0] = D_800060A4;
            gHerculesPaths[0].pts[1] = D_800060B0;
            gHerculesPaths[0].pts[2] = D_800060BC;
            gHerculesPaths[0].pts[3] = D_800060C8;
            gHerculesPaths[1].count = 4;
            gHerculesPaths[1].pts[0] = D_800060D4;
            gHerculesPaths[1].pts[1] = D_800060E0;
            gHerculesPaths[1].pts[2] = D_800060EC;
            gHerculesPaths[1].pts[3] = D_800060F8;
            break;
        case 0x1:
            gHerculesPaths[0].count = 3;
            gHerculesPaths[0].pts[0] = D_80006104;
            gHerculesPaths[0].pts[1] = D_80006110;
            gHerculesPaths[0].pts[2] = D_8000611C;
            gHerculesPaths[1].count = 1;
            gHerculesPaths[1].pts[0] = D_80006128;
            gHerculesPaths[2].count = 1;
            gHerculesPaths[2].pts[0] = D_80006134;
            gHerculesPaths[3].count = 4;
            gHerculesPaths[3].pts[0] = D_80006110;
            gHerculesPaths[3].pts[1] = D_80006104;
            gHerculesPaths[3].pts[2] = D_80006140;
            gHerculesPaths[3].pts[3] = D_8000614C;
            gHerculesPaths[4].count = 1;
            gHerculesPaths[4].pts[0] = D_80006158;
            gHerculesPaths[5].count = 1;
            gHerculesPaths[5].pts[0] = D_80006164;
            break;
        case 0x2:
            gHerculesPaths[0].count = 1;
            gHerculesPaths[0].pts[0] = D_80006170;
            gHerculesPaths[1].count = 1;
            gHerculesPaths[1].pts[0] = D_8000617C;
            break;
        case 0x30:
            gHerculesPaths[0].count = 9;
            gHerculesPaths[0].pts[0] = D_80006188;
            gHerculesPaths[0].pts[1] = D_80006194;
            gHerculesPaths[0].pts[2] = D_800061A0;
            gHerculesPaths[0].pts[3] = D_800061AC;
            gHerculesPaths[0].pts[4] = D_800061B8;
            gHerculesPaths[0].pts[5] = D_800061C4;
            gHerculesPaths[0].pts[6] = D_800061D0;
            gHerculesPaths[0].pts[7] = D_800061DC;
            gHerculesPaths[0].pts[8] = D_800061E8;
            obj->unk_5C = 0;
            obj->unk_60 = 0;
            obj->unk_170 = Hercules_WalkPath;
            break;
    }
}

/* Footsteps: `surface` is the floor's sound (-1: D_800BCCCC). Plays it at the first step frame of
 * the walk/run animations and the next sound at the second; the swim animations 0x172/0x173
 * play a random splash of bank 2, 0x176 sound 0x5D. Surface 0x8B uses bank 1.
 * D_800B6AF8/D_800B6AFC: first/second step played. */
#ifdef NON_MATCHING
/* NON_MATCHING: $s1/$s2 swapped between `obj` and `bank`. */
void Hercules_Footsteps(Object *obj, s32 surface, s32 bank) {
    s32 sfx = surface;
    f32 step1;
    f32 step2;

    if (sfx == -1) {
        sfx = D_800BCCCC;
    }
    step1 = 0.0f;
    switch (obj->unk_A4) {
        case 0x157:
        case 0x164:
        case 0x16A:
            step1 = 9.0f;
            step2 = 25.0f;
            break;
        case 0x158:
            step1 = 12.0f;
            step2 = 28.0f;
            break;
        case 0x159:
            step1 = 15.0f;
            step2 = 31.0f;
            break;
        case 0x147:
            step1 = 1.0f;
            step2 = 17.0f;
            break;
        case 0x148:
            step1 = 5.0f;
            step2 = 21.0f;
            break;
        case 0x149:
            step1 = 1.0f;
            step2 = 20.0f;
            break;
        case 0x176:
            sfx = 0x5D;
            step2 = 30.0f;
            bank = 2;
            break;
        case 0x173:
            bank = 2;
            sfx = guRandom() % 2 + 0x21;
            step2 = 21.0f;
            break;
        case 0x172:
            bank = 2;
            sfx = guRandom() % 2 + 0x1E;
            step1 = 11.0f;
            step2 = 27.0f;
            break;
    }
    if (sfx == 0x8B) {
        bank = 1;
    }
    if (step1 > 0.0f) {
        if (obj->unk_124 >= step1 && obj->unk_124 < step2 && D_800B6AF8 == 0) {
            D_800B6AF8 = 1;
            D_800B6AFC = 0;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->unk_FC, 0);
        }
        if ((obj->unk_124 >= step2 || obj->unk_124 < step1) && D_800B6AFC == 0) {
            D_800B6AF8 = 0;
            D_800B6AFC = 1;
            Audio_PlaySfxAt(sfx + 1, bank, 5000.0f, obj->unk_FC, 0);
        }
    } else {
        if (obj->unk_124 >= step1 && obj->unk_124 < step2 && D_800B6AF8 == 0) {
            D_800B6AF8 = 1;
            D_800B6AFC = 0;
        }
        if ((obj->unk_124 >= step2 || obj->unk_124 < step1) && D_800B6AFC == 0) {
            D_800B6AF8 = 0;
            D_800B6AFC = 1;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->unk_FC, 0);
        }
    }
}
#else
INCLUDE_ASM("src/game/hercules", Hercules_Footsteps);
#endif
