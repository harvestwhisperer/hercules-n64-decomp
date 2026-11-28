#include "common.h"
#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/core/heap.h"
#include "src/game/core/main.h"
#include "src/game/math/matrix.h"
#include "src/game/core/memory.h"
#include "src/game/math/mtxf.h"
#include "src/game/world/object.h"
#include "src/game/ui/pause.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/core/rumble.h"
#include "src/game/player/serena.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/gfx/texstate.h"
#include "src/game/world/motion.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/player/iolaus.h"
#include "src/game/player/hercules.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"
#include "types/rsc.h"
#include "types/effects.h"
#include "types/model.h"

extern s32 gHercWeaponMtxLocal;
extern s32 gSpellTargetCount;
extern Object *gSpellEffects[];
extern s32 sLightningBoltImages[2];
extern s32 gSpellGlowImage;
extern f32 gPlayerNodePos[3];
extern s32 sFireSpellRingImage;
extern s32 sIceBeamImage[1];
extern s32 sShockwaveImage[1];
extern s32 sFireSpellImages[5];
extern s32 gSectorWeather;     /* weather intensity of the current sector (0..255) */
extern s32 gWeatherState;     /* weather state: 0 off, 1 steady, 2 fading */
extern s32 sWeatherWindAngle;     /* weather wind angle */
extern f32 (*sWeatherCells)[3]; /* 15 x 15 grid of weather cell offsets */
extern s32 gAmbientMode;       /* ambient fade: 0 off, 1 on, 2 fading out, 3 fading in */
extern f32 gAmbientDrift[3];    /* ambient drift velocity */
extern s32 sAmbientWindAngle;       /* area 9 wind direction, 16-bit angle */
extern AmbientParticle *sAmbientParticles; /* ambient particles */
extern u8 sAmbientKinds[32];     /* particle kinds, indexed by a random number masked with the kinds wanted */
extern u8 sAmbientKind8Colors[16];     /* four rgba colours for kind 8 */
extern s32 sAmbientKind4Frames[4];     /* kind 4 animation frames (texture resources) */
extern s32 sAmbientKind8Frames[4];     /* kind 8 animation frames */
extern s32 sAmbientKind10Frames[4];     /* kind 0x10 animation frames */
extern s32 sAmbientKind1Frames[5];     /* kind 1 animation frames */
extern s32 sAmbientKind2Frames[6];     /* kind 2 animation frames */
extern s32 sMayorGlowImages[1];    /* texture list of the MayorGlow_Create object */

/* Player effect (OBJ_TYPE_SPELL, update LightningSpell_Update): collects up to five targets, enemies within
 * 2400 of the player, then objects of type OBJ_TYPE_UNK_3/OBJ_TYPE_SCENERY within 10000, and plays two sounds. */
Object *LightningSpell_Create(Object *caster) {
    Object *obj = Obj_CreateGeneric();
    s32 count;

    obj->priority = 3;
    obj->update = LightningSpell_Update;
    obj->draw = Obj_FollowPlayerNode;
    obj->type = OBJ_TYPE_SPELL;
    obj->attachMtx = &gHercWeaponMtxLocal;
    obj->worldPos[0] = 0.0f;
    obj->worldPos[1] = 0.0f;
    obj->worldPos[2] = 0.0f;
    obj->vars.spell.state = 0;
    obj->vars.spell.ready = 0;
    obj->vars.spell.effectCount = 0;
    obj->vars.spell.endDelay = 2;
    obj->vars.spell.ended = 0;
    obj->vars.spell.startFrame = gFrameCount;
    gSpellTargetCount = count = Spell_FindEnemies(gPlayer, 2400, 0x10000, 1);
    gSpellTargetCount = Spell_AddObjects(gPlayer, 10000, 0x10000, 1, count);
    Audio_PlaySfxAt(SFX0_UNK_101, 0, 4000.0f, caster->worldPos, 0);
    Audio_PlaySfxAt(SFX2_UNK_25, 2, 7000.0f, caster->worldPos, 0);
    return obj;
}

/* State machine of LightningSpell_Create: 0 waits for ready, 1 links a beam (LightningBolt_Create), a pgen and
 * a GlowDisc_Create burst to every target, 2 runs while the player plays ANIM_HERCULES_CAST_LIGHTNING (until
 * animTime reaches 64), 3 ends all effects (gSpellEffects) and frees alloc tag 13. */
void LightningSpell_Update(Object *obj) {
    s32 state = obj->vars.spell.state;
    s32 count = obj->vars.spell.effectCount;
    f32 pos[3];
    Object *effect;
    s32 i;

    switch (state) {
        case 0:
            if (obj->vars.spell.ready != 0) {
                state = 1;
            }
            break;
        case 1:
            state = 3;
            if (gSpellTargetCount != 0) {
                for (i = 0; i < gSpellTargetCount; i++) {
                    if (count < 15) {
                        effect = LightningBolt_Create(obj, gSpellTargets[i]);
                        gSpellEffects[count++] = effect;
                        gSpellEffects[count++] =
                            ParticleGen_Create(2, 0, 0, 70, 5, 0, gSpellTargets[i], (Object *)effect->vars.beam.aimHeight, 700,
                                          300, -1100, (void *)11, 12);
                        pos[0] = gSpellTargets[i]->worldPos[0];
                        pos[1] = gSpellTargets[i]->worldPos[1] + effect->vars.beam.aimHeight;
                        pos[2] = gSpellTargets[i]->worldPos[2];
                        gSpellEffects[count++] = GlowDisc_Create(pos, NULL, 12, 3.0f);
                    }
                }
                gSpellEffects[count++] = SpellGlow_Create(OBJ_TYPE_LIGHTNING_BOLT);
                gSpellEffects[count++] =
                    ParticleGen_Create(2, 0, 0, 70, 5, 0, obj, NULL, 700, 300, -1100, (void *)11, 12);
                state = 2;
            }
            break;
        case 2:
            if (gPlayer->anim != ANIM_HERCULES_CAST_LIGHTNING || gPlayer->animTime >= 64.0f) {
                state = 3;
            }
            break;
        case 3:
            if (obj->vars.spell.ended == 0) {
                obj->vars.spell.ended = 1;
                for (i = 0; i < count; i++) {
                    effect = gSpellEffects[i];
                    switch (effect->type) {
                        case OBJ_TYPE_LIGHTNING_BOLT:
                            effect->vars.beam.state = 2;
                            break;
                        case OBJ_TYPE_PARTICLE_GEN:
                            effect->vars.pgen.state = 3;
                            break;
                        case OBJ_TYPE_SPELL_GLOW:
                            effect->vars.spellGlow.state = 1;
                            break;
                        case OBJ_TYPE_GENERIC:
                            effect->destroy(effect);
                            break;
                    }
                }
                for (i = 0; i < gSpellTargetCount; i++) {
                    switch (gSpellTargets[i]->type) {
                        case OBJ_TYPE_WOLF:
                        case OBJ_TYPE_WITCH:
                        case OBJ_TYPE_HARPY:
                        case OBJ_TYPE_MINOTAUR:
                        case OBJ_TYPE_CYCLOPS:
                        case OBJ_TYPE_WARRIOR:
                        case OBJ_TYPE_THIEF:
                        case OBJ_TYPE_SATYR:
                        case OBJ_TYPE_BREAKABLE:
                            gSpellTargets[i]->vars.actor.spellStun = 0;
                            break;
                    }
                }
            }
            if (--obj->vars.spell.endDelay <= 0) {
                Resource_FreeTag(13);
                obj->destroy(obj);
            }
            break;
    }
    obj->vars.spell.state = state;
    obj->vars.spell.effectCount = count;
}

/* Beam object (OBJ_TYPE_LIGHTNING_BOLT, MSLOT_LIGHTNING_BOLT, two animated images) from owner to target; aimHeight
 * is the target's aim height by type. */
Object *LightningBolt_Create(Object *owner, Object *target) {
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(13);
    Resource_LoadModelMode0(MSLOT_LIGHTNING_BOLT, MODEL_UNK_799, 0, 0);
    sLightningBoltImages[0] = Resource_Load(IMAGE_UNK_2052);
    sLightningBoltImages[1] = Resource_Load(IMAGE_UNK_2053);
    SetAllocTag(tag);
    obj = Obj_CreateModel(MSLOT_LIGHTNING_BOLT);
    obj->update = LightningBolt_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_LIGHTNING_BOLT;
    obj->draw = (void (*)(Object *))Obj_DrawModelAnimTex;
    obj->priority = 7;
    obj->alpha = 0xF0;
    obj->vars.beam.owner = owner;
    obj->vars.beam.target = target;
    obj->timer = obj->vars.beam.frameTicks = RandRange(0, 15);
    obj->vars.beam.frameCount = 2;
    obj->vars.beam.frame = 0;
    obj->vars.beam.baseAlpha = 0xFF;
    obj->vars.beam.imageList = sLightningBoltImages;
    obj->vars.beam.state = 1;
    obj->vars.beam.texS = 0;
    obj->vars.beam.texT = 0;
    obj->vars.beam.scrollS = 0;
    obj->vars.beam.scrollT = 16;
    obj->vars.beam.tintR = 0xFF;
    obj->vars.beam.tintG = 0xFF;
    obj->vars.beam.tintB = 0xFF;
    obj->vars.beam.rollTimer = 0;
    obj->vars.beam.startFrame = gFrameCount;
    switch (target->type) {
        default:
            obj->vars.beam.aimHeight = 50;
            break;
        case 15:
            obj->vars.beam.aimHeight = 100;
            break;
        case 16:
            obj->vars.beam.aimHeight = 75;
            break;
        case 22:
            obj->vars.beam.aimHeight = 220;
            break;
        case 17:
        case 18:
        case 19:
        case 21:
        case 24:
        case 25:
        case 27:
        case 30:
            obj->vars.beam.aimHeight = 150;
            break;
    }
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    return obj;
}

/* Beam update: points from the owner to the target's aim point, stretches to the distance and
 * pulses its red tint; state 2 destroys it. */
void LightningBolt_Update(Object *obj) {
    s32 state = obj->vars.beam.state;
    Object *owner = obj->vars.beam.owner;
    Object *target = obj->vars.beam.target;
    f32 delta[3];
    s32 angles[3];
    f32 pos[3];
    f32 dist;

    switch (state) {
        case 1:
            pos[0] = target->worldPos[0];
            pos[1] = target->worldPos[1] + obj->vars.beam.aimHeight;
            pos[2] = target->worldPos[2];
            dist = Vec3_AimAngles(owner->worldPos, pos, delta, angles);
            obj->worldPos[0] = owner->worldPos[0];
            obj->worldPos[1] = owner->worldPos[1];
            obj->worldPos[2] = owner->worldPos[2];
            obj->rotX = angles[0];
            obj->rotY = angles[1];
            if (--obj->vars.beam.rollTimer <= 0) {
                obj->rotZ = RandRange(0, 0xFFFF);
                obj->vars.beam.rollTimer = RandRange(16, 35);
                obj->vars.beam.frameTicks = RandRange(6, 23);
            }
            obj->scale[2] = dist / 750.0f * 256.0f;
            obj->scale[0] = obj->scale[1] = RandRange(0, 256) + 256.0f;
            obj->vars.beam.tintR = (s32)(sinf((gFrameCount << 12) * 3.1415927f / 32768.0f) * 127.0f) + 0x80;
            break;
        case 2:
            obj->destroy(obj);
            break;
    }
    obj->vars.beam.state = state;
}

/* Glow object (OBJ_TYPE_SPELL_GLOW, MSLOT_SPELL_GLOW) at gPlayerNodePos; kind OBJ_TYPE_LIGHTNING_BOLT selects the image and a
 * pulsing tint. */
#ifdef NON_MATCHING
/* The constant 1 stays in $s2 across the calls. */
Object *SpellGlow_Create(s32 kind) {
    s32 tag = GetAllocTag();
    Object *obj;
    s32 id;
    s32 alpha;

    SetAllocTag(13);
    Resource_LoadModelMode0(MSLOT_SPELL_GLOW, MODEL_UNK_1995, 0, 0);
    id = IMAGE_UNK_2181;
    if (kind == OBJ_TYPE_LIGHTNING_BOLT) {
        id = IMAGE_UNK_1724;
    }
    gSpellGlowImage = Resource_Load(id);
    SetAllocTag(tag);
    obj = Obj_CreateModel(MSLOT_SPELL_GLOW);
    obj->update = SpellGlow_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_SPELL_GLOW;
    obj->draw = (void (*)(Object *))Obj_DrawModelAnimTex;
    obj->priority = 7;
    alpha = 0x50;
    if (kind == OBJ_TYPE_LIGHTNING_BOLT) {
        alpha = 0x80;
    }
    obj->alpha = alpha;
    obj->vars.spellGlow.frameCount = 1;
    obj->timer = obj->vars.spellGlow.frameTicks = 0;
    obj->vars.spellGlow.frame = 0;
    obj->vars.spellGlow.baseAlpha = 0xFF;
    obj->vars.spellGlow.imageList = &gSpellGlowImage;
    obj->vars.spellGlow.state = 0;
    obj->vars.spellGlow.texS = 0;
    obj->vars.spellGlow.texT = 0;
    obj->vars.spellGlow.scrollS = 0;
    obj->vars.spellGlow.scrollT = 0;
    obj->vars.spellGlow.tintR = 0;
    obj->vars.spellGlow.tintG = 0xFF;
    obj->vars.spellGlow.tintB = 0xFF;
    obj->vars.spellGlow.kind = kind;
    obj->vars.spellGlow.startFrame = gFrameCount;
    obj->scale[0] = 512.0f;
    obj->scale[1] = 512.0f;
    obj->scale[2] = 512.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/gfx/effects", SpellGlow_Create);
#endif

/* Glow update: follows gPlayerNodePos; state 1 destroys it. */
void SpellGlow_Update(Object *obj) {
    s32 state = obj->vars.spellGlow.state;

    switch (state) {
        case 0:
            obj->worldPos[0] = gPlayerNodePos[0];
            obj->worldPos[1] = gPlayerNodePos[1];
            obj->worldPos[2] = gPlayerNodePos[2];
            if (obj->vars.spellGlow.kind == OBJ_TYPE_LIGHTNING_BOLT) {
                obj->vars.spellGlow.tintR = (s32)(sinf((gFrameCount << 12) * 3.1415927f / 32768.0f) * 127.0f) + 0x80;
            }
            break;
        case 1:
            obj->destroy(obj);
            break;
    }
    obj->vars.spellGlow.state = state;
}

/* Fills gSpellTargets with up to five live enemies (types 14..31, OBJ_TYPE_BREAKABLE) closer than range to self
 * and within angle (Obj_InView); returns the count. */
s32 Spell_FindEnemies(Object *self, s32 range, s32 angle, s32 arg3) {
    Object **list = gSpellTargets;
    Object *obj;
    s32 count;
    s32 maxRank = 2;

    memset((char *)gSpellTargets, 0, sizeof(gSpellTargets));
    count = 0;
    for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
        if ((IN_RANGE(obj->type, 14, 31) || obj->type == OBJ_TYPE_BREAKABLE) && obj->health > 0 &&
            (obj->type == OBJ_TYPE_BREAKABLE || obj->vars.actor.hold.h[1] < maxRank) && obj->update != Warrior_WaitDialog &&
            Obj_Distance(obj, self, 1, 0) < range && Obj_InView(self, obj, angle, arg3)) {
            if (count >= 5) {
                return count;
            }
            *list++ = obj;
            count++;
        }
    }
    return count;
}

/* Appends objects of type OBJ_TYPE_UNK_3 or OBJ_TYPE_SCENERY to gSpellTargets after count entries, as Spell_FindEnemies. */
s32 Spell_AddObjects(Object *self, s32 range, s32 angle, s32 arg3, s32 count) {
    Object *obj;

    for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
        if ((obj->type == OBJ_TYPE_UNK_3 || obj->type == OBJ_TYPE_SCENERY) && Obj_Distance(obj, self, 1, 0) < range &&
            Obj_InView(self, obj, angle, arg3)) {
            if (count >= 5) {
                return count;
            }
            gSpellTargets[count++] = obj;
        }
    }
    return count;
}

/* Spinning ring (OBJ_TYPE_UNK_81, MSLOT_UNK_111) on the player; copies tint's alpha each frame. */
Object *FireSpellRing_Create(Object *tint) {
    Object *obj = Obj_CreateModel(MSLOT_UNK_111);

    obj->update = FireSpellRing_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_UNK_81;
    obj->draw = (void (*)(Object *))Obj_DrawModelAnimTex;
    obj->alpha = 0xFF;
    obj->scale[0] = 24.0f;
    obj->scale[1] = 24.0f;
    obj->scale[2] = 24.0f;
    obj->worldPos[0] = gPlayer->worldPos[0];
    obj->worldPos[1] = gPlayer->worldPos[1];
    obj->worldPos[2] = gPlayer->worldPos[2];
    obj->timer = obj->vars.fireSpellRing.frameTicks = 10;
    obj->vars.fireSpellRing.imageList = &sFireSpellRingImage;
    obj->vel[0] = 0.0f;
    obj->vel[1] = 0.0f;
    obj->vel[2] = 0.0f;
    obj->rotX = obj->rotY = 0;
    obj->rotZ = 0;
    obj->vars.fireSpellRing.frame = 0;
    obj->vars.fireSpellRing.frameCount = 1;
    obj->vars.fireSpellRing.baseAlpha = 0xFF;
    obj->vars.fireSpellRing.state = 0;
    obj->vars.fireSpellRing.texS = 0;
    obj->vars.fireSpellRing.texT = 0;
    obj->vars.fireSpellRing.scrollS = 0;
    obj->vars.fireSpellRing.scrollT = -16;
    obj->vars.fireSpellRing.startFrame = gFrameCount;
    obj->vars.fireSpellRing.tintR = 0xFF;
    obj->vars.fireSpellRing.tintG = 0xFF;
    obj->vars.fireSpellRing.tintB = 0xFF;
    if (tint != NULL) {
        obj->vars.fireSpellRing.tintSource = tint;
    } else {
        obj->vars.fireSpellRing.tintSource = NULL;
    }
    return obj;
}

/* Ring update: follows the player, spins and ends after 100 frames. */
void FireSpellRing_Update(Object *obj) {
    Object *tint;

    obj->worldPos[0] = gPlayer->worldPos[0];
    obj->worldPos[1] = gPlayer->worldPos[1];
    obj->worldPos[2] = gPlayer->worldPos[2];
    obj->rotY -= 0x600;
    tint = obj->vars.fireSpellRing.tintSource;
    if (tint != NULL) {
        obj->vars.fireSpellRing.tintR = obj->vars.fireSpellRing.tintG = obj->vars.fireSpellRing.tintB = obj->alpha = tint->alpha;
    }
    if (gFrameCount - obj->vars.fireSpellRing.startFrame > 100) {
        obj->destroy(obj);
        if (--gSpellEffectCount <= 0) {
            gSpellEffectCount = 0;
            Resource_FreeTag(13);
        }
    }
}

/* Player effect (OBJ_TYPE_SPELL, update IceSpell_Update) on up to five enemies within 2400 of the player. */
Object *IceSpell_Create(Object *caster) {
    Object *obj;

    Audio_PlaySfxAt(SFX1_UNK_142, 1, 6000.0f, caster->worldPos, 0);
    obj = Obj_CreateGeneric();
    obj->priority = 3;
    obj->update = IceSpell_Update;
    obj->draw = Obj_FollowPlayerNode;
    obj->type = OBJ_TYPE_SPELL;
    obj->attachMtx = &gHercWeaponMtxLocal;
    obj->worldPos[0] = 0.0f;
    obj->worldPos[1] = 0.0f;
    obj->worldPos[2] = 0.0f;
    obj->vars.spell.state = 0;
    obj->vars.spell.ready = 0;
    obj->vars.spell.effectCount = 0;
    obj->vars.spell.endDelay = 4;
    obj->vars.spell.ended = 0;
    obj->vars.spell.liveBlocks = 0;
    obj->vars.spell.startFrame = gFrameCount;
    gSpellTargetCount = Spell_FindEnemies(gPlayer, 2400, 0x10000, 1);
    return obj;
}

