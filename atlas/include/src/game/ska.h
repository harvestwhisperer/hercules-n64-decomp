#ifndef SRC_GAME_SKA_H
#define SRC_GAME_SKA_H

#include "ultra64.h"
#include "types/unknown.h"

void ska_error(char *fmt, ...);
void ska_anim_init(Unk_80042120 *anim, Unk_8001B5A4 *model);
void ska_anim_free(Unk_80042120 *anim);
void ska_anim_blend(Unk_80042120 *anim, f32 frames);
void ska_load(Unk_80042120 *anim, Unk_80042438 *data);
void ska_anim_set_time(Unk_80042120 *anim, f32 time);
void ska_rewind(Unk_80042120 *anim);
void ska_decode_key(Unk_80042120 *anim, Unk_8004263C *out);
void Model_BuildNodeMatrices(Unk_8001B5A4 *model, Unk_8004263C *pose, s32 node, Unk_8004263C *parent,
                   f32 (*parentRot)[3], Mtx *mtx);
void Shadow_Draw(f32 *pos, f32 size, s32 arg2);

#endif
