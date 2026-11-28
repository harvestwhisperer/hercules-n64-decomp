#ifndef TYPES_SKA_H
#define TYPES_SKA_H

/* SKA skeletal animation: stream header, channels, keys, pose, player. */

#include "ultra64.h"
#include "macros.h"
#include "types/model.h"
#include "types/object.h"

/* SKA node pose (src/game/gfx/ska): scale, rotation (radians), translation. */
typedef struct SkaPose {
    /* 0x00 */ f32 scale[3];
    /* 0x0C */ f32 rot[3];
    /* 0x18 */ f32 trans[3];
} SkaPose;
SIZE_ASSERT(SkaPose, 0x24);

/* SKA node key values in stream units (src/game/gfx/ska): scale, rotation (2pi / (1 << rotShift)),
 * translation (model units). */
typedef struct SkaKey {
    /* 0x00 */ s32 scale[3];
    /* 0x0C */ s32 rot[3];
    /* 0x18 */ s32 trans[3];
} SkaKey;
SIZE_ASSERT(SkaKey, 0x24);

/* `ska` resource header (docs/resources.md), followed by the bit stream: a 6-bit channel code
 * per node, then the keys. */
typedef struct SkaHeader {
    /* 0x0 */ u16 version;   /* 0x0100 */
    /* 0x2 */ u16 keyCount;
    /* 0x4 */ u16 nodeCount;
    /* 0x6 */ u8 shifts;     /* low nibble: frames per key - 1; high nibble: rotation shift - 1 */
    /* 0x7 */ u8 flags;      /* bit 0: scale keys, and scaleRange follows */
    /* 0x8 */ f32 scaleRange[2];
} SkaHeader;
SIZE_ASSERT(SkaHeader, 0x10);

/* SKA node channel flags, from the 6-bit code per node at the start of the stream (ska_load). */
typedef struct SkaChannel {
    /* 0x0 */ s32 hasScale; /* code bit 5 */
    /* 0x4 */ s32 hasTrans; /* code bit 4 */
    /* 0x8 */ s32 rotBits;  /* code bits 0-3, 15 meaning 17: largest rotation delta width */
} SkaChannel;
SIZE_ASSERT(SkaChannel, 0xC);

/* SKA animation player (src/game/gfx/ska; Object.skaAnim, 0x60 bytes from malloc): the decoder
 * state of one `ska` resource on one model, and the node pose it produces. The per-node arrays
 * share one malloc block of 0xE4 bytes per node. */
typedef struct SkaAnim {
    /* 0x00 */ SkaHeader *data; /* `ska` resource */
    /* 0x04 */ f32 *scaleRange;   /* scale = [0] + value * [1]: header +08, else sSkaDefaultScaleRange */
    /* 0x08 */ s32 keyStep;       /* frames per key (header +06 low nibble + 1) */
    /* 0x0C */ s32 rotShift;      /* rotation unit 2pi / (1 << rotShift) (header +06 high nibble + 1) */
    /* 0x10 */ ModelHeader *model;
    /* 0x14 */ f32 transScale;    /* 1 / model->scale */
    /* 0x18 */ s32 nodeCount;
    /* 0x1C */ f32 time;          /* frame of the current pose */
    /* 0x20 */ SkaPose *pose;
    /* 0x24 */ f32 blend;         /* frames left blending from blendFrom */
    /* 0x28 */ f32 blendStep;     /* 1 / initial blend frames */
    /* 0x2C */ SkaPose *blendFrom;
    /* 0x30 */ u8 *bits;          /* key stream read position */
    /* 0x34 */ s32 bitPos;
    /* 0x38 */ u8 *bitsStart;     /* first key */
    /* 0x3C */ s32 bitPosStart;
    /* 0x40 */ s32 key;           /* next key to decode */
    /* 0x44 */ SkaChannel *chans;
    /* 0x48 */ SkaKey *value;
    /* 0x4C */ SkaKey *delta;
    /* 0x50 */ SkaPose *keyPose[2]; /* decoded keys keyIndex[0], keyIndex[1] */
    /* 0x58 */ s32 keyIndex[2];   /* -1: none */
} SkaAnim;
SIZE_ASSERT(SkaAnim, 0x60);

#endif
