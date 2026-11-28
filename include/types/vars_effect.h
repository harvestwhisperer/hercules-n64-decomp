#ifndef TYPES_VARS_EFFECT_H
#define TYPES_VARS_EFFECT_H

/* ObjectVars views (types/object.h): the words at Object 0x2C..0x9F as effect, sprite and particle
 * objects. Offsets in the comments and pad names are Object offsets. Pointers to other types are
 * written `struct X *`. */

#include "ultra64.h"
#include "macros.h"

struct Object;

/* Sprites drawn by Draw3DSpriteTex32x32x32Max and animated by Sprite_Animate (fire, sparks, ripples, splashes, dinars). */
typedef struct SpriteVars {
    /* 0x02C */ s32 r; /* vertex colour */
    /* 0x030 */ s32 g;
    /* 0x034 */ s32 b;
    /* 0x038 */ s32 a; /* vertex alpha; <= 0 hides the sprite */
    /* 0x03C */ s32 frame; /* gIconTable index of the current frame */
    /* 0x040 */ s32 firstFrame;
    /* 0x044 */ s32 lastFrame;
    /* 0x048 */ s32 oneShot; /* destroyed after the last frame instead of looping */
    /* 0x04C */ s32 frameTicks; /* timer reload per frame */
    /* 0x050 */ u8 pad_50[0x8];
    /* 0x058 */ s32 cullRange; /* view-axis cull range; 0 = none */
    /* 0x05C */ s32 bottomOrigin; /* origin at the bottom edge (else centred) */
    /* 0x060 */ s32 worldAligned; /* rotation in world space (RotMat_Load) */
    /* 0x064 */ u8 pad_64[0x2C];
    /* 0x090 */ s32 hitAnim; /* gHitEffect: the attacker's animation (same word in ParticleGen) */
    /* 0x094 */ u8 pad_94[0xC];
} SpriteVars;
SIZE_ASSERT(SpriteVars, 0x74);

/* Models drawn by Obj_DrawModelAnimTex with an animated, scrolling texture (spell effects, shock waves). */
typedef struct AnimTexVars {
    /* 0x02C */ s32 frame; /* index into imageList */
    /* 0x030 */ s32 frameCount;
    /* 0x034 */ u8 pad_34[0xC];
    /* 0x040 */ s32 *imageList; /* image resource IDs */
    /* 0x044 */ u8 pad_44[0x4];
    /* 0x048 */ s32 frameTicks; /* timer reload per image */
    /* 0x04C */ u8 pad_4C[0x8];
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

#endif
