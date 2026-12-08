#include "common.h"
#include "types/geometry.h"
#include "types/math.h"
#include "types/model.h"
#include "ultra64.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
GeomCandidate gGeomSubset[4000];
GeomHit gGeomHits[128];
f32 gGeomSubsetMin[3]; /* bounding box of the last Geom_GatherSubset segment: minimum */
f32 gGeomSubsetMax[3]; /* maximum */

#include "src/game/world/geometry.h"
#include "src/game/world/object.h"
#include "src/game/core/main.h"
#include "src/game/math/vecmath.h"
#include "src/game/core/resource.h"

/* Collision data of each model slot (src/game/core/resource). */
extern s8 (*gModelSlotTriBounds[])[4];        /* per triangle: x min, x max, z min, z max, in units of 128 */

s32 gGeomSubsetCount = 0; /* count */
static s32 gGeomHitCount = 0; /* intersections found by the last Geom_IntersectSegment */
static s32 gGeomMarkedCount = 0; /* triangles marked as hit (flag 2) */
static u32 D_800B5C6C[30] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x3F800000, 0, 0, 0, 0, 0x3F800000, 0, 0, 0, 0,
    0x3F800000, 0, 0, 0, 0, 0x3F800000, 0,
};

/* Collects the collision triangles of solid objects whose xz bounds overlap the box spanned by
 * a and b (in gGeomSubset), and keeps that box. */
void Geom_GatherSubset(Vec3f *a, Vec3f *b, s32 arg2) {
    f32 la[3];
    f32 lb[3];
    s32 lo[3];
    s32 hi[3];
    Object *obj;
    Object *end;
    Object *first;
    s32 slot;
    s32 i;
    s32 count;
    s8 (*bounds)[4];
    s32 loX, hiX, loZ, hiZ;

    gGeomSubsetMin[0] = a->x;
    gGeomSubsetMax[0] = a->x;
    gGeomSubsetMin[1] = a->y;
    gGeomSubsetMax[1] = a->y;
    gGeomSubsetMin[2] = a->z;
    gGeomSubsetMax[2] = a->z;
    gGeomSubsetCount = 0;
    if (b->x < gGeomSubsetMin[0]) {
        gGeomSubsetMin[0] = b->x;
    }
    if (gGeomSubsetMax[0] < b->x) {
        gGeomSubsetMax[0] = b->x;
    }
    if (b->y < gGeomSubsetMin[1]) {
        gGeomSubsetMin[1] = b->y;
    }
    if (gGeomSubsetMax[1] < b->y) {
        gGeomSubsetMax[1] = b->y;
    }
    if (b->z < gGeomSubsetMin[2]) {
        gGeomSubsetMin[2] = b->z;
    }
    if (gGeomSubsetMax[2] < b->z) {
        gGeomSubsetMax[2] = b->z;
    }

    first = Obj_First(0);
    end = Obj_End(0);
    for (obj = first; obj <= end; obj++) {
        if ((obj->collision == 1 || obj->collision == -1) && obj->type != OBJ_TYPE_NONE &&
            gModelSlotTris[obj->vid] != NULL && gModelSlotTriBounds[obj->vid] != NULL) {
            /* The segment's box in object space. */
            la[0] = a->x - obj->worldPos[0];
            la[1] = a->y - obj->worldPos[1];
            la[2] = a->z - obj->worldPos[2];
            lb[0] = b->x - obj->worldPos[0];
            lb[1] = b->y - obj->worldPos[1];
            lb[2] = b->z - obj->worldPos[2];
            if (la[0] < lb[0]) {
                lo[0] = la[0];
                hi[0] = lb[0];
            } else {
                lo[0] = lb[0];
                hi[0] = la[0];
            }
            if (la[1] < lb[1]) {
                lo[1] = la[1];
                hi[1] = lb[1];
            } else {
                hi[1] = la[1];
                lo[1] = lb[1];
            }
            if (la[2] < lb[2]) {
                lo[2] = la[2];
                hi[2] = lb[2];
            } else {
                lo[2] = lb[2];
                hi[2] = la[2];
            }

            slot = obj->vid;
            if (gModelSlotBoundsMax[slot][0] >= lo[0] && hi[0] >= gModelSlotBoundsMin[slot][0] &&
                lo[2] <= gModelSlotBoundsMax[slot][2] && hi[2] >= gModelSlotBoundsMin[slot][2]) {
                loX = lo[0] >> 7;
                hiX = hi[0] >> 7;
                loZ = lo[2] >> 7;
                hiZ = hi[2] >> 7;
                count = gModelSlotTriCount[slot];
                bounds = gModelSlotTriBounds[slot];
                for (i = 0; i < count; i++) {
                    if (bounds[i][1] >= loX && hiX >= bounds[i][0] &&
                        bounds[i][3] >= loZ && hiZ >= bounds[i][2]) {
                        gGeomSubset[gGeomSubsetCount].obj = obj;
                        gGeomSubset[gGeomSubsetCount].tri = i;
                        gGeomSubsetCount++;
                    }
                }
                if (gGeomSubsetCount >= 4000) {
                    fatal_error("Subset buffer overflow");
                }
            }
        }
    }
}

