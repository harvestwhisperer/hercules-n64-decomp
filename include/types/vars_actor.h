#ifndef TYPES_VARS_ACTOR_H
#define TYPES_VARS_ACTOR_H

/* ObjectVars views (types/object.h): the words at Object 0x2C..0x9F as shared actor, MOJO and prop
 * views and the toolkit's object types. Offsets in the comments and pad names are Object
 * offsets. Pointers to other types are written `struct X *`. */

#include "ultra64.h"
#include "macros.h"

struct Object;

/* Word 0x4C of a carried, grabbed or thrown object, or of its carrier. */
typedef union ObjectHold {
    s32 w;                  /* hold / throw state (Throwable_Fly): 0 free, 1 held, 2 launched, 3 airborne, 4-5 sliding */
    u16 h[2];               /* h[1]: the state as the hold and spell code test it */
    struct Object *carried; /* carrier: the object it carries (Obj_PickUp) */
} ObjectHold;

/* A MOJO template (Mojo_LoadLevel) and the words Obj_CopyProps copies from it into each object. */
typedef struct MojoVars {
    /* 0x02C */ s32 p[11]; /* parameters p0..p10 (properties 11..21; MojoParams) */
    /* 0x058 */ s32 cullRange; /* gDefaultDrawRange (PropVars.cullRange) */
    /* 0x05C */ s32 particleKind; /* kinds 0x4B..0x4E: ParticleGen_Create kind */
    /* 0x060 */ s32 extra[4]; /* 0x60..0x6C: per-kind words (townsperson knock state, slide frames, group) */
    /* 0x070 */ u8 pad_70[0xC];
    /* 0x07C */ s32 notCopied[2]; /* 0x7C, 0x80: set for WARP, MNTARGT, MNSPOUT, but Obj_CopyProps does not copy them */
    /* 0x084 */ s32 dropItem; /* property 6: model slot of the dropped item, -1 none */
    /* 0x088 */ s32 extra88; /* per-kind word, copied as is */
    /* 0x08C */ s32 floorKind; /* -999 deadly (name "$"), -998 water ("~") */
    /* 0x090 */ u8 pad_90[0x4];
    /* 0x094 */ s32 dropAmount; /* property 6: amount of the dropped item */
    /* 0x098 */ u8 pad_98[0x8];
} MojoVars;
SIZE_ASSERT(MojoVars, 0x74);

/* Words generic actor code uses on any actor (actor.c, mojo.c Actor_SetParams, model.c). */
typedef struct ActorVars {
    /* 0x02C */ s32 weight; /* MOJO p0: throw speed, put-down distance, thrown damage, dust size */
    /* 0x030 */ s32 flashStep; /* hit flash (unk_28) fade per frame in ModelActor_Draw; -1 = steady cyan */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: gSpawnGroupKills[spawnGroup - 1]; 0 = none */
    /* 0x038 */ s32 knockdownDamage; /* MOJO p3: damage that knocks the actor down */
    /* 0x03C */ u8 pad_3C[0x4];
    /* 0x040 */ s32 wanderRadius; /* MOJO p5: wander radius around home */
    /* 0x044 */ s32 speed; /* MOJO p6: movement speed */
    /* 0x048 */ s32 variant; /* MOJO p7: soldier variant (some actor types only) */
    /* 0x04C */ ObjectHold hold; /* MOJO p8 slot */
    /* 0x050 */ s32 throwHeading; /* travel heading when thrown or knocked back; -999999 = none */
    /* 0x054 */ s32 range; /* MOJO p10: alert / attack range; NPC talk range */
    /* 0x058 */ s32 damageTaken; /* types 0x15, 0x18, 0x19, 0x1B: damage taken recently, or knock-down phase -1..-5 (-5 dazed: can be grabbed) */
    /* 0x05C */ u8 pad_5C[0x8];
    /* 0x064 */ s32 fadeDist; /* model slots 14..19: distance where the distance fade starts */
    /* 0x068 */ s32 downTimer; /* knock-down / daze countdown; Minotaur: struggle countdown while carried */
    /* 0x06C */ u8 pad_6C[0xC];
    /* 0x078 */ s32 spellStun; /* 1 while frozen by a spell (Actor_SpellHitUpdate) */
    /* 0x07C */ u8 pad_7C[0x4];
    /* 0x080 */ s32 sector; /* index of the containing sector (Obj_UpdateSector); -1 none */
    /* 0x084 */ s32 dropItem; /* model slot of the item dropped on death (MOJO property 6); -1 none */
    /* 0x088 */ s32 animBase; /* animation base: anim == animBase + 0xC0 plays at double speed (ModelActor_SetAnim) */
    /* 0x08C */ s32 floorKind; /* objects stood on (gFloorObject): -999 deadly, -998 water */
    /* 0x090 */ s32 attackSlots; /* 1 while it holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends (Actor_SpellHit) */
    /* 0x09C */ u8 pad_9C[0x4];
} ActorVars;
SIZE_ASSERT(ActorVars, 0x74);