/* State machine of IceSpell_Create: 1 links a beam (IceBeam_Create), a pgen and a IceBlock_Create
 * object to every target, 2 runs while the player plays ANIM_HERCULES_CAST_ICE (until animTime reaches
 * 95), 3 ends the effects and waits for the IceBlock_Create objects (liveBlocks) to finish. */
#ifdef NON_MATCHING
/* count and i get swapped saved registers. */
void IceSpell_Update(Object *obj) {
    s32 state = obj->vars.spell.state;
    s32 count = obj->vars.spell.effectCount;
    Object *effect;
    Object *spark;
    s32 i;
    s32 unused[2];

    switch (state) {
        case 0:
            if (obj->vars.spell.ready != 0) {
                state = 1;
            }
            break;
        case 1:
            if (gSpellTargetCount != 0) {
                for (i = 0; i < gSpellTargetCount; i++) {
                    if (count < 15) {
                        effect = IceBeam_Create(obj, gSpellTargets[i]);
                        gSpellEffects[count++] = effect;
                        gSpellEffects[count++] =
                            ParticleGen_Create(10, 0, 0, 70, 5, 0, gSpellTargets[i], (Object *)effect->vars.beam.aimHeight, 300,
                                          100, -300, (void *)8, 12);
                        gSpellEffects[count] = spark = IceBlock_Create(gSpellTargets[i], obj);
                        if (spark != NULL) {
                            count++;
                            obj->vars.spell.liveBlocks++;
                        }
                    }
                }
            }
            gSpellEffects[count++] = SpellGlow_Create(OBJ_TYPE_ICE_BEAM);
            gSpellEffects[count++] = ParticleGen_Create(10, 0, 0, 70, 5, 0, obj, NULL, 300, 100, -300, (void *)8, 12);
            state = 2;
            break;
        case 2:
            if (gPlayer->anim != ANIM_HERCULES_CAST_ICE || gPlayer->animTime >= 95.0f) {
                state = 3;
            }
            break;
        case 3:
            if (obj->vars.spell.ended == 0) {
                obj->vars.spell.ended = 1;
                for (i = 0; i < count; i++) {
                    effect = gSpellEffects[i];
                    switch (effect->type) {
                        case OBJ_TYPE_SPELL_GLOW:
                            effect->vars.spellGlow.state = 1;
                            break;
                        case OBJ_TYPE_ICE_BEAM:
                            effect->vars.beam.state = 2;
                            break;
                        case OBJ_TYPE_PARTICLE_GEN:
                            effect->vars.pgen.state = 3;
                            break;
                        case OBJ_TYPE_ICE_BLOCK:
                            effect->vars.iceBlock.state = 2;
                            break;
                    }
                }
            }
            if (obj->vars.spell.liveBlocks <= 0 && --obj->vars.spell.endDelay <= 0) {
                Resource_FreeTag(13);
                obj->destroy(obj);
            }
            break;
    }
    obj->vars.spell.state = state;
    obj->vars.spell.effectCount = count;
}
#else
INCLUDE_ASM("src/game/gfx/effects", IceSpell_Update);
#endif

/* Object (OBJ_TYPE_ICE_BLOCK, MSLOT_ICE_BLOCK) that fades in on the target. */
Object *IceBlock_Create(Object *target, Object *owner) {
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(13);
    Resource_LoadModelMode0(MSLOT_ICE_BLOCK, MODEL_UNK_1262, 0, 0);
    SetAllocTag(tag);
    obj = Obj_CreateModel(MSLOT_ICE_BLOCK);
    obj->update = IceBlock_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_ICE_BLOCK;
    obj->draw = (void (*)(Object *))Obj_DrawModel;
    obj->priority = 7;
    obj->alpha = 0;
    obj->rotY = RandRange(0, 0xFFFF);
    obj->vars.iceBlock.holdFrames = 140;
    obj->vars.iceBlock.target = target;
    obj->vars.iceBlock.unk_38 = 0;
    obj->vars.iceBlock.state = 1;
    obj->vars.iceBlock.owner = owner;
    obj->vars.iceBlock.fadeStep = 8;
    obj->vars.iceBlock.startFrame = gFrameCount;
    obj->scale[0] = 512.0f;
    obj->scale[1] = 512.0f;
    obj->scale[2] = 512.0f;
    return obj;
}

/* Fades in on the target, setting its unk_28 (at most 170); state 2 counts holdFrames down, then
 * plays SFX1_UNK_141, clears the target's spellStun and destroys itself. */
void IceBlock_Update(Object *obj) {
    s32 state = obj->vars.iceBlock.state;
    Object *target = obj->vars.iceBlock.target;
    Object *owner = obj->vars.iceBlock.owner;

    switch (state) {
        case 1:
            obj->worldPos[0] = target->worldPos[0];
            obj->worldPos[1] = target->worldPos[1];
            obj->worldPos[2] = target->worldPos[2];
            obj->alpha += obj->vars.iceBlock.fadeStep;
            if (obj->alpha >= 0xFF) {
                obj->alpha = 0xFE;
            }
            target->unk_28 = obj->alpha > 170 ? 170 : obj->alpha;
            break;
        case 2:
            if (--obj->vars.iceBlock.holdFrames < 0) {
                if (owner->cooldown != 0) {
                    Audio_PlaySfxAt(SFX1_UNK_141, 1, 6000.0f, gPlayer->worldPos, 0);
                    owner->cooldown = 9;
                }
                owner->vars.spell.liveBlocks--;
                target->vars.actor.spellStun = 0;
                obj->alpha = 0;
                obj->draw = Obj_NoOp;
                obj->destroy(obj);
            }
            break;
    }
    gPlayer->timer = 15;
    obj->vars.iceBlock.state = state;
}

/* Beam object (OBJ_TYPE_ICE_BEAM, MSLOT_ICE_BEAM) from owner to target, as LightningBolt_Create. */
Object *IceBeam_Create(Object *owner, Object *target) {
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(13);
    Resource_LoadModelMode0(MSLOT_ICE_BEAM, MODEL_UNK_1263, 0, 0);
    sIceBeamImage[0] = Resource_Load(IMAGE_UNK_1261);
    SetAllocTag(tag);
    obj = Obj_CreateModel(MSLOT_ICE_BEAM);
    obj->update = IceBeam_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_ICE_BEAM;
    obj->draw = (void (*)(Object *))Obj_DrawModelAnimTex;
    obj->priority = 7;
    obj->alpha = 0xF0;
    obj->vars.beam.owner = owner;
    obj->vars.beam.target = target;
    obj->timer = obj->vars.beam.frameTicks = 0;
    obj->vars.beam.frame = 0;
    obj->vars.beam.frameCount = 1;
    obj->vars.beam.baseAlpha = 0xFF;
    obj->vars.beam.imageList = sIceBeamImage;
    obj->vars.beam.state = 1;
    obj->vars.beam.texS = 0;
    obj->vars.beam.texT = 0;
    obj->vars.beam.scrollS = 0;
    obj->vars.beam.scrollT = 41;
    obj->vars.beam.tintR = 0xFF;
    obj->vars.beam.tintG = 0xFF;
    obj->vars.beam.tintB = 0xFF;
    obj->vars.beam.rollTimer = 0;
    obj->vars.beam.startFrame = gFrameCount;
    switch (target->type) {
        default:
            obj->vars.beam.aimHeight = 50;
            break;
        case 15:
            obj->vars.beam.aimHeight = 100;
            break;
        case 16:
            obj->vars.beam.aimHeight = 75;
            break;
        case 17:
        case 18:
        case 19:
        case 21:
        case 22:
        case 24:
        case 25:
        case 27:
        case 30:
            obj->vars.beam.aimHeight = 150;
            break;
    }
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    return obj;
}

/* Beam update of IceBeam_Create. */
void IceBeam_Update(Object *obj) {
    s32 state = obj->vars.beam.state;
    Object *owner = obj->vars.beam.owner;
    Object *target = obj->vars.beam.target;
    f32 delta[3];
    s32 angles[3];
    f32 pos[3];
    f32 dist;

    switch (state) {
        case 1:
            pos[0] = target->worldPos[0];
            pos[1] = target->worldPos[1] + obj->vars.beam.aimHeight;
            pos[2] = target->worldPos[2];
            dist = Vec3_AimAngles(owner->worldPos, pos, delta, angles) / 750.0f;
            obj->worldPos[0] = owner->worldPos[0];
            obj->worldPos[1] = owner->worldPos[1];
            obj->worldPos[2] = owner->worldPos[2];
            obj->rotX = angles[0];
            obj->rotY = angles[1];
            obj->vars.beam.rollTimer--;
            obj->scale[0] = obj->scale[1] = 256.0f;
            obj->vars.beam.tintR = 0xFF;
            obj->scale[2] = dist * 256.0f;
            break;
        case 2:
            obj->destroy(obj);
            break;
    }
    obj->vars.beam.state = state;
}

/* Expanding shock-wave object (OBJ_TYPE_SHOCKWAVE, MSLOT_SHOCKWAVE) with a sound emitter, at the caster. */
Object *Shockwave_Create(Object *caster) {
    f32 pos[3];
    Object *obj;
    s32 tag;
    s32 i;

    pos[0] = caster->worldPos[0];
    pos[1] = caster->worldPos[1];
    pos[2] = caster->worldPos[2];
    gSpellEffectCount = 0;
    for (i = 0; i < 1; i++) {
        tag = GetAllocTag();
        SetAllocTag(13);
        Resource_LoadModelMode0(MSLOT_SHOCKWAVE, MODEL_UNK_796_COPY, 0, 0);
        sShockwaveImage[0] = Resource_Load(IMAGE_UNK_797_COPY);
        SetAllocTag(tag);
        obj = Obj_CreateModel(MSLOT_SHOCKWAVE);
        obj->update = Shockwave_Update;
        obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
        obj->type = OBJ_TYPE_SHOCKWAVE;
        obj->draw = (void (*)(Object *))Obj_DrawModelAnimTex;
        obj->scale[0] = 3.0f;
        obj->scale[1] = 3.0f;
        obj->scale[2] = 3.0f;
        obj->alpha = 0xFF;
        obj->worldPos[0] = pos[0];
        obj->worldPos[1] = pos[1] + (i + 1) * 50;
        obj->worldPos[2] = pos[2];
        obj->vars.shockwave.maxSize = 90;
        obj->vel[0] = 0.0f;
        obj->vel[1] = 0.0f;
        obj->vel[2] = 0.0f;
        obj->rotX = obj->rotY = 0;
        obj->rotZ = 0;
        obj->timer = obj->vars.shockwave.frameTicks = 10;
        obj->vars.shockwave.frame = 0;
        obj->vars.shockwave.frameCount = 1;
        obj->vars.shockwave.baseAlpha = 0xFF;
        obj->vars.shockwave.imageList = sShockwaveImage;
        obj->vars.shockwave.texS = 0;
        obj->vars.shockwave.texT = 0;
        obj->vars.shockwave.scrollS = 0;
        obj->vars.shockwave.scrollT = -8;
        obj->vars.shockwave.tintR = 0xFF;
        obj->vars.shockwave.tintG = 0xFF;
        obj->vars.shockwave.tintB = 0xFF;
        obj->sound = SoundEmitter_Create(SFX0_UNK_21, 0, 0);
        gSpellEffectCount++;
    }
    return obj;
}

/* Shock-wave update: grows, shakes the screen and fades until its size passes maxSize. */
void Shockwave_Update(Object *obj) {
    Object *sound;

    obj->scale[0] += 5.2f;
    obj->scale[1] += 2.0f;
    obj->scale[2] = obj->scale[0];
    ScreenShake(10);
    if (obj->vars.shockwave.maxSize < obj->scale[0]) {
        sound = obj->sound;
        sound->destroy(sound);
        obj->destroy(obj);
        if (--gSpellEffectCount <= 0) {
            gSpellEffectCount = 0;
        }
    } else {
        obj->alpha = obj->vars.shockwave.baseAlpha - (s32)(obj->vars.shockwave.baseAlpha * (obj->scale[0] / obj->vars.shockwave.maxSize));
    }
}

/* As Shockwave_Update without the screen shake or the gSpellEffectCount count. */
void CyclopsShockwave_Update(Object *obj) {
    Object *sound;

    obj->scale[0] += 5.2f;
    obj->scale[1] += 2.0f;
    obj->scale[2] = obj->scale[0];
    if (obj->vars.shockwave.maxSize < obj->scale[0]) {
        sound = obj->sound;
        sound->destroy(sound);
        obj->destroy(obj);
    } else {
        obj->alpha = obj->vars.shockwave.baseAlpha - (s32)(obj->vars.shockwave.baseAlpha * (obj->scale[0] / obj->vars.shockwave.maxSize));
    }
}

/* Column object (OBJ_TYPE_FIRE_SPELL, MSLOT_FIRE_SPELL) at the caster plus a FireSpellRing_Create ring. */
Object *FireSpell_Create(Object *caster) {
    f32 pos[3];
    Object *obj;
    s32 tag;
    s32 i;

    pos[0] = caster->worldPos[0];
    pos[1] = caster->worldPos[1];
    pos[2] = caster->worldPos[2];
    gSpellEffectCount = 0;
    for (i = 0; i < 1; i++) {
        tag = GetAllocTag();
        SetAllocTag(13);
        Resource_LoadModelMode0(MSLOT_FIRE_SPELL, MODEL_UNK_930, 0, 0);
        sFireSpellImages[0] = Resource_Load(IMAGE_UNK_1030);
        sFireSpellImages[1] = Resource_Load(IMAGE_UNK_1031);
        sFireSpellImages[2] = Resource_Load(IMAGE_UNK_1032);
        sFireSpellImages[3] = Resource_Load(IMAGE_UNK_1033);
        sFireSpellImages[4] = Resource_Load(IMAGE_UNK_1034);
        Resource_LoadModelMode0(MSLOT_UNK_111, MODEL_UNK_1498, 0, 0);
        sFireSpellRingImage = Resource_Load(IMAGE_UNK_931);
        SetAllocTag(tag);
        obj = Obj_CreateModel(MSLOT_FIRE_SPELL);
        obj->update = FireSpell_Update;
        obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
        obj->type = OBJ_TYPE_FIRE_SPELL;
        obj->priority = 7;
        obj->draw = (void (*)(Object *))Obj_DrawModelAnimTex;
        obj->scale[0] = 3.0f;
        obj->scale[2] = 3.0f;
        obj->alpha = 0xFF;
        obj->scale[1] = 50.0f;
        obj->worldPos[0] = pos[0];
        obj->worldPos[1] = pos[1] + (i + 1);
        obj->worldPos[2] = pos[2];
        obj->vars.fireSpell.maxWidth = 90;
        obj->vel[0] = 0.0f;
        obj->vel[1] = 0.0f;
        obj->vel[2] = 0.0f;
        obj->rotX = obj->rotY = 0;
        obj->rotZ = 0;
        obj->timer = obj->vars.fireSpell.frameTicks = 5;
        obj->vars.fireSpell.frame = 0;
        obj->vars.fireSpell.frameCount = 5;
        obj->vars.fireSpell.baseAlpha = 0xFF;
        obj->vars.fireSpell.imageList = sFireSpellImages;
        obj->vars.fireSpell.state = 0;
        obj->vars.fireSpell.stateFrame = gFrameCount;
        obj->vars.fireSpell.minHeight = 6;
        obj->vars.fireSpell.texS = 0;
        obj->vars.fireSpell.texT = 0;
        obj->vars.fireSpell.scrollS = 0;
        obj->vars.fireSpell.scrollT = 0;
        obj->vars.fireSpell.tintR = 0xFF;
        obj->vars.fireSpell.tintG = 0xFF;
        obj->vars.fireSpell.tintB = 0xFF;
        gSpellEffectCount++;
    }
    FireSpellRing_Create(obj);
    gSpellEffectCount++;
    Audio_PlaySfxAt(SFX2_UNK_24, 2, 7000.0f, caster->worldPos, 0);
    return obj;
}

/* Column update: widens until maxWidth, holds 50 frames, then shrinks and frees alloc tag 13. */
void FireSpell_Update(Object *obj) {
    switch (obj->vars.fireSpell.state) {
        case 0:
            obj->scale[2] = obj->scale[0] += 3.0f;
            obj->alpha = obj->vars.fireSpell.baseAlpha - (s32)(obj->vars.fireSpell.baseAlpha * (obj->vars.fireSpell.minHeight / obj->scale[1]));
            if (obj->vars.fireSpell.maxWidth < obj->scale[0]) {
                obj->vars.fireSpell.state = 1;
                obj->vars.fireSpell.stateFrame = gFrameCount;
            }
            break;
        case 1:
            obj->alpha = obj->vars.fireSpell.baseAlpha - (s32)(obj->vars.fireSpell.baseAlpha * (obj->vars.fireSpell.minHeight / obj->scale[1]));
            if (gFrameCount - obj->vars.fireSpell.stateFrame > 50) {
                obj->vars.fireSpell.state = 2;
                obj->vars.fireSpell.stateFrame = gFrameCount;
            }
            break;
        case 2:
            obj->scale[1] -= 2.0f;
            if (obj->scale[1] <= obj->vars.fireSpell.minHeight) {
                obj->scale[1] = obj->vars.fireSpell.minHeight;
                obj->destroy(obj);
                if (--gSpellEffectCount <= 0) {
                    gSpellEffectCount = 0;
                    Resource_FreeTag(13);
                }
            }
            obj->alpha = obj->vars.fireSpell.baseAlpha - (s32)(obj->vars.fireSpell.baseAlpha * (obj->vars.fireSpell.minHeight / obj->scale[1]));
            break;
    }
    obj->rotY += 0x500;
}

/* Creates the weather object (OBJ_TYPE_WEATHER): snow (kind 0) or rain streaks (kind 1), its drift,
 * and the 15 x 15 grid of cells around the camera with random heights. */
void Weather_Create(s32 state, f32 *vel, s32 kind, s32 intensity) {
    f32 (*cell)[3];
    s32 i;
    s32 j;
    s32 x;
    s32 z;
    Object *obj;
    f32 scale;
    u8 *buf;
    f32 fx;
    s32 opaque;

    cell = sWeatherCells = malloc(15 * 15 * sizeof(f32[3]));
    for (i = 0, x = -1005; i < 15; i++, x += 134) {
        for (j = 0, fx = x, z = -1005; j < 15; j++, z += 134) {
            s32 shift;

            (*cell)[0] = fx;
            shift = RandRange(1, 16);
            (*cell)[1] = (s32)(((u32)Rand() >> shift) & 0x7FF) - 400;
            (*cell)[2] = z;
            cell++;
        }
    }
    gWeatherDrift[0] = vel[0];
    gWeatherDrift[1] = vel[1];
    gWeatherState = state;
    gWeatherDrift[2] = vel[2];

    opaque = 0xFF;
    obj = Obj_CreateGeneric();
    obj->priority = 8;
    obj->update = Weather_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_WEATHER;
    obj->draw = Obj_NoOp;
    obj->alpha = opaque;
    obj->worldPos[0] = 0.0f;
    obj->worldPos[1] = 0.0f;
    obj->worldPos[2] = 0.0f;
    obj->vel[0] = gWeatherDrift[0];
    obj->vel[1] = gWeatherDrift[1];
    obj->vel[2] = gWeatherDrift[2];
    obj->rotY = 0;
    obj->rotX = 0;
    obj->rotZ = 0;
    obj->vars.weather.fadeStep = 0;
    obj->vars.weather.kind = kind;
    obj->vars.weather.targetIntensity = gSectorWeather;
    obj->vars.weather.settleFrames = 2;
    if (kind == 0) {
        obj->image = Resource_Load(IMAGE_UNK_1674);
        obj->vars.weather.r = opaque;
        obj->vars.weather.g = opaque;
        obj->vars.weather.b = opaque;
        scale = 2.0f * gSectorWeather / 255.0f;
        obj->scale[0] = scale;
        obj->scale[1] = scale;
        obj->scale[2] = scale;
    } else {
        obj->image = Resource_Load(IMAGE_UNK_1673);
        obj->vars.weather.r = 0xC4;
        obj->vars.weather.g = 0xC4;
        obj->vars.weather.b = opaque;
        scale = 1.5f;
        obj->scale[0] = scale;
        obj->scale[1] = scale;
        obj->scale[2] = scale;
    }
    obj->vars.weather.fadeTicks = 10;
    obj->timer = 10;
    buf = malloc(28800);
    memset(buf, 0, 28800);
    obj->vars.weather.vtxBuf = (Vtx *)buf;
    switch (state) {
        case 0:
            obj->vars.weather.intensity = 0;
            break;
        case 2:
            obj->vars.weather.intensity = intensity;
            break;
        case 1:
            obj->vars.weather.intensity = gSectorWeather;
            break;
    }
}

