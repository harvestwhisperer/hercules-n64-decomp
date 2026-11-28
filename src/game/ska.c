#include "common.h"
#include "src/game/heap.h"
#include "src/game/geometry.h"
#include "src/game/main.h"
#include "src/game/resource.h"
#include "src/game/ska.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "types/unknown.h"

/* SKA skeletal animation player (Unk_80042120): decodes the key stream of a `ska` resource
 * (docs/resources.md) into node poses for a model, interpolates between keys and blends from
 * the previous animation; builds the node matrices; draws the drop shadow. */

extern f32 sSkaDefaultScaleRange[2];
extern f32 sIdentity3[3][3];
extern s32 sShadowFrame;
extern s32 sShadowVtxCount;
extern Vtx sShadowVtx[2][30];
extern Unk_800F6F00 *D_800F6F00[]; /* collision triangles, by model slot */
extern Vtx *D_800F95B0[];          /* vertices, by model slot */

/* Node `i` of a model, and of the animated model. */
#define MODEL_NODE(model, i) (((Unk_800449F8 *)(model)->nodes)[i])
#define SKA_NODE(anim, i) MODEL_NODE((anim)->model, i)

/* Reports a SKA error (forwards to fatal_error). */
void ska_error(char *fmt, ...) {
    fatal_error(fmt);
}

/* Sets up `anim` for `model`: allocates the per-node arrays and puts every node in its bind
 * pose. */
void ska_anim_init(Unk_80042120 *anim, Unk_8001B5A4 *model) {
    u8 *buf;
    s32 i;

    anim->data = NULL;
    anim->scaleRange = NULL;
    anim->model = model;
    anim->transScale = 1.0 / model->unk_24;
    anim->nodeCount = model->nodeCount;
    anim->time = 0.0f;
    anim->blend = 0.0f;
    anim->blendStep = 0.0f;
    anim->bits = NULL;
    anim->bitPos = 0;
    anim->bitsStart = NULL;
    anim->bitPosStart = 0;
    anim->key = 0;
    anim->keyStep = 1;
    anim->rotShift = 9;
    anim->keyIndex[0] = anim->keyIndex[1] = -1;
    buf = malloc(anim->nodeCount * sizeof(Unk_8004263C) + anim->nodeCount * sizeof(Unk_8004263C) +
                 anim->nodeCount * sizeof(Unk_80042F40) + anim->nodeCount * sizeof(Unk_80042D90) +
                 anim->nodeCount * sizeof(Unk_80042D90) + anim->nodeCount * sizeof(Unk_8004263C) +
                 anim->nodeCount * sizeof(Unk_8004263C));
    anim->pose = (Unk_8004263C *)buf;
    buf += anim->nodeCount * sizeof(Unk_8004263C);
    anim->blendFrom = (Unk_8004263C *)buf;
    buf += anim->nodeCount * sizeof(Unk_8004263C);
    anim->chans = (Unk_80042F40 *)buf;
    buf += anim->nodeCount * sizeof(Unk_80042F40);
    anim->value = (Unk_80042D90 *)buf;
    buf += anim->nodeCount * sizeof(Unk_80042D90);
    anim->delta = (Unk_80042D90 *)buf;
    buf += anim->nodeCount * sizeof(Unk_80042D90);
    anim->keyPose[0] = (Unk_8004263C *)buf;
    buf += anim->nodeCount * sizeof(Unk_8004263C);
    anim->keyPose[1] = (Unk_8004263C *)buf;
    for (i = 0; i < anim->nodeCount; i++) {
        anim->pose[i].scale[0] = anim->pose[i].scale[1] = anim->pose[i].scale[2] = 1.0f;
        anim->pose[i].rot[0] = SKA_NODE(anim, i).rot[0];
        anim->pose[i].rot[1] = SKA_NODE(anim, i).rot[1];
        anim->pose[i].rot[2] = SKA_NODE(anim, i).rot[2];
        anim->pose[i].trans[0] = SKA_NODE(anim, i).trans[0];
        anim->pose[i].trans[1] = SKA_NODE(anim, i).trans[1];
        anim->pose[i].trans[2] = SKA_NODE(anim, i).trans[2];
    }
}

/* Frees the per-node arrays of `anim`. */
void ska_anim_free(Unk_80042120 *anim) {
    if (anim->pose != NULL) {
        free(anim->pose);
        anim->pose = NULL;
    }
}

