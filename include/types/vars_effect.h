#ifndef TYPES_VARS_EFFECT_H
#define TYPES_VARS_EFFECT_H

/* ObjectVars views (types/object.h): the words at Object 0x2C..0x9F as effect, sprite and particle
 * objects. Offsets in the comments and pad names are Object offsets. Pointers to other types are
 * written `struct X *`. */

#include "ultra64.h"
#include "macros.h"

struct Object;
struct Particle;

/* Sprites drawn by Draw3DSpriteTex32x32x32Max and animated by Sprite_Animate (fire, sparks, ripples, splashes, dinars). */
typedef struct SpriteVars {
    /* 0x02C */ s32 r; /* vertex colour */
    /* 0x030 */ s32 g;
    /* 0x034 */ s32 b;
    /* 0x038 */ s32 a; /* vertex alpha; <= 0 hides the sprite */
    /* 0x03C */ s32 frame; /* gIconTable index of the current frame; distance divisor when scale[0] is -99 */
    /* 0x040 */ s32 firstFrame;
    /* 0x044 */ s32 lastFrame;
    /* 0x048 */ s32 oneShot; /* destroyed after the last frame instead of looping */
    /* 0x04C */ s32 frameTicks; /* timer reload per frame */
    /* 0x050 */ u8 pad_50[0x8];
    /* 0x058 */ s32 cullRange; /* view-axis cull range; 0 = none */
    /* 0x05C */ s32 bottomOrigin; /* origin at the bottom edge (else centred) */
    /* 0x060 */ s32 worldAligned; /* rotation in world space (RotMat_Load) */
    /* 0x064 */ u8 pad_64[0x2C];
    /* 0x090 */ s32 hitAnim; /* gHitEffect: the attacker's animation (same word in ParticleGenVars) */
    /* 0x094 */ u8 pad_94[0xC];
} SpriteVars;
SIZE_ASSERT(SpriteVars, 0x74);

/* Fire_Create's flame sprite: a sprite with a damage zone (Fire_Contact). */
typedef struct FireVars {
    /* 0x02C */ s32 r; /* vertex colour */
    /* 0x030 */ s32 g;
    /* 0x034 */ s32 b;
    /* 0x038 */ s32 a; /* vertex alpha */
    /* 0x03C */ s32 frame; /* gIconTable index of the current frame */
    /* 0x040 */ s32 firstFrame;
    /* 0x044 */ s32 lastFrame;
    /* 0x048 */ s32 oneShot;
    /* 0x04C */ s32 frameTicks; /* timer reload per frame (4, or the MOJO value) */
    /* 0x050 */ u8 pad_50[0x8];
    /* 0x058 */ s32 cullRange;
    /* 0x05C */ s32 bottomOrigin;
    /* 0x060 */ s32 worldAligned;
    /* 0x064 */ u8 pad_64[0x10];
    /* 0x074 */ s32 unk_74; /* zeroed by Fire_Contact after a hit, otherwise unused */
    /* 0x078 */ s32 unk_78; /* zeroed by Fire_Contact after a hit, otherwise unused */
    /* 0x07C */ s32 hurtRadius; /* horizontal reach of the damage zone; 0 after a hit */
    /* 0x080 */ s32 hurtHeight; /* vertical reach of the damage zone */
    /* 0x084 */ u8 pad_84[0x1C];
} FireVars;
SIZE_ASSERT(FireVars, 0x74);

/* Sprites drawn by Draw3DSprite (no creator found). */
typedef struct Sprite3DVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 halfSize; /* half the square's size; also the near-cull margin */
    /* 0x034 */ s32 rawTexels; /* image is raw RGBA16 texels without an RscImage header */
    /* 0x038 */ s32 color; /* vertex colour 0xBBGGRR */
    /* 0x03C */ s32 rotMode; /* 0 full rotation, 1 none (faces the camera), 2/3/4 only z/x/y */
    /* 0x040 */ s32 raise; /* raised by halfSize * raise */
    /* 0x044 */ u8 pad_44[0x5C];
} Sprite3DVars;
SIZE_ASSERT(Sprite3DVars, 0x74);