/* Sets the weather state (3 keeps it) and, when vel is given, the drift velocity. */
void Weather_SetState(s32 state, f32 *vel) {
    if (state != 3) {
        gWeatherState = state;
    }
    if (vel != NULL) {
        gWeatherDrift[0] = vel[0];
        gWeatherDrift[1] = vel[1];
        gWeatherDrift[2] = vel[2];
    }
}

/* Weather update: in areas 8 and 9 the drift turns with a rotating wind; the intensity fades by 2
 * per timer tick towards the sector's gSectorWeather; drawn by Weather_Draw while not off. */
void Weather_Update(Object *obj) {
    f32 vel[3];
    f32 speed;
    s32 target;

    switch (gCurrentArea) {
        case AREA_ALPSIUS:
            if (obj->vars.weather.kind == 0) {
                speed = -100.0f - obj->vars.weather.intensity * 200.0f / 255.0f;
            } else {
                speed = -300.0f;
            }
            vel[1] = speed;
            vel[0] = speed * sinf(sWeatherWindAngle * 3.1415927f / 32768.0f);
            vel[2] = speed * cosf(sWeatherWindAngle * 3.1415927f / 32768.0f);
            Weather_SetState(3, vel);
            sWeatherWindAngle = (sWeatherWindAngle + 0x40) & 0xFFFF;
            break;
        case AREA_SMPASS:
            if (obj->vars.weather.kind == 0) {
                speed = -100.0f - obj->vars.weather.intensity * 200.0f / 255.0f;
            } else {
                speed = -300.0f;
            }
            vel[1] = speed;
            vel[0] = speed * sinf(sWeatherWindAngle * 3.1415927f / 32768.0f);
            vel[2] = speed * cosf(sWeatherWindAngle * 3.1415927f / 32768.0f);
            Weather_SetState(3, vel);
            sWeatherWindAngle = (sWeatherWindAngle + 10) & 0xFFFF;
            break;
    }

    obj->vars.weather.targetIntensity = gSectorWeather;
    if (gSectorWeather != obj->vars.weather.intensity) {
        gWeatherState = 2;
        if (obj->vars.weather.targetIntensity > obj->vars.weather.intensity) {
            obj->vars.weather.fadeStep = 2;
        } else {
            obj->vars.weather.fadeStep = -2;
        }
    } else {
        obj->vars.weather.fadeStep = 0;
    }
    obj->vel[0] = gWeatherDrift[0];
    obj->vel[1] = gWeatherDrift[1];
    obj->vel[2] = gWeatherDrift[2];

    switch (gWeatherState) {
        case 0:
            obj->vars.weather.intensity = 0;
            break;
        case 1:
            obj->vars.weather.intensity = gSectorWeather;
            break;
        case 2:
            if (Obj_TickTimer(obj)) {
                obj->timer = obj->vars.weather.fadeTicks;
                obj->vars.weather.intensity += obj->vars.weather.fadeStep;
                if (obj->vars.weather.fadeStep > 0) {
                    target = obj->vars.weather.targetIntensity;
                    if (obj->vars.weather.intensity >= target) {
                        obj->vars.weather.intensity = target;
                        gWeatherState = 1;
                    }
                } else {
                    target = obj->vars.weather.targetIntensity;
                    if (obj->vars.weather.intensity <= target) {
                        obj->vars.weather.intensity = target;
                        if (target == 0) {
                            gWeatherState = 0;
                        } else {
                            gWeatherState = 1;
                        }
                    }
                }
            }
            break;
    }

    if (gWeatherState == 0) {
        obj->draw = Obj_NoOp;
    } else {
        Obj_SavePos(obj);
        obj->draw = (void (*)(Object *))Weather_Draw;
        if (gPauseScreen == 0) {
            Obj_ApplyVelocity(obj);
        }
    }
    if (obj->vars.weather.kind == 0) {
        obj->scale[0] = obj->vars.weather.intensity * 2.0f / 255.0f;
        obj->scale[1] = obj->vars.weather.intensity * 2.0f / 255.0f;
        obj->scale[2] = obj->vars.weather.intensity * 2.0f / 255.0f;
    }
}

/* Draws the weather: a textured quad for each of the 225 cells in front of the camera, the
 * cells drifting with the object's velocity and the camera and wrapping around it. */
