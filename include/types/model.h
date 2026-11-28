#ifndef TYPES_MODEL_H
#define TYPES_MODEL_H

/* Model resources: header, node table, texture table. */

#include "ultra64.h"
#include "macros.h"

/* Model node (docs/resources.md "model", node table at ModelHeader.nodes): bind pose and
 * children, read by the SKA player (src/game/gfx/ska). */
typedef struct ModelNode {
    /* 0x00 */ u8 *name;
    /* 0x04 */ s16 parent;     /* parent node index, -1 for the root (model data) */
    /* 0x06 */ s16 childCount;
    /* 0x08 */ s16 *children;  /* node indices */
    /* 0x0C */ u8 pad_0C[0x4];
    /* 0x10 */ f32 trans[3];
    /* 0x1C */ f32 rot[3];     /* radians */
} ModelNode;
SIZE_ASSERT(ModelNode, 0x28);

/* Model texture (ModelHeader.textures): `data` is an offset in the model, or 0 and `bankIndex`
 * selects an entry of the level texture bank (TexBank_Get). The data starts with the texture
 * bank entry header: u8 format, u8 flags, u8 log2 width, u8 log2 height, u8 TLUT colors - 1. */
typedef struct ModelTexture {
    /* 0x00 */ char *name;
    /* 0x04 */ u8 *data;
    /* 0x08 */ s16 bankIndex;
    /* 0x0A */ u8 pad_0A[0x2];
} ModelTexture;
SIZE_ASSERT(ModelTexture, 0xC);

/* Model header (docs/resources.md "model", version 0x0103); the loaders turn the offsets into
 * addresses by adding the header's own address. */
typedef struct ModelHeader {
    /* 0x00 */ u16 version;
    /* 0x02 */ u16 flags;
    /* 0x04 */ s32 vtxCount;
    /* 0x08 */ s32 dlCount;    /* display-list count ("#dls=%d" debug print) */
    /* 0x0C */ s16 nodeCount;
    /* 0x0E */ s16 rootNode;    /* root node (Model_BuildNodeMatrices with node -1) */
    /* 0x10 */ s16 texCount;
    /* 0x12 */ u16 unk_12;
    /* 0x14 */ ModelNode *nodes;
    /* 0x18 */ ModelTexture *textures;
    /* 0x1C */ Vtx *vertices;
    /* 0x20 */ u8 *commands;  /* command stream */
    /* 0x24 */ f32 scale;    /* model scale: node translations and the skeleton are scaled by it */
} ModelHeader;
SIZE_ASSERT(ModelHeader, 0x28);

#endif