/* Models drawn by Obj_DrawModelAnimTex with an animated, scrolling texture (spell effects, shock waves). */
typedef struct AnimTexVars {
    /* 0x02C */ s32 frame; /* index into imageList */
    /* 0x030 */ s32 frameCount;
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 baseAlpha; /* alpha the creators set (0xFF); shock waves and the fire column fade from it */
    /* 0x03C */ u8 pad_3C[0x4];
    /* 0x040 */ s32 *imageList; /* image resource IDs */
    /* 0x044 */ s32 state; /* effect state; the spell update ends the effect through it */
    /* 0x048 */ s32 frameTicks; /* timer reload per image */
    /* 0x04C */ s32 startFrame; /* gFrameCount at creation */
    /* 0x050 */ u8 pad_50[0x4];
    /* 0x054 */ s32 texS; /* accumulated s scroll */
    /* 0x058 */ s32 texT;
    /* 0x05C */ s32 scrollS; /* s scroll per image tick; 0 with scrollT 0 = clamped load */
    /* 0x060 */ s32 scrollT;
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 tintR; /* prim colour when alpha < 255 */
    /* 0x06C */ s32 tintG;
    /* 0x070 */ s32 tintB;
    /* 0x074 */ u8 pad_74[0x2C];
} AnimTexVars;
SIZE_ASSERT(AnimTexVars, 0x74);

/* Spell objects of LightningSpell_Create and IceSpell_Create (type 0x58). */
typedef struct SpellVars {
    /* 0x02C */ s32 startFrame; /* gFrameCount at creation */
    /* 0x030 */ s32 state; /* 0 wait for ready, 1 create the effects, 2 player casting, 3 end */
    /* 0x034 */ s32 ready; /* set by its draw Obj_FollowPlayerNode once gPlayerNodePos is valid */
    /* 0x038 */ s32 effectCount; /* entries written to gSpellEffects */
    /* 0x03C */ s32 endDelay; /* frames waited in state 3 before alloc tag 0xD is freed */
    /* 0x040 */ s32 ended; /* the effects were told to end */
    /* 0x044 */ s32 liveBlocks; /* ice: IceBlock_Create objects still alive */
    /* 0x048 */ u8 pad_48[0x58];
} SpellVars;
SIZE_ASSERT(SpellVars, 0x74);

/* Beams of LightningBolt_Create (type 0x50) and IceBeam_Create (type 0x4F) from owner to target. */
typedef struct BeamVars {
    /* 0x02C */ s32 frame; /* index into imageList */
    /* 0x030 */ s32 frameCount;
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 baseAlpha; /* 0xFF, unread */
    /* 0x03C */ u8 pad_3C[0x4];
    /* 0x040 */ s32 *imageList;
    /* 0x044 */ s32 state; /* 1 aim and stretch, 2 destroy (set by the spell update) */
    /* 0x048 */ s32 frameTicks;
    /* 0x04C */ s32 startFrame;
    /* 0x050 */ u8 pad_50[0x4];
    /* 0x054 */ s32 texS;
    /* 0x058 */ s32 texT;
    /* 0x05C */ s32 scrollS;
    /* 0x060 */ s32 scrollT;
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 tintR; /* lightning: pulses */
    /* 0x06C */ s32 tintG;
    /* 0x070 */ s32 tintB;
    /* 0x074 */ struct Object *owner; /* beam start */
    /* 0x078 */ struct Object *target; /* beam end */
    /* 0x07C */ s32 aimHeight; /* height above the target's worldPos to aim at, by target type */
    /* 0x080 */ s32 rollTimer; /* frames to the next random roll, width and frameTicks */
    /* 0x084 */ u8 pad_84[0x1C];
} BeamVars;
SIZE_ASSERT(BeamVars, 0x74);