#ifdef NON_MATCHING
/* Register allocation differs (the vertex pointer and cell loop). */
s32 Weather_Draw(Object *obj) {
    f32 rot[3][3];
    f32 rotZ[3][3];
    f32 v[3];
    f32 scale[3];
    f32 camDelta[3];
    s16 quad[4][2];
    s32 screenA[4];
    s32 screenB[4];
    f32 world[3];
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 sMax;
    s32 tMax;
    Vtx *vtx;
    RscImage *image;
    s32 width;
    s32 height;
    f32 (*cell)[3];
    f32 cx;
    f32 cz;
    f32 halfW;
    f32 halfH;
    s32 i;
    s32 x;
    s32 y;
    s32 z;

    vtx = obj->vars.weather.vtxBuf + (gFrameCount & 1) * 900;
    Obj_SetDrawState(obj);
    r = obj->vars.weather.r;
    g = obj->vars.weather.g;
    b = obj->vars.weather.b;
    camDelta[0] = camDelta[1] = camDelta[2] = 0.0f;
    a = obj->vars.weather.intensity;
    if (obj->vars.weather.settleFrames != 0) {
        obj->vars.weather.settleFrames--;
    } else if (gPauseScreen == 0) {
        camDelta[0] = -(gCamera->worldPos[0] - gCamera->prevPos[0]);
        camDelta[1] = -(gCamera->worldPos[1] - gCamera->prevPos[1]);
        camDelta[2] = -(gCamera->worldPos[2] - gCamera->prevPos[2]);
    }
    Mtx3_Identity(rot);
    v[0] = v[1] = v[2] = 0.0f;
    scale[0] = scale[1] = scale[2] = 1.0f;
    RotMat_Load(v, rot, 0, scale);

    image = rsc_get_data(obj->image);
    width = image->width;
    height = image->height;
    gDPPipeSync(gDisplayListHead++);
    switch (image->depth) {
        case 16:
            gDPLoadTextureBlock(gDisplayListHead++, image->texels, G_IM_FMT_RGBA, G_IM_SIZ_16b,
                                width, height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK,
                                G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
            break;
        case 32:
            gDPLoadTextureBlock(gDisplayListHead++, image->texels, G_IM_FMT_RGBA, G_IM_SIZ_32b,
                                width, height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK,
                                G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
            break;
    }

    cx = sinf(gCamera->rotY * 3.1415927f / 32768.0f) * 1000.0f;
    cz = cosf(gCamera->rotY * 3.1415927f / 32768.0f) * 1000.0f;
    if (obj->vars.weather.kind == 1) {
        /* streaks: turn the quad along the on-screen direction of motion */
        world[0] = obj->worldPos[0] + gCamera->worldPos[0];
        world[1] = obj->worldPos[1] + gCamera->worldPos[1];
        world[2] = obj->worldPos[2] + gCamera->worldPos[2];
        WorldToScreen(world, screenA);
        world[0] = obj->prevPos[0] + gCamera->worldPos[0];
        world[1] = obj->prevPos[1] + gCamera->worldPos[1];
        world[2] = obj->prevPos[2] + gCamera->worldPos[2];
        WorldToScreen(world, screenB);
        obj->rotZ = atan2s(screenB[0] - screenA[0], screenB[1] - screenA[1]) & 0xFFFF;
    }

    halfW = width >> 1;
    halfH = height >> 1;
    if (obj->rotZ != 0) {
        v[0] = halfW * obj->scale[0];
        v[1] = halfH * obj->scale[1];
        v[2] = 0.0f;
        Mtx3_Identity(rot);
        Mtx3_RotateZ(rotZ, rot, obj->rotZ * 3.1415927f / 32768.0f);
        for (i = 0; i < 4; i++) {
            switch (i) {
                case 2:
                    v[1] = -v[1];
                    break;
                case 1:
                case 3:
                    v[0] = -v[0];
                    break;
            }
            quad[i][0] = v[0] * rotZ[0][0] + v[1] * rotZ[0][1];
            quad[i][1] = v[0] * rotZ[1][0] + v[1] * rotZ[1][1];
        }
    } else {
        x = halfW * obj->scale[0];
        y = halfH * obj->scale[1];
        quad[0][0] = x;
        quad[1][0] = -x;
        quad[2][0] = -x;
        quad[3][0] = x;
        quad[0][1] = y;
        quad[1][1] = y;
        quad[2][1] = -y;
        quad[3][1] = -y;
    }

    cell = sWeatherCells;
    sMax = width << 6;
    tMax = height << 6;
    for (i = 0; i < 15 * 15; i++, cell++) {
        (*cell)[0] += camDelta[0] + obj->worldPos[0];
        (*cell)[1] += camDelta[1] + obj->worldPos[1];
        (*cell)[2] += camDelta[2] + obj->worldPos[2];
        Mtx3_MulVec(v, gViewRot, *cell);
        if ((*cell)[0] < cx + -1005.0f) {
            (*cell)[0] += 2010.0f;
        } else if ((*cell)[0] > cx + 1005.0f) {
            (*cell)[0] -= 2010.0f;
        }
        if ((*cell)[2] < cz + -1005.0f) {
            (*cell)[2] += 2010.0f;
        } else if ((*cell)[2] > cz + 1005.0f) {
            (*cell)[2] -= 2010.0f;
        }
        if ((*cell)[1] < 0.0f + -400.0f) {
            (*cell)[1] = (s32)((Rand() & 0x1FF) + 800) + 0.0f;
        } else if ((*cell)[1] > 0.0f + 1312.0f) {
            (*cell)[1] = (s32)((Rand() & 0x1FF) - 400) + 0.0f;
        }
        z = v[2];
        x = v[0];
        y = v[1];
        if (v[2] < fabsf(v[0]) || v[2] < fabsf(v[1]) || v[2] < 32.0f) {
            continue;
        }
        vtx[0].v.ob[0] = quad[2][0] + x;
        vtx[0].v.ob[1] = quad[2][1] + y;
        vtx[0].v.ob[2] = z;
        vtx[0].v.tc[0] = 0;
        vtx[0].v.tc[1] = 0;
        vtx[0].v.cn[0] = r;
        vtx[0].v.cn[1] = g;
        vtx[0].v.cn[2] = b;
        vtx[0].v.cn[3] = a;
        vtx[1].v.ob[0] = quad[3][0] + x;
        vtx[1].v.ob[1] = quad[3][1] + y;
        vtx[1].v.ob[2] = z;
        vtx[1].v.tc[0] = sMax;
        vtx[1].v.tc[1] = 0;
        vtx[1].v.cn[0] = r;
        vtx[1].v.cn[1] = g;
        vtx[1].v.cn[2] = b;
        vtx[1].v.cn[3] = a;
        vtx[2].v.ob[0] = quad[0][0] + x;
        vtx[2].v.ob[1] = quad[0][1] + y;
        vtx[2].v.ob[2] = z;
        vtx[2].v.tc[0] = sMax;
        vtx[2].v.tc[1] = tMax;
        vtx[2].v.cn[0] = r;
        vtx[2].v.cn[1] = g;
        vtx[2].v.cn[2] = b;
        vtx[2].v.cn[3] = a;
        vtx[3].v.ob[0] = quad[1][0] + x;
        vtx[3].v.ob[1] = quad[1][1] + y;
        vtx[3].v.ob[2] = z;
        vtx[3].v.tc[0] = 0;
        vtx[3].v.tc[1] = tMax;
        vtx[3].v.cn[0] = r;
        vtx[3].v.cn[1] = g;
        vtx[3].v.cn[2] = b;
        vtx[3].v.cn[3] = a;
        gSPVertex(gDisplayListHead++, vtx, 4, 0);
        gSP1Quadrangle(gDisplayListHead++, 0, 3, 2, 1, 0);
        vtx += 4;
    }
    obj->worldPos[0] = 0.0f;
    obj->worldPos[1] = 0.0f;
    obj->worldPos[2] = 0.0f;
    TexState_Set(-1);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/gfx/effects", Weather_Draw);
#endif

/* Creates model layer slot (MSLOT_WARP_LAYER0..3) 200 above pos; its alpha pulses at its own rate. */
Object *WarpFx_CreateLayer(f32 *pos, s32 slot) {
    Object *obj;
    s32 spin;

    switch (slot) {
        case MSLOT_WARP_LAYER0:
            Resource_LoadModelMode0(MSLOT_WARP_LAYER0, MODEL_WARP_LAYER0, 0, 0);
            spin = 8;
            break;
        case MSLOT_WARP_LAYER1:
            Resource_LoadModelMode0(MSLOT_WARP_LAYER1, MODEL_WARP_LAYER1, 0, 0);
            spin = 0;
            break;
        case MSLOT_WARP_LAYER2:
            Resource_LoadModelMode0(MSLOT_WARP_LAYER2, MODEL_WARP_LAYER2, 0, 0);
            spin = 11;
            break;
        case MSLOT_WARP_LAYER3:
            Resource_LoadModelMode0(MSLOT_WARP_LAYER3, MODEL_WARP_LAYER3, 0, 0);
            spin = -6;
            break;
    }
    obj = Obj_CreateModel(slot);
    obj->update = WarpFx_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_WARP_FX;
    obj->draw = (void (*)(Object *))Obj_DrawModel;
    obj->alpha = 0xFF;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    obj->worldPos[0] = pos[0];
    obj->worldPos[1] = pos[1] + 200.0f;
    obj->worldPos[2] = pos[2];
    obj->vel[0] = 0.0f;
    obj->vel[1] = 0.0f;
    obj->vel[2] = 0.0f;
    obj->rotY = 0;
    obj->rotX = 0;
    obj->rotZ = 0;
    obj->vars.texTurn.tickPeriod = 0;
    obj->timer = 0;
    obj->vars.texTurn.lastFrame = 0;
    obj->vars.texTurn.texAngle = 0;
    obj->vars.texTurn.texTurn = 0x100;
    obj->vars.texTurn.pulseShift = spin;
    return obj;
}

/* Creates the four layers MSLOT_WARP_LAYER0..3 at pos. */
void WarpFx_Create(f32 *pos) {
    WarpFx_CreateLayer(pos, MSLOT_WARP_LAYER0);
    WarpFx_CreateLayer(pos, MSLOT_WARP_LAYER1);
    WarpFx_CreateLayer(pos, MSLOT_WARP_LAYER2);
    WarpFx_CreateLayer(pos, MSLOT_WARP_LAYER3);
}


/* Faces the camera, pulses its alpha by pulseShift, and turns the texture coordinates of its
 * model by angle texTurn around the texture centre, once per frame whenever its timer fires. */
void WarpFx_Update(Object *obj) {
    f32 m[4][4];
    f32 in[3] = { 0.0f, 0.0f, 0.0f };
    f32 out[3];
    ModelHeader *model;
    u8 *texData;
    s32 sBits;
    s32 tBits;
    Vtx *vtx;
    s32 count;
    s32 halfW;
    s32 halfH;
    s32 angle;
    s32 i;

    obj->rotY =
        atan2s(obj->worldPos[0] - gCamera->worldPos[0], obj->worldPos[2] - gCamera->worldPos[2]) & 0xFFFF;
    if (obj->vars.texTurn.pulseShift > 0) {
        obj->alpha = MulSin(0x30, gFrameCount << obj->vars.texTurn.pulseShift) + 0x30;
    } else if (obj->vars.texTurn.pulseShift < 0) {
        obj->alpha = MulCos(0x30, gFrameCount << ABS(obj->vars.texTurn.pulseShift)) + 0x30;
    }
    if (Obj_TickTimer(obj)) {
        obj->timer = obj->vars.texTurn.tickPeriod;
        if (obj->vars.texTurn.lastFrame != gFrameCount) {
            obj->vars.texTurn.lastFrame = gFrameCount;
            model = rsc_get_data(gModelSlotRsc[obj->vid]);
            angle = obj->vars.texTurn.texTurn;
            texData = model->textures->data;
            count = model->vtxCount;
            vtx = model->vertices;
            sBits = texData[2];
            tBits = texData[3];
            obj->vars.texTurn.texAngle = angle;
            halfW = 1 << sBits;
            halfW >>= 1;
            halfH = 1 << tBits;
            halfH >>= 1;
            mtxf_rotate_y(m, angle * 3.1415927f / 32768.0f);
            for (i = 0; i < count; i++, vtx++) {
                in[0] = vtx->v.tc[0] / 64.0f - halfW;
                in[2] = vtx->v.tc[1] / 64.0f - halfH;
                out[0] = in[0] * m[0][0] + in[2] * m[2][0];
                out[2] = in[0] * m[0][2] + in[2] * m[2][2];
                vtx->v.tc[0] = (out[0] + halfW) * 64.0f;
                vtx->v.tc[1] = (out[2] + halfH) * 64.0f;
            }
        }
    }
}

/* Draws the sprite with a small orange glow. */
void Sprite_DrawGlow(Object *obj) {
    u8 color[4];

    Draw3DSpriteTex32x32x32Max(obj);
    color[0] = 0xFF;
    color[1] = 0x10;
    color[2] = 0;
    color[3] = 0xFF;
    DrawGourBall(obj->worldPos, color, 6, 0, 1.0f);
}

/* Creates a flame sprite at (x, y, z), width w and height h (100 when below 1); big flames use
 * frames 0x38C..0x393 in ICON_FIRE_BIG_0..7, small ones 0x394..0x39B in ICON_FIRE_0..7. */
#ifdef NON_MATCHING
/* Float scheduling of the size computations differs (as in the actor creators). */
Object *Fire_Create(f32 x, f32 y, f32 z, s32 w, s32 h, s32 arg5, s32 arg6, s32 big) {
    Object *obj;
    f32 fw;
    f32 fh;
    f32 a;
    f32 b;

    fw = w;
    fh = h;
    if (fw < 1.0f) {
        fw = 100.0f;
    }
    if (fh < 1.0f) {
        fh = 100.0f;
    }
    if (big && gIconTable[ICON_FIRE_BIG_0] == 0) {
        gIconTable[ICON_FIRE_BIG_0] = Resource_Load(IMAGE_UNK_908);
        gIconTable[ICON_FIRE_BIG_1] = Resource_Load(IMAGE_UNK_909);
        gIconTable[ICON_FIRE_BIG_2] = Resource_Load(IMAGE_UNK_910);
        gIconTable[ICON_FIRE_BIG_3] = Resource_Load(IMAGE_UNK_911);
        gIconTable[ICON_FIRE_BIG_4] = Resource_Load(IMAGE_UNK_912);
        gIconTable[ICON_FIRE_BIG_5] = Resource_Load(IMAGE_UNK_913);
        gIconTable[ICON_FIRE_BIG_6] = Resource_Load(IMAGE_UNK_914);
        gIconTable[ICON_FIRE_BIG_7] = Resource_Load(IMAGE_UNK_915);
    } else if (gIconTable[ICON_FIRE_0] == 0) {
        gIconTable[ICON_FIRE_0] = Resource_Load(IMAGE_UNK_916);
        gIconTable[ICON_FIRE_1] = Resource_Load(IMAGE_UNK_917);
        gIconTable[ICON_FIRE_2] = Resource_Load(IMAGE_UNK_918);
        gIconTable[ICON_FIRE_3] = Resource_Load(IMAGE_UNK_919);
        gIconTable[ICON_FIRE_4] = Resource_Load(IMAGE_UNK_920);
        gIconTable[ICON_FIRE_5] = Resource_Load(IMAGE_UNK_921);
        gIconTable[ICON_FIRE_6] = Resource_Load(IMAGE_UNK_922);
        gIconTable[ICON_FIRE_7] = Resource_Load(IMAGE_UNK_923);
    }
    obj = Obj_CreateGeneric();
    obj->type = OBJ_TYPE_FIRE;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    obj->update = Sprite_Animate;
    obj->priority = 2;
    obj->draw = Draw3DSpriteTex32x32x32Max;
    if (big) {
        obj->image = gIconTable[ICON_FIRE_BIG_0];
    } else {
        obj->image = gIconTable[ICON_FIRE_0];
    }
    obj->alpha = 0xFF;
    if (big) {
        fw /= 10.0f;
        fh /= 10.0f;
        a = fw / 15.0f;
        b = 12.0f;
    } else {
        fw /= 20.0f;
        fh /= 20.0f;
        a = fw / 7.5f;
        b = 6.0f;
    }
    obj->scale[0] = fw;
    obj->scale[1] = fh;
    obj->vars.fire.hurtRadius = a * 80.0f;
    obj->vars.fire.hurtHeight = fh / b * 150.0f;
    obj->vars.fire.r = 0xFF;
    obj->vars.fire.g = 0xFF;
    obj->vars.fire.b = 0xFF;
    obj->vars.fire.a = 0xFF;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->scale[2] = 1.0f;
    obj->vars.fire.cullRange = (gCurrentArea == AREA_PORTICUS) ? 20000 : 12000;
    obj->vars.fire.bottomOrigin = 1;
    obj->vars.fire.worldAligned = arg6;
    if (big) {
        obj->vars.fire.frame = RandRange(0, 7) + ICON_FIRE_BIG_0;
        obj->vars.fire.firstFrame = ICON_FIRE_BIG_0;
        obj->vars.fire.lastFrame = ICON_FIRE_BIG_7;
    } else {
        obj->vars.fire.frame = RandRange(0, 7) + ICON_FIRE_0;
        obj->vars.fire.firstFrame = ICON_FIRE_0;
        obj->vars.fire.lastFrame = ICON_FIRE_7;
    }
    obj->vars.fire.oneShot = 0;
    if (arg5 != 0) {
        obj->vars.fire.frameTicks = arg5;
    } else {
        obj->vars.fire.frameTicks = 4;
    }
    return obj;
}
#else
INCLUDE_ASM("src/game/gfx/effects", Fire_Create);
#endif

/* Animates the sprite and grows it by unk_134 per frame. */
void Spark_Update(Object *obj) {
    Sprite_Animate(obj);
    obj->scale[0] += obj->unk_134;
    obj->scale[1] += obj->unk_134;
    obj->scale[2] += obj->unk_134;
}

/* Draws the sprite with a pale blue glow. */
void Spark_Draw(Object *obj) {
    u8 color[4];

    Draw3DSpriteTex32x32x32Max(obj);
    color[0] = 0xF0;
    color[1] = 0xF0;
    color[2] = 0xFF;
    color[3] = 0xFF;
    DrawGourBall(obj->worldPos, color, 12, 0, 1.0f);
}

/* Creates a growing animated sprite at (x, y, z): frames 0x509..0x510 in ICON_SPARK_0..7. */
Object *Spark_Create(f32 x, f32 y, f32 z) {
    Object *obj;

    if (gIconTable[ICON_SPARK_0] == 0) {
        gIconTable[ICON_SPARK_0] = Resource_Load(IMAGE_UNK_1289);
        gIconTable[ICON_SPARK_1] = Resource_Load(IMAGE_UNK_1290);
        gIconTable[ICON_SPARK_2] = Resource_Load(IMAGE_UNK_1291);
        gIconTable[ICON_SPARK_3] = Resource_Load(IMAGE_UNK_1292);
        gIconTable[ICON_SPARK_4] = Resource_Load(IMAGE_UNK_1293);
        gIconTable[ICON_SPARK_5] = Resource_Load(IMAGE_UNK_1294);
        gIconTable[ICON_SPARK_6] = Resource_Load(IMAGE_UNK_1295);
        gIconTable[ICON_SPARK_7] = Resource_Load(IMAGE_UNK_1296);
    }
    obj = Obj_CreateGeneric();
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    obj->priority = 15;
    obj->update = Spark_Update;
    obj->draw = Spark_Draw;
    obj->image = gIconTable[ICON_SPARK_0];
    obj->scale[0] = 6.0f;
    obj->scale[1] = 6.0f;
    obj->scale[2] = 6.0f;
    obj->unk_134 = 0.2f;
    obj->alpha = 0xFF;
    obj->vars.sprite.r = 0xFF;
    obj->vars.sprite.g = 0xFF;
    obj->vars.sprite.b = 0xFF;
    obj->vars.sprite.a = 0xFF;
    obj->vars.sprite.cullRange = 12000;
    obj->vars.sprite.hitAnim = -1;
    obj->vars.sprite.frame = ICON_SPARK_0;
    obj->vars.sprite.firstFrame = ICON_SPARK_0;
    obj->vars.sprite.lastFrame = ICON_SPARK_7;
    obj->vars.sprite.oneShot = 1;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->vars.sprite.bottomOrigin = 0;
    obj->vars.sprite.worldAligned = 0;
    obj->vars.sprite.frameTicks = 3;
    return obj;
}

/* Creates a growing animated sprite at (x, y, z): frames 0x4B9..0x4BC in ICON_HIT_SPARK_0..3. */
Object *HitSpark_Create(f32 x, f32 y, f32 z) {
    Object *obj;

    if (gIconTable[ICON_HIT_SPARK_0] == 0) {
        gIconTable[ICON_HIT_SPARK_0] = Resource_Load(IMAGE_UNK_1209);
        gIconTable[ICON_HIT_SPARK_1] = Resource_Load(IMAGE_UNK_1210);
        gIconTable[ICON_HIT_SPARK_2] = Resource_Load(IMAGE_UNK_1211);
        gIconTable[ICON_HIT_SPARK_3] = Resource_Load(IMAGE_UNK_1212);
    }
    obj = Obj_CreateGeneric();
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    obj->priority = 15;
    obj->update = Spark_Update;
    obj->draw = Spark_Draw;
    obj->image = gIconTable[ICON_HIT_SPARK_0];
    obj->scale[0] = 3.0f;
    obj->scale[1] = 3.0f;
    obj->scale[2] = 3.0f;
    obj->unk_134 = 0.1f;
    obj->alpha = 0xFF;
    obj->vars.sprite.r = 0xFF;
    obj->vars.sprite.g = 0xFF;
    obj->vars.sprite.b = 0xFF;
    obj->vars.sprite.a = 0xFF;
    obj->vars.sprite.cullRange = 12000;
    obj->vars.sprite.hitAnim = -1;
    obj->vars.sprite.frame = ICON_HIT_SPARK_0;
    obj->vars.sprite.firstFrame = ICON_HIT_SPARK_0;
    obj->vars.sprite.lastFrame = ICON_HIT_SPARK_3;
    obj->vars.sprite.oneShot = 1;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->vars.sprite.bottomOrigin = 0;
    obj->vars.sprite.worldAligned = 0;
    obj->vars.sprite.frameTicks = 6;
    return obj;
}

/* Creates a flat ripple ring on the water surface (unk_134) under obj (frame 0x87E in
 * ICON_RIPPLE), coloured by color and drifting with a quarter of obj's velocity. */
void Ripple_Create(Object *obj, u8 *color) {
    Object *ring;

    if (gIconTable[ICON_RIPPLE] == 0) {
        gIconTable[ICON_RIPPLE] = Resource_Load(IMAGE_UNK_2174);
    }
    ring = Obj_CreateGeneric();
    ring->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    ring->priority = 7;
    ring->update = Ripple_Update;
    ring->draw = Draw3DSpriteTex32x32x32Max;
    ring->image = gIconTable[ICON_RIPPLE];
    ring->alpha = 0xFF;
    ring->scale[0] = 5.0f;
    ring->scale[1] = 5.0f;
    ring->scale[2] = 5.0f;
    ring->worldPos[0] = obj->worldPos[0];
    ring->worldPos[1] = obj->unk_134;
    ring->worldPos[2] = obj->worldPos[2];
    ring->rotX = -0x4000;
    ring->rotY = RandRange(0, 0xFFFF);
    ring->vel[0] = obj->vel[0] / 4.0f;
    ring->vel[1] = 0.0f;
    ring->vel[2] = obj->vel[2] / 4.0f;
    ring->vars.sprite.r = color[0];
    ring->vars.sprite.g = color[1];
    ring->vars.sprite.b = color[2];
    ring->vars.sprite.a = 0xFF;
    ring->vars.sprite.cullRange = 12000;
    ring->vars.sprite.bottomOrigin = 0;
    ring->vars.sprite.worldAligned = 1;
}

/* Hides the wading ripple gWadeRipple and stops its animation. */
void WadeRipple_Hide(void) {
    if (gWadeRipple != NULL) {
        gWadeRipple->alpha = 0;
        gWadeRipple->vars.sprite.a = 0;
        gWadeRipple->update = Obj_NoOp;
    }
}

/* Shows the wading ripple gWadeRipple on the water surface under obj (frames 0x876..0x87D in
 * ICON_WADE_RIPPLE_0..7), creating it on first use, coloured by color. */
void WadeRipple_Show(Object *obj, u8 *color) {
    if (gIconTable[ICON_WADE_RIPPLE_0] == 0) {
        gIconTable[ICON_WADE_RIPPLE_0] = Resource_Load(IMAGE_UNK_2166);
        gIconTable[ICON_WADE_RIPPLE_1] = Resource_Load(IMAGE_UNK_2167);
        gIconTable[ICON_WADE_RIPPLE_2] = Resource_Load(IMAGE_UNK_2168);
        gIconTable[ICON_WADE_RIPPLE_3] = Resource_Load(IMAGE_UNK_2169);
        gIconTable[ICON_WADE_RIPPLE_4] = Resource_Load(IMAGE_UNK_2170);
        gIconTable[ICON_WADE_RIPPLE_5] = Resource_Load(IMAGE_UNK_2171);
        gIconTable[ICON_WADE_RIPPLE_6] = Resource_Load(IMAGE_UNK_2172);
        gIconTable[ICON_WADE_RIPPLE_7] = Resource_Load(IMAGE_UNK_2173);
    }
    if (gWadeRipple == NULL) {
        gWadeRipple = Obj_CreateGeneric();
        gWadeRipple->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
        gWadeRipple->priority = 7;
        gWadeRipple->update = Sprite_Animate;
        gWadeRipple->draw = Draw3DSpriteTex32x32x32Max;
        gWadeRipple->image = gIconTable[ICON_WADE_RIPPLE_0];
        gWadeRipple->alpha = 0xFF;
        gWadeRipple->scale[0] = 6.0f;
        gWadeRipple->scale[1] = 6.0f;
        gWadeRipple->scale[2] = 6.0f;
        gWadeRipple->worldPos[0] = obj->worldPos[0];
        gWadeRipple->worldPos[1] = obj->unk_134;
        gWadeRipple->worldPos[2] = obj->worldPos[2];
        gWadeRipple->rotX = -0x4000;
        gWadeRipple->rotY = RandRange(0, 0xFFFF);
        gWadeRipple->vars.sprite.r = color[0];
        gWadeRipple->vars.sprite.g = color[1];
        gWadeRipple->vars.sprite.b = color[2];
        gWadeRipple->vars.sprite.cullRange = 12000;
        gWadeRipple->vars.sprite.worldAligned = 1;
        gWadeRipple->vars.sprite.frame = ICON_WADE_RIPPLE_0;
        gWadeRipple->vars.sprite.firstFrame = ICON_WADE_RIPPLE_0;
        gWadeRipple->vars.sprite.lastFrame = ICON_WADE_RIPPLE_7;
        gWadeRipple->vars.sprite.a = 0xFF;
        gWadeRipple->vars.sprite.bottomOrigin = 0;
        gWadeRipple->vars.sprite.oneShot = 0;
        gWadeRipple->vars.sprite.frameTicks = 10;
    } else {
        gWadeRipple->worldPos[0] = obj->worldPos[0];
        gWadeRipple->worldPos[1] = obj->unk_134;
        gWadeRipple->worldPos[2] = obj->worldPos[2];
        gWadeRipple->alpha = 0xFF;
        gWadeRipple->vars.sprite.a = 0xFF;
        gWadeRipple->update = Sprite_Animate;
        gWadeRipple->rotY += RandRange(-0x40, 0x120);
        gWadeRipple->vars.sprite.r = color[0];
        gWadeRipple->vars.sprite.g = color[1];
        gWadeRipple->vars.sprite.b = color[2];
    }
}

/* Splash: rises and stretches, fading by 30 a frame down to 48, while its frames run. */
void Splash_Update(Object *obj) {
    f32 dt = gDeltaTicks;
    s32 alpha;

    obj->worldPos[0] += obj->vel[0] * dt / 100.0f;
    obj->worldPos[1] += obj->vel[1] * dt / 100.0f;
    obj->worldPos[2] += obj->vel[2] * dt / 100.0f;
    obj->alpha = alpha = obj->alpha - 30;
    obj->scale[0] += 0.85f;
    obj->scale[1] += 0.35f;
    obj->scale[2] += 0.0f;
    if (alpha <= 48) {
        obj->alpha = 48;
    }
    Sprite_Animate(obj);
}

/* Creates a water splash behind obj (frames 0x7CC..0x7CF in ICON_SPLASH_0..3), coloured
 * by color, 50 higher when high is set. */
void Splash_Create(Object *obj, u8 *color, s32 high) {
    Object *splash;

    if (gIconTable[ICON_SPLASH_0] == 0) {
        gIconTable[ICON_SPLASH_0] = Resource_Load(IMAGE_UNK_1996);
        gIconTable[ICON_SPLASH_1] = Resource_Load(IMAGE_UNK_1997);
        gIconTable[ICON_SPLASH_2] = Resource_Load(IMAGE_UNK_1998);
        gIconTable[ICON_SPLASH_3] = Resource_Load(IMAGE_UNK_1999);
    }
    splash = Obj_CreateGeneric();
    splash->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    splash->priority = 8;
    splash->update = Splash_Update;
    splash->draw = Draw3DSpriteTex32x32x32Max;
    splash->image = gIconTable[ICON_SPLASH_0];
    splash->alpha = 0xFF;
    splash->scale[0] = 1.9f;
    splash->scale[1] = 1.4f;
    splash->scale[2] = 1.6f;
    splash->worldPos[0] = obj->worldPos[0] + MulSin(35, (obj->rotY + 0x8000) & 0xFFFF);
    if (high) {
        splash->worldPos[1] = obj->unk_134 + 50.0f;
    } else {
        splash->worldPos[1] = obj->unk_134;
    }
    splash->worldPos[2] = obj->worldPos[2] + MulCos(35, (obj->rotY + 0x8000) & 0xFFFF);
    splash->vel[0] = obj->vel[0] / 2.0f;
    splash->vel[1] = -250.0f;
    splash->vel[2] = obj->vel[2] / 2.0f;
    splash->vars.sprite.r = color[0];
    splash->vars.sprite.g = color[1];
    splash->vars.sprite.b = color[2];
    splash->vars.sprite.bottomOrigin = 1;
    splash->vars.sprite.a = 0xFF;
    splash->vars.sprite.cullRange = 12000;
    splash->vars.sprite.frame = ICON_SPLASH_0;
    splash->vars.sprite.firstFrame = ICON_SPLASH_0;
    splash->vars.sprite.lastFrame = ICON_SPLASH_3;
    splash->vars.sprite.worldAligned = 0;
    splash->vars.sprite.oneShot = 1;
    splash->vars.sprite.frameTicks = 13;
}

/* Ripple ring: drifts, fades by 8 a frame and grows; destroyed when transparent. */
void Ripple_Update(Object *obj) {
    f32 dt = gDeltaTicks;

    s32 alpha;

    obj->worldPos[0] += obj->vel[0] * dt / 100.0f;
    obj->worldPos[2] += obj->vel[2] * dt / 100.0f;
    obj->alpha = alpha = obj->alpha - 8;
    obj->scale[0] += 0.8f;
    obj->scale[1] += 0.8f;
    obj->scale[2] += 0.8f;
    if (alpha <= 0) {
        obj->alpha = 0;
        obj->destroy(obj);
    }
}

/* Animates a sprite: every frameTicks ticks steps frame through gIconTable[firstFrame..lastFrame]
 * into image, destroying the object at the end when oneShot is set. */
void Sprite_Animate(Object *obj) {
    if (Obj_TickTimer(obj)) {
        obj->timer = obj->vars.sprite.frameTicks;
        obj->vars.sprite.frame++;
        if (obj->vars.sprite.frame > obj->vars.sprite.lastFrame) {
            if (obj->vars.sprite.oneShot != 0) {
                obj->destroy(obj);
            }
            obj->vars.sprite.frame = obj->vars.sprite.firstFrame;
        }
        obj->image = gIconTable[obj->vars.sprite.frame];
    }
}

/* Particle generator object (OBJ_TYPE_PARTICLE_GEN): `type` picks the behaviour, pos/rot (3 floats / 3 ints)
 * place it; the generator keeps its parameters in maxCount..cfg (ParticleGenVars) and its textures
 * in textures. */
Object *ParticleGen_Create(s32 type, f32 *pos, s32 *rot, s32 count, s32 arg4, s32 arg5, Object *owner,
                           Object *target, s32 arg8, s32 arg9, s32 arg10, void *arg11, s32 arg12) {
    Object *obj = Obj_CreateGeneric();
    f32 scale;

    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    obj->priority = 8;
    obj->update = ParticleGen_Update;
    obj->draw = Obj_NoOp;
    obj->type = OBJ_TYPE_PARTICLE_GEN;
    obj->attachMtx = (s32 *)-1;
    if (pos != NULL) {
        obj->worldPos[0] = pos[0];
        obj->worldPos[1] = pos[1];
        obj->worldPos[2] = pos[2];
    } else {
        obj->worldPos[0] = 0.0f;
        obj->worldPos[1] = 0.0f;
        obj->worldPos[2] = 0.0f;
    }
    if (rot != NULL) {
        obj->rotX = rot[0];
        obj->rotY = rot[1];
        obj->rotZ = rot[2];
    } else {
        obj->rotX = 0;
        obj->rotY = 0;
        obj->rotZ = 0;
    }
    obj->alpha = 0xFF;
    obj->vars.pgen.maxCount = count;
    obj->vars.pgen.spawnCount = arg4;
    obj->vars.pgen.spawn.interval = arg5;
    obj->vars.pgen.cfg.args.owner = owner;
    obj->vars.pgen.cfg.args.target = target;
    obj->vars.pgen.cfg.args.speed = arg8;
    obj->vars.pgen.cfg.args.arg9 = arg9;
    obj->vars.pgen.cfg.args.arg10 = arg10;
    obj->vars.pgen.cfg.args.arg11 = arg11;
    obj->vars.pgen.cfg.args.arg12 = arg12;
    obj->vars.pgen.freeDelay = 5;
    obj->vars.pgen.spawnTotal = 0;
    obj->vars.pgen.state = 0;
    obj->vars.pgen.pgenType = type;
    obj->vars.pgen.liveCount = 0;
    obj->vars.pgen.particles = NULL;
    obj->vars.pgen.vtxBuf = NULL;
    obj->vars.pgen.lastSpawnFrame = 0;
    obj->vars.pgen.textures[0] = 0;
    obj->vars.pgen.textures[1] = 0;
    obj->vars.pgen.unk_88 = 0;
    obj->vars.pgen.unk_8C = 0;
    obj->vars.pgen.startFrame = gFrameCount;
    obj->vars.pgen.hitAnim = -1;
    switch (type) {
        case 78:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1687);
            break;
        case 77:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1687);
            break;
        case 1:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1687);
            break;
        case 76:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1712);
            break;
        case 75:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1705);
            break;
        case 3:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1705);
            scale = obj->vars.pgen.cfg.dust.strength / 8000.0f;
            obj->vars.pgen.maxCount += (s32)(scale * 16.0f);
            obj->vars.pgen.cfg.dust.size += (s32)(scale * 12.0f);
            break;
        case 4:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1687);
            break;
        case 2:
        case 10:
        case 12:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1706);
            break;
        case 5:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1714);
            break;
        case 6:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1685);
            break;
        case 7:
            if (gBoss->vid == MSLOT_BRAXIS) {
                obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1694);
                obj->vars.pgen.textures[1] = Resource_Load(IMAGE_UNK_1693);
            } else {
                obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1692);
                obj->vars.pgen.textures[1] = Resource_Load(IMAGE_UNK_1684);
            }
            break;
        case 8:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1715);
            obj->vars.pgen.textures[1] = Resource_Load(IMAGE_UNK_1705);
            break;
        case 11:
            obj->vars.pgen.textures[0] = Resource_Load(IMAGE_UNK_1689);
            break;
        default:
            fatal_error("Unknown pgen type(a):(%d)\n", type);
            break;
    }
    return obj;
}