/* Actor_Wander's words (enemies that wander around home with it). */
typedef struct WanderVars {
    /* 0x02C */ u8 pad_2C[0x14];
    /* 0x040 */ s32 radius; /* wander radius (ActorVars.wanderRadius) */
    /* 0x044 */ s32 speed;
    /* 0x048 */ u8 pad_48[0x30];
    /* 0x078 */ s32 timers; /* walk/stand timer << 16 | turn countdown */
    /* 0x07C */ s32 heading; /* wander heading (16-bit angle) */
    /* 0x080 */ s32 sector; /* sector it stays inside (ActorVars.sector) */
    /* 0x084 */ u8 pad_84[0x1C];
} WanderVars;
SIZE_ASSERT(WanderVars, 0x74);

/* MOJO display-list objects drawn by Obj_DrawModelProp, Obj_DrawModelScroll or Obj_DrawModelTile32. */
typedef struct PropVars {
    /* 0x02C */ s32 weight; /* MOJO p0 */
    /* 0x030 */ u8 pad_30[0x4];
    /* 0x034 */ s32 scrollS; /* MOJO p2: s scroll, n > 0 adds n per frame, n < 0 one every -n frames */
    /* 0x038 */ s32 scrollT; /* MOJO p3: t scroll, as scrollS */
    /* 0x03C */ s32 texS; /* current s offset */
    /* 0x040 */ s32 texT; /* current t offset */
    /* 0x044 */ u8 pad_44[0x4];
    /* 0x048 */ s32 headingDeg; /* MOJO p7: heading in degrees */
    /* 0x04C */ u8 pad_4C[0x8];
    /* 0x054 */ s32 alpha; /* MOJO p10: alpha of the translucent draw class, clamped 0..255 */
    /* 0x058 */ s32 cullRange; /* view-axis cull range (<= 0 or > 32000: 32000) */
    /* 0x05C */ u8 pad_5C[0x2C];
    /* 0x088 */ s32 flashStep; /* hit shade (unk_28) fade per frame; -1 = fixed cyan */
    /* 0x08C */ s32 floorKind; /* stood on: -999 deadly, -998 water */
    /* 0x090 */ u8 pad_90[0x10];
} PropVars;
SIZE_ASSERT(PropVars, 0x74);

/* Floor-only surface (collision -1: the MOJO scrolling-texture props, water) that a body stands
 * inside; Obj_MoveAndLand leaves it in D_800BDCE0. */
typedef struct SurfaceVars {
    /* 0x02C */ u8 pad_2C[0x8];
    /* 0x034 */ s32 scrollS; /* PropVars.scrollS */
    /* 0x038 */ s32 scrollT;
    /* 0x03C */ s32 texS;
    /* 0x040 */ s32 texT;
    /* 0x044 */ u8 pad_44[0x4];
    /* 0x048 */ s32 color[3]; /* MOJO p7..p9: r, g, b of the ripples, splashes and footprints on it; 0, 0, 0 = white */
    /* 0x054 */ u8 pad_54[0x4];
    /* 0x058 */ s32 cullRange;
    /* 0x05C */ u8 pad_5C[0x44];
} SurfaceVars;
SIZE_ASSERT(SurfaceVars, 0x74);

/* MOJO object (types 3, 0x48) the player can read: the A button loads dialog DLOBJ_<area>_<dialog>
 * (D_801460CC; Hercules, Iolaus and Serena interaction scans). */
typedef struct ReadableVars {
    /* 0x02C */ u8 pad_2C[0x14];
    /* 0x040 */ u32 dialog; /* MOJO p5: dialog number; 0 = not readable (u32: the scans test it unsigned) */
    /* 0x044 */ u8 pad_44[0x8];
    /* 0x04C */ s32 anyAngle; /* MOJO p8: readable without facing it */
    /* 0x050 */ s32 range; /* MOJO p9: read range; 0 = not readable */
    /* 0x054 */ u8 pad_54[0x4C];
} ReadableVars;
SIZE_ASSERT(ReadableVars, 0x74);