/* Starts blending from the current pose over `frames` frames (0: no blend). */
void ska_anim_blend(Unk_80042120 *anim, f32 frames) {
    if (frames == 0.0) {
        anim->blend = 0.0f;
        anim->blendStep = 0.0f;
        return;
    }
    memcpy((char *)anim->blendFrom, (char *)anim->pose, anim->nodeCount * sizeof(Unk_8004263C));
    anim->blend = frames;
    anim->blendStep = 1.0 / frames;
}

/* Starts animation `data` (a `ska` resource for this model) on `anim`: checks the version and
 * node count, reads the header and each node's channel code, rewinds to the first key and
 * sets the pose for frame 0. */
void ska_load(Unk_80042120 *anim, Unk_80042438 *data) {
    s32 i;
    u32 code;
    s32 rotBits;

    if (data->version != 0x100) {
        ska_error("SKA is version %d.%02d - expecting version %d.%02d", data->version >> 8,
                  data->version & 0xFF, 1, 0);
    }
    if (data->nodeCount != anim->nodeCount) {
        ska_error("SKA has %d nodes - parser has %d nodes", data->nodeCount, anim->nodeCount);
    }
    anim->data = data;
    if (data->flags & 1) {
        anim->scaleRange = data->scaleRange;
        anim->bits = (u8 *)data + 0x10;
    } else {
        anim->scaleRange = sSkaDefaultScaleRange;
        anim->bits = (u8 *)data + 8;
    }
    anim->keyStep = (data->shifts & 0xF) + 1;
    anim->rotShift = (data->shifts >> 4) + 1;
    anim->time = 0.0f;
    anim->bitPos = 0;
    memset((char *)anim->chans, 0, anim->nodeCount * sizeof(Unk_80042F40));
    for (i = 0; i < anim->nodeCount; i++) {
        if (anim->bitPos < 3) {
            code = (anim->bits[0] >> anim->bitPos) & 0x3F;
        } else {
            code = ((anim->bits[0] >> anim->bitPos) | (anim->bits[1] << (8 - anim->bitPos))) & 0x3F;
        }
        anim->bitPos += 6;
        if (anim->bitPos >= 8) {
            anim->bitPos -= 8;
            anim->bits++;
        }
        anim->chans[i].hasScale = code >> 5;
        anim->chans[i].hasTrans = (code >> 4) & 1;
        rotBits = code & 0xF;
        anim->chans[i].rotBits = rotBits;
        if (rotBits == 0xF) {
            anim->chans[i].rotBits = 17;
        }
    }
    anim->keyIndex[1] = anim->keyIndex[0] = -1;
    anim->bitsStart = anim->bits;
    anim->bitPosStart = anim->bitPos;
    ska_rewind(anim);
    ska_anim_set_time(anim, 0.0f);
}

/* Sets the pose for frame `time` (wrapping around the animation, negative times count back
 * from the end): decodes the two keys around it, keeping the last two decoded keys in
 * keyPose[], interpolates between them, then blends from blendFrom while `blend` frames are
 * left. Without an animation the pose is the model's bind pose. */