/* SpellGlow_Create's glow (type 0x52) at gPlayerNodePos. */
typedef struct SpellGlowVars {
    /* 0x02C */ s32 frame;
    /* 0x030 */ s32 frameCount;
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 baseAlpha; /* 0xFF, unread */
    /* 0x03C */ u8 pad_3C[0x4];
    /* 0x040 */ s32 *imageList;
    /* 0x044 */ s32 state; /* 0 follow gPlayerNodePos, 1 destroy (set by the spell update) */
    /* 0x048 */ s32 frameTicks;
    /* 0x04C */ s32 startFrame;
    /* 0x050 */ u8 pad_50[0x4];
    /* 0x054 */ s32 texS;
    /* 0x058 */ s32 texT;
    /* 0x05C */ s32 scrollS;
    /* 0x060 */ s32 scrollT;
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 tintR; /* kind 0x50: pulses */
    /* 0x06C */ s32 tintG;
    /* 0x070 */ s32 tintB;
    /* 0x074 */ u8 pad_74[0x8];
    /* 0x07C */ s32 kind; /* 0x50 lightning (red pulse), 0x4F ice */
    /* 0x080 */ u8 pad_80[0x20];
} SpellGlowVars;
SIZE_ASSERT(SpellGlowVars, 0x74);

/* FireSpellRing_Create's ring (type 0x51) on the player. */
typedef struct FireSpellRingVars {
    /* 0x02C */ s32 frame;
    /* 0x030 */ s32 frameCount;
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 baseAlpha; /* 0xFF, unread */
    /* 0x03C */ u8 pad_3C[0x4];
    /* 0x040 */ s32 *imageList;
    /* 0x044 */ s32 state; /* 0, unread */
    /* 0x048 */ s32 frameTicks;
    /* 0x04C */ s32 startFrame; /* destroyed 100 frames later */
    /* 0x050 */ u8 pad_50[0x4];
    /* 0x054 */ s32 texS;
    /* 0x058 */ s32 texT;
    /* 0x05C */ s32 scrollS;
    /* 0x060 */ s32 scrollT;
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 tintR; /* the tint source's alpha */
    /* 0x06C */ s32 tintG;
    /* 0x070 */ s32 tintB;
    /* 0x074 */ u8 pad_74[0x8];
    /* 0x07C */ struct Object *tintSource; /* object whose alpha becomes the ring's alpha and tint (the fire column) */
    /* 0x080 */ u8 pad_80[0x20];
} FireSpellRingVars;
SIZE_ASSERT(FireSpellRingVars, 0x74);

/* Shock waves of Shockwave_Create and CyclopsShockwave_Create (type 0x4E): grow and fade. */
typedef struct ShockwaveVars {
    /* 0x02C */ s32 frame;
    /* 0x030 */ s32 frameCount;
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 baseAlpha; /* alpha at size 0 */
    /* 0x03C */ s32 maxSize; /* scale[0] at which it ends */
    /* 0x040 */ s32 *imageList;
    /* 0x044 */ u8 pad_44[0x4];
    /* 0x048 */ s32 frameTicks;
    /* 0x04C */ u8 pad_4C[0x8];
    /* 0x054 */ s32 texS;
    /* 0x058 */ s32 texT;
    /* 0x05C */ s32 scrollS;
    /* 0x060 */ s32 scrollT;
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 tintR;
    /* 0x06C */ s32 tintG;
    /* 0x070 */ s32 tintB;
    /* 0x074 */ u8 pad_74[0x2C];
} ShockwaveVars;
SIZE_ASSERT(ShockwaveVars, 0x74);