/* Climbable (type 0x22, MOJO kind 0x62 VINECLIM): Hercules and Iolaus climb it with A. */
typedef struct ClimbableVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 surface; /* MOJO p1: 0 vine (rustle; Hercules climbs only these), else footstep sound 0x31 */
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 height; /* MOJO p3: the climb ends 150 below it */
    /* 0x03C */ u8 pad_3C[0x10];
    /* 0x04C */ ObjectHold hold; /* cleared */
    /* 0x050 */ s32 throwHeading; /* cleared */
    /* 0x054 */ s32 range; /* MOJO p10: grab range (ActorVars.range) */
    /* 0x058 */ u8 pad_58[0x48];
} ClimbableVars;
SIZE_ASSERT(ClimbableVars, 0x74);

/* Push block (type 0x23, PushBlock_Init: MOJO kind 0x61 CRATE/OLBLOCK/OLSTATUE, gOlympusBlock1..3);
 * the player starts a push by setting pushRequested, pushDelay and pushHeading. */
typedef struct PushBlockVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 pushRequested; /* set by the player; cleared when the slide starts (MOJO p1 before) */
    /* 0x034 */ s32 sliding; /* from the push until it comes to rest (then drops to the floor) */
    /* 0x038 */ u8 pad_38[0x14];
    /* 0x04C */ ObjectHold hold; /* cleared */
    /* 0x050 */ s32 throwHeading; /* cleared */
    /* 0x054 */ u8 pad_54[0xC];
    /* 0x060 */ s32 pushDelay; /* frames until the push starts (counts down to 1 while pushRequested) */
    /* 0x064 */ u8 pad_64[0x30];
    /* 0x094 */ union {
        s32 noGravity; /* other blocks in area 0x12: set by the first push, which has no gravity */
        s32 zone; /* gOlympusBlock1..3: z zone 0 / 1 / 2 (OlympusBlock_Update) */
    } olympus;
    /* 0x098 */ s32 maxY; /* gOlympusBlock1..3: start y; the block is put back when it rises above it */
    /* 0x09C */ s32 pushHeading; /* heading of the push (16-bit angle) */
} PushBlockVars;
SIZE_ASSERT(PushBlockVars, 0x74);

/* Throwable object (type 0x20, Throwable_Init: MOJO kind 0x63 BARREL/MILKCAN/STONE*). */
typedef struct ThrowableVars {
    /* 0x02C */ s32 weight; /* 500, or MOJO p0 */
    /* 0x030 */ s32 kind; /* MOJO p1, 0..7: size (Mojo_SetProperty, Solid_Contact); 0..2 and 7 break on landing, 7 when hit */
    /* 0x034 */ s32 ownDl; /* MOJO p2: 0 = drawn as the owner model while carried (Obj_DrawAttached) */
    /* 0x038 */ u8 pad_38[0x4];
    /* 0x03C */ s32 liftKind; /* MOJO p4: -99 lifted with the lift gauge (A against weight; Chiron's lift test in area 0); -1 area 0: one of Chiron's throwing rocks */
    /* 0x040 */ u8 pad_40[0xC];
    /* 0x04C */ ObjectHold hold;
    /* 0x050 */ s32 throwHeading; /* -999999 = none */
    /* 0x054 */ u8 pad_54[0x4];
    /* 0x058 */ s32 cullRange;
    /* 0x05C */ u8 pad_5C[0x28];
    /* 0x084 */ s32 dropItem; /* -1 */
    /* 0x088 */ struct Object *ownerModel; /* drawn while carried (NULL: gBreakableActors[kind]) */
    /* 0x08C */ u8 pad_8C[0x14];
} ThrowableVars;
SIZE_ASSERT(ThrowableVars, 0x74);

/* Actor spawner (type 0x40 with Spawner_Update, MOJO kind 0x5D FOTENT*): spawns actor type actorType
 * at (spawnX, spawnZ) each time spawn group spawnGroup loses an actor. The hit, spell and destroy
 * code sees it as BreakableVars. */