void ska_anim_set_time(Unk_80042120 *anim, f32 time) {
    Unk_8004263C *a;
    Unk_8004263C *b;
    s32 i;
    s32 key;
    s32 next;
    f32 t;
    f32 frac;
    f32 inv;

    if (anim->data == NULL) {
        for (i = 0; i < anim->nodeCount; i++) {
            anim->pose[i].scale[0] = anim->pose[i].scale[1] = anim->pose[i].scale[2] = 1.0f;
            anim->pose[i].rot[0] = SKA_NODE(anim, i).rot[0];
            anim->pose[i].rot[1] = SKA_NODE(anim, i).rot[1];
            anim->pose[i].rot[2] = SKA_NODE(anim, i).rot[2];
            anim->pose[i].trans[0] = SKA_NODE(anim, i).trans[0];
            anim->pose[i].trans[1] = SKA_NODE(anim, i).trans[1];
            anim->pose[i].trans[2] = SKA_NODE(anim, i).trans[2];
        }
    } else {
        key = 0;
        if (anim->data->keyCount < 2) {
            inv = 1.0f;
            frac = 0.0f;
            next = 0;
        } else {
            t = time / anim->keyStep;
            key = t;
            if (t < 0.0) {
                frac = 1.0 - (key - t);
                key--;
            } else {
                frac = t - key;
            }
            inv = 1.0 - frac;
            if (key >= 0) {
                key %= anim->data->keyCount - 1;
            } else {
                key = (anim->data->keyCount - 1) - (-key % (anim->data->keyCount - 1));
            }
            if (key == 0 && frac == 0.0 && time != 0.0) {
                key = anim->data->keyCount - 1;
            }
            next = key + 1;
            next = next < anim->data->keyCount ? next : 0;
        }

        if (anim->keyIndex[0] == key) {
            a = anim->keyPose[0];
        } else if (anim->keyIndex[1] == key) {
            a = anim->keyPose[1];
        } else {
            if (key < anim->key) {
                ska_rewind(anim);
            }
            while (anim->key != key) {
                ska_decode_key(anim, NULL);
            }
            if (anim->keyIndex[0] != next) {
                anim->keyIndex[0] = key;
                ska_decode_key(anim, anim->keyPose[0]);
                a = anim->keyPose[0];
            } else {
                anim->keyIndex[1] = key;
                ska_decode_key(anim, anim->keyPose[1]);
                a = anim->keyPose[1];
            }
        }

        if (anim->keyIndex[0] == next) {
            b = anim->keyPose[0];
        } else if (anim->keyIndex[1] == next) {
            b = anim->keyPose[1];
        } else {
            if (next < anim->key) {
                ska_rewind(anim);
            }
            while (anim->key != next) {
                ska_decode_key(anim, NULL);
            }
            if (a != anim->keyPose[0]) {
                anim->keyIndex[0] = next;
                ska_decode_key(anim, anim->keyPose[0]);
                b = anim->keyPose[0];
            } else {
                anim->keyIndex[1] = next;
                ska_decode_key(anim, anim->keyPose[1]);
                b = anim->keyPose[1];
            }
        }

        for (i = 0; i < anim->nodeCount; i++) {
            anim->pose[i].scale[0] = a[i].scale[0] * inv + b[i].scale[0] * frac;
            anim->pose[i].scale[1] = a[i].scale[1] * inv + b[i].scale[1] * frac;
            anim->pose[i].scale[2] = a[i].scale[2] * inv + b[i].scale[2] * frac;
            anim->pose[i].rot[0] = a[i].rot[0] * inv + b[i].rot[0] * frac;
            anim->pose[i].rot[1] = a[i].rot[1] * inv + b[i].rot[1] * frac;
            anim->pose[i].rot[2] = a[i].rot[2] * inv + b[i].rot[2] * frac;
            anim->pose[i].trans[0] = a[i].trans[0] * inv + b[i].trans[0] * frac;
            anim->pose[i].trans[1] = a[i].trans[1] * inv + b[i].trans[1] * frac;
            anim->pose[i].trans[2] = a[i].trans[2] * inv + b[i].trans[2] * frac;
        }
        anim->time = (key + frac) * anim->keyStep;
    }

    if (anim->blend > 0.0) {
        anim->blend -= 1.0;
        if (anim->blend < 0.0) {
            anim->blend = 0.0f;
        }
    }
    if (anim->blend > 0.0) {
        t = anim->blend * anim->blendStep;
        for (i = 0; i < anim->nodeCount; i++) {
            anim->pose[i].scale[0] += (anim->blendFrom[i].scale[0] - anim->pose[i].scale[0]) * t;
            anim->pose[i].scale[1] += (anim->blendFrom[i].scale[1] - anim->pose[i].scale[1]) * t;
            anim->pose[i].scale[2] += (anim->blendFrom[i].scale[2] - anim->pose[i].scale[2]) * t;
            anim->pose[i].rot[0] += (anim->blendFrom[i].rot[0] - anim->pose[i].rot[0]) * t;
            anim->pose[i].rot[1] += (anim->blendFrom[i].rot[1] - anim->pose[i].rot[1]) * t;
            anim->pose[i].rot[2] += (anim->blendFrom[i].rot[2] - anim->pose[i].rot[2]) * t;
            anim->pose[i].trans[0] += (anim->blendFrom[i].trans[0] - anim->pose[i].trans[0]) * t;
            anim->pose[i].trans[1] += (anim->blendFrom[i].trans[1] - anim->pose[i].trans[1]) * t;
            anim->pose[i].trans[2] += (anim->blendFrom[i].trans[2] - anim->pose[i].trans[2]) * t;
        }
    }
}

