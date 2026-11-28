#ifndef TYPES_OBJECT_H
#define TYPES_OBJECT_H

#include "ultra64.h"
#include "macros.h"
#include "types/vars_actor.h"
#include "types/vars_effect.h"
#include "types/vars_player.h"
#include "types/vars_enemy.h"
#include "types/vars_world.h"

/* Object words 0x2C..0x9F by their old names (offsets in Object), for accesses that have no
 * per-type view yet. */
typedef struct ObjectRawVars {
    /* 0x02C */ s32 unk_2C;        /* MOJO p0; throwable weight; camera target; sound emitter reverb at full volume */
    /* 0x030 */ s32 unk_30;        /* MOJO p1; throwable kind; sound emitter repeat interval */
    /* 0x034 */ s32 unk_34;        /* MOJO p2; enemy spawn group; sound emitter effect */
    /* 0x038 */ s32 unk_38;        /* MOJO p3; player: grabbed actor; sound emitter audible range */
    /* 0x03C */ s32 unk_3C;        /* MOJO p4; spawner: spawns left; sound emitter in range */
    /* 0x040 */ u32 unk_40;        /* MOJO p5; pickup bounce; sound emitter libmus handle */
    /* 0x044 */ s32 unk_44;        /* MOJO p6; spawner: spawn x; sound emitter reverb */
    /* 0x048 */ s32 unk_48;        /* MOJO p7; MOJO objects: heading in degrees; sound emitter frequency offset x10 */
    /* 0x04C */ union {
        s32 w;                     /* MOJO p8; carrier: carried object; sound emitter pan */
        u16 h[2];                  /* h[1]: hold / throw state of a carried or grabbed object */
    } unk_4C;
    /* 0x050 */ s32 unk_50;        /* MOJO p9; spawner: actor type; throw heading; sound emitter volume */
    /* 0x054 */ s32 unk_54;        /* MOJO p10; NPC: talk range; pickup lifetime; sound emitter effect to play (-1 stop) */
    /* 0x058 */ s32 unk_58;        /* pickup amount; enemy health bar: target object */
    /* 0x05C */ s32 unk_5C;        /* ares: weapon object; player: path; enemy health bar: health */
    /* 0x060 */ s32 unk_60;        /* enemy health bar: max health; sound emitter random repeat delay */
    /* 0x064 */ s32 unk_64;        /* actors: fade / sight distance; arrow: target object */
    /* 0x068 */ s32 unk_68;
    /* 0x06C */ s32 unk_6C;        /* NPC: trigger index (Trigger_Add); particle generator type */
    /* 0x070 */ s32 unk_70;
    /* 0x074 */ s32 unk_74;
    /* 0x078 */ s32 unk_78;
    /* 0x07C */ s32 unk_7C;
    /* 0x080 */ s32 unk_80;        /* actors: sector index (Obj_UpdateSector, -1 none); camera: eye object */
    /* 0x084 */ s32 unk_84;        /* actors: item dropped (model slot, -1 none; MOJO property 6) */
    /* 0x088 */ s32 unk_88;        /* ares: animation base; owner or child object; sound emitter bank 0-2 */
    /* 0x08C */ s32 unk_8C;        /* floors: -999 deadly, -998 water; NPC: trigger index; sound emitter start delay */
    /* 0x090 */ s32 unk_90;        /* player: free attacker slots; enemy: holds one; sound emitter active */
    /* 0x094 */ s32 unk_94;        /* actors: amount of the dropped item */
    /* 0x098 */ s32 unk_98;        /* pending damage (Actor_SpellHit); spawner timer */
    /* 0x09C */ s32 unk_9C;        /* spawner / ares: state; push block: push heading */
} ObjectRawVars;
SIZE_ASSERT(ObjectRawVars, 0x74);

/* Object words 0x2C..0x9F: their meaning depends on the object type (the creator, update or draw
 * callback, not the `type` value); 0x2C..0x54 are also the eleven MOJO parameters (properties
 * 11..21, MojoParams). */