/* Generator state machine (state): 0 allocates the particles and their vertices, 1 and 3 run the
 * type's updater (1 counts spawnTotal down to 3 first), 2 hides the generator and frees it after
 * freeDelay frames. */
void ParticleGen_Update(Object *obj) {
    s32 state = obj->vars.pgen.state;
    s32 type = obj->vars.pgen.pgenType;
    s32 count = obj->vars.pgen.maxCount;
    s32 size;
    void *particles;
    void *vtx;

    switch (state) {
        case 0:
            size = count * sizeof(Particle);
            if (size >= (s32)Heap_GetLargestFree()) {
                state = 2;
                break;
            }
            particles = malloc(size);
            memset(particles, 0, size);
            obj->vars.pgen.particles = particles;
            size = count * 4 * 2 * sizeof(Vtx);
            if (size >= (s32)Heap_GetLargestFree()) {
                state = 2;
                break;
            }
            vtx = malloc(size);
            memset(vtx, 0, size);
            obj->vars.pgen.vtxBuf = vtx;
            state = 1;
            break;
        case 1:
            if (obj->vars.pgen.spawnTotal > 0) {
                if (--obj->vars.pgen.spawnTotal <= 0) {
                    obj->vars.pgen.spawnTotal = 0;
                    obj->vars.pgen.state = 3;
                }
            }
            /* fallthrough */
        case 3:
            if (obj->vars.pgen.particles != NULL && obj->vars.pgen.vtxBuf != NULL) {
                switch (type) {
                    case 78:
                        state = ParticleGen_UpdateRise(obj);
                        break;
                    case 77:
                        state = ParticleGen_UpdateBounce(obj);
                        break;
                    case 1:
                        state = ParticleGen_UpdateRing(obj);
                        break;
                    case 75:
                    case 76:
                        state = ParticleGen_UpdateSmoke(obj);
                        break;
                    case 3:
                        state = ParticleGen_UpdateDust(obj);
                        break;
                    case 4:
                        state = ParticleGen_UpdateSparks(obj);
                        break;
                    case 2:
                    case 10:
                    case 12:
                        state = ParticleGen_UpdateOwnerBurst(obj);
                        break;
                    case 5:
                    case 6:
                    case 11:
                        state = ParticleGen_UpdateBurst(obj);
                        break;
                    case 7:
                    case 8:
                        state = ParticleGen_UpdateShots(obj);
                        break;
                    default:
                        fatal_error("Unknown pgen type(b):(%d)\n", type);
                        break;
                }
            } else {
                state = 2;
            }
            break;
        case 2:
            obj->draw = Obj_NoOp;
            if (--obj->vars.pgen.freeDelay <= 0) {
                state = 99;
                free(obj->vars.pgen.particles);
                free(obj->vars.pgen.vtxBuf);
                obj->destroy(obj);
            }
            break;
        default:
            fatal_error("Unknown ptmgr state:(%d)\n", state);
            break;
    }
    obj->vars.pgen.state = state;
}

/* Type 78: particles rise from the generator, drifting randomly; colour channels selected by
 * fadeMask fade out with height, and each dies after rising riseHeight. */
#ifdef NON_MATCHING
/* Matches except for the scheduling of the position update (the x step is multiplied before z is truncated). */
s32 ParticleGen_UpdateRise(Object *obj) {
    s32 count = obj->vars.pgen.maxCount;
    Particle *particles = obj->vars.pgen.particles;
    s32 state = obj->vars.pgen.state;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Particle *p;
    s32 dx;
    s32 dz;
    f32 t;

    if (Vec3_Distance(obj->worldPos, gCamera->worldPos) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x8000, 0) == 0) || far > 8000.0f) {
        obj->draw = Obj_NoOp;
    } else {
        obj->draw = ParticleGen_Draw;
        if (obj->vars.pgen.spawn.interval < gFrameCount - obj->vars.pgen.lastSpawnFrame) {
            toSpawn = obj->vars.pgen.spawnCount;
            obj->vars.pgen.lastSpawnFrame = gFrameCount;
        } else {
            toSpawn = 0;
        }
        for (i = 0; i < count; i++) {
            p = &particles[i];
            if ((p->active == 0) & (spawned < toSpawn)) {
                p->active = 1;
                obj->vars.pgen.liveCount++;
                p->pos[0] = obj->worldPos[0];
                p->pos[1] = obj->worldPos[1] + obj->vars.pgen.cfg.rise.yOffset;
                p->pos[2] = obj->worldPos[2];
                spawned++;
                if (obj->vars.pgen.cfg.rise.spawnRadius > 0) {
                    p->pos[0] += RandRange(-obj->vars.pgen.cfg.rise.spawnRadius, obj->vars.pgen.cfg.rise.spawnRadius);
                    p->pos[2] += RandRange(-obj->vars.pgen.cfg.rise.spawnRadius, obj->vars.pgen.cfg.rise.spawnRadius);
                }
                p->angle = 0;
                p->scaleX = obj->vars.pgen.cfg.rise.scale;
                p->scaleY = obj->vars.pgen.cfg.rise.scale;
                p->accel[0] = 0.0f;
                p->accel[1] = 0.0f;
                p->accel[2] = 0.0f;
                p->vel[0] = 0.0f;
                p->vel[1] = obj->vars.pgen.cfg.rise.speed;
                p->vel[2] = 0.0f;
                if (obj->vars.pgen.cfg.rise.speedJitter > 0) {
                    p->vel[1] += RandRange(-obj->vars.pgen.cfg.rise.speedJitter, obj->vars.pgen.cfg.rise.speedJitter);
                }
                p->color[0] = 0xFF;
                p->color[1] = 0xFF;
                p->color[2] = 0xFF;
                p->color[3] = 0xFF;
                p->tex = 0;
                p->unk_3E = 0;
                p->birth = gFrameCount;
            }
            if (p->active != 0) {
                dx = p->vel[0] + RandRange(-120, 120);
                dz = p->vel[2] + RandRange(-120, 120);
                p->pos[2] += dz * gDeltaTicks / 100;
                p->pos[0] += dx * gDeltaTicks / 100;
                p->pos[1] += p->vel[1] * gDeltaTicks / 100.0f;
                t = (p->pos[1] - (obj->worldPos[1] + obj->vars.pgen.cfg.rise.yOffset)) / obj->vars.pgen.cfg.rise.riseHeight;
                if (obj->vars.pgen.cfg.rise.fadeMask & 1) {
                    p->color[0] = 0xFF - (u32)(t * 254.0f);
                }
                if (obj->vars.pgen.cfg.rise.fadeMask & 2) {
                    p->color[1] = 0xFF - (u32)(t * 254.0f);
                }
                if (obj->vars.pgen.cfg.rise.fadeMask & 4) {
                    p->color[2] = 0xFF - (u32)(t * 254.0f);
                }
                if (obj->vars.pgen.cfg.rise.fadeMask & 8) {
                    p->color[3] = 0xFF - (u32)(t * 254.0f);
                }
                if (t > 0.99f) {
                    p->active = 0;
                    obj->vars.pgen.liveCount--;
                }
                p->angle = p->angle + p->unk_3E;
            }
        }
    }
    return state;
}
#else
INCLUDE_ASM("src/game/gfx/effects", ParticleGen_UpdateRise);
#endif

/* Type 77: particles thrown up with random horizontal speed fall back under gravity
 * and bounce on the generator's height, losing a quarter of their speed each time until it is
 * gone. */
s32 ParticleGen_UpdateBounce(Object *obj) {
    s32 count = obj->vars.pgen.maxCount;
    Particle *particles = obj->vars.pgen.particles;
    s32 state = obj->vars.pgen.state;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Particle *p;
    s16 speed;
    f32 dt;

    if (Vec3_Distance(obj->worldPos, gCamera->worldPos) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->draw = Obj_NoOp;
    } else {
        obj->draw = ParticleGen_Draw;
        if (obj->vars.pgen.spawn.interval < gFrameCount - obj->vars.pgen.lastSpawnFrame) {
            toSpawn = obj->vars.pgen.spawnCount;
            obj->vars.pgen.lastSpawnFrame = gFrameCount;
        } else {
            toSpawn = 0;
        }
        for (i = 0; i < count; i++) {
            p = &particles[i];
            if ((p->active == 0) & (spawned < toSpawn)) {
                p->active = 1;
                obj->vars.pgen.liveCount++;
                obj->vars.pgen.spawnTotal++;
                p->pos[0] = obj->worldPos[0];
                p->pos[1] = obj->worldPos[1] + obj->vars.pgen.cfg.bounce.yOffset;
                p->pos[2] = obj->worldPos[2];
                spawned++;
                if (obj->vars.pgen.cfg.bounce.spawnRadius > 0) {
                    p->pos[0] += RandRange(-obj->vars.pgen.cfg.bounce.spawnRadius, obj->vars.pgen.cfg.bounce.spawnRadius);
                    p->pos[2] += RandRange(-obj->vars.pgen.cfg.bounce.spawnRadius, obj->vars.pgen.cfg.bounce.spawnRadius);
                }
                p->angle = 0;
                p->scaleX = obj->vars.pgen.cfg.bounce.scale;
                p->scaleY = obj->vars.pgen.cfg.bounce.scale;
                p->accel[0] = 0.0f;
                p->accel[1] = obj->vars.pgen.cfg.bounce.gravity;
                p->accel[2] = 0.0f;
                p->vel[0] = RandRange(-obj->vars.pgen.cfg.bounce.spreadSpeed, obj->vars.pgen.cfg.bounce.spreadSpeed);
                p->vel[1] = obj->vars.pgen.cfg.bounce.speed;
                p->vel[2] = RandRange(-obj->vars.pgen.cfg.bounce.spreadSpeed, obj->vars.pgen.cfg.bounce.spreadSpeed);
                if (obj->vars.pgen.cfg.bounce.speedJitter > 0) {
                    p->vel[1] += RandRange(-obj->vars.pgen.cfg.bounce.speedJitter, obj->vars.pgen.cfg.bounce.speedJitter);
                }
                p->color[0] = 0xFF;
                p->color[1] = 0x80;
                p->color[2] = 0x80;
                p->color[3] = 0xFF;
                p->tex = 0;
                p->birth = gFrameCount;
                p->unk_3E = p->vel[1];
            }
            if (p->active != 0) {
                dt = gDeltaTicks;
                p->vel[1] += p->accel[1] * dt / 100.0f;
                p->pos[0] += p->vel[0] * dt / 100.0f;
                p->pos[1] += p->vel[1] * dt / 100.0f;
                p->pos[2] += p->vel[2] * dt / 100.0f;
                if (p->pos[1] <= obj->worldPos[1]) {
                    speed = p->unk_3E;
                    p->unk_3E = speed - speed / 4;
                    p->vel[1] = p->unk_3E;
                    if (p->vel[1] == speed) {
                        p->active = 0;
                        obj->vars.pgen.liveCount--;
                    }
                }
            }
        }
    }
    return state;
}

/* Type 1: a ring of particles circling the generator at radius `radius`, rising, growing and
 * fading. */
s32 ParticleGen_UpdateRing(Object *obj) {
    s32 count = obj->vars.pgen.maxCount;
    Particle *particles = obj->vars.pgen.particles;
    s32 state = obj->vars.pgen.state;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Particle *p;
    f32 t;

    if (Vec3_Distance(obj->worldPos, gCamera->worldPos) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->draw = Obj_NoOp;
    } else {
        obj->draw = ParticleGen_Draw;
        if (obj->vars.pgen.spawn.interval < gFrameCount - obj->vars.pgen.lastSpawnFrame) {
            toSpawn = obj->vars.pgen.spawnCount;
            obj->vars.pgen.lastSpawnFrame = gFrameCount;
        } else {
            toSpawn = 0;
        }
        for (i = 0; i < count; i++) {
            p = &particles[i];
            if ((p->active == 0) & (spawned < toSpawn)) {
                spawned++;
                p->active = 1;
                obj->vars.pgen.liveCount++;
                p->orbitAngle = spawned << 13;
                p->pos[0] = obj->worldPos[0] + sinf(p->orbitAngle * 3.1415927f / 32768.0f) * obj->vars.pgen.cfg.ring.radius;
                p->pos[1] = obj->worldPos[1] + obj->vars.pgen.cfg.ring.yOffset;
                p->pos[2] = obj->worldPos[2] + cosf(p->orbitAngle * 3.1415927f / 32768.0f) * obj->vars.pgen.cfg.ring.radius;
                p->angle = 0;
                p->scaleX = 0.1f;
                p->scaleY = 0.1f;
                p->accel[0] = 0.0f;
                p->accel[1] = 0.0f;
                p->accel[2] = 0.0f;
                p->vel[0] = 0.0f;
                p->vel[1] = 700.0f;
                p->vel[2] = 0.0f;
                p->color[0] = 0xFF;
                p->color[1] = 0xFF;
                p->color[2] = 0xFF;
                p->color[3] = 0xFF;
                p->tex = 0;
                p->unk_3E = 0x80;
            }
            if (p->active != 0) {
                p->orbitAngle += p->unk_3E;
                p->pos[0] = obj->worldPos[0] + sinf(p->orbitAngle * 3.1415927f / 32768.0f) * obj->vars.pgen.cfg.ring.radius;
                p->pos[1] += p->vel[1] * gDeltaTicks / 100.0f;
                p->pos[2] = obj->worldPos[2] + cosf(p->orbitAngle * 3.1415927f / 32768.0f) * obj->vars.pgen.cfg.ring.radius;
                t = (p->pos[1] - (obj->worldPos[1] + obj->vars.pgen.cfg.ring.yOffset)) / obj->vars.pgen.cfg.ring.riseHeight;
                p->color[1] = 0xFF - (u32)(t * 254.0f);
                p->color[2] = 0xFF - (u32)(t * 254.0f);
                p->color[3] = 0xFF - (u32)(t * 254.0f);
                p->scaleX += 0.4f;
                p->scaleY += 0.4f;
                if (t > 0.99f) {
                    p->active = 0;
                    obj->vars.pgen.liveCount--;
                }
            }
        }
    }
    return state;
}

/* Types 75 and 76: particles spawned along the generator's heading (random offset up to
 * lineSpread), drifting and spinning while they rise and grow; alpha fades from startAlpha over a
 * rise of riseHeight. */
s32 ParticleGen_UpdateSmoke(Object *obj) {
    s32 count = obj->vars.pgen.maxCount;
    Particle *particles = obj->vars.pgen.particles;
    s32 state = obj->vars.pgen.state;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Particle *p;
    s32 offset;
    f32 t;

    if (Vec3_Distance(obj->worldPos, gCamera->worldPos) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->draw = Obj_NoOp;
    } else {
        obj->draw = ParticleGen_Draw;
        if (obj->vars.pgen.spawn.interval < gFrameCount - obj->vars.pgen.lastSpawnFrame) {
            toSpawn = obj->vars.pgen.spawnCount;
            obj->vars.pgen.lastSpawnFrame = gFrameCount;
        } else {
            toSpawn = 0;
        }
        for (i = 0; i < count; i++) {
            p = &particles[i];
            if ((p->active == 0) & (spawned < toSpawn)) {
                p->active = 1;
                spawned++;
                obj->vars.pgen.liveCount++;
                if (obj->vars.pgen.cfg.smoke.lineSpread != 0) {
                    offset = RandRange(-obj->vars.pgen.cfg.smoke.lineSpread, obj->vars.pgen.cfg.smoke.lineSpread);
                    p->pos[0] = obj->worldPos[0] + MulSin(offset, obj->rotY);
                    p->pos[2] = obj->worldPos[2] + MulCos(offset, obj->rotY);
                } else {
                    p->pos[0] = obj->worldPos[0];
                    p->pos[2] = obj->worldPos[2];
                }
                p->pos[1] = obj->worldPos[1] + obj->vars.pgen.cfg.smoke.yOffset;
                p->angle = 0;
                p->scaleX = obj->vars.pgen.cfg.smoke.scale;
                p->scaleY = obj->vars.pgen.cfg.smoke.scale;
                p->accel[0] = 0.0f;
                p->accel[1] = 0.0f;
                p->accel[2] = 0.0f;
                p->vel[0] = RandRange(-40, 40);
                p->vel[1] = obj->vars.pgen.cfg.smoke.speed;
                if (obj->vars.pgen.cfg.smoke.speedJitter > 0) {
                    p->vel[1] += RandRange(-obj->vars.pgen.cfg.smoke.speedJitter, obj->vars.pgen.cfg.smoke.speedJitter);
                }
                p->vel[2] = RandRange(-40, 40);
                p->color[0] = 0xFF;
                p->color[1] = 0xFF;
                p->color[2] = 0xFF;
                p->color[3] = 0xFF;
                p->tex = 0;
                p->birth = gFrameCount;
                p->unk_3E = RandRange(-0x500, 0x500);
            }
            if (p->active != 0) {
                p->pos[0] += (s32)p->vel[0] * gDeltaTicks / 100;
                p->pos[2] += (s32)p->vel[2] * gDeltaTicks / 100;
                p->pos[1] += p->vel[1] * gDeltaTicks / 100.0f;
                if (obj->vars.pgen.pgenType == 75) {
                    p->scaleX += 0.15f;
                    p->scaleY += 0.15f;
                } else {
                    p->scaleX += 0.11f;
                    p->scaleY += 0.11f;
                }
                t = (p->pos[1] - (obj->worldPos[1] + obj->vars.pgen.cfg.smoke.yOffset)) / obj->vars.pgen.cfg.smoke.riseHeight;
                p->color[3] = obj->vars.pgen.cfg.smoke.startAlpha - (u32)(obj->vars.pgen.cfg.smoke.startAlpha * t);
                if (t > 0.99f) {
                    p->active = 0;
                    obj->vars.pgen.liveCount--;
                }
                p->angle += p->unk_3E;
            }
        }
    }
    return state;
}

/* Type 3: one dust particle per frame thrown out along the generator's heading; all share the
 * generator's dust alpha, which drops by 3 per particle update. Returns 2 (finished) once the
 * alpha is gone, the last particle has died and all maxCount have been spawned. */
#ifdef NON_MATCHING
/* Matches except for register allocation (count and the 1/100 multiplier swap $s6/$s7, float temporaries). */
s32 ParticleGen_UpdateDust(Object *obj) {
    Particle *particles = obj->vars.pgen.particles;
    s32 state = obj->vars.pgen.state;
    s32 count = obj->vars.pgen.maxCount;
    s32 size = obj->vars.pgen.cfg.dust.size;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 i;
    Particle *p;
    s32 offset;
    f32 speed;

    if (Vec3_Distance(obj->worldPos, gCamera->worldPos) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->draw = Obj_NoOp;
    } else {
        obj->draw = ParticleGen_Draw;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if ((p->active == 0) & (spawned < 1)) {
            p->active = 1;
            obj->vars.pgen.liveCount++;
            obj->vars.pgen.spawn.dustCount++;
            offset = RandRange(-90, 90);
            p->pos[0] = obj->worldPos[0] + MulSin(offset, obj->rotY);
            p->pos[2] = obj->worldPos[2] + MulCos(offset, obj->rotY);
            spawned++;
            p->angle = 0;
            p->scaleX = size;
            p->scaleY = size;
            p->accel[0] = 0.0f;
            p->accel[1] = 0.0f;
            p->accel[2] = 0.0f;
            p->pos[1] = obj->worldPos[1];
            speed = (f32)size * 30.0f / 3.0f + 40.0f;
            p->vel[0] = RandRange(-speed, speed);
            p->vel[1] = 100.0f;
            p->vel[2] = RandRange(-speed, speed);
            p->color[0] = 0x50;
            p->color[1] = 0x43;
            p->color[2] = 0x20;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = gFrameCount;
            p->unk_3E = RandRange(-0x500, 0x500);
        }
        if (p->active != 0) {
            p->scaleY += 0.4f;
            p->pos[0] += (s32)p->vel[0] * gDeltaTicks / 100;
            p->pos[1] += p->vel[1] * gDeltaTicks / 100.0f;
            p->pos[2] += (s32)p->vel[2] * gDeltaTicks / 100;
            p->scaleX += 0.4f;
            p->color[3] = obj->vars.pgen.cfg.dust.alpha;
            obj->vars.pgen.cfg.dust.alpha -= 3;
            if (obj->vars.pgen.cfg.dust.alpha < 0) {
                obj->vars.pgen.cfg.dust.alpha = 0;
            }
            if (obj->vars.pgen.cfg.dust.alpha == 0) {
                p->active = 0;
                if (--obj->vars.pgen.liveCount == 0 && obj->vars.pgen.spawn.dustCount == count) {
                    return 2;
                }
            }
            p->angle += p->unk_3E;
        }
    }
    return state;
}
#else
INCLUDE_ASM("src/game/gfx/effects", ParticleGen_UpdateDust);
#endif

