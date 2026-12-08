#include "common.h"
#include "types/model.h"
#include "types/ska.h"
#include "src/game/gfx/model.h"
#include "src/game/core/heap.h"
#include "src/game/core/main.h"
#include "src/game/world/object.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/gfx/ska.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/gfx/texstate.h"
#include "src/game/world/actor.h"
#include "src/game/math/matrix.h"
#include "src/game/math/mtxf.h"
#include "src/game/math/vecmath.h"

#define MODEL_VERSION 0x103

extern s32 gModelTriCount;              /* triangles emitted by the current model conversion */
extern s32 gActorSheathMtx;              /* matrix index of the first held-item node (-1: none) */
extern s32 gActorWeaponMtx;              /* matrix index of the second held-item node (-1: none) */
extern s32 gHercSheathMtxLocal;              /* model matrix index that OBJ_TYPE_THROWABLE objects attach to */
extern Mtx gCarryMtx;              /* copy of that model matrix */
/* Model matrix indices of actor nodes, set while drawing (-1 when not drawn). */
extern s32 gHercWeaponMtxLocal;
extern s32 gHercWeaponMtx;
extern s32 gHercSheathMtx;
extern s32 gIolausStaffMtx;
extern s32 gMnemPalmMtxLocal;
extern s32 gMnemHeadMtxLocal;
extern s32 gMnemPalmMtx;
/* Node matrices copied out of model MSLOT_UNK_121: node D_800BD368 to D_800BD300, D_800C8198 to D_800C8130. */
extern s32 D_800BD368;
extern Mtx D_800BD300;
extern s32 D_800C8198;
extern Mtx D_800C8130;

static s32 gModelRgba16Repeat = 1; /* multiplies the RGBA16 texture load size by gModelRgba16Repeat + 1 */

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
SkaAnim *SkaAnim_Create(ModelHeader *model) {
    SkaAnim *anim = malloc(sizeof(SkaAnim));

    ska_anim_init(anim, model);
    return anim;
}

#define MAX_SHADOWS 50
#define FADE_LENGTH 1300 /* distance over which actors fade out */

/* What ModelActor_Draw does with a model actor this frame (ModelActor_Visibility). */
#define VIS_DRAW 0  /* draw it */
#define VIS_CULL 1  /* skip it and free its node matrices */
#define VIS_LATER 2 /* skip it this pass: it is drawn translucent in pass 3 */

/* Beyond `near` + FADE_LENGTH from the camera (dist) the actor is not drawn and its node
 * matrices are freed; beyond `near` it fades out (one frame in draw pass 3 first). */
#define DISTANCE_FADE(near)                                                             \
    if (fade) {                                                                         \
        if (obj->dist > (near) + FADE_LENGTH) {                                         \
            return VIS_CULL;                                                            \
        }                                                                               \
        if (obj->dist > (near)) {                                                       \
            if (obj->priority == 2) {                                                   \
                obj->priority = 3;                                                      \
                return VIS_LATER;                                                       \
            }                                                                           \
            obj->alpha = 255 - (s32)((f32)(obj->dist - (near)) / FADE_LENGTH * 255.0f); \
            return VIS_DRAW;                                                            \
        }                                                                               \
    }

/* Queues the actor for the shadow pass. */
#define QUEUE_SHADOW()                                          \
    gShadowObjects[gShadowCount] = obj;                         \
    gShadowCount++;                                             \
    if (gShadowCount > MAX_SHADOWS) {                           \
        fatal_error("Too many shadows. Max %d\n", MAX_SHADOWS); \
    }

/* Fully visible, in draw pass 2, with a shadow when it has a shadow size (shadowSize). */
#define SOLID_WITH_SHADOW()        \
    if (obj->health > 0) {         \
        obj->alpha = 0xFF;         \
    }                              \
    obj->priority = 2;             \
    if (obj->shadowSize != 0.0f) { \
        QUEUE_SHADOW();            \
    }                              \
    return VIS_DRAW

/* The player: culled outside a 10000 box, blinks while invulnerable; while falling out of the
 * level (gFallTimer -50) it fades by camera distance like the actors. */
#define PLAYER_FADE()                                                    \
    if (Obj_OutsideCameraBox(obj, 10000.0f)) {                           \
        return VIS_CULL;                                                 \
    }                                                                    \
    if (gPlayerInvulnTimer > 0) {                                        \
        gPlayerInvulnTimer--;                                            \
        if (gPlayerInvulnBlink && (gFrameCount & 1)) {                   \
            *hidden = TRUE;                                              \
        }                                                                \
    }                                                                    \
    if (gFallTimer == -50) {                                             \
        dist = Obj_Distance(obj, gCamera, 1, 1);                         \
        if (dist > 8000) {                                               \
            return VIS_CULL;                                             \
        }                                                                \
        if (dist > 5000) {                                               \
            if (obj->priority == 2) {                                    \
                obj->priority = 3;                                       \
                return VIS_LATER;                                        \
            }                                                            \
            *alpha = 255 - (s32)((f32)(dist - 5000) / 3000.0f * 255.0f); \
        } else {                                                         \
            if (obj->health > 0) {                                       \
                obj->alpha = 0xFF;                                       \
            }                                                            \
            obj->priority = 2;                                           \
        }                                                                \
    }                                                                    \
    return VIS_DRAW

/* Copies node `node` of this frame's node matrices into the next model matrix table entry and
 * keeps its index in `index`. */
#define EXPORT_NODE(node, index)                                                          \
    *(gRotMats[rot_num] + gDisplayListIndex) = nodes[count * gDisplayListIndex + (node)]; \
    index = rot_num;                                                                      \
    rot_num++

/* Decides how ModelActor_Draw treats `obj` this frame (VIS_*): fades and culls it by camera
 * distance per model slot (vid) and queues its shadow. Sets *hidden for the player in camera
 * modes 3 and 4 and while it blinks, and *alpha while the falling player fades. */