typedef union ObjectVars {
    ObjectRawVars raw; /* old names, for accesses without a view yet */
    /* shared views and the actor toolkit's types (types/vars_actor.h) */
    MojoVars mojo;
    ActorVars actor;
    WanderVars wander;
    PropVars prop;
    PushBlockVars pushBlock;
    ThrowableVars throwable;
    SpawnerVars spawner;
    BreakableVars breakable;
    DamageModelVars damageModel;
    DazeFxVars dazeFx;
    PickupVars pickup;
    CameraVars camera;
    DummyVars dummy;
    NpcVars npc;
    HephaestusVars hephaestus;
    ChironVars chiron;
    CatVars cat;
    RoamerVars roamer;
    HopperVars hopper;
    CritterVars critter;
    GenObjCameraVars genObjCamera;
    SurfaceVars surface;
    ReadableVars readable;
    ClimbableVars climbable;
    /* effects (types/vars_effect.h) */
    SpriteVars sprite;
    FireVars fire;
    Sprite3DVars sprite3D;
    AnimTexVars animTex;
    SpellVars spell;
    BeamVars beam;
    SpellGlowVars spellGlow;
    FireSpellRingVars fireSpellRing;
    ShockwaveVars shockwave;
    FireSpellVars fireSpell;
    IceBlockVars iceBlock;
    WeatherVars weather;
    TexTurnVars texTurn;
    DiscVars disc;
    TrailVars trail;
    ParticleGenVars pgen;
    AmbientVars ambient;
    SoundEmitterVars soundEmitter;
    /* players (types/vars_player.h) */
    PlayerVars player;
    HerculesVars hercules;
    HerculesNpcVars herculesNpc;
    RockPieceVars rockPiece;
    IolausVars iolaus;
    IolausNpcVars iolausNpc;
    SerenaVars serena;
    SerenaNpcVars serenaNpc;
    /* enemies (types/vars_enemy.h) */
    WarriorVars warrior;
    ThiefVars thief;
    SatyrVars satyr;
    ArrowVars arrow;
    CyclopsVars cyclops;
    MinotaurVars minotaur;
    QuadrupedVars quadruped;
    WitchVars witch;
    HarpyVars harpy;
    BraxisVars braxis;
    MnemVars mnem;
    MnemRockVars mnemRock;
    WeaponVars weapon;
    /* world, scripts and UI (types/vars_world.h) */
    SkyVars sky;
    AstrLiftVars astrLift;
    GrypSliderVars grypSlider;
    GrypRiserVars grypRiser;
    MillVars mill;
    ForestGateVars forestGate;
    ChasmVars chasm;
    ShrineVars shrine;
    OlympusLiftVars olympusLift;
    WarpVars warp;
    WarpInPointVars warpInPoint;
    FrontEndVars frontEnd;
    FrontEndLogoVars frontEndLogo;
    PressStartVars pressStart;
    FrontEndMenuVars frontEndMenu;
    StoryPictureVars storyPicture;
    SwitchVars switchObj;
    EnemyHealthBarVars enemyHealthBar;
    AreaExitVars areaExit;
    TargetMarkerVars targetMarker;
    FallingBlockVars fallingBlock;
    BreakOnApproachVars breakOnApproach;
    FadeVars fade;
    PickupItemVars pickupItem;
    BreakAnimVars breakAnim;
    MovingTrapVars movingTrap;
    MnemTargetVars mnemTarget;
    MnemSpoutVars mnemSpout;
    MnemDoorVars mnemDoor;
    MnemWaterVars mnemWater;
    PauseVars pause;
    DialogObjVars dialog;
    SaveMenuVars saveMenu;
    DinarVars dinar;
    ChestVars chest;
} ObjectVars;
SIZE_ASSERT(ObjectVars, 0x74);

/* Game object: 300 slots of 0x198 bytes in the pool at sObjPool (find_hole, "no more
 * OBJECTS"); also drawn by RotMat_LoadObj / RotMat_LoadObjF. */