/* Intersects a vertical segment from pos 100000 units down with the candidate triangles. */
s32 Geom_CastDown(Vec3f *pos, s32 flags) {
    Vec3f end;

    end.x = pos->x;
    end.y = pos->y - 100000.0;
    end.z = pos->z;
    return Geom_IntersectSegment(pos, &end, flags);
}

/* Builds a model's collision triangles (bounds, and records for gModelSlotTris) from the
 * triangle commands of its command stream (opcodes up to the 0xFF end marker). */
void Geom_BuildModelTris(ModelHeader *model, s8 (*bounds)[4], GeomTri *tris) {
    s32 idx[3];
    u8 *cmd;
    s32 base;
    s32 count;
    u16 packed;
    u8 op;

    cmd = model->commands;
    base = 0;
    count = 0;
    while ((op = *cmd) != 0xFF) {
        switch (op) {
            case 0:
                cmd += 3;
                break;
            case 1:
                /* vertex load: the next triangles index the vertices after the last load */
                base += count;
                count = cmd[1] & 0x3F;
                cmd += 2;
                break;
            case 2:
            case 3:
                cmd += 6;
                break;
            case 4:
                /* one triangle: three 5-bit vertex indices */
                packed = cmd[2] | (cmd[1] << 8);
                idx[0] = (packed & 0x1F) + base;
                packed >>= 5;
                idx[1] = (packed & 0x1F) + base;
                packed >>= 5;
                idx[2] = (packed & 0x1F) + base;
                Geom_InitTri(model->vertices, idx, *bounds++, tris++);
                cmd += 3;
                break;
            case 5:
                /* two triangles */
                packed = cmd[2] | (cmd[1] << 8);
                idx[0] = (packed & 0x1F) + base;
                packed >>= 5;
                idx[1] = (packed & 0x1F) + base;
                packed >>= 5;
                idx[2] = (packed & 0x1F) + base;
                Geom_InitTri(model->vertices, idx, *bounds++, tris++);
                packed = cmd[4] | (cmd[3] << 8);
                idx[0] = (packed & 0x1F) + base;
                packed >>= 5;
                idx[1] = (packed & 0x1F) + base;
                packed >>= 5;
                idx[2] = (packed & 0x1F) + base;
                Geom_InitTri(model->vertices, idx, *bounds++, tris++);
                cmd += 5;
                break;
            case 6:
                cmd += 8;
                break;
            default:
                fatal_error("RSP decode error");
                break;
        }
    }
}

/* Intersects the segment from start to end with the candidate triangles of the last
 * Geom_GatherSubset and returns the number of hits. The hits go to gGeomHits, or with flag 1 only
 * the nearest one to gGeomHits[0]. Flags: 2 marks hit triangles (0x8000), 4 tests only floors,
 * 8 skips floors, 0x10 also accepts triangles crossed from behind. */
