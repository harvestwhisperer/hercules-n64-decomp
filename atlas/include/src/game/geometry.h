#ifndef SRC_GAME_GEOMETRY_H
#define SRC_GAME_GEOMETRY_H

#include "ultra64.h"
#include "types/unknown.h"

/* Candidate triangles near the last segment given to Geom_GatherSubset (at most 4000). */
extern s32 gGeomSubsetCount; /* count */
extern Unk_801466B0 gGeomSubset[4000];

/* Intersections found by Geom_IntersectSegment (at most 128; only [0] with flag 1). */
extern Unk_8014E3B0 gGeomHits[128];

void Geom_GatherSubset(Vec3f *a, Vec3f *b, s32 arg2);
s32 Geom_CastDown(Vec3f *pos, s32 flags);
void Geom_BuildModelTris(Unk_8001B5A4 *model, u8 *arg1, u8 *arg2);
s32 Geom_IntersectSegment(Vec3f *start, Vec3f *end, s32 flags);
void Geom_InitTri(Vtx *vtx, s32 *idx, s8 *bounds, Unk_800F6F00 *tri);

#endif