typedef struct Object {
    /* 0x000 */ s32 type;          /* 0 = free slot */
    /* 0x004 */ s32 rotX;         /* rotation x (pitch), 16-bit angle */
    /* 0x008 */ s32 rotY;         /* rotation y: heading, 16-bit angle (velocity direction in Obj_SetForwardSpeed) */
    /* 0x00C */ s32 rotZ;         /* rotation z (roll), 16-bit angle; drawn in the order y, x, z */
    /* 0x010 */ s32 vid;        /* "vid": model slot; player character (1-2 Hercules, 3-4 Iolaus, 5 Serena) */
    /* 0x014 */ s32 renderState;        /* render state from RenderState_Pack (Obj_SetDrawState) */
    /* 0x018 */ s32 alpha;        /* alpha 0..255 (0 = not drawn) */
    /* 0x01C */ s32 image;        /* image resource of sprite and 2D objects (rsc_get_data) */
    /* 0x020 */ s32 timer;        /* countdown timer in frame time (Obj_TickTimer) */
    /* 0x024 */ s32 priority;      /* draw pass, 0..15 */
    /* 0x028 */ s32 unk_28;        /* camera: mode (-1 while a change is pending); actors: hit flash (0xAA, 0xC4) */
    /* 0x02C */ ObjectVars vars;  /* words whose meaning depends on the object type */
    /* 0x0A0 */ s32 dialogAnim;        /* 1 while a dialog animates the object (its update skips its own animation) */
    /* 0x0A4 */ s32 anim;        /* current animation (ModelActor_SetAnim; -1 after ModelActor_Create) */
    /* 0x0A8 */ s32 lastAnim;        /* animation started last (not reset with anim) */
    /* 0x0AC */ s32 *attachMtx;       /* model matrix index (gRotMats) of the node it is attached to; -1 = hidden */
    /* 0x0B0 */ s32 dist;        /* last distance computed by Obj_Distance */
    /* 0x0B4 */ s32 health;        /* health */
    /* 0x0B8 */ s32 maxHealth;        /* maximum health */
    /* 0x0BC */ s32 hitDamage;        /* damage taken in the current hit window, negative (Obj_TakeDamage) */
    /* 0x0C0 */ s32 collision;        /* collision: 1 solid triangles, -1 floor only (can stand inside), 0 none */
    /* 0x0C4 */ s32 viewAngle;        /* |angle| from the last viewer's heading (Obj_InView) */
    /* 0x0C8 */ s32 unk_C8;
    /* 0x0CC */ s32 hitFrames;        /* frames since the hit window started; hitDamage is cleared after 3 */
    /* 0x0D0 */ s32 visible;        /* visible (Obj_UpdateVisible) */
    /* 0x0D4 */ s32 alerted;        /* alerted: never out of range, always sees the player (hit by an arrow, locked on) */
    /* 0x0D8 */ s32 unk_D8;        /* floors: surface kind for footsteps; actors: footstep flags (-1 unset) */
    /* 0x0DC */ s32 cooldown;        /* cooldown, one per frame */
    /* 0x0E0 */ s32 spellHit;        /* hit by the current spell (Hercules_Spells); cleared by the actor's update */
    /* 0x0E4 */ s32 unk_E4;        /* camera mode 0: player position x, set by Camera_SetMode */
    /* 0x0E8 */ s32 unk_E8;        /* camera mode 0: player position y */
    /* 0x0EC */ s32 unk_EC;        /* camera mode 0: player position z */
    /* 0x0F0 */ s32 savedRotX;        /* rotX saved with the position (Obj_SavePos) */
    /* 0x0F4 */ s32 savedRotY;        /* rotY saved */
    /* 0x0F8 */ s32 savedRotZ;        /* rotZ saved */
    /* 0x0FC */ f32 worldPos[3];     /* world position */
    /* 0x108 */ f32 vel[3];        /* per 100 ticks; added to worldPos by Obj_ApplyVelocity */
    /* 0x114 */ f32 accel[3];      /* per 100 ticks; added to vel by Obj_ApplyAccel */
    /* 0x120 */ f32 scanReach;       /* player: reach of the contact scan (written only) */
    /* 0x124 */ f32 animTime;       /* animation time in frames */
    /* 0x128 */ f32 radius;       /* collision radius */
    /* 0x12C */ f32 height;       /* height */
    /* 0x130 */ f32 shadowSize;       /* drop shadow size (Shadow_Draw); 0 = none */
    /* 0x134 */ f32 unk_134;       /* surface y of the collision == -1 object found below (Obj_MoveAndLand); effects: scale step */
    /* 0x138 */ f32 floorY;       /* floor y, passed in and out of Obj_MoveAndLand through gFloorY */
    /* 0x13C */ f32 floorNormal[3];    /* normal of the floor stood on (Obj_MoveAndLand) */
    /* 0x148 */ f32 viewPos[3];        /* view-space position: worldPos relative to the camera, rotated by the view matrix */
    /* 0x154 */ f32 scale[3];      /* 256 = 1.0 */
    /* 0x160 */ f32 prevPos[3];    /* position before this frame's movement (Obj_SavePos, Obj_MoveAndLand) */
    /* 0x16C */ void (*draw)(struct Object *obj);  /* draw callback, per frame by priority (Obj_DrawAll) */
    /* 0x170 */ void (*update)(struct Object *obj); /* update callback, per frame before the draws (Obj_RunUpdates) */
    /* 0x174 */ void (*destroy)(struct Object *obj); /* default Obj_Free frees the slot */
    /* 0x178 */ struct SkaAnim *skaAnim; /* skeletal animation state (SkaAnim_Create) */
    /* 0x17C */ Gfx *dl;      /* display list of the model slot (ModelSlot_GetDL) */
    /* 0x180 */ u8 pad_180[0x4];
    /* 0x184 */ Mtx *mtx;
    /* 0x188 */ Mtx *nodeMtx;      /* node matrices [2][node count] from malloc (ModelActor_DrawAttached) */
    /* 0x18C */ u8 pad_18C[0x4];
    /* 0x190 */ struct Object *sound; /* attached sound emitter (SoundEmitter_Create) */
    /* 0x194 */ s32 animSpeed;       /* animation speed, 256 = normal (ModelActor_SetAnim) */
} Object;
SIZE_ASSERT(Object, 0x198);

#endif
