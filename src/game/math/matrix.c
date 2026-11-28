#include "common.h"
#include "src/game/math/matrix.h"
#include "src/game/world/game.h"
#include "src/game/core/main.h"
#include "src/game/math/mathutil.h"
#include "src/game/math/vecmath.h"

static const char D_80000F60[] = "MAX NUMBER OF ROT_MATS EXCCEDED %d MAX=%d %s %d\n";
static const char D_80000F94[] = "D:/Dev/Hercules/MATRIX.c";

/* Called when a position is clamped (empty; a breakpoint target). */
void func_80017120(void) {
}

/* Loads an identity matrix. */
s32 RotMat_LoadIdentity(void) {
    s16 *p = (s16 *)&gRotMats[rot_num][gDisplayListIndex];

    p[0] = 1; p[1] = 0; p[2] = 0; p[3] = 0;
    p[4] = 0; p[5] = 1; p[6] = 0; p[7] = 0;
    p[8] = 0; p[9] = 0; p[10] = 1; p[11] = 0;
    p[12] = 0; p[13] = 0; p[14] = 0; p[15] = 1;
    p += 16;
    p[0] = 0; p[1] = 0; p[2] = 0; p[3] = 0;
    p[4] = 0; p[5] = 0; p[6] = 0; p[7] = 0;
    p[8] = 0; p[9] = 0; p[10] = 0; p[11] = 0;
    p[12] = 0; p[13] = 0; p[14] = 0; p[15] = 0;
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gRotMats[rot_num][gDisplayListIndex]),
              G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    rot_num++;
    if (rot_num >= 0x140) {
        fatal_error((char *)D_80000F60, rot_num, 0x140,
                    D_80000F94, 147);
    }
    return rot_num - 1;
}

/* Loads translation * scale * rotation (rotated by gViewRot first if arg2). */
s32 RotMat_Load(f32 *pos, f32 rot[3][3], s32 arg2, f32 *scale) {
    f32 tmp[3][3];
    f32 mf[4][4];
    f32 (*m)[3];

    if (pos[0] > 32767.0f) { pos[0] = 32767.0f; func_80017120(); }
    if (pos[1] > 32767.0f) { pos[1] = 32767.0f; func_80017120(); }
    if (pos[2] > 32767.0f) { pos[2] = 32767.0f; func_80017120(); }
    if (pos[0] < -32767.0f) { pos[0] = -32767.0f; func_80017120(); }
    if (pos[1] < -32767.0f) { pos[1] = -32767.0f; func_80017120(); }
    if (pos[2] < -32767.0f) { pos[2] = -32767.0f; func_80017120(); }
    if (arg2) {
        Mtx3_Mul(tmp, gViewRot, rot);
        m = tmp;
    } else {
        m = rot;
    }
    mf[0][0] = scale[0] * m[0][0];
    mf[0][1] = scale[0] * m[1][0];
    mf[0][2] = scale[0] * m[2][0];
    mf[0][3] = 0;
    mf[1][0] = scale[1] * m[0][1];
    mf[1][1] = scale[1] * m[1][1];
    mf[1][2] = scale[1] * m[2][1];
    mf[1][3] = 0;
    mf[2][0] = scale[2] * m[0][2];
    mf[2][1] = scale[2] * m[1][2];
    mf[2][2] = scale[2] * m[2][2];
    mf[2][3] = 0;
    mf[3][0] = pos[0];
    mf[3][1] = pos[1];
    mf[3][2] = pos[2];
    mf[3][3] = 1.0f;
    guMtxF2L(mf, &gRotMats[rot_num][gDisplayListIndex]);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gRotMats[rot_num][gDisplayListIndex]),
              G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    rot_num++;
    if (rot_num >= 0x140) {
        fatal_error((char *)D_80000F60, rot_num, 0x140,
                    D_80000F94, 204);
    }
    return rot_num - 1;
}

