#include "common.h"
#include "types/unknown.h"
#include "src/game/model.h"
#include "src/game/heap.h"
#include "src/game/main.h"
#include "src/game/object.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/ska.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/draw2d.h"
#include "src/game/tu_23C40.h"
#include "src/game/tu_304C0.h"
#include "src/game/matrix.h"
#include "src/game/mtxf.h"
#include "src/game/vecmath.h"

#define MODEL_VERSION 0x103

extern s32 D_800B5AB0;              /* multiplies the RGBA16 texture load size by D_800B5AB0 + 1 */
extern s32 gModelTriCount;              /* triangles emitted by the current model conversion */
extern s32 D_800F2F10[][3];         /* model slot bounding box maximum */
extern s32 D_800F4BE8[][3];         /* model slot bounding box minimum */
extern s32 D_800F78A0[];            /* model slot triangle count */
extern Vtx *D_800F95B0[];           /* model slot vertices */
extern s32 D_800BCC80;              /* matrix index of the first held-item node (-1: none) */
extern s32 D_800BDCE4;              /* matrix index of the second held-item node (-1: none) */
extern s32 D_800BD354;              /* model matrix index that type 0x20 objects attach to */
extern Mtx D_800BC9E8;              /* copy of that model matrix */
extern Object *gItemModelActors[];
extern Object *gShadowObjects[];        /* objects that cast a shadow this frame */
extern s32 D_800BD9DC;              /* blink while D_800C818C counts down */
extern s32 D_800BDB2C;
/* Model matrix indices of actor nodes, set while drawing (-1 when not drawn). */
extern s32 D_800BCD04;
extern s32 D_800BDB28;
extern s32 D_800BCC54;
extern s32 D_800BD2E8;
extern s32 D_800BD460;
extern s32 D_800BDAC0;
extern s32 D_800BDD54;
/* Node matrices copied out of model 0x79: node D_800BD368 to D_800BD300, D_800C8198 to D_800C8130. */
extern s32 D_800BD368;
extern Mtx D_800BD300;
extern s32 D_800C8198;
extern Mtx D_800C8130;

/* Stops with a fatal error unless `addr` lies in RDRAM (0x80000000..0x80400000). */
void CheckRdramAddr(s32 addr) {
    if (addr >= 0) {
        fatal_error("below 0x%x", addr);
    }
    if ((u32)addr > 0x80400000) {
        fatal_error("above 0x%x", addr);
    }
}

/* Allocates and sets up the skeletal animation state for `model`. */
Unk_80042120 *SkaAnim_Create(Unk_8001B5A4 *model) {
    Unk_80042120 *anim = malloc(sizeof(Unk_80042120));

    ska_anim_init(anim, model);
    return anim;
}

#define MAX_SHADOWS 50
#define FADE_LENGTH 1300 /* distance over which actors fade out */

/* Beyond `near` + FADE_LENGTH from the camera (unk_B0) the actor is not drawn and its node
 * matrices are freed; beyond `near` it fades out (one frame in update pass 3 first). */
#define DISTANCE_FADE(near)                                                                       \
    if (fade) {                                                                                   \
        if (obj->unk_B0 > (near) + FADE_LENGTH) {                                                 \
            goto cull;                                                                            \
        }                                                                                         \
        if (obj->unk_B0 > (near)) {                                                               \
            if (obj->priority == 2) {                                                             \
                obj->priority = 3;                                                                \
                return;                                                                           \
            }                                                                                     \
            obj->unk_18 = 255 - (s32)((f32)(obj->unk_B0 - (near)) / FADE_LENGTH * 255.0f);        \
            goto draw;                                                                            \
        }                                                                                         \
    }

/* Fully visible, in update pass 2, with a shadow when it has a shadow size (unk_130). */
#define SOLID_WITH_SHADOW()          \
    if (obj->unk_B4 > 0) {           \
        obj->unk_18 = 0xFF;          \
    }                                \
    obj->priority = 2;               \
    if (obj->unk_130 != 0.0f) {      \
        goto shadow;                 \
    }                                \
    goto draw

/* Copies node `node` of this frame's node matrices into the next model matrix table entry and
 * keeps its index in `index`. */
#define EXPORT_NODE(node, index)                                                        \
    *(D_800BDEA8[rot_num] + gDisplayListIndex) = nodes[count * gDisplayListIndex + (node)]; \
    index = rot_num++

#ifdef NON_MATCHING
/*
 * Update callback of a model actor (ModelActor_Create): fades and culls it by camera distance per
 * model slot (unk_10), queues its shadow, poses its skeleton from the animation, places it at its
 * position and rotation, exports some node matrices (held items, attachment points) and draws it,
 * translucent when fading or flashing (unk_28) when hit. The player (D_800BD2D0) blinks while
 * D_800C818C counts down and is hidden in camera modes 3 and 4.
 */
