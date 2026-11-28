#ifndef TYPES_EFFECTS_H
#define TYPES_EFFECTS_H

/* Particles of the particle generators and ambient effects. */

#include "ultra64.h"
#include "macros.h"

/* Particle of a particle generator (pgen object, type 0x56): ParticleGen_Update allocates maxCount
 * of them at particles (ParticleGenVars); the per-type updaters spawn and move them, ParticleGen_Draw draws each as a
 * textured quad (4 Vtx, double-buffered at vtxBuf). */
typedef struct Particle {
    /* 0x00 */ s32 active;    /* 0 free, 1 live; 2 spent (bursts, shots that hit), 3 shot bursting on a type 18 target */
    /* 0x04 */ f32 pos[3];
    /* 0x10 */ s32 angle;     /* roll of the quad, 16-bit angle; 0 = axis-aligned */
    /* 0x14 */ f32 scaleX;    /* times half the texture width */
    /* 0x18 */ f32 scaleY;    /* times half the texture height */
    /* 0x1C */ f32 accel[3];  /* per 100 ticks, added to vel */
    /* 0x28 */ f32 vel[3];    /* per 100 ticks, added to pos */
    /* 0x34 */ u8 color[4];   /* RGBA */
    /* 0x38 */ s32 birth;     /* frame counter (gFrameCount) at spawn */
    /* 0x3C */ s16 tex;       /* index into the generator's textures (ParticleGenVars.textures) */
    /* 0x3E */ s16 unk_3E;    /* per type: roll speed, bounce speed, or growth per frame */
    /* 0x40 */ s16 spin;    /* roll speed of a type 7/8 burst sprite */
    /* 0x42 */ s16 orbitAngle;    /* type 1: angle around the generator */
} Particle;
SIZE_ASSERT(Particle, 0x44);

/* Ambient particle (src/game/gfx/effects Ambient_Create: arrays of 0x44 bytes, one per grid cell;
 * moved by its update (AmbientParticle_Drift / AmbientParticle_Circle / AmbientParticle_Fall), drawn by Ambient_Draw). */
typedef struct AmbientParticle {
    /* 0x00 */ s16 type;        /* 1, 2, 4, 8 or 0x10 (sAmbientKinds) */
    /* 0x02 */ s16 state;       /* 0 = set up by the update on its first call, 1 = moving */
    /* 0x04 */ f32 pos[3];
    /* 0x10 */ s32 rot;         /* 16-bit angle of the sprite */
    /* 0x14 */ f32 scaleX;      /* sprite width scale */
    /* 0x18 */ f32 scaleY;      /* sprite height scale */
    /* 0x1C */ f32 vel[3];      /* per 100 ticks */
    /* 0x28 */ u8 color[4];
    /* 0x2C */ void (*update)(struct AmbientParticle *p);
    /* 0x30 */ s32 *frames;     /* texture resources of the animation */
    /* 0x34 */ s16 frameCount;
    /* 0x36 */ s16 frame;
    /* 0x38 */ s16 timer;       /* ticks left on the current frame */
    /* 0x3A */ s16 frameTime;
    /* 0x3C */ s16 unk_3C;
    /* 0x3E */ s16 unk_3E;
    /* 0x40 */ s16 unk_40;
    /* 0x42 */ s16 unk_42;
} AmbientParticle;
SIZE_ASSERT(AmbientParticle, 0x44);

#endif
