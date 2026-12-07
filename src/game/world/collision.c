#include "common.h"
#include "types/geometry.h"
#include "types/math.h"
#include "ultra64.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static s32 D_80146030[2];
static f32 sPlayerWallRadius; /* player radius matching Obj_CollideWalls's radiusSq (written only) */
static s32 D_8014603C;
static s32 D_80146040[4];
static Vec3f sSegmentHit; /* point hit by Collision_SegmentBlocked */

#include "src/game/world/collision.h"
#include "src/game/world/geometry.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/vecmath.h"
#include "src/game/core/resource.h"

/* Collision data of each model slot (src/game/core/resource). */

extern Object *gLastFloorObject; /* floor object found by Obj_MoveAndLand */
extern Object *gScrollWallObject; /* wall object drawn by Obj_DrawModelScroll touched in Obj_CollideWalls */
extern Object *gSegmentHitObject; /* object hit by Collision_SegmentBlocked */

/* Swaps two floats. */
void SwapF32(f32 *a, f32 *b) {
    f32 tmp = *a;

    *a = *b;
    *b = tmp;
}

/* Box `in` moved by (x, y, z). */
void Box_Translate(Box3f *out, Box3f *in, f32 x, f32 y, f32 z) {
    out->min.x = in->min.x + x;
    out->max.x = in->max.x + x;
    out->min.y = in->min.y + y;
    out->max.y = in->max.y + y;
    out->min.z = in->min.z + z;
    out->max.z = in->max.z + z;
}

/* Box enclosing boxes a and b. */
void Box_Union(Box3f *out, Box3f *a, Box3f *b) {
    out->min.x = a->min.x;
    out->min.y = a->min.y;
    out->min.z = a->min.z;
    out->max.x = a->max.x;
    out->max.y = a->max.y;
    out->max.z = a->max.z;
    if (out->min.x > b->min.x) {
        out->min.x = b->min.x;
    }
    if (out->min.y > b->min.y) {
        out->min.y = b->min.y;
    }
    if (out->min.z > b->min.z) {
        out->min.z = b->min.z;
    }
    if (out->max.x < b->max.x) {
        out->max.x = b->max.x;
    }
    if (out->max.y < b->max.y) {
        out->max.y = b->max.y;
    }
    if (out->max.z < b->max.z) {
        out->max.z = b->max.z;
    }
}

/* Moves obj from its previous position (prevPos) to worldPos against the world. Unless
 * `fallOnly`, slides it along the walls first (Obj_CollideWalls). Then casts a segment down from
 * its body through the triangles of the solid objects nearby: the highest floor under the
 * player (the nearest one for other objects) goes to gFloorY, its object to gFloorObject and
 * gLastFloorObject, its normal to gFloorNormal and floorNormal. Lands obj on it when falling onto it and
 * returns 1; with no floor at all obj stays where it was (also 1). A ceiling hit by the rising
 * player pushes it back down. */