s32 Geom_IntersectSegment(Vec3f *start, Vec3f *end, s32 flags) {
    Vec3f la;          /* start in object space */
    Vec3f lb;          /* end in object space */
    Vec3f lo;
    Vec3f hi;
    Vec3f dir;         /* unit direction, start to end */
    Vec3f hitLocal;
    Vec3f hitWorld;
    Vec3f v[3];        /* triangle vertices, lowest first */
    Vec3f n;           /* triangle normal */
    Vec3f e1;
    Vec3f e2;
    GeomHit best; /* nearest hit so far (flag 1) */
    Vec3f d;
    Vec3f c0;          /* edge x dir, per edge */
    Vec3f c1;
    Vec3f c2;
    s32 i;
    s32 j;
    Object *obj;
    Object *lastObj;
    GeomTri *tris;
    GeomTri *tri;
    Vtx *verts;
    f32 len;
    f32 len2;
    f32 len3;
    f32 d0;
    f32 d1;
    f32 t;

    lastObj = NULL;
    gGeomHitCount = 0;
    if (start->x == end->x && start->y == end->y && start->z == end->z) {
        return 0;
    }
    if (start->x < gGeomSubsetMin[0] || end->x < gGeomSubsetMin[0] || gGeomSubsetMax[0] < start->x ||
        gGeomSubsetMax[0] < end->x || start->z < gGeomSubsetMin[2] || end->z < gGeomSubsetMin[2] ||
        gGeomSubsetMax[2] < start->z || gGeomSubsetMax[2] < end->z) {
    }

    for (i = 0; i < gGeomSubsetCount; i++) {
        obj = gGeomSubset[i].obj;
        if (obj != lastObj) {
            la.x = start->x - obj->worldPos[0];
            la.y = start->y - obj->worldPos[1];
            la.z = start->z - obj->worldPos[2];
            lb.x = end->x - obj->worldPos[0];
            lb.y = end->y - obj->worldPos[1];
            lb.z = end->z - obj->worldPos[2];
            dir.x = lb.x - la.x;
            dir.y = lb.y - la.y;
            dir.z = lb.z - la.z;
            len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            dir.x /= len;
            dir.y /= len;
            dir.z /= len;
            if (la.x < lb.x) {
                lo.x = la.x;
                hi.x = lb.x;
            } else {
                lo.x = lb.x;
                hi.x = la.x;
            }
            if (la.y < lb.y) {
                lo.y = la.y;
                hi.y = lb.y;
            } else {
                lo.y = lb.y;
                hi.y = la.y;
            }
            if (la.z < lb.z) {
                lo.z = la.z;
                hi.z = lb.z;
            } else {
                lo.z = lb.z;
                hi.z = la.z;
            }
            lastObj = obj;
            tris = gModelSlotTris[obj->vid];
            verts = gModelSlotVtx[obj->vid];
        }

        tri = &tris[gGeomSubset[i].tri];
        if ((flags & 4) && !(tri->flags & 1)) {
            continue;
        }
        if ((flags & 8) && (tri->flags & 1)) {
            continue;
        }
        for (j = 0; j < 3; j++) {
            v[j].x = verts[tri->v[j]].v.ob[0];
            v[j].y = verts[tri->v[j]].v.ob[1];
            v[j].z = verts[tri->v[j]].v.ob[2];
        }
        /* v[0] is the lowest vertex */
        if (hi.y < v[0].y) {
            continue;
        }
        if (lo.y > v[1].y && lo.y > v[2].y) {
            continue;
        }

        e1.x = v[1].x - v[0].x;
        e1.y = v[1].y - v[0].y;
        e1.z = v[1].z - v[0].z;
        e2.x = v[2].x - v[0].x;
        e2.y = v[2].y - v[0].y;
        e2.z = v[2].z - v[0].z;
        n.x = e1.y * e2.z - e1.z * e2.y;
        n.y = e1.z * e2.x - e1.x * e2.z;
        n.z = e1.x * e2.y - e1.y * e2.x;

        if ((la.x == v[0].x && la.y == v[0].y && la.z == v[0].z) ||
            (la.x == v[1].x && la.y == v[1].y && la.z == v[1].z) ||
            (la.x == v[2].x && la.y == v[2].y && la.z == v[2].z)) {
            /* starts on a vertex */
            t = 0.0f;
        } else if ((lb.x == v[0].x && lb.y == v[0].y && lb.z == v[0].z) ||
                   (lb.x == v[1].x && lb.y == v[1].y && lb.z == v[1].z) ||
                   (lb.x == v[2].x && lb.y == v[2].y && lb.z == v[2].z)) {
            /* ends on a vertex */
            t = 1.0f;
            if ((flags & 1) && gGeomHitCount > 0) {
                continue;
            }
        } else {
            f32 sign;

            /* signed distances of both ends from the triangle's plane */
            sign = -1.0f;
            d.x = la.x - v[0].x;
            d.y = la.y - v[0].y;
            d.z = la.z - v[0].z;
            d0 = n.x * d.x + n.y * d.y + n.z * d.z;
            d.x = lb.x - v[0].x;
            d.y = lb.y - v[0].y;
            d.z = lb.z - v[0].z;
            d1 = n.x * d.x + n.y * d.y + n.z * d.z;
            if (d0 >= 0.0 && d1 < 0.0) {
                sign = 1.0f;
            }
            if (!((d0 >= 0.0 && d1 < 0.0) || ((flags & 0x10) && d1 >= 0.0 && d0 < 0.0))) {
                continue;
            }
            t = d0 - d1;
            t = d0 / t;
            if (t < 0.0 || t > 1.0) {
                continue;
            }
            if ((flags & 1) && gGeomHitCount > 0 && best.t <= t) {
                continue;
            }

            /* the crossing point must lie inside all three edges */
            hitLocal.x = la.x + (lb.x - la.x) * t;
            hitLocal.y = la.y + (lb.y - la.y) * t;
            hitLocal.z = la.z + (lb.z - la.z) * t;
            d.x = v[1].x - v[0].x;
            d.y = v[1].y - v[0].y;
            d.z = v[1].z - v[0].z;
            c0.x = d.y * dir.z - d.z * dir.y;
            c0.y = d.z * dir.x - d.x * dir.z;
            c0.z = d.x * dir.y - d.y * dir.x;
            d.x = v[2].x - v[1].x;
            d.y = v[2].y - v[1].y;
            d.z = v[2].z - v[1].z;
            c1.x = d.y * dir.z - d.z * dir.y;
            c1.y = d.z * dir.x - d.x * dir.z;
            c1.z = d.x * dir.y - d.y * dir.x;
            d.x = v[0].x - v[2].x;
            d.y = v[0].y - v[2].y;
            d.z = v[0].z - v[2].z;
            c2.x = d.y * dir.z - d.z * dir.y;
            c2.y = d.z * dir.x - d.x * dir.z;
            c2.z = d.x * dir.y - d.y * dir.x;
            d.x = hitLocal.x - v[0].x;
            d.y = hitLocal.y - v[0].y;
            d.z = hitLocal.z - v[0].z;
            if (sign * (c0.x * d.x + c0.y * d.y + c0.z * d.z) <= 0.0) {
                continue;
            }
            d.x = hitLocal.x - v[1].x;
            d.y = hitLocal.y - v[1].y;
            d.z = hitLocal.z - v[1].z;
            if (sign * (c1.x * d.x + c1.y * d.y + c1.z * d.z) <= 0.0) {
                continue;
            }
            d.x = hitLocal.x - v[2].x;
            d.y = hitLocal.y - v[2].y;
            d.z = hitLocal.z - v[2].z;
            if (sign * (c2.x * d.x + c2.y * d.y + c2.z * d.z) <= 0.0) {
                continue;
            }
        }

        /* hitLocal is only set by the plane test above */
        hitWorld.x = hitLocal.x + obj->worldPos[0];
        hitWorld.y = hitLocal.y + obj->worldPos[1];
        hitWorld.z = hitLocal.z + obj->worldPos[2];
        if (flags & 1) {
            best.valid = 1;
            best.unk_04 = start->y - hitLocal.y;
            best.normal.x = n.x;
            best.normal.y = n.y;
            best.normal.z = n.z;
            best.t = t;
            best.pos.x = hitWorld.x;
            best.pos.y = hitWorld.y;
            best.pos.z = hitWorld.z;
            best.localPos.x = hitLocal.x;
            best.localPos.y = hitLocal.y;
            best.localPos.z = hitLocal.z;
            best.obj = obj;
            best.tri = tri;
        } else {
            if (gGeomHitCount >= 128) {
                fatal_error("intersections array overflow!");
            }
            if (flags & 2) {
                tri->flags |= 0x8000;
                gGeomMarkedCount++;
            }
            len2 = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
            n.x /= len2;
            n.y /= len2;
            n.z /= len2;
            gGeomHits[gGeomHitCount].valid = 1;
            gGeomHits[gGeomHitCount].unk_04 = start->y - hitLocal.y;
            gGeomHits[gGeomHitCount].normal.x = n.x;
            gGeomHits[gGeomHitCount].normal.y = n.y;
            gGeomHits[gGeomHitCount].normal.z = n.z;
            gGeomHits[gGeomHitCount].t = t;
            gGeomHits[gGeomHitCount].pos.x = hitWorld.x;
            gGeomHits[gGeomHitCount].pos.y = hitWorld.y;
            gGeomHits[gGeomHitCount].pos.z = hitWorld.z;
            gGeomHits[gGeomHitCount].localPos.x = hitLocal.x;
            gGeomHits[gGeomHitCount].localPos.y = hitLocal.y;
            gGeomHits[gGeomHitCount].localPos.z = hitLocal.z;
            gGeomHits[gGeomHitCount].obj = obj;
            gGeomHits[gGeomHitCount].tri = tri;
        }
        gGeomHitCount++;
    }

    if (flags & 1) {
        if (gGeomHitCount > 0) {
            gGeomHits[0].valid = best.valid;
            gGeomHits[0].unk_04 = best.unk_04;
            gGeomHits[0].normal = best.normal;
            gGeomHits[0].t = best.t;
            gGeomHits[0].pos = best.pos;
            gGeomHits[0].localPos = best.localPos;
            gGeomHits[0].obj = best.obj;
            gGeomHits[0].tri = best.tri;
            len3 = sqrtf(gGeomHits[0].normal.x * gGeomHits[0].normal.x +
                        gGeomHits[0].normal.y * gGeomHits[0].normal.y +
                        gGeomHits[0].normal.z * gGeomHits[0].normal.z);
            gGeomHits[0].normal.x /= len3;
            gGeomHits[0].normal.y /= len3;
            gGeomHits[0].normal.z /= len3;
            if (flags & 2) {
                gGeomMarkedCount++;
                gGeomHits[0].tri->flags |= 0x8000;
            }
        } else {
            gGeomHits[0].valid = 0;
        }
    }
    return gGeomHitCount;
}