static s32 ModelActor_Visibility(Object *obj, s32 *hidden, s32 *alpha) {
    s32 fade = TRUE;
    s32 dist;

    if (gPlayer == obj) {
        if (gCamera->unk_28 == 3 || gCamera->unk_28 == 4) {
            *hidden = TRUE;
        }
    }
    if (gCamera->unk_28 == 4 && obj->visible != 0) {
        fade = FALSE;
        if (obj->health > 0) {
            obj->alpha = 0xFF;
        }
    } else if (obj->health <= 0) {
        fade = FALSE;
    }

    switch (obj->vid) {
        case MSLOT_HERCULES_1:
        case MSLOT_HERCULES_2:
            if (gPlayer == obj) {
                gHercGrabRootMtx = gHercSheathMtx = gHercWeaponMtx = gHercWeaponMtxLocal = -1;
                PLAYER_FADE();
            }
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case MSLOT_IOLAUS_1:
        case MSLOT_IOLAUS_2:
            if (gPlayer == obj) {
                gIolausStaffMtx = -1;
                PLAYER_FADE();
            }
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case MSLOT_SERENA:
            if (gPlayer == obj) {
                PLAYER_FADE();
            }
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case MSLOT_GIGANTUS:
        case MSLOT_ASTERIUS:
        case MSLOT_GRYPHUS:
            gMinotaurAxeMtx = -1;
            DISTANCE_FADE(5000);
            SOLID_WITH_SHADOW();
        case MSLOT_UNK_14:
        case MSLOT_UNK_15:
        case MSLOT_UNK_16:
        case MSLOT_UNK_17:
        case MSLOT_UNK_18:
            dist = obj->vars.actor.fadeDist;
            gActorWeaponMtx = gActorSheathMtx = -1;
            DISTANCE_FADE(dist);
            SOLID_WITH_SHADOW();
        case MSLOT_UNK_23:
        case MSLOT_UNK_24:
        case MSLOT_UNK_25:
        case MSLOT_MORRIGAN:
        case MSLOT_UNK_27:
        case MSLOT_UNK_28:
        case MSLOT_UNK_29:
        case MSLOT_UNK_30:
        case MSLOT_UNK_31:
        case MSLOT_UNK_32:
            gActorWeaponMtx = gActorSheathMtx = -1;
            DISTANCE_FADE(2200);
            SOLID_WITH_SHADOW();
        case MSLOT_UNK_20:
            gActorWeaponMtx = gActorSheathMtx = -1;
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case MSLOT_SKELETON:
            gActorWeaponMtx = gActorSheathMtx = -1;
            DISTANCE_FADE(2200);
            SOLID_WITH_SHADOW();
        case MSLOT_ARES:
            gActorWeaponMtx = gActorSheathMtx = -1;
            if (obj->shadowSize != 0.0f) {
                QUEUE_SHADOW();
            }
            return VIS_DRAW;
        case MSLOT_CYCLOPS:
            DISTANCE_FADE(5000);
            SOLID_WITH_SHADOW();
        case MSLOT_WOLF_BROWN:
        case MSLOT_WOLF_GREY:
            DISTANCE_FADE(2400);
            SOLID_WITH_SHADOW();
        case MSLOT_WOLF_SKELETON:
            DISTANCE_FADE(1600);
            SOLID_WITH_SHADOW();
        case MSLOT_THIEF:
            dist = obj->vars.actor.fadeDist;
            if (fade && obj->dist > dist + FADE_LENGTH) {
                return VIS_CULL;
            }
            if (obj->anim == ANIM_THIEF_FLEE) {
                obj->priority = 2;
                if (obj->shadowSize != 0.0f) {
                    QUEUE_SHADOW();
                }
                return VIS_DRAW;
            }
            if (fade && obj->dist > dist) {
                if (obj->priority == 2) {
                    obj->priority = 3;
                    return VIS_LATER;
                }
                obj->alpha = 255 - (s32)((f32)(obj->dist - dist) / FADE_LENGTH * 255.0f);
                return VIS_DRAW;
            }
            SOLID_WITH_SHADOW();
        case MSLOT_SATYR:
            DISTANCE_FADE(6500);
            SOLID_WITH_SHADOW();
        case MSLOT_WITCH:
            DISTANCE_FADE(3000);
            SOLID_WITH_SHADOW();
        case MSLOT_SCRIBE:
            if (obj->vars.npc.distanceFade == 0) {
                return VIS_DRAW;
            }
            DISTANCE_FADE(2200);
            SOLID_WITH_SHADOW();
        case MSLOT_CHIRON:
        case MSLOT_SALMONEUS:
        case MSLOT_APHRODITE:
        case MSLOT_UNK_43:
        case MSLOT_CAT:
        case MSLOT_UNK_45:
        case MSLOT_LITTLE_GIRL:
        case MSLOT_MAYOR:
        case MSLOT_HEPHAESTUS:
            DISTANCE_FADE(2200);
            if (obj->health > 0) {
                obj->alpha = 0xFF;
            }
            obj->priority = 2;
            if (obj->vid != MSLOT_CHIRON && obj->shadowSize != 0.0f) {
                QUEUE_SHADOW();
            }
            return VIS_DRAW;
        case MSLOT_BIRD:
            if (Obj_OutsideCameraBox(obj, 26000.0f)) {
                return VIS_CULL;
            }
            return VIS_DRAW;
        case MSLOT_BRAXIS:
            if (Obj_OutsideCameraBox(obj, 30000.0f)) {
                return VIS_CULL;
            }
            QUEUE_SHADOW();
            return VIS_DRAW;
        case MSLOT_UNK_121:
            return VIS_DRAW;
        default:
            if (Obj_OutsideCameraBox(obj, 20000.0f)) {
                return VIS_CULL;
            }
            break;
    }
    return VIS_DRAW;
}

/*
 * Draw callback of a model actor (ModelActor_Create): fades and culls it (ModelActor_Visibility),
 * poses its skeleton from the animation, places it at its position and rotation, exports some
 * node matrices (held items, attachment points) and draws it, translucent when fading or flashing
 * (unk_28) when hit.
 */