/* Rewinds the key stream to the first key and resets the decoded values to the bind pose. */
void ska_rewind(Unk_80042120 *anim) {
    s32 i;

    anim->key = 0;
    anim->bits = anim->bitsStart;
    anim->bitPos = anim->bitPosStart;
    for (i = 0; i < anim->nodeCount; i++) {
        anim->value[i].trans[0] = SKA_NODE(anim, i).trans[0] * anim->model->unk_24;
        anim->value[i].trans[1] = SKA_NODE(anim, i).trans[1] * anim->model->unk_24;
        anim->value[i].trans[2] = SKA_NODE(anim, i).trans[2] * anim->model->unk_24;
        anim->value[i].rot[0] = SKA_NODE(anim, i).rot[0] * (1 << anim->rotShift) / 6.283185307179586;
        anim->value[i].rot[1] = SKA_NODE(anim, i).rot[1] * (1 << anim->rotShift) / 6.283185307179586;
        anim->value[i].rot[2] = SKA_NODE(anim, i).rot[2] * (1 << anim->rotShift) / 6.283185307179586;
        anim->value[i].scale[0] = 0;
        anim->value[i].scale[1] = 0;
        anim->value[i].scale[2] = 0;
    }
}

/* Key stream reader: `p` is the current byte, `bit` the next bit in it (least significant
 * first). SKA_BITS reads 1..8 bits, SKA_READ up to 17 (whole bytes first), SKA_READ_SIGNED a
 * two's complement value of `n` bits. */
#define SKA_BITS(dst, n)                                                          \
    {                                                                             \
        if (bit <= 8 - (n)) {                                                     \
            dst = (p[0] >> bit) & ((1 << (n)) - 1);                               \
        } else {                                                                  \
            dst = ((p[0] >> bit) | (p[1] << (8 - bit))) & ((1 << (n)) - 1);       \
        }                                                                         \
        bit += (n);                                                               \
        if (bit >= 8) {                                                           \
            bit -= 8;                                                             \
            p++;                                                                  \
        }                                                                         \
    }
#define SKA_READ(dst, n)                                                          \
    {                                                                             \
        s32 left_ = (n);                                                          \
        s32 shift_ = 0;                                                           \
        s32 byte_;                                                                \
        dst = 0;                                                                  \
        while (left_ >= 8) {                                                      \
            if (bit == 0) {                                                       \
                byte_ = p[0];                                                     \
            } else {                                                              \
                byte_ = ((p[0] >> bit) | (p[1] << (8 - bit))) & 0xFF;             \
            }                                                                     \
            dst |= byte_ << shift_;                                               \
            p++;                                                                  \
            left_ -= 8;                                                           \
            shift_ += 8;                                                          \
        }                                                                         \
        if (left_ > 0) {                                                          \
            SKA_BITS(byte_, left_);                                               \
            dst |= byte_ << shift_;                                               \
        }                                                                         \
    }
#define SKA_READ_SIGNED(dst, n)                                                   \
    {                                                                             \
        SKA_READ(dst, n);                                                         \
        if ((dst >> ((n) - 1)) & 1) {                                             \
            dst |= -(1 << (n));                                                   \
        }                                                                         \
    }

/* Decodes the next key into value[] (and `out` as a pose when not NULL); rewinds after the last
 * key. Per key: 4-bit widths (15 meaning 17) for scale (only with header flag bit 0), rotation
 * and translation; per node, scale and translation are a presence bit and three signed values,
 * rotation a 3-bit axis mask and a signed nonzero value per axis (at most chans[].rotBits
 * wide). Keys 0 and 1 set the per-node delta, later keys add to it; the delta is then added to
 * the values. */