/* Type 4: sparks thrown up with random horizontal speed, spinning and fading as they fall back
 * under gravity; each dies on reaching the generator's height. With oneShot set the
 * generator stops after maxCount sparks and returns 2 (finished) when the last one dies. */
s32 ParticleGen_UpdateSparks(Object *obj) {
    s32 count = obj->vars.pgen.maxCount;
    Particle *particles = obj->vars.pgen.particles;
    s32 state = obj->vars.pgen.state;
    s32 done = 0;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Particle *p;
    f32 dt;

    if (Vec3_Distance(obj->worldPos, gCamera->worldPos) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->draw = Obj_NoOp;
        return state;
    }
    obj->draw = ParticleGen_Draw;
    if (obj->vars.pgen.cfg.sparks.oneShot != 0 && obj->vars.pgen.spawnTotal >= obj->vars.pgen.maxCount) {
        done = 1;
        toSpawn = 0;
    } else if (obj->vars.pgen.spawn.interval < gFrameCount - obj->vars.pgen.lastSpawnFrame) {
        toSpawn = obj->vars.pgen.spawnCount;
        obj->vars.pgen.lastSpawnFrame = gFrameCount;
    } else {
        toSpawn = 0;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if ((p->active == 0) & (spawned < toSpawn)) {
            p->active = 1;
            obj->vars.pgen.liveCount++;
            obj->vars.pgen.spawnTotal++;
            p->pos[0] = obj->worldPos[0];
            p->pos[1] = obj->worldPos[1] + obj->vars.pgen.cfg.sparks.yOffset;
            p->pos[2] = obj->worldPos[2];
            spawned++;
            if (obj->vars.pgen.cfg.sparks.spawnRadius > 0) {
                p->pos[0] += RandRange(-obj->vars.pgen.cfg.sparks.spawnRadius, obj->vars.pgen.cfg.sparks.spawnRadius);
                p->pos[2] += RandRange(-obj->vars.pgen.cfg.sparks.spawnRadius, obj->vars.pgen.cfg.sparks.spawnRadius);
            }
            p->angle = RandRange(-0x100, 0x100);
            p->scaleX = 0.7f;
            p->scaleY = 0.7f;
            p->accel[0] = 0.0f;
            p->accel[1] = obj->vars.pgen.cfg.sparks.gravity;
            p->accel[2] = 0.0f;
            p->vel[0] = RandRange(-obj->vars.pgen.cfg.sparks.spreadSpeed, obj->vars.pgen.cfg.sparks.spreadSpeed);
            p->vel[1] = obj->vars.pgen.cfg.sparks.speed;
            p->vel[2] = RandRange(-obj->vars.pgen.cfg.sparks.spreadSpeed, obj->vars.pgen.cfg.sparks.spreadSpeed);
            if (obj->vars.pgen.cfg.sparks.speedJitter > 0) {
                p->vel[1] += RandRange(-obj->vars.pgen.cfg.sparks.speedJitter, obj->vars.pgen.cfg.sparks.speedJitter);
            }
            p->color[0] = 0xFF;
            p->color[1] = 0x80;
            p->color[2] = 0x80;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = gFrameCount;
            p->unk_3E = p->vel[1];
        }
        if (p->active != 0) {
            dt = gDeltaTicks;
            p->vel[1] += p->accel[1] * dt / 100.0f;
            p->pos[0] += p->vel[0] * dt / 100.0f;
            p->pos[1] += p->vel[1] * dt / 100.0f;
            p->pos[2] += p->vel[2] * dt / 100.0f;
            p->angle += p->unk_3E;
            p->color[3] -= 0x10;
            if (p->pos[1] <= obj->worldPos[1]) {
                p->active = 0;
                obj->vars.pgen.liveCount--;
                if ((obj->vars.pgen.liveCount == 0) & (done != 0)) {
                    return 2;
                }
            }
        }
    }
    return state;
}

/* Types 2, 10 and 12: a burst at the owner (an object, -999 for a fixed spot, or NULL for
 * gPlayerNodePos) thrown out in random directions at speed under gravity; colour channels
 * selected by fadeMask fade over fadeFrames frames. Spawns only in state 1; in state 3 the
 * dead particles stay marked 2 and the generator finishes (state 2) when none is left. */
s32 ParticleGen_UpdateOwnerBurst(Object *obj) {
    s32 state = obj->vars.pgen.state;
    s32 count = obj->vars.pgen.maxCount;
    s32 spawned;
    s32 toSpawn;
    Particle *particles;
    s32 i;
    Particle *p;
    Object *owner;
    s32 minSpeed;
    s32 speed;
    f32 dt;
    f32 t;

    obj->draw = ParticleGen_Draw;
    particles = obj->vars.pgen.particles;
    spawned = 0;
    if (obj->vars.pgen.spawn.interval < gFrameCount - obj->vars.pgen.lastSpawnFrame) {
        toSpawn = obj->vars.pgen.spawnCount;
        obj->vars.pgen.lastSpawnFrame = gFrameCount;
    } else {
        toSpawn = 0;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if (state == 1 && ((p->active == 0) & (spawned < toSpawn))) {
            p->active = 1;
            spawned++;
            obj->vars.pgen.liveCount++;
            obj->vars.pgen.spawnTotal++;
            owner = obj->vars.pgen.cfg.ownerBurst.owner;
            if (owner == (Object *)-999) {
                p->pos[0] = -2735.0f;
                p->pos[1] = 300.0f;
                p->pos[2] = -1546.0f;
            } else if (owner != NULL) {
                p->pos[0] = owner->worldPos[0];
                p->pos[1] = owner->worldPos[1] + obj->vars.pgen.cfg.ownerBurst.yOffset;
                p->pos[2] = owner->worldPos[2];
            } else {
                p->pos[0] = gPlayerNodePos[0];
                p->pos[1] = gPlayerNodePos[1] + obj->vars.pgen.cfg.ownerBurst.yOffset;
                p->pos[2] = gPlayerNodePos[2];
            }
            p->angle = 0;
            if (obj->vars.pgen.pgenType == 12) {
                p->scaleX = 1.6f;
                p->scaleY = 1.6f;
            } else {
                p->scaleX = 0.6f;
                p->scaleY = 0.6f;
            }
            p->accel[0] = 0.0f;
            p->accel[1] = obj->vars.pgen.cfg.ownerBurst.gravity;
            p->accel[2] = 0.0f;
            speed = obj->vars.pgen.cfg.ownerBurst.speed;
            if (obj->vars.pgen.cfg.ownerBurst.speedJitter > 0) {
                speed += RandRange(-obj->vars.pgen.cfg.ownerBurst.speedJitter, obj->vars.pgen.cfg.ownerBurst.speedJitter);
            }
            minSpeed = -speed;
            p->vel[0] = RandRange(minSpeed, speed);
            p->vel[1] = RandRange(minSpeed, speed);
            p->vel[2] = RandRange(minSpeed, speed);
            p->color[0] = 0xFF;
            p->color[1] = 0xFF;
            p->color[2] = 0xFF;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = gFrameCount;
            p->unk_3E = p->vel[1];
        }
        if (p->active == 1) {
            dt = gDeltaTicks;
            p->vel[1] += p->accel[1] * dt / 100.0f;
            p->pos[0] += p->vel[0] * dt / 100.0f;
            p->pos[1] += p->vel[1] * dt / 100.0f;
            p->pos[2] += p->vel[2] * dt / 100.0f;
            t = (f32)(gFrameCount - p->birth) / obj->vars.pgen.cfg.ownerBurst.fadeFrames;
            if (obj->vars.pgen.cfg.ownerBurst.fadeMask & 1) {
                p->color[0] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->vars.pgen.cfg.ownerBurst.fadeMask & 2) {
                p->color[1] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->vars.pgen.cfg.ownerBurst.fadeMask & 4) {
                p->color[2] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->vars.pgen.cfg.ownerBurst.fadeMask & 8) {
                p->color[3] = 0xFF - (u32)(t * 254.0f);
            }
            if (t > 0.99f) {
                if (state != 3) {
                    p->active = 0;
                } else {
                    p->active = 2;
                }
                obj->vars.pgen.liveCount--;
            }
        }
        if (state == 3 && obj->vars.pgen.liveCount <= 0) {
            state = 2;
        }
    }
    obj->vars.pgen.state = state;
    return state;
}

/* Types 7 and 8: boss shots. Each particle is fired from the owner (owner vids 6 and 9 fire
 * from the node *fireNode) at the target (aimed aimHeight above it) at speed with a random
 * spread of 2 * spread, and lives lifetime frames. A shot that reaches the player (type 13)
 * damages it and falls away (active 2); one near a type 18 target bursts into a large fading
 * spinning sprite (active 3). Spawns only in state 1; in state 3 the generator finishes (state 2)
 * once none is alive. */
#ifdef NON_MATCHING
/* Matches except for the stack slots of count/toSpawn/state and one float register. */
s32 ParticleGen_UpdateShots(Object *obj) {
    Object *target = obj->vars.pgen.cfg.shots.target;
    s32 state = obj->vars.pgen.state;
    s32 count = obj->vars.pgen.maxCount;
    Particle *particles = obj->vars.pgen.particles;
    Object *owner = obj->vars.pgen.cfg.shots.owner;
    f32 dir[3];
    f32 spread[3];
    f32 aim[3];
    f32 from[3];
    s32 spawned;
    s32 toSpawn;
    s32 i;
    Particle *p;
    f32 dist;
    f32 speed;
    f32 size;
    f32 range;
    f32 t;
    f32 dx;
    f32 dz;
    f32 xzDist;
    s32 damage;
    s32 health;

    aim[0] = target->worldPos[0];
    aim[1] = target->worldPos[1] + obj->vars.pgen.cfg.shots.aimHeight;
    aim[2] = target->worldPos[2];
    spawned = 0;
    obj->draw = ParticleGen_Draw;
    if (obj->vars.pgen.spawn.interval < gFrameCount - obj->vars.pgen.lastSpawnFrame) {
        toSpawn = obj->vars.pgen.spawnCount;
        obj->vars.pgen.lastSpawnFrame = gFrameCount;
    } else {
        toSpawn = 0;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if (obj->vars.pgen.state == 1 && ((p->active == 0) & (spawned < toSpawn))) {
            p->active = 1;
            spawned++;
            obj->vars.pgen.liveCount++;
            obj->vars.pgen.spawnTotal++;
            if (obj->vars.pgen.cfg.shots.spread > 0) {
                spread[0] = RandRange(-obj->vars.pgen.cfg.shots.spread, obj->vars.pgen.cfg.shots.spread) * 2;
                spread[1] = RandRange(-obj->vars.pgen.cfg.shots.spread, obj->vars.pgen.cfg.shots.spread) * 2;
                spread[2] = RandRange(-obj->vars.pgen.cfg.shots.spread, obj->vars.pgen.cfg.shots.spread) * 2;
            } else {
                spread[0] = spread[1] = spread[2] = 0.0f;
            }
            if ((owner->vid == MSLOT_MNEM) | (owner->vid == MSLOT_BRAXIS)) {
                Obj_GetMtxWorldPos(owner, from, NULL, *obj->vars.pgen.cfg.shots.fireNode);
                dir[0] = target->worldPos[0] - from[0] + spread[0];
                dir[1] = target->worldPos[1] + obj->vars.pgen.cfg.shots.aimHeight - from[1] + spread[1];
                dir[2] = target->worldPos[2] - from[2] + spread[2];
            } else {
                dir[0] = target->worldPos[0] - owner->worldPos[0] + spread[0];
                dir[1] = target->worldPos[1] + obj->vars.pgen.cfg.shots.aimHeight - owner->worldPos[1] + spread[1];
                dir[2] = target->worldPos[2] - owner->worldPos[2] + spread[2];
            }
            dist = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
            speed = (f32)obj->vars.pgen.cfg.shots.speed + RandRange(-256, 256);
            dir[0] = dir[0] / dist * speed;
            dir[1] = dir[1] / dist * speed;
            dir[2] = dir[2] / dist * speed;
            if (owner->vid == MSLOT_MNEM) {
                p->pos[0] = from[0] + spread[0];
                p->pos[1] = from[1] + spread[1];
                p->pos[2] = from[2] + spread[2];
            } else {
                p->pos[0] = owner->worldPos[0] + spread[0];
                p->pos[1] = owner->worldPos[1] + spread[1];
                p->pos[2] = owner->worldPos[2] + spread[2];
            }
            p->angle = 0;
            switch (obj->vars.pgen.pgenType) {
                case 7:
                    if (owner->vid == MSLOT_MNEM) {
                        size = RandRange(0, 7) + 3.0f;
                        p->unk_3E = 0;
                        p->scaleX = size;
                        p->scaleY = size;
                    } else if (owner->vid == MSLOT_BRAXIS) {
                        size = RandRange(2, 5) + 3.0f;
                        p->unk_3E = 0;
                        p->scaleX = size;
                        p->scaleY = size;
                    }
                    break;
                case 8:
                    p->unk_3E = 2;
                    p->scaleX = 10.0f;
                    p->scaleY = 10.0f;
                    break;
            }
            p->accel[0] = 0.0f;
            p->accel[1] = 0.0f;
            p->accel[2] = 0.0f;
            p->vel[0] = dir[0];
            p->vel[1] = dir[1];
            p->vel[2] = dir[2];
            p->color[0] = 0xFF;
            p->color[1] = 0xFF;
            p->color[2] = 0xFF;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = gFrameCount;
        }
        p->pos[0] += p->vel[0] * gDeltaTicks / 100.0f;
        p->pos[1] += p->vel[1] * gDeltaTicks / 100.0f;
        p->pos[2] += p->vel[2] * gDeltaTicks / 100.0f;
        if (owner->vid == MSLOT_BRAXIS) {
            p->scaleX += 0.45f;
            p->scaleY += 0.45f;
        } else {
            p->scaleX += p->unk_3E;
            p->scaleY += p->unk_3E;
        }
        if (p->active > 0) {
            t = (f32)(gFrameCount - p->birth) / obj->vars.pgen.cfg.shots.lifetime;
            if (t > 0.99f) {
                if (obj->vars.pgen.state != 3) {
                    p->active = 0;
                } else {
                    p->active = -1;
                }
                obj->vars.pgen.liveCount--;
            }
        }
        switch (p->active) {
            case 1:
                switch (target->type) {
                    case 13:
                        range = 100.0f;
                        if (gBoss->vid == MSLOT_BRAXIS) {
                            range = 200.0f;
                        }
                        if (target->health > 0 && gPlayerInvulnTimer == 0 && Vec3_Distance(p->pos, aim) < range) {
                            p->tex = 1;
                            p->active = 2;
                            p->vel[0] = RandRange(-(obj->vars.pgen.cfg.shots.speed >> 3), obj->vars.pgen.cfg.shots.speed >> 3);
                            p->vel[1] = RandRange(-50, obj->vars.pgen.cfg.shots.speed >> 2);
                            p->vel[2] = RandRange(-(obj->vars.pgen.cfg.shots.speed >> 3), obj->vars.pgen.cfg.shots.speed >> 3);
                            p->accel[1] = -1500.0f;
                            p->scaleX = 1.5f;
                            p->scaleY = 1.5f;
                            health = target->health;
                            damage = 6;
                            if (gBoss->vid == MSLOT_BRAXIS) {
                                damage = 50;
                            }
                            if (Obj_TakeDamage(owner, target, damage) != 0) {
                                owner->unk_28 = 0;
                            } else {
                                switch (target->vid) {
                                    case MSLOT_HERCULES_1:
                                    case MSLOT_HERCULES_2:
                                        Hercules_TakeHit(owner, target, health);
                                        break;
                                    case MSLOT_IOLAUS_1:
                                    case MSLOT_IOLAUS_2:
                                        Iolaus_TakeHit(owner, target, health);
                                        break;
                                    case MSLOT_SERENA:
                                        Serena_TakeHit(owner, target, health);
                                        break;
                                }
                            }
                        }
                        break;
                    case 18:
                        dx = p->pos[0] - aim[0];
                        dz = p->pos[2] - aim[2];
                        xzDist = sqrtf(dx * dx + dz * dz);
                        if ((target->health > 0) & (xzDist < 200.0f)) {
                            p->tex = 1;
                            p->active = 3;
                            p->vel[0] = 0.0f;
                            p->vel[2] = 0.0f;
                            p->unk_3E = 1;
                            p->vel[1] = 600.0f;
                            p->scaleX = 16.0f;
                            p->scaleY = 16.0f;
                            p->pos[0] += RandRange(-500, 500);
                            p->pos[2] += RandRange(-500, 500);
                            p->spin = RandRange(-0x2000, 0x2000);
                        }
                        break;
                }
                break;
            case 2:
                p->vel[1] += p->accel[1] * gDeltaTicks / 100.0f;
                break;
            case 3:
                p->angle += p->spin;
                p->color[3] = 0xFF - (u32)(t * 254.0f);
                break;
        }
    }
    if (state == 3 && obj->vars.pgen.liveCount <= 0) {
        state = 2;
    }
    obj->vars.pgen.state = state;
    return state;
}
#else
INCLUDE_ASM("src/game/gfx/effects", ParticleGen_UpdateShots);
#endif

/* Types 5, 6 and 11: a burst at the generator thrown out in random directions at speed
 * under gravity; colour channels selected by fadeMask fade over fadeFrames frames. Dead
 * particles stay marked 2, and the generator finishes (state 2) once none is alive. */