void ModelActor_Draw(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 d[3];
    SkaPose xf;
    Mtx mtx;
    Mtx *nodes = obj->nodeMtx;
    s32 hidden = FALSE;
    SkaAnim *anim = obj->skaAnim;
    s32 alpha = -1;
    ModelHeader *model;
    s32 count;
    s32 i;

    switch (ModelActor_Visibility(obj, &hidden, &alpha)) {
        case VIS_LATER:
            return;
        case VIS_CULL:
            if (obj->nodeMtx != NULL) {
                free(obj->nodeMtx);
                obj->nodeMtx = NULL;
            }
            return;
    }
    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->rotY);
    Mtx3i_RotateX(rotA, rotB, obj->rotX);
    Mtx3i_RotateZ(rotB, rotA, obj->rotZ);
    RotMat_Build((s16 *)&mtx, rotB, 1, obj->viewPos);

    model = rsc_get_data(gModelSlotRsc[obj->vid]);
    CheckRdramAddr((s32)model);
    if (obj->nodeMtx == NULL) {
        nodes = malloc(model->nodeCount * 2 * sizeof(Mtx));
        obj->nodeMtx = nodes;
    }
    xf.scale[0] = model->scale;
    xf.scale[1] = model->scale;
    xf.scale[2] = model->scale;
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
    if (obj->vid == MSLOT_UNK_121) {
        D_800BD300 = nodes[count * gDisplayListIndex + D_800BD368];
        D_800C8130 = nodes[count * gDisplayListIndex + D_800C8198];
    }
    if (gPlayer == obj && (obj->vid == MSLOT_HERCULES_1 || obj->vid == MSLOT_HERCULES_2)) {
        EXPORT_NODE(2, gHercWeaponMtxLocal);
        EXPORT_NODE(0, gHercSheathMtxLocal);
    } else if (obj->vid == MSLOT_MNEM) {
        EXPORT_NODE(1, gMnemPalmMtxLocal);
        EXPORT_NODE(2, gMnemHeadMtxLocal);
    } else if (obj->vid == MSLOT_BRAXIS) {
        EXPORT_NODE(1, gBraxisJawMtxLocal);
    }

    for (i = 0; i < model->nodeCount; i++) {
        guMtxCatL(&nodes[count * gDisplayListIndex + i], &mtx, &nodes[count * gDisplayListIndex + i]);
    }

    /* Node matrices exported after placing the model. */
    switch (obj->vid) {
        case MSLOT_HERCULES_1:
        case MSLOT_HERCULES_2:
            if (gPlayer == obj) {
                EXPORT_NODE(2, gHercWeaponMtx);
                EXPORT_NODE(1, gHercSheathMtx);
                EXPORT_NODE(0, gHercGrabRootMtx);
            }
            break;
        case MSLOT_IOLAUS_1:
        case MSLOT_IOLAUS_2:
            if (gPlayer == obj) {
                EXPORT_NODE(28, gIolausStaffMtx);
            }
            break;
        case MSLOT_GIGANTUS:
        case MSLOT_ASTERIUS:
        case MSLOT_GRYPHUS:
            EXPORT_NODE(0, gMinotaurAxeMtx);
            break;
        case MSLOT_UNK_14:
        case MSLOT_UNK_15:
        case MSLOT_UNK_16:
        case MSLOT_UNK_17:
        case MSLOT_UNK_18:
        case MSLOT_UNK_20:
        case MSLOT_SKELETON:
        case MSLOT_ARES:
        case MSLOT_UNK_29:
        case MSLOT_UNK_30:
        case MSLOT_UNK_31:
        case MSLOT_UNK_32:
            EXPORT_NODE(0, gActorSheathMtx);
            EXPORT_NODE(1, gActorWeaponMtx);
            break;
        case MSLOT_UNK_23:
        case MSLOT_UNK_24:
        case MSLOT_UNK_25:
        case MSLOT_MORRIGAN:
        case MSLOT_UNK_27:
        case MSLOT_UNK_28:
            EXPORT_NODE(8, gActorSheathMtx);
            EXPORT_NODE(9, gActorWeaponMtx);
            break;
        case MSLOT_MNEM:
            EXPORT_NODE(1, gMnemPalmMtx);
            break;
    }

    if (hidden || (obj->alpha == 0 || alpha == 0)) {
        return;
    }
    Obj_SetDrawState(obj);
    if (alpha != -1) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_CLD_SURF, G_RM_ZB_CLD_SURF2);
        SetPrimColor(0xFF, 0xFF, 0xFF, alpha);
        gDPSetCombineLERP(gDisplayListHead++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, SHADE, 0,
                          TEXEL0, 0, PRIMITIVE, 0);
    } else if (obj->alpha < 0xFF) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_CLD_SURF, G_RM_ZB_CLD_SURF2);
        SetPrimColor(0xFF, 0xFF, 0xFF, obj->alpha);
        gDPSetCombineLERP(gDisplayListHead++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, SHADE, 0,
                          TEXEL0, 0, PRIMITIVE, 0);
    } else if (obj->unk_28 != 0) {
        /* hit flash: blend towards the primitive color by unk_28, fading by flashStep per frame */
        if (obj->vars.actor.flashStep == -1) {
            SetPrimColor(0, 0xAA, 0xAA, obj->unk_28);
        } else {
            obj->unk_28 -= obj->vars.actor.flashStep;
            if (obj->unk_28 <= 0) {
                obj->unk_28 = 0;
            }
            if (obj->vid == MSLOT_ARES && obj->vars.warrior.phase.ares < 0) {
                SetPrimColor(0xFF, 0x30, 0x30, obj->unk_28);
            } else {
                SetPrimColor(0xFF, 0xFF, 0xFF, obj->unk_28);
            }
        }
        gDPSetCombineLERP(gDisplayListHead++, PRIMITIVE, TEXEL0, PRIMITIVE_ALPHA, TEXEL0, SHADE, 0, TEXEL0, 0,
                          PRIMITIVE, TEXEL0, PRIMITIVE_ALPHA, TEXEL0, SHADE, 0, TEXEL0, 0);
    }
    gSPSegment(gDisplayListHead++, 1, OS_K0_TO_PHYSICAL(&nodes[count * gDisplayListIndex]));
    gSPDisplayList(gDisplayListHead++, obj->dl);
    TexState_Set(-1);
}

/*
 * Draws an object with its model display list at its model matrix (scaled by 16), with
 * TEXEL0 * primitive alpha blending when it is translucent. An OBJ_TYPE_THROWABLE object with
 * ownDl == 0 instead draws the skinned model of its owner (ownerModel, or gBreakableActors[kind]) re-posed
 * around the model matrix gHercSheathMtxLocal.
 */
void Obj_DrawAttached(Object *obj) {
    Mtx scale;
    Mtx world;
    Mtx root;
    Mtx ident;
    SkaPose xf;
    f32 mf[4][4];
    f32 pos[3];
    Mtx *mtx;
    Object *owner;
    ModelHeader *model;
    Mtx *nodes;
    s32 count;
    s32 i;

    if (*obj->attachMtx == -1) {
        return;
    }
    Obj_SetDrawState(obj);
    if (obj->alpha < 0xFF) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(0xFF, 0xFF, 0xFF, obj->alpha);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, TEXEL0, TEXEL0, 0,
                          PRIMITIVE, 0);
    }
    mtx = &gRotMats[*obj->attachMtx][gDisplayListIndex];
    guScale(&scale, 16.0f, 16.0f, 16.0f);
    if (obj->type == OBJ_TYPE_THROWABLE && obj->vars.throwable.ownDl == 0) {
        gCarryMtx = *(gRotMats[gHercSheathMtxLocal] + gDisplayListIndex);
        owner = (s32)obj->vars.throwable.ownerModel != 0 ? obj->vars.throwable.ownerModel : gBreakableActors[obj->vars.throwable.kind];
        model = rsc_get_data(gModelSlotRsc[owner->vid]);
        nodes = owner->nodeMtx;
        count = model->nodeCount;
        if (nodes == NULL) {
            owner->nodeMtx = malloc(count * 2 * sizeof(Mtx));
            nodes = owner->nodeMtx;
        }
        xf.scale[0] = model->scale;
        xf.scale[1] = model->scale;
        xf.scale[2] = model->scale;
        xf.rot[0] = 0.0f;
        xf.rot[1] = 0.0f;
        xf.rot[2] = 0.0f;
        xf.trans[0] = 0.0f;
        xf.trans[1] = 0.0f;
        xf.trans[2] = 0.0f;
        if (owner->skaAnim != NULL) {
            Model_BuildNodeMatrices(model, owner->skaAnim->pose, -1, &xf, NULL, &nodes[count * gDisplayListIndex]);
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
        gSPDisplayList(gDisplayListHead++, owner->dl);
        TexState_Set(-1);
    } else {
        guMtxCatL(&scale, mtx, mtx);
        gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(mtx), G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
        gSPDisplayList(gDisplayListHead++, obj->dl);
        TexState_Set(-1);
    }
}