void ModelActor_Draw(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 d[3];
    Unk_8004263C xf;
    Mtx mtx;
    Mtx *nodes = obj->unk_188;
    s32 hidden = FALSE;
    s32 fade = TRUE;
    Unk_80042120 *anim = obj->unk_178;
    s32 alpha = -1;
    Unk_8001B5A4 *model;
    s32 count;
    s32 dist;
    s32 i;
    s32 r, g, b;

    if (D_800BD2D0 == obj) {
        hidden = gCamera->unk_28 == 3 || gCamera->unk_28 == 4;
    }
    if (gCamera->unk_28 == 4 && obj->unk_D0 != 0) {
        fade = FALSE;
        if (obj->unk_B4 > 0) {
            obj->unk_18 = 0xFF;
        }
    } else if (obj->unk_B4 <= 0) {
        fade = FALSE;
    }

    switch (obj->unk_10) {
        case 1:
        case 2:
            if (D_800BD2D0 == obj) {
                D_800BCD04 = D_800BDB28 = D_800BCC54 = D_800BDD40 = -1;
                goto player;
            }
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case 3:
        case 4:
            if (D_800BD2D0 == obj) {
                D_800BD2E8 = -1;
                goto player;
            }
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case 5:
            if (D_800BD2D0 == obj) {
                goto player;
            }
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case 10:
        case 11:
        case 12:
            D_800BDCE8 = -1;
            DISTANCE_FADE(5000);
            SOLID_WITH_SHADOW();
        case 13:
            DISTANCE_FADE(5000);
            SOLID_WITH_SHADOW();
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
            D_800BCC80 = D_800BDCE4 = -1;
            DISTANCE_FADE(obj->unk_64);
            SOLID_WITH_SHADOW();
        case 19:
            if (fade && obj->unk_B0 > obj->unk_64 + FADE_LENGTH) {
                goto cull;
            }
            if (obj->unk_A4 == 0x113) {
                obj->priority = 2;
                if (obj->unk_130 != 0.0f) {
                    goto shadow;
                }
                goto draw;
            }
            if (fade && obj->unk_B0 > obj->unk_64) {
                if (obj->priority == 2) {
                    obj->priority = 3;
                    return;
                }
                obj->unk_18 = 255 - (s32)((f32)(obj->unk_B0 - obj->unk_64) / FADE_LENGTH * 255.0f);
                goto draw;
            }
            SOLID_WITH_SHADOW();
        case 20:
            D_800BCC80 = D_800BDCE4 = -1;
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case 21:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
            D_800BCC80 = D_800BDCE4 = -1;
            DISTANCE_FADE(2200);
            SOLID_WITH_SHADOW();
        case 22:
            D_800BCC80 = D_800BDCE4 = -1;
            if (obj->unk_130 != 0.0f) {
                goto shadow;
            }
            goto draw;
        case 33:
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case 35:
        case 37:
            DISTANCE_FADE(2400);
            SOLID_WITH_SHADOW();
        case 36:
            DISTANCE_FADE(1600);
            SOLID_WITH_SHADOW();
        case 38:
            DISTANCE_FADE(6500);
            SOLID_WITH_SHADOW();
        case 42:
            if (obj->unk_78 == 0) {
                goto draw;
            }
            DISTANCE_FADE(2200);
            SOLID_WITH_SHADOW();
        case 39:
        case 40:
        case 41:
        case 43:
        case 44:
        case 45:
        case 46:
        case 47:
        case 48:
            DISTANCE_FADE(2200);
            if (obj->unk_B4 > 0) {
                obj->unk_18 = 0xFF;
            }
            obj->priority = 2;
            if (obj->unk_10 != 0x27 && obj->unk_130 != 0.0f) {
                goto shadow;
            }
            goto draw;
        case 51:
            if (Obj_OutsideCameraBox(obj, 26000.0f)) {
                goto cull;
            }
            goto draw;
        case 9:
            if (Obj_OutsideCameraBox(obj, 30000.0f)) {
                goto cull;
            }
            goto shadow;
        case 121:
            goto draw;
        default:
            if (Obj_OutsideCameraBox(obj, 20000.0f)) {
                goto cull;
            }
            goto draw;
    }

player:
    if (Obj_OutsideCameraBox(obj, 10000.0f)) {
        goto cull;
    }
    if (D_800C818C > 0) {
        D_800C818C--;
        if (D_800BD9DC && (D_800BDE08 & 1)) {
            hidden = TRUE;
        }
    }
    if (D_800BDB2C == -50) {
        dist = Obj_Distance(obj, gCamera, 1, 1);
        if (dist > 8000) {
            goto cull;
        }
        if (dist > 5000) {
            if (obj->priority == 2) {
                obj->priority = 3;
                return;
            }
            alpha = 255 - (s32)((f32)(dist - 5000) / 3000.0f * 255.0f);
        } else {
            if (obj->unk_B4 > 0) {
                obj->unk_18 = 0xFF;
            }
            obj->priority = 2;
        }
    }
    goto draw;

shadow:
    gShadowObjects[D_800BD2E4++] = obj;
    if (D_800BD2E4 > MAX_SHADOWS) {
        fatal_error("Too many shadows. Max %d\n", MAX_SHADOWS);
    }

draw:
    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->unk_8);
    Mtx3i_RotateX(rotA, rotB, obj->unk_4);
    Mtx3i_RotateZ(rotB, rotA, obj->unk_C);
    func_80017CFC((s16 *)&mtx, rotB, 1, obj->pos);

    model = rsc_get_data(gModelSlotRsc[obj->unk_10]);
    CheckRdramAddr((s32)model);
    if (obj->unk_188 == NULL) {
        nodes = malloc(model->nodeCount * 2 * sizeof(Mtx));
        obj->unk_188 = nodes;
    }
    xf.scale[0] = model->unk_24;
    xf.scale[1] = model->unk_24;
    xf.scale[2] = model->unk_24;
    xf.rot[0] = 0.0f;
    xf.rot[1] = 0.0f;
    xf.rot[2] = 0.0f;
    xf.trans[0] = 0.0f;
    xf.trans[1] = 0.0f;
    xf.trans[2] = 0.0f;
    count = model->nodeCount;
    if (anim != NULL) {
        Model_BuildNodeMatrices(model, anim->pose, -1, &xf, NULL, &nodes[count * gDisplayListIndex]);
    } else {
        Model_BuildNodeMatrices(model, NULL, -1, &xf, NULL, &nodes[count * gDisplayListIndex]);
    }

    /* Node matrices exported before placing the model. */
    if (obj->unk_10 == 0x79) {
        D_800BD300 = nodes[count * gDisplayListIndex + D_800BD368];
        D_800C8130 = nodes[count * gDisplayListIndex + D_800C8198];
    }
    if (D_800BD2D0 == obj && (obj->unk_10 == 1 || obj->unk_10 == 2)) {
        EXPORT_NODE(2, D_800BCD04);
        EXPORT_NODE(1, D_800BD354);
    } else if (obj->unk_10 == 6) {
        EXPORT_NODE(1, D_800BD460);
        EXPORT_NODE(2, D_800BDAC0);
    } else if (obj->unk_10 == 9) {
        EXPORT_NODE(1, D_800C81AC);
    }

    for (i = 0; i < model->nodeCount; i++) {
        guMtxCatL(&nodes[count * gDisplayListIndex + i], &mtx, &nodes[count * gDisplayListIndex + i]);
    }

    /* Node matrices exported after placing the model. */
    switch (obj->unk_10) {
        case 1:
        case 2:
            if (D_800BD2D0 == obj) {
                EXPORT_NODE(2, D_800BDB28);
                EXPORT_NODE(1, D_800BCC54);
                EXPORT_NODE(0, D_800BDD40);
            }
            break;
        case 3:
        case 4:
            if (D_800BD2D0 == obj) {
                EXPORT_NODE(28, D_800BD2E8);
            }
            break;
        case 6:
            EXPORT_NODE(1, D_800BDD54);
            break;
        case 10:
        case 11:
        case 12:
            EXPORT_NODE(0, D_800BDCE8);
            break;
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 20:
        case 21:
        case 22:
        case 29:
        case 30:
        case 31:
        case 32:
            EXPORT_NODE(0, D_800BCC80);
            EXPORT_NODE(1, D_800BDCE4);
            break;
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
            EXPORT_NODE(8, D_800BCC80);
            EXPORT_NODE(9, D_800BDCE4);
            break;
    }

    if (hidden || alpha == 0 || obj->unk_18 == 0) {
        return;
    }
    Obj_SetDrawState(obj);
    if (alpha != -1) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
        SetPrimColor(0xFF, 0xFF, 0xFF, alpha);
        gDPSetCombineLERP(gDisplayListHead++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, SHADE, 0,
                          TEXEL0, 0, PRIMITIVE, 0);
    } else if (obj->unk_18 < 0xFF) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
        SetPrimColor(0xFF, 0xFF, 0xFF, obj->unk_18);
        gDPSetCombineLERP(gDisplayListHead++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, SHADE, 0,
                          TEXEL0, 0, PRIMITIVE, 0);
    } else if (obj->unk_28 != 0) {
        /* hit flash: blend towards the primitive color by unk_28, fading by unk_30 per frame */
        if (obj->unk_30 == -1) {
            r = 0;
            g = 0xAA;
            b = 0xAA;
        } else {
            obj->unk_28 -= obj->unk_30;
            if (obj->unk_28 <= 0) {
                obj->unk_28 = 0;
            }
            if (obj->unk_10 == 0x16 && obj->unk_9C < 0) {
                r = 0xFF;
                g = 0x30;
                b = 0x30;
            } else {
                r = 0xFF;
                g = 0xFF;
                b = 0xFF;
            }
        }
        SetPrimColor(r, g, b, obj->unk_28);
        gDPSetCombineLERP(gDisplayListHead++, PRIMITIVE, TEXEL0, PRIMITIVE_ALPHA, TEXEL0, SHADE, 0, TEXEL0, 0,
                          PRIMITIVE, TEXEL0, PRIMITIVE_ALPHA, TEXEL0, SHADE, 0, TEXEL0, 0);
    }
    gSPSegment(gDisplayListHead++, 1, OS_K0_TO_PHYSICAL(&nodes[count * gDisplayListIndex]));
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    TexState_Set(-1);
    return;