#ifdef NON_MATCHING
/* Written with generic bit-reading macros: the ROM's reader has a switch per residual width (1..7) with its own masks, so the code is about 0xA00 bytes longer. */
void ska_decode_key(Unk_80042120 *anim, Unk_8004263C *out) {
    u8 *p;
    s32 bit;
    s32 scaleBits;
    s32 rotBits;
    s32 transBits;
    s32 n;
    s32 i;
    s32 flag;
    s32 scale[3];
    s32 rot[3];
    s32 trans[3];

    p = anim->bits;
    bit = anim->bitPos;
    scaleBits = 0;
    if (anim->data->flags & 1) {
        SKA_BITS(scaleBits, 4);
        if (scaleBits == 15) {
            scaleBits = 17;
        }
    }
    SKA_BITS(rotBits, 4);
    if (rotBits == 15) {
        rotBits = 17;
    }
    SKA_BITS(transBits, 4);
    if (transBits == 15) {
        transBits = 17;
    }

    for (i = 0; i < anim->nodeCount; i++) {
        scale[0] = scale[1] = scale[2] = 0;
        if ((anim->data->flags & 1) && anim->chans[i].hasScale && scaleBits != 0) {
            SKA_BITS(flag, 1);
            if (flag) {
                SKA_READ_SIGNED(scale[0], scaleBits);
                SKA_READ_SIGNED(scale[1], scaleBits);
                SKA_READ_SIGNED(scale[2], scaleBits);
            }
        }

        rot[0] = rot[1] = rot[2] = 0;
        if (rotBits > 0) {
            n = anim->chans[i].rotBits;
            if (rotBits < n) {
                n = rotBits;
            }
            SKA_BITS(flag, 3);
            if (flag & 1) {
                SKA_READ_SIGNED(rot[0], n);
                if (rot[0] >= 0) {
                    rot[0]++;
                }
            }
            if (flag & 2) {
                SKA_READ_SIGNED(rot[1], n);
                if (rot[1] >= 0) {
                    rot[1]++;
                }
            }
            if (flag & 4) {
                SKA_READ_SIGNED(rot[2], n);
                if (rot[2] >= 0) {
                    rot[2]++;
                }
            }
        }

        trans[0] = trans[1] = trans[2] = 0;
        if (anim->chans[i].hasTrans && transBits != 0) {
            SKA_BITS(flag, 1);
            if (flag) {
                SKA_READ_SIGNED(trans[0], transBits);
                SKA_READ_SIGNED(trans[1], transBits);
                SKA_READ_SIGNED(trans[2], transBits);
            }
        }

        if (anim->key < 2) {
            anim->delta[i].scale[0] = scale[0];
            anim->delta[i].scale[1] = scale[1];
            anim->delta[i].scale[2] = scale[2];
            anim->delta[i].rot[0] = rot[0];
            anim->delta[i].rot[1] = rot[1];
            anim->delta[i].rot[2] = rot[2];
            anim->delta[i].trans[0] = trans[0];
            anim->delta[i].trans[1] = trans[1];
            anim->delta[i].trans[2] = trans[2];
        } else {
            anim->delta[i].scale[0] += scale[0];
            anim->delta[i].scale[1] += scale[1];
            anim->delta[i].scale[2] += scale[2];
            anim->delta[i].rot[0] += rot[0];
            anim->delta[i].rot[1] += rot[1];
            anim->delta[i].rot[2] += rot[2];
            anim->delta[i].trans[0] += trans[0];
            anim->delta[i].trans[1] += trans[1];
            anim->delta[i].trans[2] += trans[2];
        }
        anim->value[i].scale[0] += anim->delta[i].scale[0];
        anim->value[i].scale[1] += anim->delta[i].scale[1];
        anim->value[i].scale[2] += anim->delta[i].scale[2];
        anim->value[i].rot[0] += anim->delta[i].rot[0];
        anim->value[i].rot[1] += anim->delta[i].rot[1];
        anim->value[i].rot[2] += anim->delta[i].rot[2];
        anim->value[i].trans[0] += anim->delta[i].trans[0];
        anim->value[i].trans[1] += anim->delta[i].trans[1];
        anim->value[i].trans[2] += anim->delta[i].trans[2];

        if (out != NULL) {
            out[i].scale[0] = anim->scaleRange[0] + (f32)anim->value[i].scale[0] * anim->scaleRange[1];
            out[i].scale[1] = anim->scaleRange[0] + (f32)anim->value[i].scale[1] * anim->scaleRange[1];
            out[i].scale[2] = anim->scaleRange[0] + (f32)anim->value[i].scale[2] * anim->scaleRange[1];
            out[i].rot[0] = (f32)anim->value[i].rot[0] * 6.283185307179586 / (f32)(1 << anim->rotShift);
            out[i].rot[1] = (f32)anim->value[i].rot[1] * 6.283185307179586 / (f32)(1 << anim->rotShift);
            out[i].rot[2] = (f32)anim->value[i].rot[2] * 6.283185307179586 / (f32)(1 << anim->rotShift);
            out[i].trans[0] = (f32)anim->value[i].trans[0] * anim->transScale;
            out[i].trans[1] = (f32)anim->value[i].trans[1] * anim->transScale;
            out[i].trans[2] = (f32)anim->value[i].trans[2] * anim->transScale;
        }
    }
    anim->bits = p;
    anim->bitPos = bit;
    anim->key++;
    if (anim->key >= anim->data->keyCount) {
        ska_rewind(anim);
    }
}
#else
INCLUDE_ASM("src/game/ska", ska_decode_key);
#endif