/*
 * Draws a skinned model actor: poses the model's nodes from its animation into the actor's node
 * matrices (allocated on first use, one set per frame buffer), places them at the actor's matrix
 * and calls its display list with the matrices as segment 1. Some models also copy two node
 * matrices into the model matrix table for held items (gActorSheathMtx, gActorWeaponMtx).
 */
void ModelActor_DrawAttached(Object *obj) {
    Mtx scale;
    SkaPose xf;
    Mtx *nodes = obj->nodeMtx;
    SkaAnim *anim = obj->skaAnim;
    ModelHeader *model;
    Mtx *mtx;
    s32 count;
    s32 i;

    if (*obj->attachMtx == -1) {
        return;
    }
    model = rsc_get_data(gModelSlotRsc[obj->vid]);
    CheckRdramAddr((s32)model);
    Obj_SetDrawState(obj);
    if (obj->nodeMtx == NULL) {
        nodes = malloc(model->nodeCount * 2 * sizeof(Mtx));
        obj->nodeMtx = nodes;
    }
    mtx = &gRotMats[*obj->attachMtx][gDisplayListIndex];
    guScale(&scale, 16.0f, 16.0f, 16.0f);
    guMtxCatL(&scale, mtx, mtx);
    count = model->nodeCount;
    xf.scale[0] = model->scale;
    xf.scale[1] = model->scale;
    xf.scale[2] = model->scale;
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
    switch (obj->vid) {
        case MSLOT_UNK_14:
        case MSLOT_UNK_15:
        case MSLOT_UNK_16:
        case MSLOT_UNK_17:
        case MSLOT_UNK_18:
        case MSLOT_UNK_20:
        case MSLOT_SKELETON:
        case MSLOT_ARES:
        case MSLOT_UNK_29:
        case MSLOT_UNK_30:
        case MSLOT_UNK_31:
        case MSLOT_UNK_32:
            EXPORT_NODE(0, gActorSheathMtx);
            EXPORT_NODE(1, gActorWeaponMtx);
            break;
        case MSLOT_UNK_23:
        case MSLOT_UNK_24:
        case MSLOT_UNK_25:
        case MSLOT_MORRIGAN:
        case MSLOT_UNK_27:
        case MSLOT_UNK_28:
            EXPORT_NODE(8, gActorSheathMtx);
            EXPORT_NODE(9, gActorWeaponMtx);
            break;
    }
    gSPSegment(gDisplayListHead++, 1, OS_K0_TO_PHYSICAL(&nodes[count * gDisplayListIndex]));
    gSPDisplayList(gDisplayListHead++, obj->dl);
    TexState_Set(-1);
}

void Model_SetRgba16Repeat(s32 arg0) {
    gModelRgba16Repeat = arg0;
}

/* Destroy callback of a model actor: frees its buffer and animation state, then the object. */
void ModelActor_Destroy(Object *obj) {
    free(obj->nodeMtx);
    ska_anim_free(obj->skaAnim);
    free(obj->skaAnim);
    Obj_Free(obj);
}

/* Creates a model actor drawing model slot `model` at (x, y, z). */
Object *ModelActor_Create(s32 model, s32 x, s32 y, s32 z) {
    Object *obj;

    rsc_get_data(gModelSlotRsc[model]);
    obj = Obj_Create(OBJ_TYPE_UNK_1, x, y, z);
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->anim = -1;
    obj->destroy = ModelActor_Destroy;
    obj->vid = model;
    obj->nodeMtx = NULL;
    obj->draw = ModelActor_Draw;
    obj->dl = ModelSlot_GetDL(model);
    obj->skaAnim = SkaAnim_Create(rsc_get_data(gModelSlotRsc[obj->vid]));
    obj->alpha = 0xFF;
    Obj_SavePos(obj);
    return obj;
}

/* Advances the animation by the frame time at the object's speed; returns 1 when it wrapped
 * (or there is no animation). */
s32 ModelActor_AnimLoop(Object *obj) {
    SkaAnim *anim = obj->skaAnim;
    f32 step = obj->animSpeed;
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
    obj->animTime = frame;
    return frame < prev;
}

/* Advances the animation like ModelActor_AnimLoop but stops on the last frame; returns 1 there. */
s32 ModelActor_AnimOnce(Object *obj) {
    SkaAnim *anim = obj->skaAnim;
    f32 step = obj->animSpeed;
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
        obj->animTime = anim->time;
        return 1;
    } else {
        ska_anim_set_time(anim, frame);
        obj->animTime = anim->time;
        return 0;
    }
}

/* Sets the animation to fraction `t` of its length (clamped to the last frame); returns 1 at
 * the end. */
s32 ModelActor_AnimSetFraction(Object *obj, f32 t) {
    SkaAnim *anim = obj->skaAnim;
    s32 last;
    f32 frame;

    if (anim == NULL) {
        return 1;
    }
    last = anim->data->keyCount - 1;
    frame = last;
    frame *= t;
    if (frame > last) {
        ska_anim_set_time(anim, last);
        obj->animTime = anim->time;
        return 1;
    } else {
        ska_anim_set_time(anim, frame);
        obj->animTime = anim->time;
        return 0;
    }
}

/* Sets the animation to the position of `value` in [lo, hi] (clamped). */
s32 ModelActor_AnimSetRange(Object *obj, s32 value, s32 lo, s32 hi) {
    SkaAnim *anim = obj->skaAnim;
    s32 range = hi - lo;
    s32 last;
    f32 t;
    f32 frame;

    value = (value < lo) ? lo : (value > hi) ? hi : value;
    t = (f32)(value - lo) / (f32)range;
    if (anim == NULL) {
        return 0;
    }
    last = anim->data->keyCount - 1;
    frame = last;
    frame *= t;
    if (frame > last) {
        frame = last;
    } else if (frame <= 0.0f) {
        frame = 0.0f;
    }
    ska_anim_set_time(anim, frame);
    obj->animTime = anim->time;
    return 0;
}