s32 Obj_MoveAndLand(Object *obj, s32 fallOnly) {
    Vec3f lo;
    Vec3f hi;
    Vec3f unused40;
    Vec3f n;
    Vec3f c0;
    Vec3f c1;
    Vec3f c2;
    Vec3f unused90;
    Vec3f dir;
    Vec3f unusedB0;
    Vec3f tmp;
    Vec3f unusedD0;
    Vec3f start;
    Vec3f end;
    Vec3f hit;
    Vec3f unused110;
    Vec3f v0;
    Vec3f v1;
    Vec3f v2;
    Box3f box;
    Box3f boxNow;
    Box3f boxPrev;
    Vec3f delta;
    Vec3f pos;
    Vec3f wall;
    f32 radiusSq;
    s32 wallMode;
    s32 blocked;
    f32 minGap;
    s32 isPlayer;
    s32 i;
    s32 take;
    Object *other;
    GeomTri *tri;
    Vtx *verts;
    f32 best;
    f32 ceiling;
    f32 gap;
    f32 d0;
    f32 d1;
    f32 t;
    f32 e0;

    gFloorNormal[0] = 0.0f;
    gFloorNormal[1] = 0.0f;
    gFloorNormal[2] = 0.0f;
    gWallNormal[0] = 0.0f;
    gWallNormal[1] = 0.0f;
    gWallNormal[2] = 0.0f;
    box.min.x = -(obj->radius + 150.0f);
    box.min.y = 50.0f;
    box.min.z = -(obj->radius + 150.0f);
    box.max.x = obj->radius + 150.0f;
    box.max.y = obj->height;
    box.max.z = obj->radius + 150.0f;
    wallMode = 0;
    blocked = 0;
    gLastFloorObject = NULL;
    gWallObject = NULL;
    gFloorObject = NULL;
    gSurfaceObject = NULL;
    gScrollWallObject = NULL;
    radiusSq = 101.0f * 101.0f;
    isPlayer = obj == gPlayer;

    if (!fallOnly) {
        Vec3_Sub(&delta.x, obj->worldPos, obj->prevPos);
        pos.x = obj->prevPos[0];
        pos.y = obj->prevPos[1];
        pos.z = obj->prevPos[2];
        if (isPlayer) {
            wallMode = 1;
            if (obj->vid == 5) {
                sPlayerWallRadius = 151.0f;
                radiusSq = 151.0f * 151.0f;
            } else {
                radiusSq = 101.0f * 101.0f;
                sPlayerWallRadius = 101.0f;
                if (obj->radius > 101.0f) {
                    sPlayerWallRadius = 201.0f;
                    radiusSq = 201.0f * 201.0f;
                }
            }
        }
        Obj_CollideWalls(obj, &pos, &delta, &box, &wall, &radiusSq, wallMode);
        if (obj->collision != -1) {
            Vec3_Add(obj->worldPos, &delta.x, &pos.x);
        }
    }

    /* candidate triangles around the move */
    Box_Translate(&boxNow, &box, obj->worldPos[0], obj->worldPos[1], obj->worldPos[2]);
    Box_Translate(&boxPrev, &box, obj->prevPos[0], obj->prevPos[1], obj->prevPos[2]);
    Box_Union(&box, &boxPrev, &boxNow);
    lo.x = box.min.x;
    lo.y = box.min.y;
    lo.z = box.min.z;
    hi.x = box.max.x;
    hi.y = box.max.y;
    hi.z = box.max.z;
    if (hi.x < lo.x) {
        SwapF32(&lo.x, &hi.x);
    }
    if (lo.y > hi.y) {
        SwapF32(&lo.y, &hi.y);
    }
    if (lo.z > hi.z) {
        SwapF32(&lo.z, &hi.z);
    }
    Geom_GatherSubset(&lo, &hi, 1);

    /* vertical segment from the body down */
    start.x = obj->worldPos[0];
    if (isPlayer) {
        start.y = obj->prevPos[1] + obj->height;
    } else {
        ceiling = obj->height - 100.0f;
        if (ceiling < 50.0) {
            ceiling = 50.0f;
        }
        start.y = obj->worldPos[1] + ceiling;
    }
    start.z = obj->worldPos[2];
    end.x = obj->worldPos[0];
    end.y = obj->worldPos[1] - 25000.0f;
    end.z = obj->worldPos[2];
    ceiling = 25000.0f;
    Vec3_Sub(&dir.x, &end.x, &start.x);
    best = 2.0f;
    minGap = 1000000.0f;

    for (i = 0; i < gGeomSubsetCount; i++) {
        other = gGeomSubset[i].obj;
        tri = &gModelSlotTris[other->vid][gGeomSubset[i].tri];
        verts = gModelSlotVtx[other->vid];
        v0.x = verts[tri->v[0]].v.ob[0] + other->worldPos[0];
        v0.y = verts[tri->v[0]].v.ob[1] + other->worldPos[1];
        v0.z = verts[tri->v[0]].v.ob[2] + other->worldPos[2];
        v1.x = verts[tri->v[1]].v.ob[0] + other->worldPos[0];
        v1.y = verts[tri->v[1]].v.ob[1] + other->worldPos[1];
        v1.z = verts[tri->v[1]].v.ob[2] + other->worldPos[2];
        v2.x = verts[tri->v[2]].v.ob[0] + other->worldPos[0];
        v2.y = verts[tri->v[2]].v.ob[1] + other->worldPos[1];
        v2.z = verts[tri->v[2]].v.ob[2] + other->worldPos[2];
        Vec3_TriNormal(&n.x, &v0.x, &v1.x, &v2.x);

        /* the segment must cross the plane from the front */
        d0 = Vec3_Dot(&n.x, Vec3_Sub(&tmp.x, &start.x, &v0.x));
        d1 = Vec3_Dot(&n.x, Vec3_Sub(&tmp.x, &end.x, &v0.x));
        if (!(d0 >= 0.0f && d1 < 0.0)) {
            continue;
        }
        t = d0 - d1;
        if (!(fabsf(t) > 1e-7)) {
            continue;
        }
        t = d0 / t;
        if (!(t >= 0.0f && t <= 1.0)) {
            continue;
        }
        Vec3_Sub(&tmp.x, &end.x, &start.x);
        Vec3_Scale(&hit.x, &tmp.x, t);
        Vec3_Add(&hit.x, &hit.x, &start.x);

        /* the crossing point must lie inside all three edges */
        Vec3_Cross(&c0.x, Vec3_Sub(&tmp.x, &v1.x, &v0.x), &dir.x);
        Vec3_Cross(&c1.x, Vec3_Sub(&tmp.x, &v2.x, &v1.x), &dir.x);
        Vec3_Cross(&c2.x, Vec3_Sub(&tmp.x, &v0.x, &v2.x), &dir.x);
        e0 = Vec3_Dot(&c0.x, Vec3_Sub(&tmp.x, &hit.x, &v0.x));
        d0 = Vec3_Dot(&c1.x, Vec3_Sub(&tmp.x, &hit.x, &v1.x));
        d1 = Vec3_Dot(&c2.x, Vec3_Sub(&tmp.x, &hit.x, &v2.x));
        if (e0 >= 0.0f && d0 >= 0.0f && d1 >= 0.0f) {
            if (other->collision == -1 && hit.y >= obj->worldPos[1]) {
                obj->unk_134 = hit.y;
                gSurfaceObject = other;
            } else {
                take = FALSE;
                if (isPlayer) {
                    /* lowest ceiling above the head while rising */
                    if (obj->vel[1] > 0.0f && hit.y < ceiling &&
                        obj->prevPos[1] + (obj->height - 100.0f) < hit.y) {
                        ceiling = hit.y;
                    }
                    /* highest floor below the head */
                    gap = obj->prevPos[1] + (obj->height - 100.0f) - hit.y;
                    if (gap >= 0.0f && gap < minGap) {
                        minGap = gap;
                        take = TRUE;
                    }
                } else if (t < best) {
                    take = TRUE;
                }
                if (take) {
                    best = t;
                    gFloorObject = other;
                    gLastFloorObject = other;
                    gFloorNormal[0] = n.x;
                    gFloorNormal[1] = n.y;
                    gFloorNormal[2] = n.z;
                }
            }
        }
    }

    if (best != 2.0) {
        Vec3_Sub(&tmp.x, &end.x, &start.x);
        Vec3_Scale(&hit.x, &tmp.x, best);
        Vec3_Add(&hit.x, &hit.x, &start.x);
        gFloorY = hit.y;
        if (ceiling != 25000.0f) {
            blocked = TRUE;
        }
    }
    if (best == 2.0) {
        /* no floor: stay */
        obj->worldPos[0] = obj->prevPos[0];
        obj->worldPos[1] = obj->prevPos[1];
        obj->worldPos[2] = obj->prevPos[2];
        gFloorNormal[0] = 0.0f;
        gFloorNormal[1] = 0.0f;
        gFloorNormal[2] = 0.0f;
        obj->floorNormal[0] = gFloorNormal[0];
        obj->floorNormal[1] = gFloorNormal[1];
        obj->floorNormal[2] = gFloorNormal[2];
        gWallObject = NULL;
        gFloorObject = NULL;
        return 1;
    }
    if (best != 2.0) {
        if (obj->worldPos[1] <= gFloorY && !blocked && obj->vel[1] <= 0.0f) {
            /* landed */
            obj->worldPos[1] = gFloorY;
            obj->vel[1] = 0.0f;
            obj->floorNormal[0] = gFloorNormal[0];
            obj->floorNormal[1] = gFloorNormal[1];
            obj->floorNormal[2] = gFloorNormal[2];
            return 1;
        }
    }
    if (blocked) {
        if (fabsf(ceiling - obj->worldPos[1]) < obj->height + 300.0f) {
            obj->worldPos[0] = obj->prevPos[0];
            obj->worldPos[1] = obj->prevPos[1];
            obj->worldPos[2] = obj->prevPos[2];
        } else {
            obj->worldPos[1] = ceiling - (obj->height + 150.0f);
        }
        if (obj->vel[1] > 0.0f) {
            obj->vel[1] = -50.0f;
        }
        gFloorNormal[0] = 0.0f;
        gFloorNormal[1] = 0.0f;
        gFloorNormal[2] = 0.0f;
        obj->floorNormal[0] = gFloorNormal[0];
        obj->floorNormal[1] = gFloorNormal[1];
    } else {
        gFloorNormal[0] = 0.0f;
        gFloorNormal[1] = 0.0f;
        gFloorNormal[2] = 0.0f;
        obj->floorNormal[0] = gFloorNormal[0];
        obj->floorNormal[1] = gFloorNormal[1];
    }
    gFloorObject = NULL;
    obj->floorNormal[2] = gFloorNormal[2];
    return 0;
}