/* FireSpell_Create's fire column (type 0x4D): widens, holds, shrinks. */
typedef struct FireSpellVars {
    /* 0x02C */ s32 frame;
    /* 0x030 */ s32 frameCount;
    /* 0x034 */ u8 pad_34[0x4];
    /* 0x038 */ s32 baseAlpha; /* alpha = baseAlpha * (1 - minHeight / scale[1]) */
    /* 0x03C */ s32 maxWidth; /* scale[0] at which widening stops */
    /* 0x040 */ s32 *imageList;
    /* 0x044 */ s32 state; /* 0 widen, 1 hold 50 frames, 2 shrink and end */
    /* 0x048 */ s32 frameTicks;
    /* 0x04C */ s32 stateFrame; /* gFrameCount when the current state began */
    /* 0x050 */ s32 minHeight; /* scale[1] it shrinks to before ending */
    /* 0x054 */ s32 texS;
    /* 0x058 */ s32 texT;
    /* 0x05C */ s32 scrollS;
    /* 0x060 */ s32 scrollT;
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 tintR;
    /* 0x06C */ s32 tintG;
    /* 0x070 */ s32 tintB;
    /* 0x074 */ u8 pad_74[0x2C];
} FireSpellVars;
SIZE_ASSERT(FireSpellVars, 0x74);

/* IceBlock_Create's block (type 0x5D) that encases an enemy. */
typedef struct IceBlockVars {
    /* 0x02C */ u8 pad_2C[0xC];
    /* 0x038 */ s32 unk_38; /* 0, unread */
    /* 0x03C */ u8 pad_3C[0x8];
    /* 0x044 */ s32 state; /* 1 fade in on the target, 2 count down then end (set by the spell update) */
    /* 0x048 */ u8 pad_48[0x4];
    /* 0x04C */ s32 startFrame;
    /* 0x050 */ u8 pad_50[0x4];
    /* 0x054 */ s32 holdFrames; /* frames before it melts in state 2 */
    /* 0x058 */ struct Object *owner; /* the ice spell object (its liveBlocks) */
    /* 0x05C */ u8 pad_5C[0x1C];
    /* 0x078 */ struct Object *target; /* enemy it encases */
    /* 0x07C */ s32 fadeStep; /* alpha added per frame in state 1 */
    /* 0x080 */ u8 pad_80[0x20];
} IceBlockVars;
SIZE_ASSERT(IceBlockVars, 0x74);

/* Weather_Create's snow or rain object (type 0x53). */
typedef struct WeatherVars {
    /* 0x02C */ s32 r; /* quad colour */
    /* 0x030 */ s32 g;
    /* 0x034 */ s32 b;
    /* 0x038 */ s32 intensity; /* quad alpha 0..255; snow scale follows it */
    /* 0x03C */ s32 fadeTicks; /* timer reload between intensity steps */
    /* 0x040 */ u8 pad_40[0x14];
    /* 0x054 */ s32 fadeStep; /* intensity step per tick: +2, -2 or 0 */
    /* 0x058 */ s32 kind; /* 0 snow, 1 rain streaks */
    /* 0x05C */ s32 targetIntensity; /* gSectorWeather, copied each frame */
    /* 0x060 */ s32 settleFrames; /* frames before camera motion moves the cells */
    /* 0x064 */ u8 pad_64[0x14];
    /* 0x078 */ Vtx *vtxBuf; /* 2 x 900 vertices, double-buffered */
    /* 0x07C */ u8 pad_7C[0x24];
} WeatherVars;
SIZE_ASSERT(WeatherVars, 0x74);

/* WarpFx_CreateLayer's model layers (type 0x54, model slots 0x73..0x76): pulsing alpha, turning texture. */
typedef struct TexTurnVars {
    /* 0x02C */ s32 lastFrame; /* gFrameCount of the last texture turn (once per frame) */
    /* 0x030 */ s32 texAngle; /* last turn angle (written only) */
    /* 0x034 */ s32 texTurn; /* angle the texture coordinates turn by per tick */
    /* 0x038 */ u8 pad_38[0x10];
    /* 0x048 */ s32 tickPeriod; /* timer reload (0 = every frame) */
    /* 0x04C */ u8 pad_4C[0x20];
    /* 0x06C */ s32 pulseShift; /* alpha pulse rate as a shift of gFrameCount: > 0 sin, < 0 cos, 0 none */
    /* 0x070 */ u8 pad_70[0x30];
} TexTurnVars;
SIZE_ASSERT(TexTurnVars, 0x74);