cull:
    if (obj->unk_188 != NULL) {
        free(obj->unk_188);
        obj->unk_188 = NULL;
    }
}
#else
INCLUDE_ASM("src/game/model", ModelActor_Draw);
#endif

/*
 * Draws an object with its model display list at its model matrix (scaled by 16), with
 * TEXEL0 * primitive alpha blending when it is translucent. A type 0x20 object with unk_34 == 0
 * instead draws the skinned model of its owner (unk_88, or gItemModelActors[unk_30]) re-posed
 * around the model matrix D_800BD354.
 */
void func_8003EF08(Object *obj) {
    Mtx scale;
    Mtx world;
    Mtx root;
    Mtx ident;
    Unk_8004263C xf;
    u8 unused[0x60];
    f32 mf[4][4];
    f32 pos[3];
    Mtx *mtx;
    Object *owner;
    Unk_8001B5A4 *model;
    Mtx *nodes;
    s32 count;
    s32 i;

    if (*(s32 *)obj->unk_AC == -1) {
        return;
    }
    Obj_SetDrawState(obj);
    if (obj->unk_18 < 0xFF) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(0xFF, 0xFF, 0xFF, obj->unk_18);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, TEXEL0, TEXEL0, 0,
                          PRIMITIVE, 0);
    }
    mtx = &D_800BDEA8[*(s32 *)obj->unk_AC][gDisplayListIndex];
    guScale(&scale, 16.0f, 16.0f, 16.0f);
    if (obj->type == 0x20 && obj->unk_34 == 0) {
        D_800BC9E8 = *(D_800BDEA8[D_800BD354] + gDisplayListIndex);
        owner = obj->unk_88 != 0 ? (Object *)obj->unk_88 : gItemModelActors[obj->unk_30];
        model = rsc_get_data(gModelSlotRsc[owner->unk_10]);
        nodes = owner->unk_188;
        count = model->nodeCount;
        if (nodes == NULL) {
            owner->unk_188 = malloc(count * 2 * sizeof(Mtx));
            nodes = owner->unk_188;
        }
        xf.scale[0] = model->unk_24;
        xf.scale[1] = model->unk_24;
        xf.scale[2] = model->unk_24;
        xf.rot[0] = 0.0f;
        xf.rot[1] = 0.0f;
        xf.rot[2] = 0.0f;
        xf.trans[0] = 0.0f;
        xf.trans[1] = 0.0f;
        xf.trans[2] = 0.0f;
        if (owner->unk_178 != NULL) {
            Model_BuildNodeMatrices(model, owner->unk_178->pose, -1, &xf, NULL, &nodes[count * gDisplayListIndex]);
        } else {
            Model_BuildNodeMatrices(model, NULL, -1, &xf, NULL, &nodes[count * gDisplayListIndex]);
        }
        guMtxIdent(&ident);
        for (i = 0; i < count; i++) {
            guMtxCatL(&nodes[count * gDisplayListIndex + i], &ident, &nodes[count * gDisplayListIndex + i]);
        }
        /* Move the pose so that its root node sits at the model matrix. */
        root = nodes[count * gDisplayListIndex];
        guMtxCatL(&scale, &root, &root);
        guMtxL2F(mf, &root);
        mtxf_get_translation(mf, pos);
        pos[0] = -pos[0];
        pos[1] = -pos[1];
        pos[2] = -pos[2];
        guTranslate(&scale, pos[0], pos[1], pos[2]);
        guScale(&world, 16.0f, 16.0f, 16.0f);
        guMtxCatL(&world, mtx, &world);
        guMtxCatL(&scale, &world, &world);
        for (i = 0; i < model->nodeCount; i++) {
            guMtxCatL(&nodes[count * gDisplayListIndex + i], &world, &nodes[count * gDisplayListIndex + i]);
        }
        gSPSegment(gDisplayListHead++, 1, OS_K0_TO_PHYSICAL(&nodes[count * gDisplayListIndex]));
        gSPDisplayList(gDisplayListHead++, owner->unk_17C);
        TexState_Set(-1);
    } else {
        guMtxCatL(&scale, mtx, mtx);
        gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(mtx), G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
        gSPDisplayList(gDisplayListHead++, obj->unk_17C);
        TexState_Set(-1);
    }
}

/*
 * Draws a skinned model actor: poses the model's nodes from its animation into the actor's node
 * matrices (allocated on first use, one set per frame buffer), places them at the actor's matrix
 * and calls its display list with the matrices as segment 1. Some models also copy two node
 * matrices into the model matrix table for held items (D_800BCC80, D_800BDCE4).
 * The ROM stores D_800BCC80 before rot_num.
 */
