#include "common.h"
#include "types/unknown.h"
#include "src/game/collision.h"
#include "src/game/geometry.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/vecmath.h"

/* Collision data of each model slot (src/game/resource). */
extern s32 D_800F2F10[][3];        /* bounding box maximum */
extern s32 D_800F4BE8[][3];        /* bounding box minimum */
extern Unk_800F6F00 *D_800F6F00[]; /* triangles */
extern Vtx *D_800F95B0[];          /* vertices */

extern f32 gFloorNormal[3];  /* normal of the floor found by Obj_MoveAndLand */
extern f32 gWallNormal[3];  /* wall normal from Obj_CollideWalls */
extern Object *D_800BDE50; /* floor object found by Obj_MoveAndLand */
extern Object *D_800BDA10; /* wall object drawn by func_80015190 touched in Obj_CollideWalls */
extern s32 D_800BDB2C;
extern Object *D_800BD9D4; /* object hit by Collision_SegmentBlocked */
extern Vec3f sSegmentHit;   /* point hit by Collision_SegmentBlocked */
extern f32 D_80146038;     /* player radius matching Obj_CollideWalls's radiusSq (written only) */

/* Swaps two floats. */
void SwapF32(f32 *a, f32 *b) {
    f32 tmp = *a;

    *a = *b;
    *b = tmp;
}

/* Box `in` moved by (x, y, z). */
void Box_Translate(Unk_8002D4EC *out, Unk_8002D4EC *in, f32 x, f32 y, f32 z) {
    out->min.x = in->min.x + x;
    out->max.x = in->max.x + x;
    out->min.y = in->min.y + y;
    out->max.y = in->max.y + y;
    out->min.z = in->min.z + z;
    out->max.z = in->max.z + z;
}

