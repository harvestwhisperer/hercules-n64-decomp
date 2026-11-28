#ifndef SRC_GAME_TU_7A8B0_H
#define SRC_GAME_TU_7A8B0_H

#include "ultra64.h"
#include "types/object.h"

struct Unk_80082A7C;

Object *func_80079CB0(Object *caster);
void func_80079DC8(Object *obj);
Object *func_8007A19C(Object *owner, Object *target);
void func_8007A36C(Object *obj);
Object *func_8007A510(s32 kind);
void func_8007A668(Object *obj);
s32 func_8007A740(Object *self, s32 range, s32 angle, s32 arg3);
s32 func_8007A8AC(Object *self, s32 range, s32 angle, s32 arg3, s32 count);
Object *func_8007A9BC(Object *tint);
void func_8007AB04(Object *obj);
Object *func_8007ABB8(Object *caster);
void func_8007AC8C(Object *obj);
Object *func_8007AFA8(Object *target, Object *owner);
void func_8007B0CC(Object *obj);
Object *func_8007B208(Object *owner, Object *target);
void func_8007B3B0(Object *obj);
Object *func_8007B4B8(Object *caster);
void func_8007B6B8(Object *obj);
void func_8007B798(Object *obj);
Object *func_8007B848(Object *caster);
void func_8007BAD0(Object *obj);
void func_8007BC94(s32 state, f32 *vel, s32 kind, s32 intensity);
void func_8007BF64(s32 state, f32 *vel);
void func_8007BFAC(Object *obj);
s32 func_8007C344(Object *obj);
Object *func_8007CE1C(f32 *pos, s32 slot);
void func_8007CFC8(f32 *pos);
void func_8007D018(Object *obj);
void func_8007D258(Object *obj);
Object *func_8007D2B8(f32 x, f32 y, f32 z, s32 w, s32 h, s32 arg5, s32 arg6, s32 big);
void func_8007D66C(Object *obj);
void func_8007D6C4(Object *obj);
Object *func_8007D724(f32 x, f32 y, f32 z);
Object *func_8007D8E0(f32 x, f32 y, f32 z);
void func_8007DA5C(Object *obj, u8 *color);
void func_8007DBB8(void);
void func_8007DBE4(Object *obj, u8 *color);
void func_8007DE30(Object *obj);
void func_8007DF00(Object *obj, u8 *color, s32 high);
void func_8007E11C(Object *obj);
void func_8007E1C0(Object *obj);
Object *ParticleGen_Create(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, Object *owner,
                      Object *target, s32 arg8, s32 arg9, s32 arg10, void *arg11, s32 arg12);
void ParticleGen_Update(Object *obj);
s32 func_8007E7B4(Object *obj);
s32 func_8007ECC8(Object *obj);
s32 func_8007F070(Object *obj);
s32 func_8007F4BC(Object *obj);
s32 func_8007F948(Object *obj);
s32 func_8007FD20(Object *obj);
s32 func_800800E4(Object *obj);
s32 func_800805C4(Object *obj);
s32 func_80080EF0(Object *obj);
void ParticleGen_Draw(Object *obj);
void func_80081BA8(Object *obj, Object *target);
void func_80081F10(Object *obj);
Object *func_80081F48(f32 *pos, u8 *color, s32 count, f32 scale);
void Ambient_Create(s32 mode, s32 kinds, s32 grid);
void func_80082800(s32 mode, f32 *vel);
void Ambient_Update(Object *obj);
void func_80082A7C(struct Unk_80082A7C *p);
void func_80082C58(struct Unk_80082A7C *p);
void func_80082E50(struct Unk_80082A7C *p);
s32 Ambient_Draw(Object *obj);
Object *func_80083B1C(s32 slot);
Object *func_80083C58(s32 slot);
void Ambient_InitArea(s32 area);
extern s32 D_8017A8A0;
extern Object *D_8017A8E0; /* current hit effect of func_80081BA8 */

#endif