typedef struct SpawnerVars {
    /* 0x02C */ s32 actorWeight; /* MOJO p0: weight of the spawned actors (0 = their default) */
    /* 0x030 */ s32 actorHealth; /* MOJO p1: health of the spawned actors (0 = default) */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: waits for a kill in gSpawnGroupKills[spawnGroup - 1]; copied to the actor */
    /* 0x038 */ s32 actorKnockdown; /* MOJO p3: knock-down damage of the spawned actors (0 = default) */
    /* 0x03C */ s32 spawnsLeft; /* MOJO p4 */
    /* 0x040 */ s32 health; /* MOJO p5: own health */
    /* 0x044 */ s32 spawnX; /* MOJO p6 (Spawner_Destroyed reads it as BreakableVars.debrisKind) */
    /* 0x048 */ s32 headingDeg; /* MOJO p7: heading of its damage model, degrees */
    /* 0x04C */ s32 spawnZ; /* MOJO p8 */
    /* 0x050 */ s32 actorType; /* MOJO p9: actor type spawned (actor_spawn) */
    /* 0x054 */ s32 actorRange; /* MOJO p10: range of the spawned actors (0 = default) */
    /* 0x058 */ s32 cullRange;
    /* 0x05C */ u8 pad_5C[0x1C];
    /* 0x078 */ s32 spellStun;
    /* 0x07C */ u8 pad_7C[0x8];
    /* 0x084 */ s32 dropItem;
    /* 0x088 */ s32 flashStep;
    /* 0x08C */ struct Object *damageModel; /* model shown once hit (Spawner_CreateModel) */
    /* 0x090 */ u8 pad_90[0x4];
    /* 0x094 */ s32 dropAmount;
    /* 0x098 */ s32 delay; /* frames left before a spawn (105); BreakableVars.pendingDamage on a spell hit */
    /* 0x09C */ s32 state; /* 0 wait for a kill, 1 delay, 2 spawn, 3 done */
} SpawnerVars;
SIZE_ASSERT(SpawnerVars, 0x74);

/* Breakable objects: type 0x40 (spawners, MOJO kind 0x5B/0x5C CRCKWAL* cracked walls) and the
 * 0x41 statues; words of their hit, spell and destroy code (Spawner_Contact, Breakable_SpellHit*,
 * Spawner_Destroyed, Obj_SpawnDebris). */
typedef struct BreakableVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 actorHealth; /* spawner: SpawnerVars.actorHealth (cleared after a spell stun); walls: MOJO p1 */
    /* 0x034 */ u8 pad_34[0xC];
    /* 0x040 */ s32 health; /* MOJO p5: health at load */
    /* 0x044 */ s32 debrisKind; /* MOJO p6: 1..3 leave debris model 0x3C..0x3E when destroyed; else fades out */
    /* 0x048 */ s32 headingDeg; /* MOJO p7: heading of the debris and damage model, degrees */
    /* 0x04C */ u8 pad_4C[0x4];
    /* 0x050 */ s32 actorType; /* MOJO p9: non-zero = a spawner (back to Spawner_Update after a spell stun) */
    /* 0x054 */ u8 pad_54[0x20];
    /* 0x074 */ struct Object *slider; /* gGrypStatue0..3: object started (GrypSlider_Update) when it breaks */
    /* 0x078 */ s32 spellStun; /* 1 while frozen by a spell */
    /* 0x07C */ u8 pad_7C[0x8];
    /* 0x084 */ s32 dropItem;
    /* 0x088 */ s32 flashStep; /* hit shade fade per frame (PropVars.flashStep); -1 = fixed cyan */
    /* 0x08C */ struct Object *damageModel; /* spawner: model shown once hit (Spawner_CreateModel); walls: floorKind */
    /* 0x090 */ u8 pad_90[0x4];
    /* 0x094 */ s32 dropAmount;
    /* 0x098 */ s32 pendingDamage; /* damage applied when the spell stun ends */
    /* 0x09C */ u8 pad_9C[0x4];
} BreakableVars;
SIZE_ASSERT(BreakableVars, 0x74);

/* Model of a breakable (type 0x45): the spawner's damage model (Spawner_CreateModel,
 * SpawnerModel_Update) and debris (Obj_SpawnDebris). */
typedef struct DamageModelVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame (ActorVars.flashStep) */
    /* 0x034 */ u8 pad_34[0x2C];
    /* 0x060 */ s32 hitPending; /* a hit to animate (0xC..0xF by health) */
    /* 0x064 */ s32 animDone; /* the damage animation has ended (ModelActor_AnimOnce) */
    /* 0x068 */ u8 pad_68[0x38];
} DamageModelVars;
SIZE_ASSERT(DamageModelVars, 0x74);