/* Tests the segment a-b against the triangles of the solid objects (collision > 0) near it,
 * from b to a, and also from a to b when gFallTimer is -50. On a hit, keeps the object in
 * gSegmentHitObject and the point in sSegmentHit and returns 1. */
s32 Collision_SegmentBlocked(Vec3f *a, Vec3f *b) {
    Vec3f dir[2];
    Vec3f tmp;
    Vec3f n;
    Vec3f c0;
    Vec3f c1;
    Vec3f c2;
    Vec3f start;
    Vec3f end;
    Vec3f hit;
    Vec3f v0;
    Vec3f v1;
    Vec3f v2;
    s32 i;
    s32 passes;
    s32 pass;
    Object *obj;
    GeomTri *tri;
    Vtx *verts;
    f32 d0;
    f32 d1;
    f32 t;
    f32 e0;

    passes = 1;
    gSegmentHitObject = NULL;
    if (gFallTimer == -50) {
        passes = 2;
    }
    Geom_GatherSubset(a, b, 1);
    Vec3_Sub(&dir[0].x, &a->x, &b->x);
    Vec3_Normalize(&dir[0].x, &dir[0].x);
    Vec3_Sub(&dir[1].x, &b->x, &a->x);
    Vec3_Normalize(&dir[1].x, &dir[1].x);

    for (i = 0; i < gGeomSubsetCount; i++) {
        obj = gGeomSubset[i].obj;
        if (obj->collision <= 0) {
            continue;
        }
        tri = &gModelSlotTris[obj->vid][gGeomSubset[i].tri];
        verts = gModelSlotVtx[obj->vid];
        v0.x = verts[tri->v[0]].v.ob[0] + obj->worldPos[0];
        v0.y = verts[tri->v[0]].v.ob[1] + obj->worldPos[1];
        v0.z = verts[tri->v[0]].v.ob[2] + obj->worldPos[2];
        v1.x = verts[tri->v[1]].v.ob[0] + obj->worldPos[0];
        v1.y = verts[tri->v[1]].v.ob[1] + obj->worldPos[1];
        v1.z = verts[tri->v[1]].v.ob[2] + obj->worldPos[2];
        v2.x = verts[tri->v[2]].v.ob[0] + obj->worldPos[0];
        v2.y = verts[tri->v[2]].v.ob[1] + obj->worldPos[1];
        v2.z = verts[tri->v[2]].v.ob[2] + obj->worldPos[2];
        Vec3_TriNormal(&n.x, &v0.x, &v1.x, &v2.x);

        for (pass = 0; pass < passes; pass++) {
            do {
                do {
                    switch (pass) {
                        case 0:
                            start = *b;
                            end = *a;
                            break;
                        case 1:
                            start = *a;
                            end = *b;
                            break;
                    }
                } while (0);
            } while (0);
            /* the segment must cross the plane from the front */
            d0 = Vec3_Dot(&n.x, Vec3_Sub(&tmp.x, &start.x, &v0.x));
            d1 = Vec3_Dot(&n.x, Vec3_Sub(&tmp.x, &end.x, &v0.x));
            if (!(d0 >= 0.0 && d1 < 0.0)) {
                continue;
            }
            t = d0 - d1;
            if (!(fabsf(t) > 1e-7)) {
                continue;
            }
            t = d0 / t;
            if (!(t >= 0.0 && t < 1.0)) {
                continue;
            }
            Vec3_Sub(&tmp.x, &end.x, &start.x);
            Vec3_Scale(&hit.x, &tmp.x, t);
            Vec3_Add(&hit.x, &hit.x, &start.x);

            /* the crossing point must lie inside all three edges */
            Vec3_Cross(&c0.x, Vec3_Sub(&tmp.x, &v1.x, &v0.x), &dir[pass].x);
            Vec3_Cross(&c1.x, Vec3_Sub(&tmp.x, &v2.x, &v1.x), &dir[pass].x);
            Vec3_Cross(&c2.x, Vec3_Sub(&tmp.x, &v0.x, &v2.x), &dir[pass].x);
            e0 = Vec3_Dot(&c0.x, Vec3_Sub(&tmp.x, &hit.x, &v0.x));
            d0 = Vec3_Dot(&c1.x, Vec3_Sub(&tmp.x, &hit.x, &v1.x));
            d1 = Vec3_Dot(&c2.x, Vec3_Sub(&tmp.x, &hit.x, &v2.x));
            if (e0 > 0.0f && d0 > 0.0f && d1 > 0.0f) {
                gSegmentHitObject = obj;
                sSegmentHit = hit;
                return 1;
            }
        }
    }
    return 0;
}