#ifdef NON_MATCHING
void func_8003F3F4(Object *obj) {
    Mtx scale;
    Unk_8004263C xf;
    Mtx *nodes = obj->unk_188;
    Unk_80042120 *anim = obj->unk_178;
    Unk_8001B5A4 *model;
    Mtx *mtx;
    s32 count;
    s32 i;

    if (*(s32 *)obj->unk_AC == -1) {
        return;
    }
    model = rsc_get_data(gModelSlotRsc[obj->unk_10]);
    CheckRdramAddr((s32)model);
    Obj_SetDrawState(obj);
    if (obj->unk_188 == NULL) {
        nodes = malloc(model->nodeCount * 2 * sizeof(Mtx));
        obj->unk_188 = nodes;
    }
    mtx = &D_800BDEA8[*(s32 *)obj->unk_AC][gDisplayListIndex];
    guScale(&scale, 16.0f, 16.0f, 16.0f);
    guMtxCatL(&scale, mtx, mtx);
    count = model->nodeCount;
    xf.scale[0] = model->unk_24;
    xf.scale[1] = model->unk_24;
    xf.scale[2] = model->unk_24;
    xf.rot[0] = 0.0f;
    xf.rot[1] = 0.0f;
    xf.rot[2] = 0.0f;
    xf.trans[0] = 0.0f;
    xf.trans[1] = 0.0f;
    xf.trans[2] = 0.0f;
    if (anim != NULL) {
        Model_BuildNodeMatrices(model, anim->pose, -1, &xf, NULL, &nodes[count * gDisplayListIndex]);
    } else {
        Model_BuildNodeMatrices(model, NULL, -1, &xf, NULL, &nodes[count * gDisplayListIndex]);
    }
    for (i = 0; i < model->nodeCount; i++) {
        guMtxCatL(&nodes[count * gDisplayListIndex + i], mtx, &nodes[count * gDisplayListIndex + i]);
    }
    switch (obj->unk_10) {
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 20:
        case 21:
        case 22:
        case 29:
        case 30:
        case 31:
        case 32:
            *(D_800BDEA8[rot_num] + gDisplayListIndex) = nodes[count * gDisplayListIndex + 0];
            D_800BCC80 = rot_num++;
            *(D_800BDEA8[rot_num] + gDisplayListIndex) = nodes[count * gDisplayListIndex + 1];
            D_800BDCE4 = rot_num;
            rot_num++;
            break;
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
            *(D_800BDEA8[rot_num] + gDisplayListIndex) = nodes[count * gDisplayListIndex + 8];
            D_800BCC80 = rot_num++;
            *(D_800BDEA8[rot_num] + gDisplayListIndex) = nodes[count * gDisplayListIndex + 9];
            D_800BDCE4 = rot_num;
            rot_num++;
            break;
    }
    gSPSegment(gDisplayListHead++, 1, OS_K0_TO_PHYSICAL(&nodes[count * gDisplayListIndex]));
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    TexState_Set(-1);
}
#else
INCLUDE_ASM("src/game/model", func_8003F3F4);
#endif

void func_8003F874(s32 arg0) {
    D_800B5AB0 = arg0;
}

/* Destroy callback of a model actor: frees its buffer and animation state, then the object. */
void ModelActor_Destroy(Object *obj) {
    free(obj->unk_188);
    ska_anim_free(obj->unk_178);
    free(obj->unk_178);
    Obj_Free(obj);
}

/* Creates a model actor drawing model slot `model` at (x, y, z). */
Object *ModelActor_Create(s32 model, s32 x, s32 y, s32 z) {
    Object *obj;

    rsc_get_data(gModelSlotRsc[model]);
    obj = Obj_Create(1, x, y, z);
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_A4 = -1;
    obj->destroy = ModelActor_Destroy;
    obj->unk_10 = model;
    obj->unk_188 = NULL;
    obj->update = ModelActor_Draw;
    obj->unk_17C = ModelSlot_GetDL(model);
    obj->unk_178 = SkaAnim_Create(rsc_get_data(gModelSlotRsc[obj->unk_10]));
    obj->unk_18 = 0xFF;
    Obj_SavePos(obj);
    return obj;
}

/* Advances the animation by the frame time at the object's speed; returns 1 when it wrapped
 * (or there is no animation). */
s32 ModelActor_AnimLoop(Object *obj) {
    Unk_80042120 *anim = obj->unk_178;
    f32 step = obj->unk_194;
    f32 prev;
    f32 frame;

    if (anim == NULL) {
        return 1;
    }
    step = step / 256.0;
    step = step * gDeltaTime;
    step = step / 0.03;
    prev = anim->time;
    ska_anim_set_time(anim, prev + step);
    frame = anim->time;
    obj->unk_124 = frame;
    return frame < prev;
}

/* Advances the animation like ModelActor_AnimLoop but stops on the last frame; returns 1 there. */
s32 ModelActor_AnimOnce(Object *obj) {
    Unk_80042120 *anim = obj->unk_178;
    f32 step = obj->unk_194;
    f32 frame;
    f32 last;

    if (anim == NULL) {
        return 1;
    }
    step = step / 256.0;
    step = step * gDeltaTime;
    step = step / 0.03;
    frame = anim->time;
    frame = frame + step;
    last = anim->data->keyCount - 1;
    if (frame > last) {
        ska_anim_set_time(anim, last);
        obj->unk_124 = anim->time;
        return 1;
    } else {
        ska_anim_set_time(anim, frame);
        obj->unk_124 = anim->time;
        return 0;
    }
}

/* Sets the animation to fraction `t` of its length (clamped to the last frame); returns 1 at
 * the end. The ROM converts the frame count to float twice; this C converts it once. */
#ifdef NON_MATCHING
s32 func_8003FB64(Object *obj, f32 t) {
    Unk_80042120 *anim = obj->unk_178;
    s32 last;
    f32 frame;

    if (anim == NULL) {
        return 1;
    }
    last = anim->data->keyCount - 1;
    frame = last * t;
    if (frame > last) {
        ska_anim_set_time(anim, last);
        obj->unk_124 = anim->time;
        return 1;
    } else {
        ska_anim_set_time(anim, frame);
        obj->unk_124 = anim->time;
        return 0;
    }
}
#else
INCLUDE_ASM("src/game/model", func_8003FB64);
#endif

/* Sets the animation to the position of `value` in [lo, hi] (clamped). The ROM converts the
 * frame count to float twice; this C converts it once. */