/* Fixed-point version for an object: rotation in Q15, scale 256 = 1.0, obj->mtx set. */
s32 RotMat_LoadObj(Object *obj, s32 rot[3][3], s32 arg2) {
    s32 tmp[3][3];
    s32 scaled[3][3];
    s32 s[3];
    s32 (*out)[3] = tmp;
    s32 (*m)[3] = scaled;
    s32 uniform = 0;
    s16 *p;

    if (obj->viewPos[0] > 32767.0f) { obj->viewPos[0] = 32767.0f; func_80017120(); }
    if (obj->viewPos[1] > 32767.0f) { obj->viewPos[1] = 32767.0f; func_80017120(); }
    if (obj->viewPos[2] > 32767.0f) { obj->viewPos[2] = 32767.0f; func_80017120(); }
    if (obj->viewPos[0] < -32767.0f) { obj->viewPos[0] = -32767.0f; func_80017120(); }
    if (obj->viewPos[1] < -32767.0f) { obj->viewPos[1] = -32767.0f; func_80017120(); }
    if (obj->viewPos[2] < -32767.0f) { obj->viewPos[2] = -32767.0f; func_80017120(); }
    s[0] = obj->scale[0];
    s[1] = obj->scale[1];
    s[2] = obj->scale[2];
    if (s[0] == s[1] && s[0] == s[2]) {
        uniform = 1;
        m = rot;
    } else {
        m[0][0] = (rot[0][0] * s[0]) >> 8;
        m[0][1] = (rot[0][1] * s[1]) >> 8;
        m[0][2] = (rot[0][2] * s[2]) >> 8;
        m[1][0] = (rot[1][0] * s[0]) >> 8;
        m[1][1] = (rot[1][1] * s[1]) >> 8;
        m[1][2] = (rot[1][2] * s[2]) >> 8;
        m[2][0] = (rot[2][0] * s[0]) >> 8;
        m[2][1] = (rot[2][1] * s[1]) >> 8;
        m[2][2] = (rot[2][2] * s[2]) >> 8;
    }
    if (arg2) {
        Mtx3i_Mul(out, gViewRoti, m);
    } else {
        out = m;
    }
    if (uniform) {
        out[0][0] = (out[0][0] * s[0]) >> 8;
        out[0][1] = (out[0][1] * s[1]) >> 8;
        out[0][2] = (out[0][2] * s[2]) >> 8;
        out[1][0] = (out[1][0] * s[0]) >> 8;
        out[1][1] = (out[1][1] * s[1]) >> 8;
        out[1][2] = (out[1][2] * s[2]) >> 8;
        out[2][0] = (out[2][0] * s[0]) >> 8;
        out[2][1] = (out[2][1] * s[1]) >> 8;
        out[2][2] = (out[2][2] * s[2]) >> 8;
    }
    p = (s16 *)&gRotMats[rot_num][gDisplayListIndex];
    p[0] = out[0][0] >> 15;
    p[1] = out[1][0] >> 15;
    p[2] = out[2][0] >> 15;
    p[3] = 0;
    p[4] = out[0][1] >> 15;
    p[5] = out[1][1] >> 15;
    p[6] = out[2][1] >> 15;
    p[7] = 0;
    p[8] = out[0][2] >> 15;
    p[9] = out[1][2] >> 15;
    p[10] = out[2][2] >> 15;
    p[11] = 0;
    p[12] = obj->viewPos[0];
    p[13] = obj->viewPos[1];
    p[14] = obj->viewPos[2];
    p[15] = 1;
    p += 16;
    p[0] = out[0][0] * 2;
    p[1] = out[1][0] * 2;
    p[2] = out[2][0] * 2;
    p[3] = 0;
    p[4] = out[0][1] * 2;
    p[5] = out[1][1] * 2;
    p[6] = out[2][1] * 2;
    p[7] = 0;
    p[8] = out[0][2] * 2;
    p[9] = out[1][2] * 2;
    p[10] = out[2][2] * 2;
    p[11] = 0;
    p[12] = 0;
    p[13] = 0;
    p[14] = 0;
    p[15] = 0;
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gRotMats[rot_num][gDisplayListIndex]),
              G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    obj->mtx = &gRotMats[rot_num][gDisplayListIndex];
    rot_num++;
    if (rot_num >= 0x140) {
        fatal_error((char *)D_80000F60, rot_num, 0x140,
                    D_80000F94, 338);
    }
    return rot_num - 1;
}

