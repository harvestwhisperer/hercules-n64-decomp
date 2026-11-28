#ifndef SRC_GAME_GFX_SKA_H
#define SRC_GAME_GFX_SKA_H

#include "ultra64.h"
#include "types/model.h"
#include "types/ska.h"

/* Objects whose shadow Obj_DrawAll draws with Shadow_Draw this frame (count gShadowCount). */
extern Object *gShadowObjects[50];

void ska_error(char *fmt, ...);
void ska_anim_init(SkaAnim *anim, ModelHeader *model);
void ska_anim_free(SkaAnim *anim);
void ska_anim_blend(SkaAnim *anim, f32 frames);
void ska_load(SkaAnim *anim, SkaHeader *data);
void ska_anim_set_time(SkaAnim *anim, f32 time);
void ska_rewind(SkaAnim *anim);
void ska_decode_key(SkaAnim *anim, SkaPose *out);
void Model_BuildNodeMatrices(ModelHeader *model, SkaPose *pose, s32 node, SkaPose *parent,
                   f32 (*parentRot)[3], Mtx *mtx);
void Shadow_Draw(f32 *pos, f32 size, s32 flags);

#endif