/* Fills a collision triangle from three vertex indices: its xz bounds (in units of 128), its
 * vertices starting from the lowest one, and floor (1) or wall (4) flags from its normal. */
void Geom_InitTri(Vtx *vtx, s32 *idx, s8 *bounds, GeomTri *tri) {
    f32 e1[3];
    f32 e2[3];
    f32 n[3];
    s32 minX, maxX, minZ, maxZ;
    s32 i;
    s32 lowest;
    s32 x, z;
    f32 len;

    maxX = vtx[idx[0]].v.ob[0];
    maxZ = vtx[idx[0]].v.ob[2];
    minX = maxX;
    minZ = maxZ;
    for (i = 1; i < 3; i++) {
        x = vtx[idx[i]].v.ob[0];
        if (x < minX) {
            minX = x;
        }
        if (maxX < x) {
            maxX = x;
        }
        z = vtx[idx[i]].v.ob[2];
        if (z < minZ) {
            minZ = z;
        }
        if (maxZ < z) {
            maxZ = z;
        }
    }
    minX >>= 7;
    maxX >>= 7;
    minZ >>= 7;
    maxZ >>= 7;
    bounds[0] = minX;
    bounds[1] = maxX;
    bounds[2] = minZ;
    bounds[3] = maxZ;

    lowest = !(vtx[idx[0]].v.ob[1] < vtx[idx[1]].v.ob[1]);
    if (vtx[idx[2]].v.ob[1] < vtx[idx[lowest]].v.ob[1]) {
        lowest = 2;
    }
    for (i = 0; i < 3; i++) {
        tri->v[i] = idx[(lowest + i) % 3];
    }

    e1[0] = vtx[tri->v[1]].v.ob[0] - vtx[tri->v[0]].v.ob[0];
    e1[1] = vtx[tri->v[1]].v.ob[1] - vtx[tri->v[0]].v.ob[1];
    e1[2] = vtx[tri->v[1]].v.ob[2] - vtx[tri->v[0]].v.ob[2];
    e2[0] = vtx[tri->v[2]].v.ob[0] - vtx[tri->v[0]].v.ob[0];
    e2[1] = vtx[tri->v[2]].v.ob[1] - vtx[tri->v[0]].v.ob[1];
    e2[2] = vtx[tri->v[2]].v.ob[2] - vtx[tri->v[0]].v.ob[2];
    n[0] = e1[1] * e2[2] - e1[2] * e2[1];
    n[1] = e1[2] * e2[0] - e1[0] * e2[2];
    n[2] = e1[0] * e2[1] - e1[1] * e2[0];
    if (fabsf(n[0]) < 0.01 && fabsf(n[1]) < 0.01 && fabsf(n[2]) < 0.01) {
        n[1] = 1.0f;
    }
    len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    n[0] /= len;
    n[1] /= len;
    n[2] /= len;

    tri->flags = 0;
    if (fabsf(n[1]) < 0.65) {
        tri->flags |= 4;
    } else if (n[1] >= 0.0) {
        tri->flags |= 1;
    }
    tri->flags &= 0x3FFF;
}
