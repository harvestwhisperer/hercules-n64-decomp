#ifndef TYPES_GEOMETRY_H
#define TYPES_GEOMETRY_H

/* Sectors and collision triangles. */

#include "ultra64.h"
#include "macros.h"
#include "types/math.h"
#include "types/object.h"

/* Sector (src/game/world/game table, filled by Sector_Load from a `#` model): a closed polygon. */
typedef struct Sector {
    /* 0x00 */ s32 id;         /* sector number (color byte 1 of point 0), 999 until set */
    /* 0x04 */ s32 count;      /* points, the first repeated at the end */
    /* 0x08 */ s32 kind;     /* kind (MOJO name prefix): 0 '#', 1 '@' camera, 2 '(' not for the player, 3 ''' weather, 4 ignored */
    /* 0x0C */ s32 weather;     /* color byte 2 of point 0; kind 3: weather intensity (gSectorWeather) */
    /* 0x10 */ s32 cameraPreset;     /* color byte 1 of point 1, -1 for 0: camera preset (ModifyCamera) */
    /* 0x14 */ s32 (*points)[2]; /* (x, z) */
} Sector;
SIZE_ASSERT(Sector, 0x18);

/* Collision triangle (src/game/world/geometry, built by Geom_InitTri; gModelSlotTris buffers). */
typedef struct GeomTri {
    /* 0x0 */ u16 v[3];  /* vertex indices, lowest vertex (y) first */
    /* 0x6 */ u16 flags; /* 1 = floor, 4 = wall, 0x8000 = hit (Geom_IntersectSegment flag 2) */
} GeomTri;
SIZE_ASSERT(GeomTri, 0x8);

/* Candidate triangle (src/game/world/geometry gGeomSubset, filled by Geom_GatherSubset). */
typedef struct GeomCandidate {
    /* 0x0 */ Object *obj;
    /* 0x4 */ u16 tri;  /* index into gModelSlotTris[obj->vid] */
    /* 0x6 */ u8 pad_6[0x2];
} GeomCandidate;
SIZE_ASSERT(GeomCandidate, 0x8);

/* Segment-triangle intersection (src/game/world/geometry gGeomHits, filled by Geom_IntersectSegment). */
typedef struct GeomHit {
    /* 0x00 */ s32 valid;
    /* 0x04 */ f32 unk_04;     /* segment start y less the hit's object-space y */
    /* 0x08 */ Vec3f normal;   /* unit triangle normal, object space */
    /* 0x14 */ f32 t;          /* hit position along the segment, 0..1 */
    /* 0x18 */ Vec3f pos;      /* hit point, world space */
    /* 0x24 */ Vec3f localPos; /* hit point, object space */
    /* 0x30 */ Object *obj;
    /* 0x34 */ GeomTri *tri;
} GeomHit;
SIZE_ASSERT(GeomHit, 0x38);

#endif