/* Starts animation `anim` (ska slot) at `speed` unless it is already playing; the actor's own
 * animation (`animBase + 0xC0`) plays at double speed, and model 9 blends over 8 frames. */
void ModelActor_SetAnim(Object *obj, s32 anim, s32 speed) {
    SkaAnim *state;
    void *ska;

    ska = Resource_GetSka(anim);
    state = obj->skaAnim;

    if (state == NULL) {
        return;
    }
    if (anim == obj->vars.actor.animBase + 192) {
        obj->animSpeed = speed * 2;
    } else {
        obj->animSpeed = speed;
    }
    if (anim != obj->anim) {
        if (obj->vid == MSLOT_BRAXIS) {
            ska_anim_blend(state, 8.0f);
        } else {
            ska_anim_blend(state, 0.0f);
        }
        ska_load(state, ska);
        obj->lastAnim = anim;
        obj->anim = anim;
        obj->animTime = state->time;
    }
}

/* Starts animation `anim` from the start without blending, unless it is already playing. */
void ModelActor_StartAnim(Object *obj, s32 anim, s32 speed) {
    void *ska = Resource_GetSka(anim);
    SkaAnim *state = obj->skaAnim;

    if (state == NULL) {
        return;
    }
    obj->animSpeed = speed;
    if (anim != obj->anim) {
        ska_anim_blend(state, 0.0f);
        ska_load(state, ska);
        obj->lastAnim = anim;
        obj->animTime = 0.0f;
        obj->anim = anim;
    }
}

/* Restarts animation `anim` from frame 0, even if it is already playing. */
void ModelActor_RestartAnim(Object *obj, s32 anim, s32 speed) {
    void *ska = Resource_GetSka(anim);
    SkaAnim *state = obj->skaAnim;

    if (state == NULL) {
        return;
    }
    obj->animSpeed = speed;
    ska_anim_blend(state, 0.0f);
    ska_load(state, ska);
    ska_anim_set_time(state, 0.0f);
    obj->lastAnim = anim;
    obj->animTime = 0.0f;
    obj->anim = anim;
}

/* Restarts the current animation from frame 0. */
void ModelActor_RewindAnim(Object *obj) {
    void *ska = Resource_GetSka(obj->anim);
    SkaAnim *state = obj->skaAnim;

    if (state == NULL) {
        return;
    }
    ska_anim_blend(state, 0.0f);
    ska_load(state, ska);
    ska_anim_set_time(state, 0.0f);
    obj->animTime = 0.0f;
}

/* Switches to animation `anim` keeping the current animation time (speed as ModelActor_SetAnim). */
void ModelActor_SwitchAnim(Object *obj, s32 anim, s32 speed) {
    void *ska = Resource_GetSka(anim);
    SkaAnim *state = obj->skaAnim;
    f32 frame;

    if (state == NULL) {
        return;
    }
    if (anim == obj->vars.actor.animBase + 192) {
        obj->animSpeed = speed * 2;
    } else {
        obj->animSpeed = speed;
    }
    if (anim != obj->anim) {
        obj->anim = anim;
        frame = state->time;
        ska_anim_blend(state, 0.0f);
        obj->lastAnim = anim;
        ska_load(state, ska);
        ska_anim_set_time(state, frame);
        obj->animTime = state->time;
    }
}

/* Switches to animation `anim` at the current time plus `offset` frames, blending over `blend`. */
void ModelActor_SwitchAnimBlend(Object *obj, s32 anim, s32 speed, s32 offset, f32 blend) {
    void *ska = Resource_GetSka(anim);
    SkaAnim *state = obj->skaAnim;
    f32 frame;

    if (state == NULL) {
        return;
    }
    obj->animSpeed = speed;
    if (anim != obj->anim) {
        obj->anim = anim;
        frame = state->time + offset;
        ska_anim_blend(state, blend);
        obj->lastAnim = anim;
        ska_load(state, ska);
        ska_anim_set_time(state, frame);
        obj->animTime = state->time;
    }
}

/* Starts animation `anim` at time `frame`, blending over `blend`. */
void ModelActor_SetAnimAt(Object *obj, s32 anim, s32 speed, f32 frame, f32 blend) {
    void *ska = Resource_GetSka(anim);
    SkaAnim *state = obj->skaAnim;

    if (state == NULL) {
        return;
    }
    obj->animSpeed = speed;
    if (anim != obj->anim) {
        obj->anim = anim;
        ska_anim_blend(state, blend);
        obj->lastAnim = anim;
        ska_load(state, ska);
        ska_anim_set_time(state, frame);
        obj->animTime = state->time;
    }
}

/*
 * Converts the RSP model `rsp` of model slot `slot` into an F3DEX2 display list written at
 * `dlStart`: relocates the header offsets, records the bounding box, vertices and triangle
 * count of the slot, resolves the textures and translates the command stream. Model slots
 * MSLOT_FIRE_SPELL to 113 skip the texture loads, MSLOT_FRONTEND_LOGO skips the texture
 * coordinate edits. Returns the end of the display list.
 */
