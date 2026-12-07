#ifndef SRC_GAME_WORLD_GEOMETRY_H
#define SRC_GAME_WORLD_GEOMETRY_H

#include "ultra64.h"
#include "types/geometry.h"
#include "types/math.h"
#include "types/model.h"

/* Candidate triangles near the last segment given to Geom_GatherSubset (at most 4000). */
extern s32 gGeomSubsetCount; /* count */
extern GeomCandidate gGeomSubset[4000];

/* Intersections found by Geom_IntersectSegment (at most 128; only [0] with flag 1). */
extern GeomHit gGeomHits[128];

void Geom_GatherSubset(Vec3f *a, Vec3f *b, s32 arg2);
s32 Geom_CastDown(Vec3f *pos, s32 flags);
void Geom_BuildModelTris(ModelHeader *model, s8 (*bounds)[4], GeomTri *tris);
s32 Geom_IntersectSegment(Vec3f *start, Vec3f *end, s32 flags);
void Geom_InitTri(Vtx *vtx, s32 *idx, s8 *bounds, GeomTri *tri);

#endif