s32 ParticleGen_UpdateBurst(Object *obj) {
    s32 state = obj->vars.pgen.state;
    s32 count = obj->vars.pgen.maxCount;
    s32 spawned;
    s32 toSpawn;
    Particle *particles;
    s32 i;
    Particle *p;
    s32 minSpeed;
    s32 speed;
    f32 dt;
    f32 t;

    obj->draw = ParticleGen_Draw;
    particles = obj->vars.pgen.particles;
    spawned = 0;
    if (obj->vars.pgen.spawn.interval < gFrameCount - obj->vars.pgen.lastSpawnFrame) {
        toSpawn = obj->vars.pgen.spawnCount;
        obj->vars.pgen.lastSpawnFrame = gFrameCount;
    } else {
        toSpawn = 0;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if ((p->active == 0) & (spawned < toSpawn)) {
            p->active = 1;
            obj->vars.pgen.liveCount++;
            obj->vars.pgen.spawnTotal++;
            p->pos[0] = obj->worldPos[0];
            p->pos[1] = obj->worldPos[1] + obj->vars.pgen.cfg.burst.yOffset;
            p->pos[2] = obj->worldPos[2];
            p->angle = 0;
            p->scaleX = obj->vars.pgen.cfg.burst.scale;
            p->scaleY = obj->vars.pgen.cfg.burst.scale;
            p->accel[0] = 0.0f;
            p->accel[1] = obj->vars.pgen.cfg.burst.gravity;
            p->accel[2] = 0.0f;
            spawned++;
            speed = obj->vars.pgen.cfg.burst.speed;
            if (obj->vars.pgen.cfg.burst.speedJitter > 0) {
                speed += RandRange(-obj->vars.pgen.cfg.burst.speedJitter, obj->vars.pgen.cfg.burst.speedJitter);
            }
            minSpeed = -speed;
            p->vel[0] = RandRange(minSpeed, speed);
            p->vel[1] = RandRange(minSpeed, speed);
            p->vel[2] = RandRange(minSpeed, speed);
            p->color[0] = 0xFF;
            p->color[1] = 0xFF;
            p->color[2] = 0xFF;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = gFrameCount;
            p->unk_3E = p->vel[1];
        }
        if (p->active == 1) {
            dt = gDeltaTicks;
            p->vel[1] += p->accel[1] * dt / 100.0f;
            p->pos[0] += p->vel[0] * dt / 100.0f;
            p->pos[1] += p->vel[1] * dt / 100.0f;
            p->pos[2] += p->vel[2] * dt / 100.0f;
            t = (f32)(gFrameCount - p->birth) / obj->vars.pgen.cfg.burst.fadeFrames;
            if (obj->vars.pgen.cfg.burst.fadeMask & 1) {
                p->color[0] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->vars.pgen.cfg.burst.fadeMask & 2) {
                p->color[1] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->vars.pgen.cfg.burst.fadeMask & 4) {
                p->color[2] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->vars.pgen.cfg.burst.fadeMask & 8) {
                p->color[3] = 0xFF - (u32)(t * 254.0f);
            }
            if (t > 0.99f) {
                p->active = 2;
                obj->vars.pgen.liveCount--;
            }
        }
        if (obj->vars.pgen.liveCount <= 0) {
            state = 2;
        }
    }
    obj->vars.pgen.state = state;
    return state;
}

/* Draw callback of a particle generator: each live particle is a camera-facing textured quad
 * (texture textures[tex], RGBA16 or RGBA32 image resource) at its view-space position,
 * scaled by scaleX/scaleY and rolled by angle; vertices go to this frame's half of vtxBuf. */
void ParticleGen_Draw(Object *obj) {
    f32 v[3];
    f32 out[3];
    f32 m[3][3];
    f32 rot[3][3];
    s16 corner[4][2];
    s32 count = obj->vars.pgen.maxCount;
    Vtx *vtx = obj->vars.pgen.vtxBuf;
    s32 i = 0;
    Particle *particles = obj->vars.pgen.particles;
    Particle *p;
    RscImage *img;
    s32 width;
    s32 height;
    s32 depth;
    u8 *texels;
    s32 x;
    s32 y;
    s32 z;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 *textures;
    f32 halfW;
    f32 halfH;
    s32 k;
    s16 cx;
    s16 cy;
    Vtx *start;

    vtx += count * (gFrameCount & 1) * 4;
    Obj_SetDrawState(obj);
    Mtx3_Identity(m);
    v[0] = v[1] = v[2] = 0.0f;
    out[0] = out[1] = out[2] = 1.0f;
    RotMat_Load(v, m, 0, out);
    obj->image = -1;
    textures = &obj->vars.pgen.textures[0];
    for (; i < count; i++) {
        p = &particles[i];
        if (p->active == 0) {
            continue;
        }
        if (obj->image != textures[p->tex]) {
            obj->image = textures[p->tex];
            img = rsc_get_data(obj->image);
            width = img->width;
            height = img->height;
            texels = img->texels;
            depth = img->depth;
            gDPPipeSync(gDisplayListHead++);
            switch (depth) {
                case 16:
                    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_16b, width,
                                        height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                        G_TX_NOLOD, G_TX_NOLOD);
                    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                    break;
                case 32:
                    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_32b, width,
                                        height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                        G_TX_NOLOD, G_TX_NOLOD);
                    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                    break;
            }
        }
        r = p->color[0];
        g = p->color[1];
        b = p->color[2];
        a = p->color[3];
        v[0] = p->pos[0] - gCamera->worldPos[0];
        v[1] = p->pos[1] - gCamera->worldPos[1];
        v[2] = p->pos[2] - gCamera->worldPos[2];
        Mtx3_MulVec(out, gViewRot, v);
        x = out[0];
        y = out[1];
        z = out[2];
        if (out[2] < fabsf(out[0]) || out[2] < fabsf(out[1]) || out[2] < 32.0f) {
            continue;
        }
        halfW = width >> 1;
        halfH = height >> 1;
        if (p->angle != 0) {
            v[0] = halfW * p->scaleX;
            v[1] = halfH * p->scaleY;
            v[2] = 0.0f;
            Mtx3_Identity(m);
            Mtx3_RotateZ(rot, m, p->angle * 3.1415927f / 32768.0f);
            for (k = 0; k < 4; k++) {
                switch (k) {
                    case 2:
                        v[1] = -v[1];
                        break;
                    case 1:
                    case 3:
                        v[0] = -v[0];
                        break;
                }
                corner[k][0] = v[0] * rot[0][0] + v[1] * rot[0][1];
                corner[k][1] = v[0] * rot[1][0] + v[1] * rot[1][1];
            }
        } else {
            cx = halfW * p->scaleX;
            cy = halfH * p->scaleY;
            corner[0][0] = cx;
            corner[0][1] = cy;
            corner[1][0] = -cx;
            corner[1][1] = cy;
            corner[2][0] = -cx;
            corner[2][1] = -cy;
            corner[3][0] = cx;
            corner[3][1] = -cy;
        }
        start = vtx;
        vtx->v.ob[0] = corner[0][0] + x;
        vtx->v.ob[1] = corner[0][1] + y;
        vtx->v.ob[2] = z;
        vtx->v.cn[0] = r;
        vtx->v.cn[1] = g;
        vtx->v.cn[2] = b;
        vtx->v.cn[3] = a;
        vtx->v.tc[0] = 0;
        vtx->v.tc[1] = 0;
        vtx++;
        vtx->v.ob[0] = corner[1][0] + x;
        vtx->v.ob[1] = corner[1][1] + y;
        vtx->v.ob[2] = z;
        vtx->v.cn[0] = r;
        vtx->v.cn[1] = g;
        vtx->v.cn[2] = b;
        vtx->v.cn[3] = a;
        vtx->v.tc[0] = width << 6;
        vtx->v.tc[1] = 0;
        vtx++;
        vtx->v.ob[0] = corner[2][0] + x;
        vtx->v.ob[1] = corner[2][1] + y;
        vtx->v.ob[2] = z;
        vtx->v.cn[0] = r;
        vtx->v.cn[1] = g;
        vtx->v.cn[2] = b;
        vtx->v.cn[3] = a;
        vtx->v.tc[0] = width << 6;
        vtx->v.tc[1] = height << 6;
        vtx++;
        vtx->v.ob[0] = corner[3][0] + x;
        vtx->v.ob[1] = corner[3][1] + y;
        vtx->v.ob[2] = z;
        vtx->v.cn[0] = r;
        vtx->v.cn[1] = g;
        vtx->v.cn[2] = b;
        vtx->v.cn[3] = a;
        vtx->v.tc[0] = 0;
        vtx->v.tc[1] = height << 6;
        vtx++;
        gSPVertex(gDisplayListHead++, start, 4, 0);
        gSP1Quadrangle(gDisplayListHead++, 0, 3, 2, 1, 0);
    }
    TexState_Set(-1);
}

/* Hit effect of a melee blow by obj on target: rumble, a hit sound chosen by the target's kind,
 * then a spark burst (HitSpark_Create) or particle type 11. Only one at a time (gHitEffect). */
void HitEffect_Create(Object *obj, Object *target) {
    f32 pos[3];
    s32 sfx;
    s32 spray = FALSE;

    if (target == NULL) {
        return;
    }
    Rumble_SendCmd(3, 0);
    Rumble_SendCmd(2, 3);
    Rumble_SendCmd(4, 0);
    if (gHitEffect == NULL) {
        switch (obj->vid) {
            case MSLOT_IOLAUS_1:
            case MSLOT_IOLAUS_2:
                sfx = SFX0_UNK_129;
                break;
            case MSLOT_HERCULES_1:
            case MSLOT_HERCULES_2:
            case MSLOT_SERENA:
                sfx = SFX0_UNK_116;
                break;
        }
        if (target->type == OBJ_TYPE_PUSH_BLOCK || (target->type == OBJ_TYPE_THROWABLE && target->vars.throwable.kind == 7)) {
            Audio_PlaySfxAt(SFX0_UNK_120, 0, 4000.0f, obj->worldPos, 0);
        } else if (target->type == OBJ_TYPE_THROWABLE && target->vars.throwable.kind == 6) {
            Audio_PlaySfxAt(sfx, 0, 4000.0f, obj->worldPos, 0);
        } else if (target->type == OBJ_TYPE_UNK_3 || target->type == OBJ_TYPE_SCENERY) {
            switch (target->unk_D8) {
                case SFX0_UNK_61:
                    Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_147, 1, 4000.0f, obj->worldPos, 0);
                    spray = TRUE;
                    break;
                case SFX0_UNK_71:
                    Audio_PlaySfxAt(sfx, 0, 4000.0f, obj->worldPos, 0);
                    break;
                case SFX0_UNK_139:
                    Audio_PlaySfxAt(SFX0_UNK_120, 0, 4000.0f, obj->worldPos, 0);
                    break;
                default:
                    Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_147, 1, 4000.0f, obj->worldPos, 0);
                    spray = TRUE;
                    break;
            }
        } else if (target->update != Spawner_Update) {
            spray = TRUE;
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_147, 1, 4000.0f, obj->worldPos, 0);
        }
        if (!spray) {
            gHitEffect = HitSpark_Create(obj->worldPos[0] + MulSin(40, obj->rotY),
                                       obj->worldPos[1] + obj->height - 50.0f,
                                       obj->worldPos[2] + MulCos(40, obj->rotY));
        } else {
            pos[0] = obj->worldPos[0] + MulSin(50, obj->rotY);
            pos[1] = obj->worldPos[1];
            pos[2] = obj->worldPos[2] + MulCos(50, obj->rotY);
            gHitEffect = ParticleGen_Create(11, pos, 0, 16, 16, 0, (Object *)11,
                                       (Object *)(s32)(obj->height - 50.0f), 300, 150, -1300,
                                       (void *)15, 1);
        }
        gHitEffect->vars.sprite.hitAnim = obj->anim;
    } else if (gHitEffect->type == OBJ_TYPE_NONE) {
        gHitEffect = NULL;
    }
}

/* Destroys a GlowDisc_Create object: frees its buffer. */
void GlowDisc_Destroy(Object *obj) {
    free(obj->vars.disc.vtxBuf);
    Obj_Free(obj);
}

/* Creates an OBJ_TYPE_GENERIC object drawn by Obj_DrawDisc at pos, with colour rgba (default white),
 * scale and a zeroed buffer of (count + 1) * 32 bytes in vtxBuf. */
Object *GlowDisc_Create(f32 *pos, u8 *color, s32 count, f32 scale) {
    Object *obj;
    s32 size;
    void *buf;

    obj = Obj_CreateGeneric();
    obj->destroy = GlowDisc_Destroy;
    obj->type = OBJ_TYPE_GENERIC;
    obj->priority = 7;
    obj->renderState = RenderState_Pack(0, 1, 1, 1, 0, 0, 2, 0);
    obj->draw = Obj_DrawDisc;
    obj->scale[0] = obj->scale[1] = obj->scale[2] = scale;
    if (pos != NULL) {
        obj->worldPos[0] = pos[0];
        obj->worldPos[1] = pos[1];
        obj->worldPos[2] = pos[2];
    }
    obj->rotY = 0;
    obj->rotX = 0;
    obj->rotZ = 0;
    if (color != NULL) {
        obj->vars.disc.r = color[0];
        obj->vars.disc.g = color[1];
        obj->vars.disc.b = color[2];
        obj->alpha = color[3];
    } else {
        obj->vars.disc.r = 0xFF;
        obj->vars.disc.g = 0xFF;
        obj->vars.disc.b = 0xFF;
        obj->alpha = 0xFF;
    }
    size = (count + 1) * 32;
    obj->vars.disc.segments = count;
    obj->vars.disc.cullRange = 12000;
    obj->vars.disc.parent = NULL;
    obj->attachMtx = NULL;
    buf = malloc(size);
    memset(buf, 0, size);
    obj->vars.disc.vtxBuf = buf;
    return obj;
}

/* Creates the ambient particle object: a grid x grid field of particles 2144 wide and 800
 * high, of random kinds from the mask kinds (1, 2, 4, 8, 0x10), each with a random mover;
 * mode is the fade mode (gAmbientMode). */
void Ambient_Create(s32 mode, s32 kinds, s32 grid) {
    Object *obj;
    s32 size;
    void *buf;
    AmbientParticle *p;
    s32 kind;
    s32 i;
    s32 j;
    s32 c;

    gAmbientMode = mode;
    gAmbientDrift[0] = 0.0f;
    gAmbientDrift[1] = 0.0f;
    gAmbientDrift[2] = 0.0f;
    obj = Obj_CreateGeneric();
    obj->priority = 10;
    obj->update = Ambient_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_AMBIENT;
    obj->draw = (void (*)(Object *))Ambient_Draw;
    obj->alpha = 0xFF;
    obj->worldPos[0] = 0.0f;
    obj->worldPos[1] = 0.0f;
    obj->worldPos[2] = 0.0f;
    obj->vel[0] = gAmbientDrift[0];
    obj->vel[1] = gAmbientDrift[1];
    obj->vel[2] = gAmbientDrift[2];
    obj->vars.ambient.particleCount = grid * grid;
    obj->rotY = 0;
    obj->rotX = 0;
    obj->rotZ = 0;
    obj->vars.ambient.grid = grid;
    obj->vars.ambient.fadeTicks = 10;
    obj->timer = 10;
    obj->vars.ambient.fieldHeight = 800;
    obj->vars.ambient.cellSize = 2144 / grid;
    obj->vars.ambient.halfWidth = grid * obj->vars.ambient.cellSize / 2;
    size = obj->vars.ambient.particleCount * 128;
    buf = malloc(size);
    memset(buf, 0, size);
    obj->vars.ambient.vtxBuf = buf;
    switch (mode) {
        case 0:
        case 3:
            obj->vars.ambient.fadeAlpha = 0;
            break;
        case 1:
        case 2:
            obj->vars.ambient.fadeAlpha = 0xFF;
            break;
    }
    p = malloc(obj->vars.ambient.particleCount * sizeof(AmbientParticle));
    sAmbientParticles = p;
    if (kinds & 1) {
        sAmbientKind1Frames[0] = Resource_Load(IMAGE_UNK_856);
        sAmbientKind1Frames[1] = Resource_Load(IMAGE_UNK_857);
        sAmbientKind1Frames[2] = Resource_Load(IMAGE_UNK_858);
        sAmbientKind1Frames[3] = Resource_Load(IMAGE_UNK_859);
        sAmbientKind1Frames[4] = Resource_Load(IMAGE_UNK_860);
    }
    if (kinds & 2) {
        sAmbientKind2Frames[0] = Resource_Load(IMAGE_UNK_924);
        sAmbientKind2Frames[1] = Resource_Load(IMAGE_UNK_925);
        sAmbientKind2Frames[2] = Resource_Load(IMAGE_UNK_926);
        sAmbientKind2Frames[3] = Resource_Load(IMAGE_UNK_927);
        sAmbientKind2Frames[4] = Resource_Load(IMAGE_UNK_928);
        sAmbientKind2Frames[5] = Resource_Load(IMAGE_UNK_929);
    }
    if (kinds & 8) {
        sAmbientKind8Frames[0] = Resource_Load(IMAGE_UNK_476);
        sAmbientKind8Frames[1] = Resource_Load(IMAGE_UNK_477);
        sAmbientKind8Frames[2] = Resource_Load(IMAGE_UNK_478);
        sAmbientKind8Frames[3] = Resource_Load(IMAGE_UNK_479);
    }
    if (kinds & 4) {
        sAmbientKind4Frames[0] = Resource_Load(IMAGE_UNK_1480);
        sAmbientKind4Frames[1] = Resource_Load(IMAGE_UNK_1482);
        sAmbientKind4Frames[2] = Resource_Load(IMAGE_UNK_1484);
        sAmbientKind4Frames[3] = Resource_Load(IMAGE_UNK_1486);
    }
    if (kinds & 0x10) {
        sAmbientKind10Frames[0] = Resource_Load(IMAGE_UNK_1481);
        sAmbientKind10Frames[1] = Resource_Load(IMAGE_UNK_1483);
        sAmbientKind10Frames[2] = Resource_Load(IMAGE_UNK_1485);
        sAmbientKind10Frames[3] = Resource_Load(IMAGE_UNK_1487);
    }
    /* Waits for the PI to be idle; i is then 0. */
    while ((i = osPiGetStatus()) != 0) {
    }
    kind = 0;
    for (; i < obj->vars.ambient.grid; i++) {
        for (j = 0; j < obj->vars.ambient.grid; j++) {
            while (kind == 0) {
                kind = sAmbientKinds[((u32)Rand() >> 5) & kinds];
            }
            p->state = 0;
            p->pos[0] = i * obj->vars.ambient.cellSize - obj->vars.ambient.halfWidth;
            p->pos[1] = RandRange(-obj->vars.ambient.fieldHeight / 2, obj->vars.ambient.fieldHeight);
            p->pos[2] = j * obj->vars.ambient.cellSize - obj->vars.ambient.halfWidth;
            if (kind == 4 || kind == 0x10) {
                p->update = AmbientParticle_Fall;
            } else if (kind == 8) {
                p->update = AmbientParticle_Drift;
            } else {
                switch (Rand() & 1) {
                    case 0:
                        p->update = AmbientParticle_Drift;
                        break;
                    case 1:
                        p->update = AmbientParticle_Circle;
                        p->unk_3C = RandRange(0, 0xFFFF);
                        break;
                }
            }
            switch (kind) {
                case 1:
                    p->type = 1;
                    p->frames = sAmbientKind1Frames;
                    p->frameCount = 5;
                    p->frame = RandRange(0, 5);
                    p->timer = 4;
                    p->frameTime = 4;
                    p->scaleX = 1.5f;
                    p->scaleY = 1.5f;
                    p->color[0] = RandRange(0x50, 0xFF);
                    p->color[1] = RandRange(0x50, 0xFF);
                    p->color[2] = RandRange(0x50, 0xFF);
                    p->color[3] = 0xFF;
                    break;
                case 2:
                    p->type = 2;
                    p->frames = sAmbientKind2Frames;
                    p->frameCount = 6;
                    p->frame = RandRange(0, 6);
                    p->timer = 10;
                    p->frameTime = 10;
                    p->color[0] = 0xFF;
                    p->color[1] = 0xFF;
                    p->color[2] = 0xFF;
                    p->color[3] = 0xFF;
                    p->scaleX = 1.3f;
                    p->scaleY = 1.3f;
                    break;
                case 4:
                    p->type = 4;
                    p->frames = sAmbientKind4Frames;
                    p->frameCount = 4;
                    p->frame = RandRange(0, 4);
                    p->timer = 5;
                    p->frameTime = 5;
                    p->scaleX = 1.0f;
                    p->scaleY = 1.0f;
                    p->color[0] = 0xFF;
                    p->color[1] = 0xFF;
                    p->color[2] = 0xFF;
                    p->color[3] = 0xFF;
                    break;
                case 0x10:
                    p->type = 0x10;
                    p->frames = sAmbientKind10Frames;
                    p->frameCount = 4;
                    p->frame = RandRange(0, 4);
                    p->timer = 5;
                    p->frameTime = 5;
                    p->scaleX = 1.0f;
                    p->scaleY = 1.0f;
                    p->color[0] = 0xFF;
                    p->color[1] = 0xFF;
                    p->color[2] = 0xFF;
                    p->color[3] = 0xFF;
                    break;
                case 8:
                    p->type = 8;
                    p->frames = sAmbientKind8Frames;
                    p->frameCount = 4;
                    p->frame = RandRange(0, 4);
                    p->timer = 3;
                    p->frameTime = 3;
                    p->scaleX = 1.0f;
                    p->scaleY = 1.0f;
                    c = ((u32)Rand() >> 6) & 0xC;
                    p->color[0] = sAmbientKind8Colors[c + 0];
                    p->color[1] = sAmbientKind8Colors[c + 1];
                    p->color[2] = sAmbientKind8Colors[c + 2];
                    p->color[3] = sAmbientKind8Colors[c + 3];
                    break;
                case 0:
                default:
                    fatal_error("Invalid amb type:%d\n", kind);
                    break;
            }
            kind = 0;
            p->rot = 0;
            p++;
        }
    }
}