u8 *Model_Convert(s32 slot, ModelHeader *rsp, u8 *dlStart) {
    Gfx *dl = (Gfx *)dlStart;
    ModelHeader *model = rsp;
    s32 debug = 0;
    u32 base = (u32)model;
    s32 min[3];
    s32 max[3];
    s32 i;
    s32 j;
    Vtx *verts;
    ModelNode *node;
    ModelTexture *textures;
    u8 *cmd;
    u8 *args;
    u8 *stCmd;
    u8 *triCmd;
    s32 vtxBase;
    s32 vtxIndex = 0;
    Vtx *vtx;
    u32 mtx;
    u32 w;
    s32 b0, b1, b2, b3; /* the bytes of w, most significant first */
    s32 a, b, c, d, e, f;
    s32 arg; /* the command's operand byte */
    s32 cms, cmt;
    s32 flags;
    s32 masks, maskt;
    u8 *tlut;
    s32 width, height;
    u8 *data;
    s32 ref; /* texture data offset, or bank index when the offset is 0 */
    s32 palCount;
    u8 *texels;

    gModelTriCount = 0;
    if (model->version != MODEL_VERSION) {
        fatal_error("wrong rsp vers. Need:%d Is:%d\n", MODEL_VERSION, model->version);
    }
    model->textures = (ModelTexture *)((u8 *)model->textures + (u32)model);
    model->commands += (u32)model;
    model->vertices = (Vtx *)((u8 *)model->vertices + (u32)model);
    model->nodes = (ModelNode *)((u8 *)model->nodes + (u32)model);

    min[2] = min[1] = min[0] = 0x7FFFFFFF;
    max[2] = max[1] = max[0] = -0x7FFFFFFF;
    verts = model->vertices;
    gModelSlotVtx[slot] = verts;
    for (j = 0; j < model->vtxCount; j++) {
        if (verts[j].v.ob[0] < min[0]) min[0] = verts[j].v.ob[0];
        if (verts[j].v.ob[1] < min[1]) min[1] = verts[j].v.ob[1];
        if (verts[j].v.ob[2] < min[2]) min[2] = verts[j].v.ob[2];
        if (verts[j].v.ob[0] > max[0]) max[0] = verts[j].v.ob[0];
        if (verts[j].v.ob[1] > max[1]) max[1] = verts[j].v.ob[1];
        if (verts[j].v.ob[2] > max[2]) max[2] = verts[j].v.ob[2];
    }
    gModelSlotBoundsMin[slot][0] = min[0];
    gModelSlotBoundsMin[slot][1] = min[1];
    gModelSlotBoundsMin[slot][2] = min[2];
    gModelSlotBoundsMax[slot][0] = max[0];
    gModelSlotBoundsMax[slot][1] = max[1];
    gModelSlotBoundsMax[slot][2] = max[2];

    node = model->nodes;
    for (i = 0; i < model->nodeCount; i++) {
        node[i].children = (s16 *)((u8 *)node[i].children + base);
        node[i].name += base;
    }

    textures = model->textures;
    for (i = 0; i < model->texCount; i++) {
        ref = (s32)textures[i].data;
        textures[i].name += base;
        if (ref == 0) {
            ref = textures[i].bankIndex;
            if (ref == -1) {
                fatal_error("-1 tbk index");
            }
            textures[i].data = TexBank_Get(ref);
        } else {
            textures[i].data = (u8 *)ref + base;
        }
    }

    vtxIndex = 0;
    vtxBase = 0;
    cmd = model->commands;
    vtx = model->vertices;
    gDPSetAlphaCompare(dl++, G_AC_THRESHOLD);
    gDPSetBlendColor(dl++, 0, 0, 0, 0);
    dl = func_80042004(dl, -1);
    gDPPipeSync(dl++);

    while (TRUE) {
        switch (cmd[0]) {
            case 0: /* load matrix cmd[1..2] from segment 1 */
                if (debug) {
                    DebugPrintf("MTXLOAD\n");
                }
                mtx = 0x01000000 + ((cmd[1] + (cmd[2] << 8)) << 6);
                gSPMatrix(dl++, mtx, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
                cmd += 3;
                break;

            case 1: /* load cmd[1] vertices */
                args = cmd;
                cmd += 2;
                arg = args[1] & 0x3F;
                gSPVertex(dl++, &vtx[vtxIndex], arg, vtxBase);
                for (i = 0; i < arg; i++) {
                    vtx[vtxIndex + i].v.cn[3] = 0x80;
                }
                vtxIndex += args[1] & 0x3F;
                vtxBase += args[1] & 0x3F;
                break;

            case 2: /* vertex color */
                arg = cmd[1];
                b0 = cmd[2];
                b1 = cmd[3];
                b2 = cmd[4];
                b3 = cmd[5];
                w = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
                gSPModifyVertex(dl++, arg, G_MWO_POINT_RGBA, w);
                cmd += 6;
                break;

            case 3: /* vertex texture coordinates */
                if (slot != MSLOT_FRONTEND_LOGO) {
                    stCmd = cmd;
                    cmd += 6;
                    arg = stCmd[1];
                    b0 = stCmd[2];
                    b1 = stCmd[3];
                    b2 = stCmd[4];
                    b3 = stCmd[5];
                    w = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
                    gSPModifyVertex(dl++, arg, G_MWO_POINT_ST, w);
                } else {
                    cmd += 6;
                }
                break;

            case 4: /* one triangle, three 5-bit indices */
                vtxBase = 0;
                a = b = c = cmd[2] + (cmd[1] << 8);
                b = (u32)b >> 5;
                c >>= 10;
                a &= 0x1F;
                b &= 0x1F;
                c &= 0x1F;
                gSP1Triangle(dl++, a, b, c, a);
                gModelTriCount += 1;
                cmd += 3;
                break;

            case 5: /* two triangles */
                triCmd = cmd;
                cmd += 5;
                vtxBase = 0;
                a = b = c = triCmd[2] + (triCmd[1] << 8);
                b = (u32)b >> 5;
                c >>= 10;
                a &= 0x1F;
                b &= 0x1F;
                c &= 0x1F;
                d = e = f = triCmd[4] + (triCmd[3] << 8);
                e = (u32)e >> 5;
                f >>= 10;
                d &= 0x1F;
                e &= 0x1F;
                f &= 0x1F;
                gSP2Triangles(dl++, a, b, c, a, d, e, f, d);
                gModelTriCount += 2;
                break;

            case 6: /* load texture cmd[2] with clamp/mirror flags cmd[4] */
                arg = cmd[2];
                texels = textures[arg].data;
                flags = cmd[4];
                cms = flags & 3;
                cmt = (flags >> 2) & 3;
                gDPPipeSync(dl++);
                data = textures[arg].data;
                texels += 8;
                palCount = data[4] + 1;
                width = 1 << data[2];
                masks = data[2];
                height = 1 << data[3];
                maskt = data[3];
                if (!(slot < MSLOT_ICE_BLOCK ? slot >= MSLOT_FIRE_SPELL : FALSE)) {
                    switch (data[0]) {
                        case 1: /* CI4, 16-color TLUT */
                            tlut = texels;
                            palCount += 3; /* TLUT rounded up to 4 colors */
                            palCount &= 0xFFFC;
                            texels += palCount * 2;
                            gDPLoadTextureBlock(dl++, texels, G_IM_FMT_CI, G_IM_SIZ_4b, width, height,
                                                0, cms, cmt, masks, maskt, G_TX_NOLOD, G_TX_NOLOD);
                            gDPLoadTLUT_pal16(dl++, 0, tlut);
                            gDPSetTextureLUT(dl++, G_TT_RGBA16);
                            break;
                        case 3: /* CI8, 256-color TLUT */
                            tlut = texels;
                            palCount += 3;
                            palCount &= 0xFFFC;
                            texels += palCount * 2;
                            gDPLoadTextureBlock(dl++, texels, G_IM_FMT_CI, G_IM_SIZ_8b, width, height,
                                                0, cms, cmt, masks, maskt, G_TX_NOLOD, G_TX_NOLOD);
                            gDPLoadTLUT_pal256(dl++, tlut);
                            gDPSetTextureLUT(dl++, G_TT_RGBA16);
                            break;
                        case 4:
                            gDPLoadTextureBlock(dl++, texels, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, height,
                                                0, cms, cmt, masks, maskt, G_TX_NOLOD, G_TX_NOLOD);
                            gDPSetTextureLUT(dl++, G_TT_NONE);
                            break;
                        case 5:
                            gDPLoadTextureBlock(dl++, texels, G_IM_FMT_RGBA, G_IM_SIZ_32b, width, height,
                                                0, cms, cmt, masks, maskt, G_TX_NOLOD, G_TX_NOLOD);
                            gDPSetTextureLUT(dl++, G_TT_NONE);
                            break;
                        case 2:
                        case 6:
                        case 7:
                            break;
                    }
                }
                dl = func_80042004(dl, textures[arg].data[1] & 2);
                cmd += 8;
                break;

            case 0xFF:
                gDPPipeSync(dl++);
                gSPEndDisplayList(dl++);
                gModelSlotTriCount[slot] = gModelTriCount;
                return (u8 *)dl;

            default:
                fatal_error("BAD RSP COMMAND2");
                break;
        }
    }
}

/*
 * Model conversion for model mode 2 (ModelSlot_LoadWithGeom): as Model_Convert, without the alpha compare
 * and blend color prelude, the per-slot exceptions and the texture tile sizes; RGBA16 textures
 * load gModelRgba16Repeat + 1 times their height and RGBA32 textures are 32x32, both with 32x32 wrap
 * masks. Debug prints (disabled) describe each command.
 */
u8 *Model_ConvertMode2(s32 slot, ModelHeader *rsp, u8 *dlStart) {
    Gfx *dl = (Gfx *)dlStart;
    ModelHeader *model = rsp;
    s32 debug = 0;
    u32 base = (u32)model;
    s32 min[3];
    s32 max[3];
    s32 i;
    s32 j;
    s32 k;
    Vtx *verts;
    ModelNode *node;
    ModelTexture *textures;
    u8 *cmd;
    u8 *args;
    u8 *stCmd;
    u8 *triCmd;
    s32 vtxBase;
    s32 vtxIndex = 0;
    s32 s, t; /* printed by the MDUV debug print, never set */
    Vtx *vtx;
    u32 mtx;
    u32 w;
    s32 b0, b1, b2, b3;
    s32 a, b, c, d, e, f;
    s32 arg; /* the command's operand byte */
    s32 cms, cmt;
    s32 flags;
    s32 masks, maskt;
    s32 width, height;
    s32 palCount;
    u8 *data;
    u8 *texels;
    u8 *tlut;
    s32 ref; /* texture data offset, or bank index when the offset is 0 */

    gModelTriCount = 0;
    if (model->version != MODEL_VERSION) {
        fatal_error("wrong rsp vers. Need:%d Is:%d\n", MODEL_VERSION, model->version);
    }
    model->textures = (ModelTexture *)((u8 *)model->textures + (u32)model);
    model->commands += (u32)model;
    model->vertices = (Vtx *)((u8 *)model->vertices + (u32)model);
    model->nodes = (ModelNode *)((u8 *)model->nodes + (u32)model);
    if (debug) {
        DebugPrintf("version=%x\n", model->version);
        DebugPrintf("flags=%d\n", model->flags);
        DebugPrintf("#vtxs=%d\n", model->vtxCount);
        DebugPrintf("#dls=%d\n", model->dlCount);
        DebugPrintf("#textures=%d\n", model->texCount);
        DebugPrintf("#nodes=%d\n", model->nodeCount);
    }

    min[2] = min[1] = min[0] = 0x7FFFFFFF;
    max[2] = max[1] = max[0] = -0x7FFFFFFF;
    verts = model->vertices;
    gModelSlotVtx[slot] = verts;
    for (j = 0; j < model->vtxCount; j++) {
        if (verts[j].v.ob[0] < min[0]) min[0] = verts[j].v.ob[0];
        if (verts[j].v.ob[1] < min[1]) min[1] = verts[j].v.ob[1];
        if (verts[j].v.ob[2] < min[2]) min[2] = verts[j].v.ob[2];
        if (verts[j].v.ob[0] > max[0]) max[0] = verts[j].v.ob[0];
        if (verts[j].v.ob[1] > max[1]) max[1] = verts[j].v.ob[1];
        if (verts[j].v.ob[2] > max[2]) max[2] = verts[j].v.ob[2];
    }
    gModelSlotBoundsMin[slot][0] = min[0];
    gModelSlotBoundsMin[slot][1] = min[1];
    gModelSlotBoundsMin[slot][2] = min[2];
    gModelSlotBoundsMax[slot][0] = max[0];
    gModelSlotBoundsMax[slot][1] = max[1];
    gModelSlotBoundsMax[slot][2] = max[2];

    node = model->nodes;
    for (i = 0; i < model->nodeCount; i++) {
        node[i].children = (s16 *)((u8 *)node[i].children + base);
        node[i].name += base;
        for (k = 0; k < node[i].childCount; k++) {
        }
    }

    textures = model->textures;
    for (i = 0; i < model->texCount; i++) {
        ref = (s32)textures[i].data;
        textures[i].name += base;
        if (ref == 0) {
            ref = textures[i].bankIndex;
            if (ref == -1) {
                fatal_error("-1 tbk index");
            }
            textures[i].data = TexBank_Get(ref);
        } else {
            textures[i].data = (u8 *)ref + base;
        }
    }

    vtxIndex = 0;
    vtxBase = 0;
    cmd = model->commands;
    vtx = model->vertices;
    gDPPipeSync(dl++);

    while (TRUE) {
        switch (cmd[0]) {
            case 0: /* load matrix cmd[1..2] from segment 1 */
                if (debug) {
                    DebugPrintf("MTXLOAD\n");
                }
                mtx = 0x01000000 + ((cmd[1] + (cmd[2] << 8)) << 6);
                gSPMatrix(dl++, mtx, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
                cmd += 3;
                break;

            case 1: /* load cmd[1] vertices */
                args = cmd;
                cmd += 2;
                arg = args[1];
                if (debug) {
                    DebugPrintf("VTXLOAD num=%d from=%d\n", arg, vtxIndex);
                }
                gSPVertex(dl++, &vtx[vtxIndex], arg, vtxBase);
                for (i = 0; i < arg; i++) {
                    vtx[vtxIndex + i].v.cn[3] = 0x80;
                }
                vtxIndex += args[1];
                vtxBase += args[1];
                break;

            case 2: /* vertex color */
                arg = cmd[1];
                b0 = cmd[2];
                b1 = cmd[3];
                b2 = cmd[4];
                b3 = cmd[5];
                w = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
                gSPModifyVertex(dl++, arg, G_MWO_POINT_RGBA, w);
                cmd += 6;
                break;

            case 3: /* vertex texture coordinates */
                stCmd = cmd;
                cmd += 6;
                arg = stCmd[1];
                if (debug) {
                    DebugPrintf("MDUV index=%d val=%d,%d\n", arg, s, t);
                }
                b0 = stCmd[2];
                b1 = stCmd[3];
                b2 = stCmd[4];
                b3 = stCmd[5];
                w = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
                gSPModifyVertex(dl++, arg, G_MWO_POINT_ST, w);
                break;

            case 4: /* one triangle, three 5-bit indices */
                a = b = c = cmd[2] + (cmd[1] << 8);
                b = (u32)b >> 5;
                c >>= 10;
                a &= 0x1F;
                b &= 0x1F;
                c &= 0x1F;
                if (debug) {
                    DebugPrintf("TRI %d,%d,%d\n", a, b, c);
                }
                vtxBase = 0;
                gSP1Triangle(dl++, a, b, c, a);
                gModelTriCount += 1;
                cmd += 3;
                break;

            case 5: /* two triangles */
                triCmd = cmd;
                cmd += 5;
                vtxBase = 0;
                a = b = c = triCmd[2] + (triCmd[1] << 8);
                b = (u32)b >> 5;
                c >>= 10;
                a &= 0x1F;
                b &= 0x1F;
                c &= 0x1F;
                d = e = f = triCmd[4] + (triCmd[3] << 8);
                e = (u32)e >> 5;
                f >>= 10;
                d &= 0x1F;
                e &= 0x1F;
                f &= 0x1F;
                gSP2Triangles(dl++, a, b, c, a, d, e, f, d);
                gModelTriCount += 2;
                break;

            case 6: /* load texture cmd[2] with clamp/mirror flags cmd[4] */
                arg = cmd[2];
                texels = textures[arg].data;
                flags = cmd[4];
                cms = flags & 3;
                cmt = (flags >> 2) & 3;
                texels += 8;
                cmd += 8;
                if (debug) {
                    DebugPrintf("TLOD %d %d 0x%x\n", arg, (u32)texels & 0xF, texels);
                }
                gDPPipeSync(dl++);
                switch (textures[arg].data[0]) {
                    case 1: /* CI4, 16-color TLUT before the texels */
                        tlut = texels;
                        data = textures[arg].data;
                        palCount = data[4] + 1;
                        width = 1 << data[2];
                        masks = data[2];
                        height = 1 << data[3];
                        maskt = data[3];
                        palCount += 3;
                        palCount &= 0xFFFC;
                        texels += palCount * 2;
                        gDPSetTextureImage(dl++, G_IM_FMT_CI, G_IM_SIZ_16b, 1, texels);
                        gDPSetTile(dl++, G_IM_FMT_CI, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, cmt, maskt,
                                   G_TX_NOLOD, cms, masks, G_TX_NOLOD);
                        gDPLoadSync(dl++);
                        gDPLoadBlock(dl++, G_TX_LOADTILE, 0, 0, ((width * height + 3) >> 2) - 1,
                                     CALC_DXT(width, G_IM_SIZ_4b_BYTES));
                        gDPPipeSync(dl++);
                        gDPSetTile(dl++, G_IM_FMT_CI, G_IM_SIZ_4b, 0, 0, G_TX_RENDERTILE, 0, cmt, maskt,
                                   G_TX_NOLOD, cms, masks, G_TX_NOLOD);
                        gDPLoadTLUT_pal16(dl++, 0, tlut);
                        gDPSetTextureLUT(dl++, G_TT_RGBA16);
                        break;
                    case 3: /* CI8, 256-color TLUT before the texels */
                        tlut = texels;
                        data = textures[arg].data;
                        palCount = data[4] + 1;
                        width = 1 << data[2];
                        masks = data[2];
                        height = 1 << data[3];
                        maskt = data[3];
                        palCount += 3;
                        palCount &= 0xFFFC;
                        texels += palCount * 2;
                        gDPSetTextureImage(dl++, G_IM_FMT_CI, G_IM_SIZ_16b, 1, texels);
                        gDPSetTile(dl++, G_IM_FMT_CI, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, cmt, maskt,
                                   G_TX_NOLOD, cms, masks, G_TX_NOLOD);
                        gDPLoadSync(dl++);
                        gDPLoadBlock(dl++, G_TX_LOADTILE, 0, 0, ((width * height + 1) >> 1) - 1,
                                     CALC_DXT(width, G_IM_SIZ_8b_BYTES));
                        gDPPipeSync(dl++);
                        gDPSetTile(dl++, G_IM_FMT_CI, G_IM_SIZ_8b, (width + 7) >> 3, 0, G_TX_RENDERTILE, 0,
                                   cmt, maskt, G_TX_NOLOD, cms, masks, G_TX_NOLOD);
                        gDPLoadTLUT_pal256(dl++, tlut);
                        gDPSetTextureLUT(dl++, G_TT_RGBA16);
                        break;
                    case 4: /* RGBA16, gModelRgba16Repeat + 1 images stacked */
                        width = 1 << textures[arg].data[2];
                        height = 1 << textures[arg].data[3];
                        gDPSetTextureImage(dl++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, texels);
                        gDPSetTile(dl++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, 0, 5,
                                   G_TX_NOLOD, 0, 5, G_TX_NOLOD);
                        gDPLoadSync(dl++);
                        gDPLoadBlock(dl++, G_TX_LOADTILE, 0, 0, width * (height * (gModelRgba16Repeat + 1)) - 1,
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
                gModelSlotTriCount[slot] = gModelTriCount;
                return (u8 *)dl;

            default:
                fatal_error("BAD RSP COMMAND3");
                break;
        }
    }
}

/* Returns `dl` unchanged (an empty display-list hook of the model converter). */
Gfx *func_80042004(Gfx *dl, s32 flags) {
    return dl;
}

/* Puts the object's camera-space position in `pos`; returns 1 when any coordinate is beyond
 * `range`. */
s32 Obj_OutsideCameraBox(Object *obj, f32 range) {
    f32 d[3];

    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    if (fabsf(obj->viewPos[0]) > range) {
        return 1;
    }
    if (fabsf(obj->viewPos[1]) > range) {
        return 1;
    }
    if (fabsf(obj->viewPos[2]) > range) {
        return 1;
    }
    return 0;
}