/* Box enclosing boxes a and b. */
void Box_Union(Unk_8002D4EC *out, Unk_8002D4EC *a, Unk_8002D4EC *b) {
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

/* Moves obj from its previous position (unk_160) to unk_FC against the world. Unless
 * `fallOnly`, slides it along the walls first (Obj_CollideWalls). Then casts a segment down from
 * its body through the triangles of the solid objects nearby: the highest floor under the
 * player (the nearest one for other objects) goes to gFloorY, its object to gFloorObject and
 * D_800BDE50, its normal to gFloorNormal and unk_13C. Lands obj on it when falling onto it and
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
    Unk_8002D4EC box;
    Unk_8002D4EC boxNow;
    Unk_8002D4EC boxPrev;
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
    Unk_800F6F00 *tri;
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
    box.min.x = -(obj->unk_128 + 150.0f);
    box.min.y = 50.0f;
    box.min.z = -(obj->unk_128 + 150.0f);
    box.max.x = obj->unk_128 + 150.0f;
    box.max.y = obj->unk_12C;
    box.max.z = obj->unk_128 + 150.0f;
    wallMode = 0;
    blocked = 0;
    D_800BDE50 = NULL;
    gWallObject = 0;
    gFloorObject = NULL;
    D_800BDCE0 = NULL;
    D_800BDA10 = NULL;
    radiusSq = 101.0f * 101.0f;
    isPlayer = obj == D_800BD2D0;

    if (!fallOnly) {
        Vec3_Sub(&delta.x, obj->unk_FC, obj->unk_160);
        pos.x = obj->unk_160[0];
        pos.y = obj->unk_160[1];
        pos.z = obj->unk_160[2];
        if (isPlayer) {
            wallMode = 1;
            if (obj->unk_10 == 5) {
                D_80146038 = 151.0f;
                radiusSq = 151.0f * 151.0f;
            } else {
                radiusSq = 101.0f * 101.0f;
                D_80146038 = 101.0f;
                if (obj->unk_128 > 101.0f) {
                    D_80146038 = 201.0f;
                    radiusSq = 201.0f * 201.0f;
                }
            }
        }
        Obj_CollideWalls(obj, &pos, &delta, &box, &wall, &radiusSq, wallMode);
        if (obj->unk_C0 != -1) {
            Vec3_Add(obj->unk_FC, &delta.x, &pos.x);
        }
    }

    /* candidate triangles around the move */
    Box_Translate(&boxNow, &box, obj->unk_FC[0], obj->unk_FC[1], obj->unk_FC[2]);
    Box_Translate(&boxPrev, &box, obj->unk_160[0], obj->unk_160[1], obj->unk_160[2]);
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
    start.x = obj->unk_FC[0];
    if (isPlayer) {
        start.y = obj->unk_160[1] + obj->unk_12C;
    } else {
        ceiling = obj->unk_12C - 100.0f;
        if (ceiling < 50.0) {
            ceiling = 50.0f;
        }
        start.y = obj->unk_FC[1] + ceiling;
    }
    start.z = obj->unk_FC[2];
    end.x = obj->unk_FC[0];
    end.y = obj->unk_FC[1] - 25000.0f;
    end.z = obj->unk_FC[2];
    ceiling = 25000.0f;
    Vec3_Sub(&dir.x, &end.x, &start.x);
    best = 2.0f;
    minGap = 1000000.0f;

    for (i = 0; i < gGeomSubsetCount; i++) {
        other = gGeomSubset[i].obj;
        tri = &D_800F6F00[other->unk_10][gGeomSubset[i].tri];
        verts = D_800F95B0[other->unk_10];
        v0.x = verts[tri->v[0]].v.ob[0] + other->unk_FC[0];
        v0.y = verts[tri->v[0]].v.ob[1] + other->unk_FC[1];
        v0.z = verts[tri->v[0]].v.ob[2] + other->unk_FC[2];
        v1.x = verts[tri->v[1]].v.ob[0] + other->unk_FC[0];
        v1.y = verts[tri->v[1]].v.ob[1] + other->unk_FC[1];
        v1.z = verts[tri->v[1]].v.ob[2] + other->unk_FC[2];
        v2.x = verts[tri->v[2]].v.ob[0] + other->unk_FC[0];
        v2.y = verts[tri->v[2]].v.ob[1] + other->unk_FC[1];
        v2.z = verts[tri->v[2]].v.ob[2] + other->unk_FC[2];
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
            if (other->unk_C0 == -1 && hit.y >= obj->unk_FC[1]) {
                obj->unk_134 = hit.y;
                D_800BDCE0 = other;
            } else {
                take = FALSE;
                if (isPlayer) {
                    /* lowest ceiling above the head while rising */
                    if (obj->vel[1] > 0.0f && hit.y < ceiling &&
                        obj->unk_160[1] + (obj->unk_12C - 100.0f) < hit.y) {
                        ceiling = hit.y;
                    }
                    /* highest floor below the head */
                    gap = obj->unk_160[1] + (obj->unk_12C - 100.0f) - hit.y;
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
                    D_800BDE50 = other;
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
        obj->unk_FC[0] = obj->unk_160[0];
        obj->unk_FC[1] = obj->unk_160[1];
        obj->unk_FC[2] = obj->unk_160[2];
        gFloorNormal[0] = 0.0f;
        gFloorNormal[1] = 0.0f;
        gFloorNormal[2] = 0.0f;
        obj->unk_13C[0] = gFloorNormal[0];
        obj->unk_13C[1] = gFloorNormal[1];
        obj->unk_13C[2] = gFloorNormal[2];
        gWallObject = 0;
        gFloorObject = NULL;
        return 1;
    }
    if (best != 2.0) {
        if (obj->unk_FC[1] <= gFloorY && !blocked && obj->vel[1] <= 0.0f) {
            /* landed */
            obj->unk_FC[1] = gFloorY;
            obj->vel[1] = 0.0f;
            obj->unk_13C[0] = gFloorNormal[0];
            obj->unk_13C[1] = gFloorNormal[1];
            obj->unk_13C[2] = gFloorNormal[2];
            return 1;
        }
    }
    if (blocked) {
        if (fabsf(ceiling - obj->unk_FC[1]) < obj->unk_12C + 300.0f) {
            obj->unk_FC[0] = obj->unk_160[0];
            obj->unk_FC[1] = obj->unk_160[1];
            obj->unk_FC[2] = obj->unk_160[2];
        } else {
            obj->unk_FC[1] = ceiling - (obj->unk_12C + 150.0f);
        }
        if (obj->vel[1] > 0.0f) {
            obj->vel[1] = -50.0f;
        }
        gFloorNormal[0] = 0.0f;
        gFloorNormal[1] = 0.0f;
        gFloorNormal[2] = 0.0f;
        obj->unk_13C[0] = gFloorNormal[0];
        obj->unk_13C[1] = gFloorNormal[1];
    } else {
        gFloorNormal[0] = 0.0f;
        gFloorNormal[1] = 0.0f;
        gFloorNormal[2] = 0.0f;
        obj->unk_13C[0] = gFloorNormal[0];
        obj->unk_13C[1] = gFloorNormal[1];
    }
    gFloorObject = NULL;
    obj->unk_13C[2] = gFloorNormal[2];
    return 0;
}

/* Tests the segment a-b against the triangles of the solid objects (unk_C0 > 0) near it,
 * from b to a, and also from a to b when D_800BDB2C is -50. On a hit, keeps the object in
 * D_800BD9D4 and the point in sSegmentHit and returns 1. Not matching: `pass` and &hit swap
 * registers ($s1/$s2). */
#ifdef NON_MATCHING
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
    Unk_800F6F00 *tri;
    Vtx *verts;
    f32 d0;
    f32 d1;
    f32 t;
    f32 e0;

    passes = 1;
    D_800BD9D4 = NULL;
    if (D_800BDB2C == -50) {
        passes = 2;
    }
    Geom_GatherSubset(a, b, 1);
    Vec3_Sub(&dir[0].x, &a->x, &b->x);
    Vec3_Normalize(&dir[0].x, &dir[0].x);
    Vec3_Sub(&dir[1].x, &b->x, &a->x);
    Vec3_Normalize(&dir[1].x, &dir[1].x);

    for (i = 0; i < gGeomSubsetCount; i++) {
        obj = gGeomSubset[i].obj;
        if (obj->unk_C0 <= 0) {
            continue;
        }
        tri = &D_800F6F00[obj->unk_10][gGeomSubset[i].tri];
        verts = D_800F95B0[obj->unk_10];
        v0.x = verts[tri->v[0]].v.ob[0] + obj->unk_FC[0];
        v0.y = verts[tri->v[0]].v.ob[1] + obj->unk_FC[1];
        v0.z = verts[tri->v[0]].v.ob[2] + obj->unk_FC[2];
        v1.x = verts[tri->v[1]].v.ob[0] + obj->unk_FC[0];
        v1.y = verts[tri->v[1]].v.ob[1] + obj->unk_FC[1];
        v1.z = verts[tri->v[1]].v.ob[2] + obj->unk_FC[2];
        v2.x = verts[tri->v[2]].v.ob[0] + obj->unk_FC[0];
        v2.y = verts[tri->v[2]].v.ob[1] + obj->unk_FC[1];
        v2.z = verts[tri->v[2]].v.ob[2] + obj->unk_FC[2];
        Vec3_TriNormal(&n.x, &v0.x, &v1.x, &v2.x);

        for (pass = 0; pass < passes; pass++) {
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
                D_800BD9D4 = obj;
                sSegmentHit = hit;
                return 1;
            }
        }
    }
    return 0;
}
#else
INCLUDE_ASM("src/game/collision", Collision_SegmentBlocked);
#endif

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

    minX = other->unk_FC[0] + D_800F4BE8[other->unk_10][0];
    maxX = other->unk_FC[0] + D_800F2F10[other->unk_10][0];
    minZ = other->unk_FC[2] + D_800F4BE8[other->unk_10][2];
    maxY = other->unk_FC[1] + D_800F2F10[other->unk_10][1];
    side = 0;
    maxZ = other->unk_FC[2] + D_800F2F10[other->unk_10][2];
    r = obj->unk_128 / 2.0f;
    if (maxY < obj->unk_FC[1]) {
        return 0;
    }
    if (obj->unk_FC[1] + obj->unk_12C < other->unk_FC[1] + D_800F4BE8[other->unk_10][1]) {
        return 0;
    }
    if (maxY <= obj->unk_160[1] && obj->unk_FC[1] <= maxY && minX - r <= obj->unk_FC[0] &&
        obj->unk_FC[0] <= maxX + r && minZ - r <= obj->unk_FC[2] && obj->unk_FC[2] <= maxZ + r) {
        /* came down onto the top */
        obj->unk_FC[1] = maxY + 1.0f;
        return 1;
    }
    if (obj->unk_FC[0] < minX - r || maxX + r < obj->unk_FC[0] || obj->unk_FC[2] < minZ - r ||
        maxZ + r < obj->unk_FC[2]) {
        return 0;
    }

    /* sides the previous position was outside of: 1 +x, 4 -x, 2 +z, 8 -z */
    dx = obj->unk_160[0] - other->unk_FC[0];
    if (D_800F2F10[other->unk_10][0] + r <= dx) {
        side |= 1;
    }
    if (dx <= D_800F4BE8[other->unk_10][0] - r) {
        side |= 4;
    }
    dz = obj->unk_160[2] - other->unk_FC[2];
    if (D_800F2F10[other->unk_10][2] + r <= dz) {
        side |= 2;
    }
    if (dz <= D_800F4BE8[other->unk_10][2] - r) {
        side |= 8;
    }
    switch (side) {
        case 1:
        case 3:
        case 9:
            obj->unk_FC[0] = other->unk_FC[0] + D_800F2F10[other->unk_10][0] + r;
            break;
        case 2:
            obj->unk_FC[2] = other->unk_FC[2] + D_800F2F10[other->unk_10][2] + r;
            break;
        case 4:
        case 5:
        case 6:
            obj->unk_FC[0] = other->unk_FC[0] + D_800F4BE8[other->unk_10][0] - r;
            break;
        case 8:
            obj->unk_FC[2] = other->unk_FC[2] + D_800F4BE8[other->unk_10][2] - r;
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

/* Wall hit (n is the wall normal negated). An unk_C0 == -1 wall drawn by func_80015190 is only
 * recorded in D_800BDA10, and object type 0x4A passes the other unk_C0 == -1 walls; otherwise
 * slides vel along the wall and pushes it out to the radius less 10 (an unk_C0 == -1 obj is
 * moved onto the wall plane instead), and records the wall. */
#define HIT_WALL()                                                                    \
    if (other->unk_C0 == -1) {                                                        \
        if (other->update == (void *)func_80015190) {                                 \
            D_800BDA10 = other;                                                       \
            continue;                                                                 \
        }                                                                             \
        if (obj->type == 0x4A) {                                                      \
            continue;                                                                 \
        }                                                                             \
    }                                                                                 \
    if (obj->unk_C0 != -1) {                                                          \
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
        if (obj == D_800BD2D0 || obj->type == 0x4A) {                                 \
            Vec3_Scale(&tmp.x, &n.x, (obj->unk_128 - 10.0f - dist) * -0.2f);          \
        } else {                                                                      \
            Vec3_Scale(&tmp.x, &n.x, (obj->unk_128 - 10.0f - dist) * -0.4f);          \
        }                                                                             \
        Vec3_Add(&vel->x, &tmp.x, &vel->x);                                           \
    } else {                                                                          \
        obj->unk_FC[0] = proj.x;                                                      \
        obj->unk_FC[2] = proj.z;                                                      \
    }                                                                                 \
    gWallObject = (s32)other;                                                          \
    gWallNormal[0] = -n.x;                                                             \
    gWallNormal[1] = -n.y;                                                             \
    gWallNormal[2] = -n.z

/* Wall response for a body at pos moving by vel: pushes vel back from the walls (triangles
 * of the solid objects nearby with normal y < 0.8) that the body's radius (unk_128) touches or
 * that the move crosses, and keeps the wall object in gWallObject and its normal in
 * gWallNormal. With `mode` 1 (the player) or 2 it also pushes away from triangle corners
 * within the radius (squared, *radiusSq, the nearest one wins). */
void Obj_CollideWalls(Object *obj, Vec3f *pos, Vec3f *vel, Unk_8002D4EC *box, Vec3f *arg4, f32 *radiusSq,
                   s32 mode) {
    Unk_8002D4EC b;
    Unk_8002D4EC unused30;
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
    Unk_800F6F00 *tri;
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
    if (obj == D_800BD2D0) {
        if (obj->unk_48 == 1) {
            hv.y = vel->y;
        }
        lift = 130.0f;
    } else {
        lift = obj->unk_12C / 2.0f;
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
        tri = &D_800F6F00[other->unk_10][gGeomSubset[i].tri];
        verts = D_800F95B0[other->unk_10];
        v0.x = verts[tri->v[0]].v.ob[0] + other->unk_FC[0];
        v0.y = verts[tri->v[0]].v.ob[1] + other->unk_FC[1];
        v0.z = verts[tri->v[0]].v.ob[2] + other->unk_FC[2];
        v1.x = verts[tri->v[1]].v.ob[0] + other->unk_FC[0];
        v1.y = verts[tri->v[1]].v.ob[1] + other->unk_FC[1];
        v1.z = verts[tri->v[1]].v.ob[2] + other->unk_FC[2];
        v2.x = verts[tri->v[2]].v.ob[0] + other->unk_FC[0];
        v2.y = verts[tri->v[2]].v.ob[1] + other->unk_FC[1];
        v2.z = verts[tri->v[2]].v.ob[2] + other->unk_FC[2];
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
            if (dist < obj->unk_128 && approach <= 0.0f) {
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
        if (mode != 0 && other->unk_C0 != -1 && !(dist < 0.0f) &&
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
                highY = next.y + obj->unk_12C;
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