/* GlowDisc_Create's glow disc drawn by Obj_DrawDisc: a fan fading from the centre colour to black. */
typedef struct DiscVars {
    /* 0x02C */ s32 r; /* centre colour */
    /* 0x030 */ s32 g;
    /* 0x034 */ s32 b;
    /* 0x038 */ s32 segments; /* fan segments */
    /* 0x03C */ u8 pad_3C[0x1C];
    /* 0x058 */ s32 cullRange; /* view-axis cull range */
    /* 0x05C */ struct Object *parent; /* object it follows (at its model matrix *attachMtx when set); NULL = own position */
    /* 0x060 */ u8 pad_60[0x18];
    /* 0x078 */ Vtx *vtxBuf; /* fan vertices, double-buffered (freed by GlowDisc_Destroy) */
    /* 0x07C */ u8 pad_7C[0x24];
} DiscVars;
SIZE_ASSERT(DiscVars, 0x74);

/* TrailEffect_Create's weapon trail drawn by DrawTrailEffect. */
typedef struct TrailVars {
    /* 0x02C */ struct Object *owner; /* object the trail belongs to (unread) */
    /* 0x030 */ s32 *mtxIndex; /* the model matrix index variable to follow (gActorWeaponMtx, ...) */
    /* 0x034 */ f32 (*ends)[3]; /* the two end points in that matrix's space */
    /* 0x038 */ s32 baseAlpha; /* alpha restored on restart */
    /* 0x03C */ s32 fading; /* stop sampling and halve the alpha each frame */
    /* 0x040 */ f32 (*points)[3]; /* ring buffer of sampled point pairs */
    /* 0x044 */ s32 pointCount; /* ring buffer length */
    /* 0x048 */ s32 color; /* RGBA r << 24 | g << 16 | b << 8 | a; a fades */
    /* 0x04C */ s32 sampleCount; /* samples written so far; next index = sampleCount % pointCount */
    /* 0x050 */ s32 command; /* -50 off, 0xFFFF restart (becomes -40 running), -60 fade */
    /* 0x054 */ u8 pad_54[0x4C];
} TrailVars;
SIZE_ASSERT(TrailVars, 0x74);

/* ParticleGen_Create's particle generator (type 0x56). Words 0x38..0x50 are ParticleGen_Create's
 * arguments 6..12; their meaning depends on the generator type (pgenType). */