#ifdef NON_MATCHING
/* Float version of RotMat_LoadObj. Matches except for float register allocation. */
s32 RotMat_LoadObjF(Object *obj, f32 rot[3][3], s32 arg2) {
    f32 tmp[3][3];
    f32 mf[4][4];
    f32 (*m)[3];
    f32 sx;
    f32 sy;
    f32 sz;

    if (obj->viewPos[0] > 32767.0f) { obj->viewPos[0] = 32767.0f; func_80017120(); }
    if (obj->viewPos[1] > 32767.0f) { obj->viewPos[1] = 32767.0f; func_80017120(); }
    if (obj->viewPos[2] > 32767.0f) { obj->viewPos[2] = 32767.0f; func_80017120(); }
    if (obj->viewPos[0] < -32767.0f) { obj->viewPos[0] = -32767.0f; func_80017120(); }
    if (obj->viewPos[1] < -32767.0f) { obj->viewPos[1] = -32767.0f; func_80017120(); }
    if (obj->viewPos[2] < -32767.0f) { obj->viewPos[2] = -32767.0f; func_80017120(); }
    if (arg2) {
        Mtx3_Mul(tmp, gViewRot, rot);
        m = tmp;
    } else {
        m = rot;
    }
    sx = obj->scale[0] / 256.0;
    sy = obj->scale[1] / 256.0;
    sz = obj->scale[2] / 256.0;
    mf[0][0] = sx * m[0][0];
    mf[0][1] = sx * m[1][0];
    mf[0][2] = sx * m[2][0];
    mf[0][3] = 0;
    mf[1][0] = sy * m[0][1];
    mf[1][1] = sy * m[1][1];
    mf[1][2] = sy * m[2][1];
    mf[1][3] = 0;
    mf[2][0] = sz * m[0][2];
    mf[2][1] = sz * m[1][2];
    mf[2][2] = sz * m[2][2];
    mf[2][3] = 0;
    mf[3][0] = obj->viewPos[0];
    mf[3][1] = obj->viewPos[1];
    mf[3][2] = obj->viewPos[2];
    mf[3][3] = 1.0f;
    guMtxF2L(mf, &gRotMats[rot_num][gDisplayListIndex]);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gRotMats[rot_num][gDisplayListIndex]),
              G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    obj->mtx = &gRotMats[rot_num][gDisplayListIndex];
    rot_num++;
    if (rot_num >= 0x140) {
        fatal_error((char *)D_80000F60, rot_num, 0x140,
                    D_80000F94, 427);
    }
    return rot_num - 1;
}
#else
INCLUDE_ASM("src/game/math/matrix", RotMat_LoadObjF);
#endif

/* Writes a fixed-point matrix (Q15 rotation, translation `pos`) to `mtx` without loading it. */
void RotMat_Build(s16 *p, s32 rot[3][3], s32 arg2, f32 *pos) {
    s32 tmp[3][3];
    s32 unused[3][3];
    s32 t[3];
    s32 (*out)[3] = tmp;

    t[0] = pos[0];
    t[1] = pos[1];
    t[2] = pos[2];
    if (arg2) {
        Mtx3i_Mul(out, gViewRoti, rot);
    } else {
        out = rot;
    }
    p[0] = out[0][0] >> 15;
    p[1] = out[1][0] >> 15;
    p[2] = out[2][0] >> 15;
    p[3] = 0;
    p[4] = out[0][1] >> 15;
    p[5] = out[1][1] >> 15;
    p[6] = out[2][1] >> 15;
    p[7] = 0;
    p[8] = out[0][2] >> 15;
    p[9] = out[1][2] >> 15;
    p[10] = out[2][2] >> 15;
    p[11] = 0;
    p[12] = t[0];
    p[13] = t[1];
    p[14] = t[2];
    p[15] = 1;
    p += 16;
    p[0] = out[0][0] * 2;
    p[1] = out[1][0] * 2;
    p[2] = out[2][0] * 2;
    p[3] = 0;
    p[4] = out[0][1] * 2;
    p[5] = out[1][1] * 2;
    p[6] = out[2][1] * 2;
    p[7] = 0;
    p[8] = out[0][2] * 2;
    p[9] = out[1][2] * 2;
    p[10] = out[2][2] * 2;
    p[11] = 0;
    p[12] = 0;
    p[13] = 0;
    p[14] = 0;
    p[15] = 0;
}