/* Pushes obj out of the bounding box of solid object `other`'s model: onto its top when obj
 * came from above, else back out of the side it came from (by its previous position). Returns
 * 1 when obj touched the box. */
s32 Obj_PushOutOfBox(Object *obj, Object *other) {
    f32 minX;
    f32 maxX;
    f32 minZ;
    f32 maxY;
    f32 maxZ;
    f32 r;
    s32 side;
    s32 dx;
    s32 dz;

    minX = other->worldPos[0] + gModelSlotBoundsMin[other->vid][0];
    maxX = other->worldPos[0] + gModelSlotBoundsMax[other->vid][0];
    minZ = other->worldPos[2] + gModelSlotBoundsMin[other->vid][2];
    maxY = other->worldPos[1] + gModelSlotBoundsMax[other->vid][1];
    side = 0;
    maxZ = other->worldPos[2] + gModelSlotBoundsMax[other->vid][2];
    r = obj->radius / 2.0f;
    if (maxY < obj->worldPos[1]) {
        return 0;
    }
    if (obj->worldPos[1] + obj->height < other->worldPos[1] + gModelSlotBoundsMin[other->vid][1]) {
        return 0;
    }
    if (maxY <= obj->prevPos[1] && obj->worldPos[1] <= maxY && minX - r <= obj->worldPos[0] &&
        obj->worldPos[0] <= maxX + r && minZ - r <= obj->worldPos[2] && obj->worldPos[2] <= maxZ + r) {
        /* came down onto the top */
        obj->worldPos[1] = maxY + 1.0f;
        return 1;
    }
    if (obj->worldPos[0] < minX - r || maxX + r < obj->worldPos[0] || obj->worldPos[2] < minZ - r ||
        maxZ + r < obj->worldPos[2]) {
        return 0;
    }

    /* sides the previous position was outside of: 1 +x, 4 -x, 2 +z, 8 -z */
    dx = obj->prevPos[0] - other->worldPos[0];
    if (gModelSlotBoundsMax[other->vid][0] + r <= dx) {
        side |= 1;
    }
    if (dx <= gModelSlotBoundsMin[other->vid][0] - r) {
        side |= 4;
    }
    dz = obj->prevPos[2] - other->worldPos[2];
    if (gModelSlotBoundsMax[other->vid][2] + r <= dz) {
        side |= 2;
    }
    if (dz <= gModelSlotBoundsMin[other->vid][2] - r) {
        side |= 8;
    }
    switch (side) {
        case 1:
        case 3:
        case 9:
            obj->worldPos[0] = other->worldPos[0] + gModelSlotBoundsMax[other->vid][0] + r;
            break;
        case 2:
            obj->worldPos[2] = other->worldPos[2] + gModelSlotBoundsMax[other->vid][2] + r;
            break;
        case 4:
        case 5:
        case 6:
            obj->worldPos[0] = other->worldPos[0] + gModelSlotBoundsMin[other->vid][0] - r;
            break;
        case 8:
            obj->worldPos[2] = other->worldPos[2] + gModelSlotBoundsMin[other->vid][2] - r;
            break;
    }
    return 1;
}