/* Builds the matrix of `node` (-1: the root, model->unk_0E) and, recursively, of its children
 * into mtx[node]: scale, rotation and translation are those of `parent` (the parent node's
 * accumulated pose, rotation matrix `parentRot`, NULL for none) plus the node's own from
 * `pose` (NULL: the bind pose). Rotations accumulate as angles (x, then y, then z). */
void Model_BuildNodeMatrices(Unk_8001B5A4 *model, Unk_8004263C *pose, s32 node, Unk_8004263C *parent,
                   f32 (*parentRot)[3], Mtx *mtx) {
    Unk_8004263C cur;
    f32 rot[3][3];
    f32 m[4][4];
    f32 tx;
    f32 ty;
    f32 tz;
    f32 x;
    f32 y;
    f32 z;
    f32 sx;
    f32 cx;
    f32 sy;
    f32 cy;
    f32 sz;
    f32 cz;
    s32 i;

    if (node < 0) {
        node = model->unk_0E;
    }
    if (parentRot == NULL) {
        parentRot = sIdentity3;
    }
    cur = *parent;
    if (pose != NULL) {
        cur.scale[0] *= pose[node].scale[0];
        cur.scale[1] *= pose[node].scale[1];
        cur.scale[2] *= pose[node].scale[2];
        cur.rot[0] += pose[node].rot[0];
        cur.rot[1] += pose[node].rot[1];
        cur.rot[2] += pose[node].rot[2];
        tx = pose[node].trans[0];
        ty = pose[node].trans[1];
        tz = pose[node].trans[2];
    } else {
        cur.rot[0] += MODEL_NODE(model, node).rot[0];
        cur.rot[1] += MODEL_NODE(model, node).rot[1];
        cur.rot[2] += MODEL_NODE(model, node).rot[2];
        tx = MODEL_NODE(model, node).trans[0];
        ty = MODEL_NODE(model, node).trans[1];
        tz = MODEL_NODE(model, node).trans[2];
    }
    x = (tx * parentRot[0][0] + ty * parentRot[1][0] + tz * parentRot[2][0]) * parent->scale[0];
    y = (tx * parentRot[0][1] + ty * parentRot[1][1] + tz * parentRot[2][1]) * parent->scale[1];
    z = (tx * parentRot[0][2] + ty * parentRot[1][2] + tz * parentRot[2][2]) * parent->scale[2];
    cur.trans[0] += x;
    cur.trans[1] += y;
    cur.trans[2] += z;

    sx = sinf(cur.rot[0]);
    cx = cosf(cur.rot[0]);
    sy = sinf(cur.rot[1]);
    cy = cosf(cur.rot[1]);
    sz = sinf(cur.rot[2]);
    cz = cosf(cur.rot[2]);
    rot[0][0] = cy * cz;
    rot[0][1] = cy * sz;
    rot[0][2] = -sy;
    rot[1][0] = sx * sy * cz + cx * -sz;
    rot[1][1] = sx * sy * sz + cx * cz;
    rot[1][2] = sx * cy;
    rot[2][0] = cx * sy * cz + -sx * -sz;
    rot[2][1] = cx * sy * sz + -sx * cz;
    rot[2][2] = cx * cy;
    m[0][0] = rot[0][0] * cur.scale[0];
    m[0][1] = rot[0][1] * cur.scale[0];
    m[0][2] = rot[0][2] * cur.scale[0];
    m[0][3] = 0.0f;
    m[1][0] = rot[1][0] * cur.scale[1];
    m[1][1] = rot[1][1] * cur.scale[1];
    m[1][2] = rot[1][2] * cur.scale[1];
    m[1][3] = 0.0f;
    m[2][0] = rot[2][0] * cur.scale[2];
    m[2][1] = rot[2][1] * cur.scale[2];
    m[2][2] = rot[2][2] * cur.scale[2];
    m[2][3] = 0.0f;
    m[3][0] = cur.trans[0];
    m[3][1] = cur.trans[1];
    m[3][2] = cur.trans[2];
    m[3][3] = 1.0f;
    guMtxF2L(m, &mtx[node]);
    for (i = 0; i < MODEL_NODE(model, node).childCount; i++) {
        Model_BuildNodeMatrices(model, pose, MODEL_NODE(model, node).children[i], &cur, rot, mtx);
    }
}