typedef struct ParticleGenVars {
    /* 0x02C */ s32 maxCount; /* particle slots */
    /* 0x030 */ s32 spawnCount; /* particles per spawn tick */
    /* 0x034 */ union {
        s32 interval; /* frames between spawn ticks */
        s32 dustCount; /* type 3: particles spawned so far */
    } spawn;
    /* 0x038 */ union {
        struct {
            /* 0x038 */ struct Object *owner;
            /* 0x03C */ struct Object *target;
            /* 0x040 */ s32 speed;
            /* 0x044 */ s32 arg9;
            /* 0x048 */ s32 arg10;
            /* 0x04C */ void *arg11;
            /* 0x050 */ s32 arg12;
        } args; /* as ParticleGen_Create stores them */
        struct {
            /* 0x038 */ s32 spawnRadius; /* random x/z offset range */
            /* 0x03C */ s32 yOffset; /* spawn height */
            /* 0x040 */ s32 speed; /* rise speed (vel y) */
            /* 0x044 */ s32 speedJitter;
            /* 0x048 */ s32 riseHeight; /* rise over which the masked channels fade */
            /* 0x04C */ s32 fadeMask; /* channels that fade: 1 r, 2 g, 4 b, 8 a */
            /* 0x050 */ s32 scale; /* particle scale */
        } rise; /* type 0x4E */
        struct {
            /* 0x038 */ s32 spawnRadius;
            /* 0x03C */ s32 yOffset;
            /* 0x040 */ s32 speed; /* initial vel y */
            /* 0x044 */ s32 speedJitter;
            /* 0x048 */ s32 gravity; /* accel y */
            /* 0x04C */ s32 spreadSpeed; /* random horizontal speed range */
            /* 0x050 */ s32 scale;
        } bounce; /* type 0x4D */
        struct {
            /* 0x038 */ s32 radius; /* orbit radius */
            /* 0x03C */ s32 yOffset;
            /* 0x040 */ u8 pad_40[0x8];
            /* 0x048 */ s32 riseHeight; /* rise over which g, b and a fade */
            /* 0x04C */ u8 pad_4C[0x8];
        } ring; /* type 1 */
        struct {
            /* 0x038 */ s32 riseHeight; /* rise over which the alpha fades */
            /* 0x03C */ s32 yOffset;
            /* 0x040 */ s32 speed; /* vel y */
            /* 0x044 */ s32 startAlpha;
            /* 0x048 */ s32 scale; /* initial particle scale */
            /* 0x04C */ s32 lineSpread; /* random offset along the heading (rotY) */
            /* 0x050 */ s32 speedJitter;
        } smoke; /* types 0x4B, 0x4C */
        struct {
            /* 0x038 */ s32 size; /* particle scale and spread speed */
            /* 0x03C */ s32 strength; /* adds strength / 8000 to the count and size */
            /* 0x040 */ u8 pad_40[0x4];
            /* 0x044 */ s32 alpha; /* shared alpha of all particles */
            /* 0x048 */ u8 pad_48[0xC];
        } dust; /* type 3 */
        struct {
            /* 0x038 */ s32 spawnRadius;
            /* 0x03C */ s32 yOffset;
            /* 0x040 */ s32 speed; /* vel y */
            /* 0x044 */ s32 speedJitter;
            /* 0x048 */ s32 gravity;
            /* 0x04C */ s32 spreadSpeed;
            /* 0x050 */ s32 oneShot; /* stop after maxCount spawns */
        } sparks; /* type 4 */
        struct {
            /* 0x038 */ struct Object *owner; /* spawn at it; -999 a fixed spot, NULL gPlayerNodePos */
            /* 0x03C */ s32 yOffset; /* height above the owner */
            /* 0x040 */ s32 speed; /* random-direction speed */
            /* 0x044 */ s32 speedJitter;
            /* 0x048 */ s32 gravity;
            /* 0x04C */ s32 fadeMask;
            /* 0x050 */ s32 fadeFrames; /* particle lifetime */
        } ownerBurst; /* types 2, 10, 12 */
        struct {
            /* 0x038 */ struct Object *owner; /* shooter */
            /* 0x03C */ struct Object *target; /* object aimed at */
            /* 0x040 */ s32 speed; /* shot speed */
            /* 0x044 */ s32 lifetime; /* frames a shot lives */
            /* 0x048 */ s32 aimHeight; /* height above the target's worldPos */
            /* 0x04C */ s32 *fireNode; /* model matrix index to fire from (owner vid 6 or 9) */
            /* 0x050 */ s32 spread; /* random aim and position spread */
        } shots; /* types 7, 8 */
        struct {
            /* 0x038 */ s32 fadeFrames; /* particle lifetime */
            /* 0x03C */ s32 yOffset;
            /* 0x040 */ s32 speed; /* random-direction speed */
            /* 0x044 */ s32 speedJitter;
            /* 0x048 */ s32 gravity;
            /* 0x04C */ s32 fadeMask;
            /* 0x050 */ s32 scale;
        } burst; /* types 5, 6, 11 */
    } cfg;
    /* 0x054 */ s32 spawnTotal; /* particles spawned so far; ParticleGen_Update counts a positive value down to state 3 */
    /* 0x058 */ u8 pad_58[0x8];
    /* 0x060 */ s32 freeDelay; /* frames in state 2 before it is freed */
    /* 0x064 */ s32 startFrame; /* gFrameCount at creation */
    /* 0x068 */ s32 state; /* 0 allocate, 1 run, 3 stopping (no new spawns), 2 finish */
    /* 0x06C */ s32 pgenType; /* generator type (ParticleGen_Create) */
    /* 0x070 */ s32 liveCount; /* particles alive */
    /* 0x074 */ struct Particle *particles; /* maxCount particles */
    /* 0x078 */ Vtx *vtxBuf; /* maxCount * 4 vertices, double-buffered */
    /* 0x07C */ s32 lastSpawnFrame; /* gFrameCount of the last spawn tick */
    /* 0x080 */ s32 textures[2]; /* image resources, indexed by Particle.tex */
    /* 0x088 */ s32 unk_88; /* zeroed, unread */
    /* 0x08C */ s32 unk_8C; /* zeroed, unread */
    /* 0x090 */ s32 hitAnim; /* gHitEffect: the attacker's animation (same word in SpriteVars) */
    /* 0x094 */ u8 pad_94[0xC];
} ParticleGenVars;
SIZE_ASSERT(ParticleGenVars, 0x74);