/* Daze effect (type 0x45, model 0x52, DazeFx_Spawn): spins above a dazed actor. */
typedef struct DazeFxVars {
    /* 0x02C */ u8 pad_2C[0x24];
    /* 0x050 */ s32 height; /* above the owner: 330, 450 (types 0x15/0x16), 380 (0x1E) */
    /* 0x054 */ struct Object *owner; /* dazed actor */
    /* 0x058 */ u8 pad_58[0x48];
} DazeFxVars;
SIZE_ASSERT(DazeFxVars, 0x74);

/* Dropped item (type 0x46, Obj_DropItem, Pickup_Update, Pickup_Contact). */
typedef struct PickupVars {
    /* 0x02C */ u8 pad_2C[0x14];
    /* 0x040 */ s32 bounce; /* bounce speed (0xB22, x0.75 per landing); bounces while > 100 */
    /* 0x044 */ u8 pad_44[0x10];
    /* 0x054 */ s32 lifetime; /* frames left (200), -1 stays, 0 taken (fades out) */
    /* 0x058 */ s32 amount; /* dinars, or the gItems index of a silver key (set to -1 when taken) */
    /* 0x05C */ u8 pad_5C[0x44];
} PickupVars;
SIZE_ASSERT(PickupVars, 0x74);

/* The camera (gCamera, type 7; gSavedCamera). Camera_UseAreaCamera copies a whole GENOBJ camera
 * (type 0x3F) over it, so its MOJO words land here too (target = the GENOBJ id). */
typedef struct CameraVars {
    /* 0x02C */ struct Object *target; /* object looked at and followed */
    /* 0x030 */ s32 aimX; /* aim point offset from the target (CameraMode.aimX) */
    /* 0x034 */ s32 aimY;
    /* 0x038 */ s32 aimZ;
    /* 0x03C */ s32 dist; /* distance from the aim point, eases to wantedDist */
    /* 0x040 */ s32 pitch; /* wanted pitch (16-bit angle) */
    /* 0x044 */ s32 yaw; /* wanted yaw relative to the target heading */
    /* 0x048 */ s32 turnRate; /* yaw turn rate, 0x8000 = 1.0 */
    /* 0x04C */ s32 offsetX; /* camera position relative to the aim point */
    /* 0x050 */ s32 offsetY;
    /* 0x054 */ s32 offsetZ;
    /* 0x058 */ s32 snap; /* jump to the wanted distance and angles once (Camera_SetMode arg2) */
    /* 0x05C */ s32 wantedDist; /* by the player's speed (D_80145FC0..CC) */
    /* 0x060 */ s32 turnAngle; /* heading difference before it turns behind the player */
    /* 0x064 */ s32 prevMode;
    /* 0x068 */ s32 jumpToClear; /* mode 11: move to sCameraClearPos at once (Camera_FindClearBehind result, always 0) */
    /* 0x06C */ s32 pitchSettled; /* mode 18: pitch within 12 */
    /* 0x070 */ s32 yawSettled; /* mode 18: yaw within 12 */
    /* 0x074 */ u8 pad_74[0x4];
    /* 0x078 */ s32 lookHeight; /* height above the target looked at (modes 10, 12, 18) */
    /* 0x07C */ s32 backZ; /* mode 18: z distance behind the player */
    /* 0x080 */ struct Object *eye; /* object the camera sits at (modes 10, 12: GENOBJ camera, dialog) */
    /* 0x084 */ s32 firstFrame; /* set by a mode change: Camera_UpdateFromEyeSmooth snaps its smoothed target */
    /* 0x088 */ u8 pad_88[0x18];
} CameraVars;
SIZE_ASSERT(CameraVars, 0x74);

/* GENOBJ camera (type 0x3F, MOJO kind 0x57; gGenObjCameras): chosen by id when the player enters an
 * area, arrives at a warp-in point or a sector, or a dialog cuts to it (Camera_UseAreaCamera). */
typedef struct GenObjCameraVars {
    /* 0x02C */ s32 id; /* MOJO p0: warp-in point, sector or dialog camera id; -1 = the area start */
    /* 0x030 */ s32 kind; /* MOJO p1: 0 path camera (mode 12; in a sector the player walks path id - 1), 1 fixed eye (mode 10, gSectorCamera) */
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 path; /* MOJO p3: area start: path the player walks, + 1 (0 none) */
    /* 0x03C */ u8 pad_3C[0x64];
} GenObjCameraVars;
SIZE_ASSERT(GenObjCameraVars, 0x74);