/* Drop shadow of an object at `pos`, `size` wide: projects the 16x16 shadow texture
 * (resource D_800BCEF4) on the upward-facing collision triangles under it (Geom_GatherSubset
 * within `size` and 1000 below, Geom_CastDown for the ground height), fading with the height
 * above the ground (not with `flags` bit 1) and with each vertex's depth; fog on with bit 0.
 * At most 9 triangles per frame (sShadowVtxCount vertices of sShadowVtx[gDisplayListIndex]). */
#ifdef NON_MATCHING
/* Scheduling of the display list stores around the rsc_get_data call and of the first-object setup in the loop. */
void Shadow_Draw(f32 *pos, f32 size, s32 flags) {
    Vec3f a;
    Vec3f b;
    Vec3f rel;
    f32 u[3];
    f32 v[3];
    f32 alpha[3];
    Object *obj;
    Vtx *verts;
    Unk_800F6F00 *tri;
    f32 fade;
    f32 top;
    f32 minU;
    f32 maxU;
    f32 minV;
    f32 maxV;
    f32 minY;
    f64 half;
    s32 i;
    s32 k;

    obj = NULL;
    if (size <= 0.0f) {
        return;
    }
    if (sShadowFrame != gDisplayListIndex) {
        sShadowFrame = gDisplayListIndex;
        sShadowVtxCount = 0;
    }
    half = size / 2.0;
    a.x = pos[0] - half;
    a.y = pos[1] - 1000.0;
    a.z = pos[2] - half;
    b.x = pos[0] + half;
    b.y = pos[1];
    b.z = pos[2] + half;
    Geom_GatherSubset(&a, &b, 1);
    a.x = pos[0];
    a.y = pos[1] + 8.333333334;
    a.z = pos[2];
    if (!Geom_CastDown(&a, 1)) {
        return;
    }
    if (flags & 2) {
        fade = 1.0f;
    } else {
        fade = (a.y - gGeomHits[0].pos.y) / 1000.0;
        if (fade > 1.0) {
            fade = 1.0f;
        }
        fade = 1.0 - fade;
        if (fade < 0.1) {
            fade = 0.1f;
        }
    }

    gDPPipeSync(gDisplayListHead++);
    gSPClearGeometryMode(gDisplayListHead++, G_ZBUFFER | G_SHADE | G_CULL_BOTH | G_FOG | G_LIGHTING |
                                                 G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_SHADING_SMOOTH);
    gSPSetGeometryMode(gDisplayListHead++, G_ZBUFFER | G_SHADE | G_CULL_BACK | G_SHADING_SMOOTH);
    gDPSetTexturePersp(gDisplayListHead++, G_TP_PERSP);
    gDPSetColorDither(gDisplayListHead++, G_CD_NOISE);
    gSPTexture(gDisplayListHead++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
    gSPClearGeometryMode(gDisplayListHead++, G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    if (flags & 1) {
        gDPSetFogColor(gDisplayListHead++, 255, 255, 255, 255);
        gDPSetRenderMode(gDisplayListHead++, 0x055A4F50, 0); /* fog, then G_RM_AA_ZB_XLU_DECAL2 */
    } else {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_DECAL, G_RM_AA_ZB_XLU_DECAL2);
    }
    gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, 0, TEXEL0, 0, SHADE, 0, 0, 0, 0, 0, TEXEL0, 0, SHADE,
                      0);
    gDPSetAlphaCompare(gDisplayListHead++, G_AC_THRESHOLD);
    gDPSetBlendColor(gDisplayListHead++, 128, 128, 128, 20);
    gDPLoadTextureBlock(gDisplayListHead++, rsc_get_data(D_800BCEF4), G_IM_FMT_I, G_IM_SIZ_8b, 16, 16, 0,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                        G_TX_NOLOD, G_TX_NOLOD);

    for (i = 0; i < gGeomSubsetCount; i++) {
        if (sShadowVtxCount >= 27) {
            break;
        }
        if (gGeomSubset[i].obj != obj) {
            obj = gGeomSubset[i].obj;
            rel.x = pos[0] - obj->unk_FC[0];
            rel.y = pos[1] - obj->unk_FC[1];
            rel.z = pos[2] - obj->unk_FC[2];
            verts = D_800F95B0[obj->unk_10];
            gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(obj->mtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
            top = rel.y + 5.7;
        }
        tri = &D_800F6F00[obj->unk_10][gGeomSubset[i].tri];
        a.x = verts[tri->v[1]].v.ob[0] - verts[tri->v[0]].v.ob[0];
        a.y = verts[tri->v[1]].v.ob[1] - verts[tri->v[0]].v.ob[1];
        a.z = verts[tri->v[1]].v.ob[2] - verts[tri->v[0]].v.ob[2];
        b.x = verts[tri->v[2]].v.ob[0] - verts[tri->v[0]].v.ob[0];
        b.y = verts[tri->v[2]].v.ob[1] - verts[tri->v[0]].v.ob[1];
        b.z = verts[tri->v[2]].v.ob[2] - verts[tri->v[0]].v.ob[2];
        /* only triangles facing up */
        if (a.z * b.x - a.x * b.z <= 0.0) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            u[k] = (rel.x - verts[tri->v[k]].v.ob[0]) / (size * fade) + 0.5;
            v[k] = (rel.z - verts[tri->v[k]].v.ob[2]) / (size * fade) + 0.5;
            alpha[k] = 1.0 - (rel.y - verts[tri->v[k]].v.ob[1]) / 1000.0;
            if (alpha[k] < 0.2) {
                alpha[k] = 0.2f;
            }
            if (alpha[k] < 0.0) {
                alpha[k] = 0.0f;
            }
            if (alpha[k] > 1.0) {
                alpha[k] = 1.0f;
            }
            if (k == 0) {
                minU = maxU = u[0];
                minV = maxV = v[0];
                minY = verts[tri->v[0]].v.ob[1];
            } else {
                if (u[k] < minU) {
                    minU = u[k];
                } else if (maxU < u[k]) {
                    maxU = u[k];
                }
                if (v[k] < minV) {
                    minV = v[k];
                } else if (maxV < v[k]) {
                    maxV = v[k];
                }
                if (verts[tri->v[k]].v.ob[1] < minY) {
                    minY = verts[tri->v[k]].v.ob[1];
                }
            }
        }
        /* skip triangles outside the texture or above the object */
        if (minU >= 1.0 || maxU <= 0.0 || minV >= 1.0 || (maxV <= 0.0 || top <= minY)) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.ob[0] = verts[tri->v[k]].v.ob[0];
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.ob[1] = verts[tri->v[k]].v.ob[1];
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.ob[2] = verts[tri->v[k]].v.ob[2];
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.flag = 0;
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.tc[0] = u[k] * 16.0 * 32.0;
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.tc[1] = v[k] * 16.0 * 32.0;
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.cn[0] = 0xFF;
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.cn[1] = 0xFF;
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.cn[2] = 0xFF;
            sShadowVtx[gDisplayListIndex][sShadowVtxCount + k].v.cn[3] = alpha[k] * 120.0;
        }
        gSPVertex(gDisplayListHead++, &sShadowVtx[gDisplayListIndex][sShadowVtxCount], 3, 0);
        gSP1Triangle(gDisplayListHead++, 0, 2, 1, 0);
        sShadowVtxCount += 3;
    }

    gDPPipeSync(gDisplayListHead++);
    gDPSetPrimColor(gDisplayListHead++, 0, 0, 0, 0, 0, 0);
    gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
    gSPTexture(gDisplayListHead++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
}
#else
INCLUDE_ASM("src/game/ska", Shadow_Draw);
#endif
