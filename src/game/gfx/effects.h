#ifndef SRC_GAME_GFX_EFFECTS_H
#define SRC_GAME_GFX_EFFECTS_H

#include "ultra64.h"
#include "types/object.h"
#include "types/effects.h"

struct AmbientParticle;

Object *LightningSpell_Create(Object *caster);
void LightningSpell_Update(Object *obj);
Object *LightningBolt_Create(Object *owner, Object *target);
void LightningBolt_Update(Object *obj);
Object *SpellGlow_Create(s32 kind);
void SpellGlow_Update(Object *obj);
s32 Spell_FindEnemies(Object *self, s32 range, s32 angle, s32 arg3);
s32 Spell_AddObjects(Object *self, s32 range, s32 angle, s32 arg3, s32 count);
Object *FireSpellRing_Create(Object *tint);
void FireSpellRing_Update(Object *obj);
Object *IceSpell_Create(Object *caster);
void IceSpell_Update(Object *obj);
Object *IceBlock_Create(Object *target, Object *owner);
void IceBlock_Update(Object *obj);
Object *IceBeam_Create(Object *owner, Object *target);
void IceBeam_Update(Object *obj);
Object *Shockwave_Create(Object *caster);
void Shockwave_Update(Object *obj);
void CyclopsShockwave_Update(Object *obj);
Object *FireSpell_Create(Object *caster);
void FireSpell_Update(Object *obj);
void Weather_Create(s32 state, f32 *vel, s32 kind, s32 intensity);
void Weather_SetState(s32 state, f32 *vel);
void Weather_Update(Object *obj);
s32 Weather_Draw(Object *obj);
Object *WarpFx_CreateLayer(f32 *pos, s32 slot);
void WarpFx_Create(f32 *pos);
void WarpFx_Update(Object *obj);
void Sprite_DrawGlow(Object *obj);
Object *Fire_Create(f32 x, f32 y, f32 z, s32 w, s32 h, s32 arg5, s32 arg6, s32 big);
void Spark_Update(Object *obj);
void Spark_Draw(Object *obj);
Object *Spark_Create(f32 x, f32 y, f32 z);
Object *HitSpark_Create(f32 x, f32 y, f32 z);
void Ripple_Create(Object *obj, u8 *color);
void WadeRipple_Hide(void);
void WadeRipple_Show(Object *obj, u8 *color);
void Splash_Update(Object *obj);
void Splash_Create(Object *obj, u8 *color, s32 high);
void Ripple_Update(Object *obj);
void Sprite_Animate(Object *obj);
Object *ParticleGen_Create(s32 type, f32 *pos, s32 *rot, s32 count, s32 arg4, s32 arg5, Object *owner,
                           Object *target, s32 arg8, s32 arg9, s32 arg10, void *arg11, s32 arg12);
void ParticleGen_Update(Object *obj);
s32 ParticleGen_UpdateRise(Object *obj);
s32 ParticleGen_UpdateBounce(Object *obj);
s32 ParticleGen_UpdateRing(Object *obj);
s32 ParticleGen_UpdateSmoke(Object *obj);
s32 ParticleGen_UpdateDust(Object *obj);
s32 ParticleGen_UpdateSparks(Object *obj);
s32 ParticleGen_UpdateOwnerBurst(Object *obj);
s32 ParticleGen_UpdateShots(Object *obj);
s32 ParticleGen_UpdateBurst(Object *obj);
void ParticleGen_Draw(Object *obj);
void HitEffect_Create(Object *obj, Object *target);
void GlowDisc_Destroy(Object *obj);
Object *GlowDisc_Create(f32 *pos, u8 *color, s32 count, f32 scale);
void Ambient_Create(s32 mode, s32 kinds, s32 grid);
void Ambient_SetMode(s32 mode, f32 *vel);
void Ambient_Update(Object *obj);
void AmbientParticle_Drift(struct AmbientParticle *p);
void AmbientParticle_Circle(struct AmbientParticle *p);
void AmbientParticle_Fall(struct AmbientParticle *p);
s32 Ambient_Draw(Object *obj);
Object *MayorGlow_Create(s32 slot);
Object *CyclopsShockwave_Create(s32 slot);
void Ambient_InitArea(s32 area);
extern s32 gSpellEffectCount;          /* live spell effect objects (ring, column, shock wave); frees alloc tag 0xD at 0 */
extern s32 gCyclopsShockwaveImage;          /* texture of the CyclopsShockwave_Create object, loaded by Mojo_LoadLevel */
extern Object *gHitEffect; /* current hit effect of HitEffect_Create */
extern f32 gWeatherDrift[3];  /* weather drift velocity */

#endif