/* Pushes vel away from the corner at (dx, dz) and keeps its squared distance as the new limit. */
#define PUSH_FROM_CORNER()          \
    *radiusSq = d2;                 \
    len = sqrtf(d2);                \
    tmp.x = dx / len;               \
    tmp.y = 0.0f;                   \
    tmp.z = dz / len;               \
    Vec3_Add(&vel->x, &tmp.x, &vel->x)

/* Wall hit (n is the wall normal negated). An collision == -1 wall drawn by Obj_DrawModelScroll is only
 * recorded in gScrollWallObject, and an OBJ_TYPE_ARROW object passes the other collision == -1 walls; otherwise
 * slides vel along the wall and pushes it out to the radius less 10 (an collision == -1 obj is
 * moved onto the wall plane instead), and records the wall. */
#define HIT_WALL()                                                                    \
    if (other->collision == -1) {                                                        \
        if (other->draw == (void *)Obj_DrawModelScroll) {                                 \
            gScrollWallObject = other;                                                       \
            continue;                                                                 \
        }                                                                             \
        if (obj->type == OBJ_TYPE_ARROW) {                                                      \
            continue;                                                                 \
        }                                                                             \
    }                                                                                 \
    if (obj->collision != -1) {                                                          \
        wn.x = -n.x;                                                                  \
        wn.y = 0.0f;                                                                  \
        wn.z = -n.z;                                                                  \
        Vec3_Normalize(&wn.x, &wn.x);                                                 \
        approach = Vec3_Dot(&wn.x, &vel->x);                                          \
        Vec3_Scale(&tmp.x, &wn.x, -approach);                                         \
        if (tmp.y != 0.0 && n.y < 0.0f) {                                             \
            tmp.y = 0.0f;                                                             \
        }                                                                             \
        Vec3_Add(&vel->x, &tmp.x, &vel->x);                                           \
        if (obj == gPlayer || obj->type == OBJ_TYPE_ARROW) {                                 \
            Vec3_Scale(&tmp.x, &n.x, (obj->radius - 10.0f - dist) * -0.2f);          \
        } else {                                                                      \
            Vec3_Scale(&tmp.x, &n.x, (obj->radius - 10.0f - dist) * -0.4f);          \
        }                                                                             \
        Vec3_Add(&vel->x, &tmp.x, &vel->x);                                           \
    } else {                                                                          \
        obj->worldPos[0] = proj.x;                                                      \
        obj->worldPos[2] = proj.z;                                                      \
    }                                                                                 \
    gWallObject = other;                                                              \
    gWallNormal[0] = -n.x;                                                             \
    gWallNormal[1] = -n.y;                                                             \
    gWallNormal[2] = -n.z