#ifdef NON_MATCHING
s32 func_8003FC00(Object *obj, s32 value, s32 lo, s32 hi) {
    Unk_80042120 *anim = obj->unk_178;
    s32 range = hi - lo;
    s32 last;
    f32 t;
    f32 frame;

    if (value < lo) {
        value = lo;
    } else if (value > hi) {
        value = hi;
    }
    t = (f32)(value - lo) / (f32)range;
    if (anim == NULL) {
        return 0;
    }
    last = anim->data->keyCount - 1;
    frame = last * t;
    if (frame > last) {
        frame = last;
    } else if (frame <= 0.0f) {
        frame = 0.0f;
    }
    ska_anim_set_time(anim, frame);
    obj->unk_124 = anim->time;
    return 0;
}
#else
INCLUDE_ASM("src/game/model", func_8003FC00);
#endif

/* Starts animation `anim` (ska slot) at `speed` unless it is already playing; the actor's own
 * animation (`unk_88 + 0xC0`) plays at double speed, and model 9 blends over 8 frames. */
void ModelActor_SetAnim(Object *obj, s32 anim, s32 speed) {
    Unk_80042120 *state;
    void *ska;

    ska = Resource_GetSka(anim);
    state = obj->unk_178;

    if (state == NULL) {
        return;
    }
    if (anim == obj->unk_88 + 0xC0) {
        obj->unk_194 = speed * 2;
    } else {
        obj->unk_194 = speed;
    }
    if (anim != obj->unk_A4) {
        if (obj->unk_10 == 9) {
            ska_anim_blend(state, 8.0f);
        } else {
            ska_anim_blend(state, 0.0f);
        }
        ska_load(state, ska);
        obj->unk_A8 = anim;
        obj->unk_A4 = anim;
        obj->unk_124 = state->time;
    }
}

/* Starts animation `anim` from the start without blending, unless it is already playing. */
void func_8003FD98(Object *obj, s32 anim, s32 speed) {
    void *ska = Resource_GetSka(anim);
    Unk_80042120 *state = obj->unk_178;

    if (state == NULL) {
        return;
    }
    obj->unk_194 = speed;
    if (anim != obj->unk_A4) {
        ska_anim_blend(state, 0.0f);
        ska_load(state, ska);
        obj->unk_A8 = anim;
        obj->unk_124 = 0.0f;
        obj->unk_A4 = anim;
    }
}

/* Restarts animation `anim` from frame 0, even if it is already playing. */
void ModelActor_RestartAnim(Object *obj, s32 anim, s32 speed) {
    void *ska = Resource_GetSka(anim);
    Unk_80042120 *state = obj->unk_178;

    if (state == NULL) {
        return;
    }
    obj->unk_194 = speed;
    ska_anim_blend(state, 0.0f);
    ska_load(state, ska);
    ska_anim_set_time(state, 0.0f);
    obj->unk_A8 = anim;
    obj->unk_124 = 0.0f;
    obj->unk_A4 = anim;
}

/* Restarts the current animation from frame 0. */
void func_8003FED4(Object *obj) {
    void *ska = Resource_GetSka(obj->unk_A4);
    Unk_80042120 *state = obj->unk_178;

    if (state == NULL) {
        return;
    }
    ska_anim_blend(state, 0.0f);
    ska_load(state, ska);
    ska_anim_set_time(state, 0.0f);
    obj->unk_124 = 0.0f;
}

/* Switches to animation `anim` keeping the current animation time (speed as ModelActor_SetAnim). */
void func_8003FF54(Object *obj, s32 anim, s32 speed) {
    void *ska = Resource_GetSka(anim);
    Unk_80042120 *state = obj->unk_178;
    f32 frame;

    if (state == NULL) {
        return;
    }
    if (anim == obj->unk_88 + 0xC0) {
        obj->unk_194 = speed * 2;
    } else {
        obj->unk_194 = speed;
    }
    if (anim != obj->unk_A4) {
        obj->unk_A4 = anim;
        frame = state->time;
        ska_anim_blend(state, 0.0f);
        obj->unk_A8 = anim;
        ska_load(state, ska);
        ska_anim_set_time(state, frame);
        obj->unk_124 = state->time;
    }
}

/* Switches to animation `anim` at the current time plus `offset` frames, blending over `blend`. */
void func_80040014(Object *obj, s32 anim, s32 speed, s32 offset, f32 blend) {
    void *ska = Resource_GetSka(anim);
    Unk_80042120 *state = obj->unk_178;
    f32 frame;

    if (state == NULL) {
        return;
    }
    obj->unk_194 = speed;
    if (anim != obj->unk_A4) {
        obj->unk_A4 = anim;
        frame = state->time + offset;
        ska_anim_blend(state, blend);
        obj->unk_A8 = anim;
        ska_load(state, ska);
        ska_anim_set_time(state, frame);
        obj->unk_124 = state->time;
    }
}

/* Starts animation `anim` at time `frame`, blending over `blend`. */
void func_800400D8(Object *obj, s32 anim, s32 speed, f32 frame, f32 blend) {
    void *ska = Resource_GetSka(anim);
    Unk_80042120 *state = obj->unk_178;

    if (state == NULL) {
        return;
    }
    obj->unk_194 = speed;
    if (anim != obj->unk_A4) {
        obj->unk_A4 = anim;
        ska_anim_blend(state, blend);
        obj->unk_A8 = anim;
        ska_load(state, ska);
        ska_anim_set_time(state, frame);
        obj->unk_124 = state->time;
    }
}

INCLUDE_RODATA("src/game/model", D_80002B00);

INCLUDE_RODATA("src/game/model", D_80002B20);

INCLUDE_RODATA("src/game/model", D_80002B30);

#ifdef NON_MATCHING
/*
 * Converts the RSP model `model` of model slot `slot` into an F3DEX2 display list written at
 * `dlStart`: relocates the header offsets, records the bounding box, vertices and triangle
 * count of the slot, resolves the textures and translates the command stream. Model slots
 * 0x6A..0x71 skip the texture loads, slot 0x85 skips the texture coordinate edits. Returns the
 * end of the display list.
 */