/* Townsperson (type 0x1E, Dummy_Init: MOJO kinds 0x5E..0x60 FADUMMY), knocked over by hits and throws. */
typedef struct DummyVars {
    /* 0x02C */ s32 weight; /* 100 */
    /* 0x030 */ u8 pad_30[0x4];
    /* 0x034 */ s32 spawnGroup; /* 0 */
    /* 0x038 */ s32 knockdownDamage; /* 50 */
    /* 0x03C */ u8 pad_3C[0x8];
    /* 0x044 */ s32 speed; /* 0 */
    /* 0x048 */ s32 variant; /* 0 */
    /* 0x04C */ ObjectHold hold;
    /* 0x050 */ s32 throwHeading; /* travel heading when thrown; slide heading when knocked over */
    /* 0x054 */ u8 pad_54[0x4];
    /* 0x058 */ s32 unused58; /* cleared, never read */
    /* 0x05C */ u8 pad_5C[0x4];
    /* 0x060 */ s32 knockState; /* 0 standing, -5 dazed, -1/-2 sliding back/forward, -3/-4 tipping, -6 down */
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 slideFrames; /* frames of sliding left (70 while dazed at load) */
    /* 0x06C */ s32 group; /* MOJO kind: 0x5E run group, 0x5F throw group (dazed), 0x60 plain */
    /* 0x070 */ u8 pad_70[0x18];
    /* 0x088 */ s32 flashStep; /* hit shade fade per frame (PropVars.flashStep) */
    /* 0x08C */ u8 pad_8C[0x14];
} DummyVars;
SIZE_ASSERT(DummyVars, 0x74);

/* Town NPCs with a talk trigger (npc.c creators, Npc_Update, Salmoneus/LittleGirl updates); the
 * characters' NPC forms (HerculesNpcVars, ...) keep their talk trigger at the same word. */
typedef struct NpcVars {
    /* 0x02C */ s32 weight; /* 200 */
    /* 0x030 */ u8 pad_30[0x18];
    /* 0x048 */ s32 dialogIndex; /* type 0x37: dialog of the late trigger (D_800C7FA8) */
    /* 0x04C */ u8 pad_4C[0x8];
    /* 0x054 */ s32 range; /* MOJO p10: talk trigger range */
    /* 0x058 */ u8 pad_58[0x14];
    /* 0x06C */ s32 triggerIndex; /* talk trigger (Trigger_Add kind 6) */
    /* 0x070 */ u8 pad_70[0x8];
    /* 0x078 */ s32 distanceFade; /* scribe: fades with distance (0 when hidden in area 0x31) */
    /* 0x07C */ struct Object *glow; /* mayor: glow object until gDialogVars.mayorGem; wider push-out box */
    /* 0x080 */ s32 sector; /* -1 */
    /* 0x084 */ u8 pad_84[0x4];
    /* 0x088 */ struct Object *light; /* mayor: light object, fades with the glow */
    /* 0x08C */ s32 lateTrigger; /* type 0x37: -1 = add the trigger on the first update, then its index */
    /* 0x090 */ s32 idleAnim; /* animation looped by Npc_Update */
    /* 0x094 */ u8 pad_94[0xC];
} NpcVars;
SIZE_ASSERT(NpcVars, 0x74);

/* Hephaestus (type 0x33, Hephaestus_Create). */
typedef struct HephaestusVars {
    /* 0x02C */ s32 weight; /* 200 */
    /* 0x030 */ u8 pad_30[0x24];
    /* 0x054 */ s32 range; /* talk trigger range */
    /* 0x058 */ u8 pad_58[0x14];
    /* 0x06C */ s32 triggerIndex; /* talk trigger (calls Hephaestus_Talk) */
    /* 0x070 */ u8 pad_70[0x10];
    /* 0x080 */ s32 sector; /* -1 */
    /* 0x084 */ u8 pad_84[0x4];
    /* 0x088 */ s32 workHeading; /* heading kept at the anvil; -100000 = take the first rotY */
    /* 0x08C */ u8 pad_8C[0x14];
} HephaestusVars;
SIZE_ASSERT(HephaestusVars, 0x74);