/* Sets the ambient fade mode (4 keeps it) and drift velocity. */
void Ambient_SetMode(s32 mode, f32 *vel) {
    if (mode != 4) {
        gAmbientMode = mode;
    }
    gAmbientDrift[0] = vel[0];
    gAmbientDrift[1] = vel[1];
    gAmbientDrift[2] = vel[2];
}

/* Ambient object pre-update: turns the wind in area 9, fades the alpha in or out, then moves
 * every particle (paused while a pause screen is shown). */
void Ambient_Update(Object *obj) {
    f32 vel[3];
    s32 i;
    s32 alpha;
    AmbientParticle *p;

    if (gCurrentArea == AREA_ALPSIUS) {
        vel[0] = sinf(sAmbientWindAngle * 3.1415927f / 32768.0f) * 300.0f;
        vel[1] = -300.0f;
        vel[2] = cosf(sAmbientWindAngle * 3.1415927f / 32768.0f) * 300.0f;
        Ambient_SetMode(4, vel);
        sAmbientWindAngle = (sAmbientWindAngle + 10) & 0xFFFF;
    }
    p = sAmbientParticles;
    obj->vel[0] = gAmbientDrift[0];
    obj->vel[1] = gAmbientDrift[1];
    obj->vel[2] = gAmbientDrift[2];
    switch (gAmbientMode) {
        case 0:
            obj->vars.ambient.fadeAlpha = 0;
            break;
        case 1:
            obj->vars.ambient.fadeAlpha = 0xFF;
            break;
        case 3:
            if (Obj_TickTimer(obj)) {
                alpha = obj->vars.ambient.fadeAlpha + 2;
                obj->vars.ambient.fadeAlpha = alpha;
                obj->timer = obj->vars.ambient.fadeTicks;
                if (alpha >= 0xFF) {
                    obj->vars.ambient.fadeAlpha = 0xFF;
                    gAmbientMode = 1;
                }
            }
            break;
        case 2:
            if (Obj_TickTimer(obj)) {
                alpha = obj->vars.ambient.fadeAlpha - 2;
                obj->timer = obj->vars.ambient.fadeTicks;
                obj->vars.ambient.fadeAlpha = alpha;
                if (alpha <= 0) {
                    obj->vars.ambient.fadeAlpha = 0;
                    gAmbientMode = 0;
                }
            }
            break;
    }
    if (gAmbientMode == 0) {
        obj->draw = Obj_NoOp;
        return;
    }
    Obj_SavePos(obj);
    obj->draw = (void (*)(Object *))Ambient_Draw;
    if (gPauseScreen == 0) {
        for (i = 0; i < obj->vars.ambient.particleCount; i++) {
            p->update(p);
            p++;
        }
    }
}

/* Ambient particle that drifts at a random speed (types 1, 2, 8; type 8 also jitters
 * vertically). */
void AmbientParticle_Drift(AmbientParticle *p) {
    f32 jitter[3];
    s32 range;
    s32 lo;

    switch (p->state) {
        case 0:
            p->unk_3C = 0;
            if (p->type == 1) {
                range = 200;
                p->vel[1] = RandRange(-200, 200);
            } else if (p->type == 2) {
                range = 40;
                p->vel[1] = RandRange(-40, 40);
            } else if (p->type == 8) {
                range = 250;
                p->unk_3C = 1;
                p->vel[1] = RandRange(-75, 75);
            }
            lo = -range;
            p->vel[0] = RandRange(lo, range);
            p->vel[2] = RandRange(lo, range);
            p->state = 1;
            break;
        case 1:
            jitter[0] = jitter[1] = jitter[2] = 0.0f;
            if (p->unk_3C) {
                jitter[1] = RandRange(-200, 200);
            }
            p->pos[0] += (jitter[0] + p->vel[0]) * gDeltaTicks / 100.0f;
            p->pos[1] += (jitter[1] + p->vel[1]) * gDeltaTicks / 100.0f;
            p->pos[2] += (jitter[2] + p->vel[2]) * gDeltaTicks / 100.0f;
            p->timer -= gDeltaTicks;
            if (p->timer <= 0) {
                p->timer = p->frameTime;
                if (++p->frame >= p->frameCount) {
                    p->frame = 0;
                }
            }
            break;
    }
}

/* Ambient particle that circles: velocity follows a sine of the frame counter, with per-axis
 * amplitudes picked at start. */
void AmbientParticle_Circle(AmbientParticle *p) {
    f32 ax;
    f32 ay;
    f32 az;
    f32 angle;
    s32 range;
    s32 lo;

    switch (p->state) {
        case 0:
            if (p->type == 1) {
                range = 350;
            } else if (p->type == 2) {
                range = 150;
            } else if (p->type == 8) {
                range = 225;
            }
            lo = -range;
            p->unk_3E = RandRange(lo, range);
            p->unk_40 = RandRange(lo, range);
            p->unk_42 = RandRange(lo, range);
            p->state = 1;
            break;
        case 1:
            angle = (((gFrameCount + p->unk_3C) << 7) & 0xFFFF) * 3.1415927f / 32768.0f;
            ax = p->unk_3E;
            p->vel[0] = ax * sinf(angle);
            ay = p->unk_40;
            p->vel[1] = ay * sinf(angle);
            az = p->unk_42;
            p->vel[2] = az * cosf(angle);
            p->pos[0] += p->vel[0] * gDeltaTicks / 100.0f;
            p->pos[1] += p->vel[1] * gDeltaTicks / 100.0f;
            p->pos[2] += p->vel[2] * gDeltaTicks / 100.0f;
            p->timer -= gDeltaTicks;
            if (p->timer <= 0) {
                p->timer = p->frameTime;
                if (++p->frame >= p->frameCount) {
                    p->frame = 0;
                }
            }
            break;
    }
}

#ifdef NON_MATCHING
/* Float register allocation differs (one more callee-saved register). */
/* Ambient particle that falls and sways (types 4 and 0x10, leaves): unk_3C sway amplitude,
 * unk_3E sway direction, unk_40/unk_42 phase and speed. */
void AmbientParticle_Fall(AmbientParticle *p) {
    f32 sway;
    f32 dir;

    switch (p->state) {
        case 0:
            p->vel[1] = RandRange(-200, -50);
            p->unk_3C = RandRange(75, 400);
            p->unk_3E = RandRange(0, 0xFFFF);
            p->unk_40 = RandRange(0, 8);
            p->unk_42 = RandRange(12, 14);
            p->state = 1;
            break;
        case 1:
            p->pos[1] += p->vel[1] * gDeltaTicks / 100.0f;
            sway = p->unk_3C;
            sway = sway * sinf(((gFrameCount + p->unk_40) << p->unk_42) * 3.1415927f / 32768.0f) *
                   gDeltaTicks / 100.0f;
            dir = p->unk_3E * 3.1415927f / 32768.0f;
            p->pos[0] += sway * sinf(dir);
            p->pos[0] += sway * cosf(dir);
            p->timer -= gDeltaTicks;
            if (p->timer <= 0) {
                p->timer = p->frameTime;
                if (++p->frame >= p->frameCount) {
                    p->frame = 0;
                }
            }
            break;
    }
}
#else
INCLUDE_ASM("src/game/gfx/effects", AmbientParticle_Fall);
#endif

#ifdef NON_MATCHING
/* Register allocation and scheduling differ. */
/* Draws the ambient particles as camera-facing textured quads (render mode XLU, no z-buffer);
 * the field moves with the camera and particles that leave it wrap around. Returns 1. */
s32 Ambient_Draw(Object *obj) {
    f32 rot0[3][3];
    f32 rot[3][3];
    f32 v[3];
    f32 scale[3];
    f32 camDelta[3];
    s16 corners[4][2];
    s32 unused[8];
    RscImage *img;
    u8 *texels;
    s32 width;
    s32 height;
    s32 i;
    s32 j;
    Vtx *vtx;
    s32 lastFrame;
    AmbientParticle *p;
    s32 lastType;
    s32 halfW;
    s32 fieldH;
    f32 aheadX;
    f32 aheadZ;
    f32 hw;
    f32 hh;
    s32 sx;
    s32 sy;
    s32 lo;
    s32 x;
    s32 y;
    s32 z;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    f32 baseY;

    lastFrame = -1;
    lastType = -1;
    p = sAmbientParticles;
    vtx = &obj->vars.ambient.vtxBuf[obj->vars.ambient.particleCount * (gFrameCount & 1) * 4];
    halfW = obj->vars.ambient.halfWidth;
    fieldH = obj->vars.ambient.fieldHeight;
    Obj_SetDrawState(obj);
    gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    if (gPauseScreen != 0) {
        camDelta[0] = camDelta[1] = camDelta[2] = 0.0f;
    } else {
        camDelta[0] = -(gCamera->worldPos[0] - gCamera->prevPos[0]);
        camDelta[1] = -(gCamera->worldPos[1] - gCamera->prevPos[1]);
        camDelta[2] = -(gCamera->worldPos[2] - gCamera->prevPos[2]);
    }
    Mtx3_Identity(rot0);
    baseY = 0.0f;
    v[0] = v[1] = v[2] = baseY;
    scale[0] = scale[1] = scale[2] = 1.0f;
    RotMat_Load(v, rot0, 0, scale);
    aheadX = sinf(gCamera->rotY * 3.1415927f / 32768.0f) * 1000.0f;
    i = 0;
    aheadZ = cosf(gCamera->rotY * 3.1415927f / 32768.0f) * 1000.0f;
    for (; i < obj->vars.ambient.particleCount; i++) {
        if (p->frame != lastFrame || p->type != lastType) {
            lastFrame = p->frame;
            lastType = p->type;
            img = rsc_get_data(p->frames[p->frame]);
            width = img->width;
            texels = img->texels;
            height = img->height;
            gDPPipeSync(gDisplayListHead++);
            switch (img->depth) {
                case 16:
                    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_16b, width,
                                        height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                                        G_TX_NOLOD);
                    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                    break;
                case 32:
                    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_32b, width,
                                        height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                                        G_TX_NOLOD);
                    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                    break;
            }
        }
        hw = width >> 1;
        hh = height >> 1;
        if (p->rot != 0) {
            v[0] = hw * p->scaleX;
            v[1] = hh * p->scaleY;
            v[2] = 0.0f;
            Mtx3_Identity(rot0);
            Mtx3_RotateZ(rot, rot0, p->rot * 3.1415927f / 32768.0f);
            for (j = 0; j < 4; j++) {
                switch (j) {
                    case 2:
                        v[1] = -v[1];
                        break;
                    case 1:
                    case 3:
                        v[0] = -v[0];
                        break;
                }
                corners[j][0] = v[0] * rot[0][0] + v[1] * rot[0][1];
                corners[j][1] = v[0] * rot[1][0] + v[1] * rot[1][1];
            }
        } else {
            sx = hw * p->scaleX;
            sy = hh * p->scaleY;
            corners[0][0] = sx;
            corners[1][0] = -sx;
            corners[2][0] = -sx;
            corners[3][0] = sx;
            corners[0][1] = sy;
            corners[1][1] = sy;
            corners[2][1] = -sy;
            corners[3][1] = -sy;
        }
        p->pos[0] += camDelta[0] + obj->worldPos[0];
        p->pos[1] += camDelta[1] + obj->worldPos[1];
        p->pos[2] += camDelta[2] + obj->worldPos[2];
        Mtx3_MulVec(v, gViewRot, p->pos);
        if (p->pos[0] < -halfW + aheadX) {
            p->pos[0] += 2 * (f32)halfW;
        } else if (halfW + aheadX < p->pos[0]) {
            p->pos[0] -= 2 * (f32)halfW;
        }
        if (p->pos[2] < -halfW + aheadZ) {
            p->pos[2] += 2 * (f32)halfW;
        } else if (halfW + aheadZ < p->pos[2]) {
            p->pos[2] -= 2 * (f32)halfW;
        }
        lo = -fieldH / 2;
        if (p->pos[1] < lo + baseY) {
            p->pos[1] = fieldH + (Rand() & 0x1FF) + baseY;
        } else if (fieldH + 0x200 + baseY < p->pos[1]) {
            p->pos[1] = lo + (Rand() & 0x1FF) + baseY;
        }
        r = p->color[0];
        g = p->color[1];
        b = p->color[2];
        a = p->color[3];
        z = v[2];
        x = v[0];
        y = v[1];
        p++;
        if (!(v[2] < fabsf(v[0])) && !(v[2] < fabsf(v[1])) && !(v[2] < 32.0f)) {
            vtx[0].v.ob[0] = corners[2][0] + x;
            vtx[0].v.ob[1] = corners[2][1] + y;
            vtx[0].v.ob[2] = z;
            vtx[0].v.tc[0] = 0;
            vtx[0].v.tc[1] = 0;
            vtx[0].v.cn[0] = r;
            vtx[0].v.cn[1] = g;
            vtx[0].v.cn[2] = b;
            vtx[0].v.cn[3] = a;
            vtx[1].v.ob[0] = corners[3][0] + x;
            vtx[1].v.ob[1] = corners[3][1] + y;
            vtx[1].v.ob[2] = z;
            vtx[1].v.tc[0] = width << 6;
            vtx[1].v.tc[1] = 0;
            vtx[1].v.cn[0] = r;
            vtx[1].v.cn[1] = g;
            vtx[1].v.cn[2] = b;
            vtx[1].v.cn[3] = a;
            vtx[2].v.ob[0] = corners[0][0] + x;
            vtx[2].v.ob[1] = corners[0][1] + y;
            vtx[2].v.ob[2] = z;
            vtx[2].v.tc[0] = width << 6;
            vtx[2].v.tc[1] = height << 6;
            vtx[2].v.cn[0] = r;
            vtx[2].v.cn[1] = g;
            vtx[2].v.cn[2] = b;
            vtx[2].v.cn[3] = a;
            vtx[3].v.ob[0] = corners[1][0] + x;
            vtx[3].v.ob[1] = corners[1][1] + y;
            vtx[3].v.ob[2] = z;
            vtx[3].v.tc[0] = 0;
            vtx[3].v.tc[1] = height << 6;
            vtx[3].v.cn[0] = r;
            vtx[3].v.cn[1] = g;
            vtx[3].v.cn[2] = b;
            vtx[3].v.cn[3] = a;
            gSPVertex(gDisplayListHead++, vtx, 4, 0);
            gSP1Quadrangle(gDisplayListHead++, 0, 3, 2, 1, 0);
            vtx += 4;
        }
    }
    obj->worldPos[0] = 0.0f;
    obj->worldPos[1] = 0.0f;
    obj->worldPos[2] = 0.0f;
    TexState_Set(-1);
    return 1;
}
#else
INCLUDE_ASM("src/game/gfx/effects", Ambient_Draw);
#endif

/* Creates the slot's model object (resource 0x5DA) drawn by Obj_DrawModelAnimTex, with texture
 * resource 0x3A3; OBJ_TYPE_UNK_81. */
Object *MayorGlow_Create(s32 slot) {
    Object *obj;

    Resource_LoadModelMode0(slot, MODEL_UNK_1498, 0, 0);
    sMayorGlowImages[0] = Resource_Load(IMAGE_UNK_931);
    obj = Obj_CreateModel(slot);
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_UNK_81;
    obj->draw = (void (*)(Object *))Obj_DrawModelAnimTex;
    obj->alpha = 0xF0;
    obj->vars.animTex.frameTicks = 10;
    obj->timer = 10;
    obj->vars.animTex.baseAlpha = 0xFF;
    obj->vars.animTex.scrollS = 8;
    obj->vars.animTex.scrollT = -3;
    obj->vars.animTex.tintR = 0x39;
    obj->vars.animTex.tintG = 0x7B;
    obj->vel[0] = 0.0f;
    obj->vel[1] = 0.0f;
    obj->vel[2] = 0.0f;
    obj->rotY = 0;
    obj->rotX = 0;
    obj->rotZ = 0;
    obj->vars.animTex.frame = 0;
    obj->vars.animTex.frameCount = 1;
    obj->vars.animTex.imageList = sMayorGlowImages;
    obj->vars.animTex.state = 0;
    obj->vars.animTex.texS = 0;
    obj->vars.animTex.texT = 0;
    obj->vars.animTex.tintB = 0xC6;
    obj->scale[0] = 20.0f;
    obj->scale[1] = 20.0f;
    obj->scale[2] = 20.0f;
    obj->vars.animTex.startFrame = gFrameCount;
    return obj;
}

/* Creates the slot's model object drawn by Obj_DrawModelAnimTex, pre-updated by CyclopsShockwave_Update, with
 * a looping sound emitter (SFX0_UNK_21); OBJ_TYPE_SHOCKWAVE. */
Object *CyclopsShockwave_Create(s32 slot) {
    s32 unused[4];
    Object *obj;

    obj = Obj_CreateModel(slot);
    obj->update = CyclopsShockwave_Update;
    obj->renderState = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_SHOCKWAVE;
    obj->draw = (void (*)(Object *))Obj_DrawModelAnimTex;
    obj->alpha = 0xFF;
    obj->vars.shockwave.frameTicks = 10;
    obj->timer = 10;
    obj->vars.shockwave.maxSize = 120;
    obj->vars.shockwave.imageList = &gCyclopsShockwaveImage;
    obj->vel[0] = 0.0f;
    obj->vel[1] = 0.0f;
    obj->vel[2] = 0.0f;
    obj->rotY = 0;
    obj->rotX = 0;
    obj->rotZ = 0;
    obj->vars.shockwave.frame = 0;
    obj->vars.shockwave.frameCount = 1;
    obj->vars.shockwave.baseAlpha = 0xFF;
    obj->vars.shockwave.texS = 0;
    obj->vars.shockwave.texT = 0;
    obj->vars.shockwave.scrollS = 0;
    obj->vars.shockwave.scrollT = -8;
    obj->vars.shockwave.tintR = 0xFF;
    obj->vars.shockwave.tintG = 0xFF;
    obj->vars.shockwave.tintB = 0xFF;
    obj->scale[0] = 3.0f;
    obj->scale[1] = 3.0f;
    obj->scale[2] = 3.0f;
    obj->sound = SoundEmitter_Create(SFX0_UNK_21, 0, 0);
    return obj;
}

/* Starts the ambient effect of an area: weather (Weather_Create) in smpass and alpsius, otherwise
 * ambient particles (Ambient_Create) with the area's particle kinds and grid size. */
void Ambient_InitArea(s32 area) {
    f32 vel[3];

    switch (area) {
        case AREA_ALPSIUS:
            vel[0] = 0.0f;
            vel[2] = 0.0f;
            gSectorWeather = 0xFF;
            vel[1] = -300.0f;
            Weather_Create(1, vel, 0, 0xFF);
            break;
        case AREA_SMPASS:
            vel[0] = 0.0f;
            vel[2] = 0.0f;
            gSectorWeather = 0;
            vel[1] = -300.0f;
            Weather_Create(0, vel, 0, 0);
            break;
        case AREA_NESPA:
            Ambient_Create(1, 2, 6);
            break;
        case AREA_FOREST:
        case AREA_DEMO1:
            Ambient_Create(1, 0x19, 3);
            break;
        case AREA_CAVE:
            Ambient_Create(1, 0xE, 2);
            break;
        case AREA_FARM:
            Ambient_Create(1, 0x10, 3);
            break;
        case AREA_TRAYCUS:
            Ambient_Create(1, 6, 2);
            break;
        case AREA_RDTHRACE:
            Ambient_Create(1, 0xC, 3);
            break;
        case AREA_SEAPATH:
        case AREA_PORTICUS:
        case AREA_DEMO3:
            Ambient_Create(1, 2, 2);
            break;
        case AREA_GOS:
            Ambient_Create(1, 0xA, 4);
            break;
        case AREA_DEMO5:
            break;
    }
}