/* Ambient_Create's ambient particle field (type 0x5C). */
typedef struct AmbientVars {
    /* 0x02C */ u8 pad_2C[0xC];
    /* 0x038 */ s32 fadeAlpha; /* fade level 0..255 stepped by gAmbientMode */
    /* 0x03C */ s32 fadeTicks; /* timer reload between fade steps */
    /* 0x040 */ u8 pad_40[0x14];
    /* 0x054 */ s32 grid; /* particles per side */
    /* 0x058 */ s32 particleCount; /* grid * grid */
    /* 0x05C */ s32 cellSize;
    /* 0x060 */ s32 halfWidth; /* wrap distance */
    /* 0x064 */ s32 fieldHeight;
    /* 0x068 */ u8 pad_68[0x10];
    /* 0x078 */ Vtx *vtxBuf; /* particleCount * 4 vertices, double-buffered */
    /* 0x07C */ u8 pad_7C[0x24];
} AmbientVars;
SIZE_ASSERT(AmbientVars, 0x74);

/* SoundEmitter_Create's positional sound (type 0x5B), played by the audio thread. */
typedef struct SoundEmitterVars {
    /* 0x02C */ s32 reverbMax; /* reverb at the emitter (> 0x80 none), scaled by distance */
    /* 0x030 */ s32 repeatDelay; /* seconds between plays; 0 = once */
    /* 0x034 */ s32 fx; /* effect number in the bank */
    /* 0x038 */ s32 range; /* audible range; 0 = everywhere */
    /* 0x03C */ s32 inRange; /* listener was in range last frame */
    /* 0x040 */ u32 handle; /* libmus effect handle; 0 = none */
    /* 0x044 */ s32 reverb;
    /* 0x048 */ s32 freqOffset; /* frequency offset x10 */
    /* 0x04C */ s32 pan;
    /* 0x050 */ s32 volume;
    /* 0x054 */ s32 playFx; /* effect for the audio thread to start; -1 stop */
    /* 0x058 */ u8 pad_58[0x4];
    /* 0x05C */ s32 randomRepeat; /* random repeat delay on (value unused) */
    /* 0x060 */ s32 randomRange; /* random extra delay 1..n seconds */
    /* 0x064 */ u8 pad_64[0x24];
    /* 0x088 */ s32 bank; /* effect bank 0..2 */
    /* 0x08C */ s32 startDelay; /* ticks before the first play */
    /* 0x090 */ s32 enabled; /* 0 silences and stops it */
    /* 0x094 */ u8 pad_94[0xC];
} SoundEmitterVars;
SIZE_ASSERT(SoundEmitterVars, 0x74);

#endif