/* Chiron (type 0x28, Chiron_Create): walks his paths or wanders around home. */
typedef struct ChironVars {
    /* 0x02C */ s32 weight; /* 1000 */
    /* 0x030 */ u8 pad_30[0x4];
    /* 0x034 */ s32 spawnGroup; /* 0 */
    /* 0x038 */ u8 pad_38[0x4];
    /* 0x03C */ s32 homeZ;
    /* 0x040 */ s32 wanderRadius; /* MOJO p5 */
    /* 0x044 */ s32 wanderTimers; /* walk timer << 16 | turn timer (Chiron_Wander) */
    /* 0x048 */ s32 wanderHeading; /* low half: wander heading; high half kept */
    /* 0x04C */ ObjectHold hold;
    /* 0x050 */ u8 pad_50[0x4];
    /* 0x054 */ s32 range; /* talk trigger range */
    /* 0x058 */ u8 pad_58[0x8];
    /* 0x060 */ s32 homeX;
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 pathPoint; /* next point of the walk path */
    /* 0x06C */ s32 triggerIndex; /* talk trigger */
    /* 0x070 */ u8 pad_70[0x10];
    /* 0x080 */ s32 sector; /* -1 */
    /* 0x084 */ u8 pad_84[0x1C];
} ChironVars;
SIZE_ASSERT(ChironVars, 0x74);

/* The cat (type 0x2E, Cat_Create). */
typedef struct CatVars {
    /* 0x02C */ u8 pad_2C[0x2C];
    /* 0x058 */ s32 state; /* 0 home, 1 run to gCatTarget, 2 wait, 3 run home, 5 stay, 6 done */
    /* 0x05C */ u8 pad_5C[0x10];
    /* 0x06C */ s32 triggerIndex; /* trigger "DLCAT_START" */
    /* 0x070 */ u8 pad_70[0xC];
    /* 0x07C */ s32 homeSaved; /* gCatHome has been taken from its position */
    /* 0x080 */ s32 sector; /* -1 */
    /* 0x084 */ u8 pad_84[0x1C];
} CatVars;
SIZE_ASSERT(CatVars, 0x74);

/* Roaming animal (type 0x3D, Bird_Create; actor type 0x26 copies all MOJO parameters over 0x2C..0x54):
 * walks between its start point and three waypoints. */
typedef struct RoamerVars {
    /* 0x02C */ s32 point[3][3]; /* MOJO p0..p8: waypoints 1..3 (x, y, z) */
    /* 0x050 */ s32 startX;
    /* 0x054 */ u8 pad_54[0x4];
    /* 0x058 */ s32 startZ;
    /* 0x05C */ s32 arrived; /* pick the next point */
    /* 0x060 */ s32 pointIndex; /* 0 start, 1..3 waypoint */
    /* 0x064 */ s32 target[3]; /* point walked to (x, y, z) */
    /* 0x070 */ s32 startY;
    /* 0x074 */ u8 pad_74[0xC];
    /* 0x080 */ s32 sector; /* -1 */
    /* 0x084 */ u8 pad_84[0x1C];
} RoamerVars;
SIZE_ASSERT(RoamerVars, 0x74);

/* Hopping animal (type 0x3B, Frog_Create). */
typedef struct HopperVars {
    /* 0x02C */ s32 weight; /* 200 (then MOJO p0: actor type 0x25 copies all MOJO parameters) */
    /* 0x030 */ u8 pad_30[0x28];
    /* 0x058 */ s32 home[3]; /* x, y (unused), z */
    /* 0x064 */ u8 pad_64[0x18];
    /* 0x07C */ s32 hopDone; /* ModelActor_AnimOnce result of the previous frame */
    /* 0x080 */ s32 sector; /* -1 */
    /* 0x084 */ u8 pad_84[0x1C];
} HopperVars;
SIZE_ASSERT(HopperVars, 0x74);

/* Small animal (type 0x3C, Critter_Create). */
typedef struct CritterVars {
    /* 0x02C */ s32 weight; /* 200 */
    /* 0x030 */ u8 pad_30[0x28];
    /* 0x058 */ s32 home[3]; /* x, y (unused), z */
    /* 0x064 */ s32 moveTimer; /* frames until the next random choice (20..60) */
    /* 0x068 */ s32 walking;
    /* 0x06C */ s32 heading; /* wanted heading */
    /* 0x070 */ u8 pad_70[0x30];
} CritterVars;
SIZE_ASSERT(CritterVars, 0x74);

#endif