u8 *Model_Convert(s32 slot, Unk_8001B5A4 *model, u8 *dlStart) {
    Gfx *dl = (Gfx *)dlStart;
    s32 debug = 0;
    s32 min[3];
    s32 max[3];
    s32 i;
    Vtx *vtx;
    Unk_800449F8 *node;
    Unk_80040184 *textures;
    Unk_80040184 *tex;
    u8 *cmd;
    s32 vtxIndex;
    s32 vtxBase;
    s32 n;
    u32 w;
    s32 a, b, c, d, e, f;
    s32 idx;
    s32 cms, cmt;
    s32 masks, maskt;
    s32 width, height;
    u8 *data;
    u8 *tlut;
    u8 *texels;

    gModelTriCount = 0;
    if (model->version != MODEL_VERSION) {
        fatal_error("wrong rsp vers. Need:%d Is:%d\n", MODEL_VERSION, model->version);
    }
    model->textures += (u32)model;
    model->commands += (u32)model;
    model->vertices += (u32)model;
    model->nodes += (u32)model;

    min[0] = min[1] = min[2] = 0x7FFFFFFF;
    max[0] = max[1] = max[2] = -0x7FFFFFFF;
    vtx = (Vtx *)model->vertices;
    D_800F95B0[slot] = vtx;
    for (i = 0; i < model->vtxCount; i++) {
        if (vtx[i].v.ob[0] < min[0]) min[0] = vtx[i].v.ob[0];
        if (vtx[i].v.ob[1] < min[1]) min[1] = vtx[i].v.ob[1];
        if (vtx[i].v.ob[2] < min[2]) min[2] = vtx[i].v.ob[2];
        if (vtx[i].v.ob[0] > max[0]) max[0] = vtx[i].v.ob[0];
        if (vtx[i].v.ob[1] > max[1]) max[1] = vtx[i].v.ob[1];
        if (vtx[i].v.ob[2] > max[2]) max[2] = vtx[i].v.ob[2];
    }
    D_800F4BE8[slot][0] = min[0];
    D_800F4BE8[slot][1] = min[1];
    D_800F4BE8[slot][2] = min[2];
    D_800F2F10[slot][0] = max[0];
    D_800F2F10[slot][1] = max[1];
    D_800F2F10[slot][2] = max[2];

    node = (Unk_800449F8 *)model->nodes;
    for (i = 0; i < model->nodeCount; i++) {
        node[i].children = (s16 *)((u8 *)node[i].children + (u32)model);
        node[i].name += (u32)model;
    }

    textures = (Unk_80040184 *)model->textures;
    for (i = 0; i < model->texCount; i++) {
        textures[i].name += (u32)model;
        if (textures[i].data == NULL) {
            if (textures[i].bankIndex == -1) {
                fatal_error("-1 tbk index");
            }
            textures[i].data = TexBank_Get(textures[i].bankIndex);
        } else {
            textures[i].data += (u32)model;
        }
    }

    vtxIndex = 0;
    vtxBase = 0;
    cmd = model->commands;
    vtx = (Vtx *)model->vertices;
    gDPSetAlphaCompare(dl++, G_AC_THRESHOLD);
    gDPSetBlendColor(dl++, 0, 0, 0, 0);
    dl = func_80042004(dl, -1);
    gDPPipeSync(dl++);

    while (TRUE) {
        switch (cmd[0]) {
            case 0: /* load matrix cmd[1..2] from segment 1 */
                if (debug) {
                    DebugPrintf("MTXLOAD\n", dl);
                }
                gSPMatrix(dl++, 0x01000000 + ((cmd[1] + (cmd[2] << 8)) << 6),
                          G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
                cmd += 3;
                break;

            case 1: /* load cmd[1] vertices */
                n = cmd[1] & 0x3F;
                gSPVertex(dl++, &vtx[vtxIndex], n, vtxBase);
                for (i = 0; i < n; i++) {
                    vtx[vtxIndex + i].v.cn[3] = 0x80;
                }
                vtxIndex += cmd[1] & 0x3F;
                vtxBase += cmd[1] & 0x3F;
                cmd += 2;
                break;

            case 2: /* vertex color */
                gSPModifyVertex(dl++, cmd[1], G_MWO_POINT_RGBA,
                                (cmd[2] << 24) | (cmd[3] << 16) | (cmd[4] << 8) | cmd[5]);
                cmd += 6;
                break;

            case 3: /* vertex texture coordinates */
                if (slot != 0x85) {
                    gSPModifyVertex(dl++, cmd[1], G_MWO_POINT_ST,
                                    (cmd[2] << 24) | (cmd[3] << 16) | (cmd[4] << 8) | cmd[5]);
                }
                cmd += 6;
                break;

            case 4: /* one triangle, three 5-bit indices */
                vtxBase = 0;
                w = cmd[2] + (cmd[1] << 8);
                a = w & 0x1F;
                b = (w >> 5) & 0x1F;
                c = (w >> 10) & 0x1F;
                gSP1Triangle(dl++, a, b, c, a);
                gModelTriCount += 1;
                cmd += 3;
                break;

            case 5: /* two triangles */
                vtxBase = 0;
                w = cmd[2] + (cmd[1] << 8);
                a = w & 0x1F;
                b = (w >> 5) & 0x1F;
                c = (w >> 10) & 0x1F;
                w = cmd[4] + (cmd[3] << 8);
                d = w & 0x1F;
                e = (w >> 5) & 0x1F;
                f = (w >> 10) & 0x1F;
                gSP2Triangles(dl++, a, b, c, a, d, e, f, d);
                gModelTriCount += 2;
                cmd += 5;
                break;

            case 6: /* load texture cmd[2] with clamp/mirror flags cmd[4] */
                idx = cmd[2];
                tex = &textures[idx];
                gDPPipeSync(dl++);
                data = tex->data;
                cms = cmd[4] & 3;
                cmt = (cmd[4] >> 2) & 3;
                masks = data[2];
                maskt = data[3];
                width = 1 << masks;
                height = 1 << maskt;
                tlut = data + 8;
                if (slot >= 0x72 || slot < 0x6A) {
                    switch (data[0]) {
                        case 1: /* CI4, 16-color TLUT */
                            texels = tlut + ((data[4] + 1 + 3) & 0xFFFC) * 2;
                            gDPLoadTextureBlock(dl++, texels, G_IM_FMT_CI, G_IM_SIZ_4b, width, height,
                                                0, cms, cmt, masks, maskt, G_TX_NOLOD, G_TX_NOLOD);
                            gDPLoadTLUT_pal16(dl++, 0, tlut);
                            gDPSetTextureLUT(dl++, G_TT_RGBA16);
                            break;
                        case 3: /* CI8, 256-color TLUT */
                            texels = tlut + ((data[4] + 1 + 3) & 0xFFFC) * 2;
                            gDPLoadTextureBlock(dl++, texels, G_IM_FMT_CI, G_IM_SIZ_8b, width, height,
                                                0, cms, cmt, masks, maskt, G_TX_NOLOD, G_TX_NOLOD);
                            gDPLoadTLUT_pal256(dl++, tlut);
                            gDPSetTextureLUT(dl++, G_TT_RGBA16);
                            break;
                        case 4:
                            gDPLoadTextureBlock(dl++, tlut, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, height,
                                                0, cms, cmt, masks, maskt, G_TX_NOLOD, G_TX_NOLOD);
                            gDPSetTextureLUT(dl++, G_TT_NONE);
                            break;
                        case 5:
                            gDPLoadTextureBlock(dl++, tlut, G_IM_FMT_RGBA, G_IM_SIZ_32b, width, height,
                                                0, cms, cmt, masks, maskt, G_TX_NOLOD, G_TX_NOLOD);
                            gDPSetTextureLUT(dl++, G_TT_NONE);
                            break;
                        case 2:
                        case 6:
                        case 7:
                            break;
                    }
                }
                cmd += 8;
                dl = func_80042004(dl, textures[idx].data[1] & 2);
                break;

            case 0xFF:
                gDPPipeSync(dl++);
                gSPEndDisplayList(dl++);
                D_800F78A0[slot] = gModelTriCount;
                return (u8 *)dl;

            default:
                fatal_error("BAD RSP COMMAND2");
                break;
        }
    }
}
#else
INCLUDE_ASM("src/game/model", Model_Convert);
#endif

INCLUDE_RODATA("src/game/model", D_80002B6C);

#ifdef NON_MATCHING
/*
 * Model conversion for model mode 2 (func_8001B068): as Model_Convert, without the alpha compare
 * and blend color prelude, the per-slot exceptions and the texture tile sizes; RGBA16 textures
 * load D_800B5AB0 + 1 times their height and RGBA32 textures are 32x32, both with 32x32 wrap
 * masks. Debug prints (disabled) describe each command.
 */
u8 *Model_ConvertMode2(s32 slot, Unk_8001B5A4 *model, u8 *dlStart) {
    Gfx *dl = (Gfx *)dlStart;
    s32 debug = 0;
    s32 min[3];
    s32 max[3];
    s32 i;
    s32 j;
    Vtx *vtx;
    Unk_800449F8 *node;
    Unk_80040184 *textures;
    u8 *cmd;
    s32 vtxIndex;
    s32 vtxBase;
    s32 n;
    u32 w;
    s32 a, b, c, d, e, f;
    s32 idx;
    s32 cms, cmt;
    s32 masks, maskt;
    s32 width, height;
    u8 *data;
    u8 *texels;
    s32 s, t; /* printed by the MDUV debug print, never set */

    gModelTriCount = 0;
    if (model->version != MODEL_VERSION) {
        fatal_error("wrong rsp vers. Need:%d Is:%d\n", MODEL_VERSION, model->version);
    }
    model->textures += (u32)model;
    model->commands += (u32)model;
    model->vertices += (u32)model;
    model->nodes += (u32)model;
    if (debug) {
        DebugPrintf("version=%x\n", model->version);
        DebugPrintf("flags=%d\n", model->flags);
        DebugPrintf("#vtxs=%d\n", model->vtxCount);
        DebugPrintf("#dls=%d\n", model->unk_08);
        DebugPrintf("#textures=%d\n", model->texCount);
        DebugPrintf("#nodes=%d\n", model->nodeCount);
    }

    min[0] = min[1] = min[2] = 0x7FFFFFFF;
    max[0] = max[1] = max[2] = -0x7FFFFFFF;
    vtx = (Vtx *)model->vertices;
    D_800F95B0[slot] = vtx;
    for (i = 0; i < model->vtxCount; i++) {
        if (vtx[i].v.ob[0] < min[0]) min[0] = vtx[i].v.ob[0];
        if (vtx[i].v.ob[1] < min[1]) min[1] = vtx[i].v.ob[1];
        if (vtx[i].v.ob[2] < min[2]) min[2] = vtx[i].v.ob[2];
        if (vtx[i].v.ob[0] > max[0]) max[0] = vtx[i].v.ob[0];
        if (vtx[i].v.ob[1] > max[1]) max[1] = vtx[i].v.ob[1];
        if (vtx[i].v.ob[2] > max[2]) max[2] = vtx[i].v.ob[2];
    }
    D_800F4BE8[slot][0] = min[0];
    D_800F4BE8[slot][1] = min[1];
    D_800F4BE8[slot][2] = min[2];
    D_800F2F10[slot][0] = max[0];
    D_800F2F10[slot][1] = max[1];
    D_800F2F10[slot][2] = max[2];

    node = (Unk_800449F8 *)model->nodes;
    for (i = 0; i < model->nodeCount; i++) {
        node[i].children = (s16 *)((u8 *)node[i].children + (u32)model);
        node[i].name += (u32)model;
        for (j = 0; j < node[i].childCount; j++) {
        }
    }

    textures = (Unk_80040184 *)model->textures;
    for (i = 0; i < model->texCount; i++) {
        textures[i].name += (u32)model;
        if (textures[i].data == NULL) {
            if (textures[i].bankIndex == -1) {
                fatal_error("-1 tbk index");
            }
            textures[i].data = TexBank_Get(textures[i].bankIndex);
        } else {
            textures[i].data += (u32)model;
        }
    }

    vtxIndex = 0;
    vtxBase = 0;
    cmd = model->commands;
    vtx = (Vtx *)model->vertices;
    gDPPipeSync(dl++);

    while (TRUE) {
        switch (cmd[0]) {
            case 0: /* load matrix cmd[1..2] from segment 1 */
                if (debug) {
                    DebugPrintf("MTXLOAD\n");
                }
                gSPMatrix(dl++, 0x01000000 + ((cmd[1] + (cmd[2] << 8)) << 6),
                          G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
                cmd += 3;
                break;

            case 1: /* load cmd[1] vertices */
                n = cmd[1];
                if (debug) {
                    DebugPrintf("VTXLOAD num=%d from=%d\n", n, vtxIndex);
                }
                gSPVertex(dl++, &vtx[vtxIndex], n, vtxBase);
                for (i = 0; i < n; i++) {
                    vtx[vtxIndex + i].v.cn[3] = 0x80;
                }
                vtxIndex += cmd[1];
                vtxBase += cmd[1];
                cmd += 2;
                break;

            case 2: /* vertex color */
                gSPModifyVertex(dl++, cmd[1], G_MWO_POINT_RGBA,
                                (cmd[2] << 24) | (cmd[3] << 16) | (cmd[4] << 8) | cmd[5]);
                cmd += 6;
                break;

            case 3: /* vertex texture coordinates */
                if (debug) {
                    DebugPrintf("MDUV index=%d val=%d,%d\n", cmd[1], s, t);
                }
                gSPModifyVertex(dl++, cmd[1], G_MWO_POINT_ST,
                                (cmd[2] << 24) | (cmd[3] << 16) | (cmd[4] << 8) | cmd[5]);
                cmd += 6;
                break;

            case 4: /* one triangle, three 5-bit indices */
                w = cmd[2] + (cmd[1] << 8);
                a = w & 0x1F;
                b = (w >> 5) & 0x1F;
                c = (w >> 10) & 0x1F;
                if (debug) {
                    DebugPrintf("TRI %d,%d,%d\n", a, b, c);
                }
                vtxBase = 0;
                gSP1Triangle(dl++, a, b, c, a);
                gModelTriCount += 1;
                cmd += 3;
                break;

            case 5: /* two triangles */
                vtxBase = 0;
                w = cmd[2] + (cmd[1] << 8);
                a = w & 0x1F;
                b = (w >> 5) & 0x1F;
                c = (w >> 10) & 0x1F;
                w = cmd[4] + (cmd[3] << 8);
                d = w & 0x1F;
                e = (w >> 5) & 0x1F;
                f = (w >> 10) & 0x1F;
                gSP2Triangles(dl++, a, b, c, a, d, e, f, d);
                gModelTriCount += 2;
                cmd += 5;
                break;

            case 6: /* load texture cmd[2] with clamp/mirror flags cmd[4] */
                idx = cmd[2];
                texels = textures[idx].data + 8;
                cms = cmd[4] & 3;
                cmt = (cmd[4] >> 2) & 3;
                cmd += 8;
                if (debug) {
                    DebugPrintf("TLOD %d %d 0x%x\n", idx, (u32)texels & 0xF, texels);
                }
                gDPPipeSync(dl++);
                data = textures[idx].data;
                masks = data[2];
                maskt = data[3];
                width = 1 << masks;
                height = 1 << maskt;
                switch (data[0]) {
                    case 1: /* CI4, 16-color TLUT before the texels */
                        gDPSetTextureImage(dl++, G_IM_FMT_CI, G_IM_SIZ_16b, 1,
                                           texels + ((data[4] + 1 + 3) & 0xFFFC) * 2);
                        gDPSetTile(dl++, G_IM_FMT_CI, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, cmt, maskt,
                                   G_TX_NOLOD, cms, masks, G_TX_NOLOD);
                        gDPLoadSync(dl++);
                        gDPLoadBlock(dl++, G_TX_LOADTILE, 0, 0, ((width * height + 3) >> 2) - 1,
                                     CALC_DXT(width, G_IM_SIZ_4b_BYTES));
                        gDPPipeSync(dl++);
                        gDPSetTile(dl++, G_IM_FMT_CI, G_IM_SIZ_4b, 0, 0, G_TX_RENDERTILE, 0, cmt, maskt,
                                   G_TX_NOLOD, cms, masks, G_TX_NOLOD);
                        gDPLoadTLUT_pal16(dl++, 0, texels);
                        gDPSetTextureLUT(dl++, G_TT_RGBA16);
                        break;
                    case 3: /* CI8, 256-color TLUT before the texels */
                        gDPSetTextureImage(dl++, G_IM_FMT_CI, G_IM_SIZ_16b, 1,
                                           texels + ((data[4] + 1 + 3) & 0xFFFC) * 2);
                        gDPSetTile(dl++, G_IM_FMT_CI, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, cmt, maskt,
                                   G_TX_NOLOD, cms, masks, G_TX_NOLOD);
                        gDPLoadSync(dl++);
                        gDPLoadBlock(dl++, G_TX_LOADTILE, 0, 0, ((width * height + 1) >> 1) - 1,
                                     CALC_DXT(width, G_IM_SIZ_8b_BYTES));
                        gDPPipeSync(dl++);
                        gDPSetTile(dl++, G_IM_FMT_CI, G_IM_SIZ_8b, (width + 7) >> 3, 0, G_TX_RENDERTILE, 0,
                                   cmt, maskt, G_TX_NOLOD, cms, masks, G_TX_NOLOD);
                        gDPLoadTLUT_pal256(dl++, texels);
                        gDPSetTextureLUT(dl++, G_TT_RGBA16);
                        break;
                    case 4: /* RGBA16, D_800B5AB0 + 1 images stacked */
                        gDPSetTextureImage(dl++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, texels);
                        gDPSetTile(dl++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, 0, 5,
                                   G_TX_NOLOD, 0, 5, G_TX_NOLOD);
                        gDPLoadSync(dl++);
                        gDPLoadBlock(dl++, G_TX_LOADTILE, 0, 0, width * (height * (D_800B5AB0 + 1)) - 1,
                                     CALC_DXT(width, G_IM_SIZ_16b_BYTES));
                        gDPPipeSync(dl++);
                        gDPSetTile(dl++, G_IM_FMT_RGBA, G_IM_SIZ_16b, (width * 2 + 7) >> 3, 0,
                                   G_TX_RENDERTILE, 0, 0, 5, G_TX_NOLOD, 0, 5, G_TX_NOLOD);
                        break;
                    case 5: /* RGBA32, 32x32 */
                        gDPSetTextureImage(dl++, G_IM_FMT_RGBA, G_IM_SIZ_32b, 1, texels);
                        gDPSetTile(dl++, G_IM_FMT_RGBA, G_IM_SIZ_32b, 0, 0, G_TX_LOADTILE, 0, 0, 5,
                                   G_TX_NOLOD, 0, 5, G_TX_NOLOD);
                        gDPLoadSync(dl++);
                        gDPLoadBlock(dl++, G_TX_LOADTILE, 0, 0, 32 * 32 - 1, CALC_DXT(32, G_IM_SIZ_32b_BYTES));
                        gDPPipeSync(dl++);
                        gDPSetTile(dl++, G_IM_FMT_RGBA, G_IM_SIZ_32b, 8, 0, G_TX_RENDERTILE, 0, 0, 5,
                                   G_TX_NOLOD, 0, 5, G_TX_NOLOD);
                        break;
                    case 2:
                    case 6:
                    case 7:
                        break;
                }
                break;

            case 0xFF:
                gDPPipeSync(dl++);
                gSPEndDisplayList(dl++);
                D_800F78A0[slot] = gModelTriCount;
                return (u8 *)dl;

            default:
                fatal_error("BAD RSP COMMAND3");
                break;
        }
    }
}
#else
INCLUDE_ASM("src/game/model", Model_ConvertMode2);
#endif

/* Returns `dl` unchanged (an empty display-list hook of the model converter). */
Gfx *func_80042004(Gfx *dl, s32 flags) {
    return dl;
}

/* Puts the object's camera-space position in `pos`; returns 1 when any coordinate is beyond
 * `range`. */
s32 Obj_OutsideCameraBox(Object *obj, f32 range) {
    f32 d[3];

    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    if (fabsf(obj->pos[0]) > range) {
        return 1;
    }
    if (fabsf(obj->pos[1]) > range) {
        return 1;
    }
    if (fabsf(obj->pos[2]) > range) {
        return 1;
    }
    return 0;
}