/* Wall response for a body at pos moving by vel: pushes vel back from the walls (triangles
 * of the solid objects nearby with normal y < 0.8) that the body's radius (radius) touches or
 * that the move crosses, and keeps the wall object in gWallObject and its normal in
 * gWallNormal. With `mode` 1 (the player) or 2 it also pushes away from triangle corners
 * within the radius (squared, *radiusSq, the nearest one wins). */
void Obj_CollideWalls(Object *obj, Vec3f *pos, Vec3f *vel, Box3f *box, Vec3f *arg4, f32 *radiusSq,
                   s32 mode) {
    Box3f b;
    Box3f unused30;
    Vec3f n;
    Vec3f c0;
    Vec3f c1;
    Vec3f c2;
    Vec3f unused88;
    Vec3f unused98;
    Vec3f tmp;
    Vec3f unusedB8;
    Vec3f lo;
    Vec3f hi;
    Vec3f unusedE8;
    Vec3f unusedF8;
    Vec3f proj;
    Vec3f wn;
    Vec3f unused128;
    Vec3f v0;
    Vec3f v1;
    Vec3f v2;
    Vec3f velN;
    Vec3f hv;
    Vec3f next;
    Vec3f cross;
    s32 i;
    s32 k;
    s32 low;
    s32 high;
    Object *other;
    GeomTri *tri;
    Vtx *verts;
    f32 lift;
    f32 cx;
    f32 cz;
    f32 ny;
    f32 approach;
    f32 dist;
    f32 distNext;
    f32 t;
    f32 e0;
    f32 e1;
    f32 e2;
    f32 px;
    f32 pz;
    f32 dx;
    f32 dz;
    f32 d2;
    f32 lowY;
    f32 highY;
    f32 len;

    hv.x = vel->x;
    hv.y = 0.0f;
    hv.z = vel->z;
    if (obj == gPlayer) {
        if (obj->vars.player.groundState == 1) {
            hv.y = vel->y;
        }
        lift = 130.0f;
    } else {
        lift = obj->height / 2.0f;
    }
    pos->y += lift;
    Vec3_Add(&next.x, &hv.x, &pos->x);
    Box_Translate(&b, box, pos->x, pos->y, pos->z);
    lo.x = b.min.x;
    lo.y = b.min.y;
    lo.z = b.min.z;
    hi.x = b.max.x;
    hi.y = b.max.y;
    hi.z = b.max.z;
    if (hi.x < lo.x) {
        SwapF32(&lo.x, &hi.x);
    }
    if (lo.y > hi.y) {
        SwapF32(&lo.y, &hi.y);
    }
    if (lo.z > hi.z) {
        SwapF32(&lo.z, &hi.z);
    }
    Geom_GatherSubset(&lo, &hi, 1);

    for (i = 0; i < gGeomSubsetCount; i++) {
        other = gGeomSubset[i].obj;
        tri = &gModelSlotTris[other->vid][gGeomSubset[i].tri];
        verts = gModelSlotVtx[other->vid];
        v0.x = verts[tri->v[0]].v.ob[0] + other->worldPos[0];
        v0.y = verts[tri->v[0]].v.ob[1] + other->worldPos[1];
        v0.z = verts[tri->v[0]].v.ob[2] + other->worldPos[2];
        v1.x = verts[tri->v[1]].v.ob[0] + other->worldPos[0];
        v1.y = verts[tri->v[1]].v.ob[1] + other->worldPos[1];
        v1.z = verts[tri->v[1]].v.ob[2] + other->worldPos[2];
        v2.x = verts[tri->v[2]].v.ob[0] + other->worldPos[0];
        v2.y = verts[tri->v[2]].v.ob[1] + other->worldPos[1];
        v2.z = verts[tri->v[2]].v.ob[2] + other->worldPos[2];
        Vec3_TriNormal(&n.x, &v0.x, &v1.x, &v2.x);
        ny = n.y;
        if (!(ny < 0.8f)) {
            continue; /* floor */
        }

        if (mode == 1) {
            Vec3_Normalize(&velN.x, &vel->x);
            approach = Vec3_Dot(&n.x, &velN.x);
        } else {
            approach = Vec3_Dot(&n.x, &vel->x);
        }
        dist = Vec3_Dot(&n.x, Vec3_Sub(&tmp.x, &pos->x, &v0.x));
        if (dist >= 0.0f) {
            if (dist < obj->radius && approach <= 0.0f) {
                distNext = Vec3_Dot(&n.x, Vec3_Sub(&tmp.x, &next.x, &v0.x));
                /* nearest point of the plane */
                Vec3_Scale(&tmp.x, &n.x, -dist);
                Vec3_Add(&proj.x, &tmp.x, &pos->x);
                n.x = -n.x;
                n.y = -n.y;
                n.z = -n.z;
                Vec3_Cross(&c0.x, Vec3_Sub(&tmp.x, &v1.x, &v0.x), &n.x);
                Vec3_Cross(&c1.x, Vec3_Sub(&tmp.x, &v2.x, &v1.x), &n.x);
                Vec3_Cross(&c2.x, Vec3_Sub(&tmp.x, &v0.x, &v2.x), &n.x);
                e0 = Vec3_Dot(&c0.x, Vec3_Sub(&tmp.x, &proj.x, &v0.x));
                e1 = Vec3_Dot(&c1.x, Vec3_Sub(&tmp.x, &proj.x, &v1.x));
                e2 = Vec3_Dot(&c2.x, Vec3_Sub(&tmp.x, &proj.x, &v2.x));
                if (e0 >= 0.0f && e1 >= 0.0f && e2 >= 0.0f) {
                    /* within the radius of the wall */
                    HIT_WALL();
                } else {
                    /* the move crosses the wall */
                    t = dist - distNext;
                    if (fabsf(t) > 1e-7) {
                        t = dist / t;
                        cross.x = pos->x + (next.x - pos->x) * t;
                        cross.y = pos->y + (next.y - pos->y) * t;
                        cross.z = pos->z + (next.z - pos->z) * t;
                        e0 = Vec3_Dot(&c0.x, Vec3_Sub(&tmp.x, &cross.x, &v0.x));
                        e1 = Vec3_Dot(&c1.x, Vec3_Sub(&tmp.x, &cross.x, &v1.x));
                        e2 = Vec3_Dot(&c2.x, Vec3_Sub(&tmp.x, &cross.x, &v2.x));
                        if (e0 >= 0.0f && e1 >= 0.0f && e2 >= 0.0f) {
                            HIT_WALL();
                        }
                    }
                }
            }
        }

        /* corners of the triangle within the radius, in the body's height band */
        if (mode != 0 && other->collision != -1 && !(dist < 0.0f) &&
            (mode != 2 || (!(dist >= 176.0f) && !(ny > 0.2f)))) {
            if (mode == 1 && (approach == -1.0f || approach > 0.0f)) {
                continue;
            }
            for (k = 0; k < 3; k++) {
                switch (k) {
                    case 0:
                        px = pos->x;
                        pz = pos->z;
                        break;
                    case 1:
                        px = next.x;
                        pz = next.z;
                        break;
                    case 2:
                        px = (pos->x + next.x) / 2.0f;
                        pz = (pos->z + next.z) / 2.0f;
                        break;
                }
                lowY = next.y + 50.0f;
                highY = next.y + obj->height;
                low = 0;
                high = 0;
                if (!(v0.y < lowY) && v0.y < highY) {
                    dx = px - v0.x;
                    dz = pz - v0.z;
                    d2 = dx * dx + dz * dz;
                    if (d2 < *radiusSq) {
                        PUSH_FROM_CORNER();
                        continue;
                    }
                } else if (v0.y < lowY) {
                    low = 1;
                } else {
                    high = 1;
                }
                if (!(v1.y < lowY) && v1.y < highY) {
                    dx = px - v1.x;
                    dz = pz - v1.z;
                    d2 = dx * dx + dz * dz;
                    if (d2 < *radiusSq) {
                        PUSH_FROM_CORNER();
                        continue;
                    }
                } else if (v1.y < lowY) {
                    low = 2;
                } else {
                    high = 2;
                }
                if (!(v2.y < lowY) && v2.y < highY) {
                    dx = px - v2.x;
                    dz = pz - v2.z;
                    d2 = dx * dx + dz * dz;
                    if (d2 < *radiusSq) {
                        PUSH_FROM_CORNER();
                        continue;
                    }
                } else if (v0.y < lowY) { /* tests v0, not v2 */
                    low = 3;
                } else {
                    high = 3;
                }
                /* the triangle spans the band: use its (last) corner below it */
                if (low != 0 && high != 0) {
                    switch (low) {
                        case 1:
                            cx = v0.x;
                            cz = v0.z;
                            break;
                        case 2:
                            cx = v1.x;
                            cz = v1.z;
                            break;
                        case 3:
                            cx = v2.x;
                            cz = v2.z;
                            break;
                    }
                    dx = px - cx;
                    dz = pz - cz;
                    d2 = dx * dx + dz * dz;
                    if (d2 < *radiusSq) {
                        PUSH_FROM_CORNER();
                    }
                }
            }
        }
    }
    pos->y -= lift;
}
