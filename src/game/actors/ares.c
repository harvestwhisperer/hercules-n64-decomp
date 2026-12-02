#include "common.h"
#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/ui/dialog.h"
#include "src/game/world/mojo.h"
#include "src/game/world/object.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"

/* Armed humanoid enemies (object type OBJ_TYPE_WARRIOR) built from one model slot `vid`:
 * MSLOT_UNK_14-MSLOT_UNK_18, MSLOT_UNK_20, MSLOT_SKELETON, MSLOT_ARES (Ares, the boss) and
 * MSLOT_UNK_23-MSLOT_UNK_32 (town people that turn hostile through a dialog); fields in
 * vars.warrior (WarriorVars). Each carries a weapon object with a trail effect (the weapon's
 * vars.weapon.trail). Ares (vars.warrior.phase.ares) splits into three: itself and the two copies
 * sAresCopy1 / sAresCopy2. */

extern s32 gAresWave;          /* Ares wave state */
extern Object *sAresCopy1;      /* Ares copies */
extern Object *sAresCopy2;
extern s32 gActorWeaponMtx;
extern s32 gAresWaveKills;          /* enemies of the current wave defeated */

/* Draws the actor, then its weapon (and the weapon's trail while alive); town people still
 * waiting for their dialog draw no weapon. */
void Warrior_Draw(Object *obj) {
    Object *weapon;

    ModelActor_Draw(obj);
    if (obj->vid >= MSLOT_UNK_23 && obj->vid <= MSLOT_UNK_32 && obj->update == Warrior_WaitDialog) {
        return;
    }
    weapon = obj->vars.warrior.weapon;
    if (weapon != NULL) {
        weapon->alpha = obj->alpha;
        Obj_DrawAttached(weapon);
        if (obj->health > 0) {
            DrawTrailEffect(weapon->vars.weapon.trail);
        }
    }
}

/* Draws the actor (ModelActor_DrawAttached) and its weapon. */
void Warrior_DrawHeld(Object *obj) {
    Object *weapon = obj->vars.warrior.weapon;

    ModelActor_DrawAttached(obj);
    Obj_DrawAttached(weapon);
}

/* Creates the actor with model `model` at (x, y, z), holding weapon model `weaponModel`
 * with a trail effect. */
Object *Warrior_Create(s32 x, s32 y, s32 z, s32 weaponModel, s32 model) {
    f32 start[3] = { 0.0f, 0.0f, 1.0f };
    f32 end[3] = { 0.0f, 0.0f, 300.0f };
    u8 color[4] = { 0xFA, 0, 0, 0 };
    Object *obj = ModelActor_Create(model, x, y, z);
    Object *weapon;
    Object *trail;

    gModelSlotObj[model] = obj;
    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->worldPos[0] = obj->vars.warrior.homeX = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = obj->vars.warrior.homeZ = z;
    obj->floorY = y;
    obj->vars.warrior.weight = 200;
    obj->vars.warrior.speed = 100;
    obj->vars.warrior.sector = -1;
    obj->vars.warrior.dropItem = -1;
    obj->vars.warrior.spawnGroup = 0;
    obj->vars.warrior.state = 0;
    obj->vars.warrior.hold.w = 0;
    obj->vars.warrior.attackCooldown = 0;
    obj->vars.warrior.mode.wander.timers = 0;
    obj->vars.warrior.mode.wander.heading = 0;
    obj->vars.warrior.animBase = 0;
    obj->vars.warrior.attackSlots = 0;
    obj->vars.warrior.fight.move = 0;
    obj->vars.warrior.phase.engaged = 0;
    obj->vars.warrior.flag.skipDaze = 0;
    if (model >= MSLOT_UNK_23 && model <= MSLOT_UNK_32) {
        if (IN_RANGE(model, MSLOT_UNK_23, MSLOT_UNK_29)) {
            obj->vars.warrior.animBase = 40;
        }
        if (model != MSLOT_UNK_28) {
            obj->update = Warrior_WaitDialog;
        } else {
            obj->update = Warrior_Update;
        }
    } else {
        obj->update = Warrior_Update;
    }
    obj->unk_28 = 0;
    if (model == MSLOT_SKELETON || model == MSLOT_UNK_32 || model == MSLOT_UNK_14 || model == MSLOT_UNK_25) {
        obj->renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    } else {
        obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    }
    obj->health = obj->maxHealth = 1;
    obj->type = OBJ_TYPE_WARRIOR;
    obj->attachMtx = &gHercGrabRootMtx;
    obj->draw = Warrior_Draw;
    obj->vars.warrior.dialogTrigger = -1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;

    weapon = Weapon_Create(weaponModel);
    weapon->priority = obj->priority;
    weapon->attachMtx = &gActorWeaponMtx;
    obj->vars.warrior.weapon = weapon;
    color[3] = 0x60;
    start[0] = 0.0f;
    start[1] = 0.0f;
    start[2] = -1.0f;
    end[0] = 0.0f;
    end[1] = 0.0f;
    end[2] = -150.0f;
    switch (model) {
        case MSLOT_UNK_14:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->vars.warrior.fadeDist = 2200;
            break;
        case MSLOT_UNK_15:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->vars.warrior.fadeDist = 2200;
            break;
        case MSLOT_UNK_16:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->vars.warrior.fadeDist = 1200;
            break;
        case MSLOT_UNK_17:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->vars.warrior.fadeDist = 2200;
            break;
        case MSLOT_UNK_18:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->vars.warrior.fadeDist = 2200;
            break;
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
            color[0] = 140;
            color[1] = 230;
            color[2] = 140;
            obj->vars.warrior.fadeDist = 2200;
            break;
        case MSLOT_UNK_20:
            color[0] = 230;
            color[1] = 140;
            color[2] = 140;
            obj->vars.warrior.fadeDist = 3000;
            break;
        case MSLOT_SKELETON:
            color[0] = 150;
            color[1] = 150;
            color[2] = 210;
            obj->vars.warrior.fadeDist = 2200;
            break;
        case MSLOT_ARES:
            color[0] = 150;
            color[1] = 150;
            color[2] = 210;
            obj->vars.warrior.fadeDist = 25000;
            break;
    }
    if (gCurrentArea == AREA_ARESLAIR) {
        obj->vars.warrior.fadeDist = 20000;
    }
    trail = TrailEffect_Create(&gActorWeaponMtx, start, end, color, 4);
    trail->update = WarriorTrail_Update;
    trail->vars.trail.owner = obj;
    trail->draw = Obj_NoOp;
    weapon->vars.weapon.trail = trail;
    ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STAND, 160);
    obj->radius = 200.0f;
    obj->height = 300.0f;
    obj->shadowSize = 125.0f;
    return obj;
}

/* Defeated: fall animation (on the back or front when it lands that way, else ANIM_WARRIOR_DEATH),
 * then fades out and frees itself and its weapon. Counts the kill (gSpawnGroupKills[spawnGroup -
 * 1], and in AREA_ARESLAIR the Ares wave counter); Ares makes its copies fade too and starts
 * "DLSTR06_ARES_DEFEATED" if the player is alive. */
void Warrior_Defeated(Object *obj) {
    s32 isAres = FALSE;
    s32 done;
    Object *weapon;

    if (obj->vid != MSLOT_ARES || obj->vars.warrior.phase.ares == 3) {
        if (obj->vid == MSLOT_ARES) {
            if (sAresCopy1->update != Ares_CopyVanish) {
                sAresCopy1->update = Ares_CopyVanish;
                sAresCopy2->update = Ares_CopyVanish;
            }
            if (obj->update != Warrior_Defeated) {
                obj->update = Warrior_Defeated;
                Audio_PlaySfxAt(guRandom() % 2 + SFX2_ARES_DEATH, 2, 6000.0f, obj->worldPos, 0);
            }
        } else if (obj->update != Warrior_Defeated) {
            obj->update = Warrior_Defeated;
            if (obj->vid == MSLOT_SKELETON) {
                Audio_PlaySfxAt(SFX2_UNK_84, 2, 5000.0f, obj->worldPos, 0);
            }
        }
        if (obj->vid != MSLOT_ARES && obj->vars.warrior.spawnGroup > 0) {
            gSpawnGroupKills[obj->vars.warrior.spawnGroup - 1]++;
            obj->vars.warrior.spawnGroup = 0;
        }
    }
    done = ModelActor_AnimOnce(obj);
    if (obj->anim != obj->vars.warrior.animBase + ANIM_WARRIOR_FALL1
        && obj->anim != obj->vars.warrior.animBase + ANIM_WARRIOR_FALL2
        && obj->anim != obj->vars.warrior.animBase + ANIM_WARRIOR_DEATH) {
        if (RandRange(-1, 7) != 0) {
            if (Obj_CanMoveBack(obj)) {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_FALL1, 384);
            } else if (Obj_CanMoveForward(obj)) {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_FALL2, 384);
            } else {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_DEATH, 128);
            }
        } else {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_DEATH, 128);
        }
    }
    if (done == 1) {
        weapon = obj->vars.warrior.weapon;
        obj->priority = 8;
        obj->alpha -= 6;
        if (weapon != NULL) {
            weapon->priority = 8;
            weapon->alpha = obj->alpha;
        }
    }
    if (obj->alpha <= 0) {
        if (obj->vid == MSLOT_ARES) {
            isAres = TRUE;
        } else if (gCurrentArea == AREA_ARESLAIR) {
            gAresWaveKills++;
        }
        obj->alpha = 0;
        Obj_DropItem(obj);
        weapon = obj->vars.warrior.weapon;
        if (weapon != NULL) {
            weapon->destroy(weapon);
        }
        obj->destroy(obj);
        if (isAres) {
            if (sAresCopy1 != NULL && sAresCopy2 != NULL && sAresCopy1->update != Ares_CopyVanish) {
                sAresCopy1->update = Ares_CopyVanish;
                sAresCopy2->update = Ares_CopyVanish;
            }
            if (gPlayer->health > 0) {
                Dialog_LoadByName("DLSTR06_ARES_DEFEATED");
            }
        }
    }
}

/* Weapon trail (its owner = the warrior): freed with its owner; drawn (command 0xFFFF) during the
 * owner's attack animations unless command is -40, which other animations turn into -60. */
void WarriorTrail_Update(Object *trail) {
    Object *owner = trail->vars.trail.owner;

    if (owner == NULL || owner->health <= 0) {
        trail->destroy(trail);
        return;
    }
    switch (owner->anim) {
        case ANIM_WARRIOR_SWING1:
        case ANIM_WARRIOR_SWING2:
        case ANIM_WARRIOR_LUNGE1:
        case ANIM_WARRIOR_LUNGE2:
        case ANIM_WARRIOR_DASH1:
        case ANIM_WARRIOR_DASH2:
        case ANIM_WARRIOR_LUNGE3:
        case ANIM_UNK_220:
        case ANIM_UNK_232:
        case ANIM_UNK_233:
        case ANIM_UNK_249:
        case ANIM_UNK_250:
        case ANIM_UNK_251:
        case ANIM_UNK_252:
            if (trail->vars.trail.command == -40) {
                break;
            }
            trail->vars.trail.command = 0xFFFF;
            /* fallthrough */
        default:
            if (trail->vars.trail.command == -40) {
                trail->vars.trail.command = -60;
            }
            break;
    }
}

/* Wanders around (homeX, homeZ) within `radius` (and its sector, if any): walks with
 * random turns, heads back when outside; faces the player instead while within fadeDist and
 * the player's stickSpeed > 30. */
void Warrior_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
    f32 speed = obj->vars.warrior.speed / 130.0f;
    s32 walkTimer;
    s32 turnTimer;
    s32 hi7C;
    s32 facing;
    s32 state;
    s32 anim;
    s32 animSpeed;
    f32 dx;
    f32 dz;
    s32 dist;
    s32 fwd;

    Obj_ReleaseAttackSlot(obj);
    facing = obj->vars.warrior.mode.wander.heading & 0xFFFF;
    hi7C = (u32)obj->vars.warrior.mode.wander.heading >> 16;
    walkTimer = (u32)obj->vars.warrior.mode.wander.timers >> 16;
    turnTimer = obj->vars.warrior.mode.wander.timers & 0xFFFF;
    state = obj->vars.warrior.state & 0xFFFF;
    animSpeed = 0;

    if (obj->vars.warrior.fadeDist >= obj->dist && gPlayer->vars.player.stickSpeed > 30) {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 15.0f);
        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_UNK_190, 160);
        obj->vars.warrior.mode.wander.heading = (hi7C << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        do {
            anim = obj->anim;
            walkTimer--;
        } while (0);
        if (state == 4) {
            anim = obj->vars.warrior.animBase + ANIM_WARRIOR_WALK;
            animSpeed = speed * 160.0f;
        }
        if (anim == obj->vars.warrior.animBase + ANIM_WARRIOR_WALK) {
            dx = obj->worldPos[0] - homeX;
            dz = obj->worldPos[2] - homeZ;
            dist = sqrtf(dx * dx + dz * dz);
            if (turnTimer != 0) {
                turnTimer--;
                obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 15.0f);
            } else if (dist > radius) {
                turnTimer = RandRange(190, 400);
                facing = atan2s(dx, dz) & 0xFFFF;
                obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 10.0f);
            } else {
                turnTimer = RandRange(70, 190);
                facing = (obj->rotY + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 15.0f);
            }
            if (obj->vars.warrior.sector >= 0) {
                obj->vel[0] = MulSin(speed * 120.0f, obj->rotY) * 2;
                obj->vel[2] = MulCos(speed * 120.0f, obj->rotY) * 2;
                Obj_ApplyVelocity(obj);
                if (!ObjectisInSector(obj, obj->vars.warrior.sector)
                    && !PointInCone(obj->worldPos[0], obj->worldPos[2], (facing + 0x8000) & 0xFFFF, homeX, homeZ,
                                      0x4000)) {
                    turnTimer = RandRange(100, 210);
                    facing = atan2s(dx, dz) & 0xFFFF;
                    obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 10.0f);
                    Obj_RestorePos(obj);
                    obj->vel[0] = MulSin(speed * 120.0f, obj->rotY) * 2;
                    obj->vel[2] = MulCos(speed * 120.0f, obj->rotY) * 2;
                    Obj_ApplyVelocity(obj);
                }
            } else {
                fwd = speed * 120.0f;
                obj->vel[0] = MulSin(fwd, obj->rotY) * 2;
                obj->vel[2] = MulCos(fwd, obj->rotY) * 2;
                Obj_ApplyVelocity(obj);
            }
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
                Obj_TurnToward(obj, gPlayer, 4);
                animSpeed = 160;
                anim = obj->vars.warrior.animBase + ANIM_WARRIOR_STAND;
            }
        }
        if (animSpeed != 0) {
            ModelActor_SetAnim(obj, anim, animSpeed);
        }
    } else if (state == 3) {
        if (obj->anim == obj->vars.warrior.animBase + ANIM_UNK_194) {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_WALK, speed * 160.0f);
            facing = (obj->rotY + 0x8000) & 0xFFFF;
            turnTimer = RandRange(130, 160);
            walkTimer = RandRange(30, 40);
        } else {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STAND, 160);
            walkTimer = RandRange(20, 50);
        }
    } else {
        if (RandRange(1, 6) >= 4) {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_WALK, speed * 160.0f);
        } else {
            if (state == 4) {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_WALK, speed * 160.0f);
            } else {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STAND, 160);
            }
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 110);
    }
    if (state == 3 && obj->anim == obj->vars.warrior.animBase + ANIM_WARRIOR_STAND) {
        obj->vars.warrior.state &= 0xFFFF0000;
    }
    obj->vars.warrior.mode.wander.heading = (hi7C << 16) | facing;
    obj->vars.warrior.mode.wander.timers = (walkTimer << 16) | turnTimer;
}

/* Fights the player at distance `dist`: runs at them beyond 900; between 265 and 900 approaches,
 * circles (moves 3/4/5: back, left, right) or lunges (ANIM_WARRIOR_DASH1/ANIM_WARRIOR_DASH2) while
 * the player's viewAngle < 0xA80; closer, attacks (Warrior_ChooseAttack) or turns towards the
 * player. */
#ifdef NON_MATCHING
/* Register allocation and the sharing of the RandRange tails in move 0 differ. */
void Warrior_Fight(Object *obj, s32 dist) {
    s32 anim;
    s32 animSpeed = 0;
    s32 lunge = FALSE;
    s32 move = obj->vars.warrior.fight.move & 0xFFFF;
    s32 timer = (u32)obj->vars.warrior.fight.move >> 16;
    f32 speed = obj->vars.warrior.speed / 130.0f;
    s32 fwd;
    s32 angle;

    if (dist > 900) {
        anim = obj->vars.warrior.animBase + ANIM_UNK_194;
        animSpeed = speed * 256.0f;
        timer = 0;
        angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 3.0f);
        move = 0;
        fwd = speed * 1000.0f;
        obj->vel[0] = MulSin(fwd, obj->rotY);
        obj->vel[2] = MulCos(fwd, obj->rotY);
        Obj_ApplyVelocity(obj);
    } else if (dist > 265) {
        if (obj->vars.warrior.attackCooldown == 0) {
            obj->vars.warrior.attackCooldown = RandRange(10, 20);
        }
        if (timer != 0) {
            timer--;
            if (timer == 0) {
                move = 0;
            }
        }
        switch (move) {
            case 0:
                if (Obj_TakeAttackSlot(obj)) {
                    move = 1;
                    if (RandRange(0, 3) != 0) {
                        timer = RandRange(5, 15);
                    } else if (dist > 500) {
                        Obj_SavePos(obj);
                        fwd = speed * 460.0f;
                        obj->vel[0] = MulSin(fwd, obj->rotY);
                        obj->vel[2] = MulCos(fwd, obj->rotY);
                        Obj_ApplyVelocity(obj);
                        move = 1;
                        if (Obj_InSectorKind(obj, 4)) {
                            timer = RandRange(5, 15);
                        } else {
                            move = 2;
                            timer = RandRange(5, 10);
                        }
                        Obj_RestorePosKeepRot(obj);
                    } else {
                        timer = RandRange(5, 10);
                    }
                } else {
                    timer = RandRange(10, 20);
                    move = (guRandom() & 1) ? 4 : 5;
                }
                break;
            case 1:
                Obj_TurnToward(obj, gPlayer, 4);
                anim = obj->vars.warrior.animBase + ANIM_UNK_186;
                animSpeed = speed * 256.0f;
                fwd = speed * 460.0f;
                obj->vel[0] = MulSin(fwd, obj->rotY);
                obj->vel[2] = MulCos(fwd, obj->rotY);
                Obj_ApplyVelocity(obj);
                break;
            case 2:
                if (gPlayer->viewAngle < 0xA80) {
                    animSpeed = 256;
                    if (guRandom() & 1) {
                        lunge = TRUE;
                        anim = obj->vars.warrior.animBase + ANIM_WARRIOR_DASH1;
                    } else {
                        lunge = TRUE;
                        anim = obj->vars.warrior.animBase + ANIM_WARRIOR_DASH2;
                    }
                    timer = 0;
                    move = 0;
                    if (obj->vid == MSLOT_ARES) {
                        Audio_PlaySfxAt(guRandom() % 4 + SFX2_ARES_ATTACK, 2, 6000.0f, obj->worldPos, 0);
                    } else if (obj->vid == MSLOT_SKELETON) {
                        Audio_PlaySfxAt(guRandom() % 4 + SFX2_UNK_80, 2, 6000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_75, 1, 4000.0f, obj->worldPos, 0);
                    }
                } else {
                    angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
                    if (obj->vid != MSLOT_ARES) {
                        obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 15.0f);
                    } else {
                        obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 10.0f);
                    }
                    animSpeed = 160;
                    anim = obj->vars.warrior.animBase + ANIM_UNK_190;
                }
                break;
            case 3:
                anim = obj->vars.warrior.animBase + ANIM_UNK_187;
                animSpeed = speed * 256.0f;
                Obj_TurnToward(obj, gPlayer, 4);
                fwd = speed * 460.0f;
                obj->vel[0] = MulSin(fwd, (obj->rotY + 0x8000) & 0xFFFF);
                obj->vel[2] = MulCos(fwd, (obj->rotY + 0x8000) & 0xFFFF);
                Obj_ApplyVelocity(obj);
                break;
            case 4:
                anim = obj->vars.warrior.animBase + ANIM_UNK_188;
                animSpeed = speed * 256.0f;
                Obj_TurnToward(obj, gPlayer, 4);
                fwd = speed * 460.0f;
                obj->vel[0] = MulSin(fwd, (obj->rotY - 0x4000) & 0xFFFF);
                obj->vel[2] = MulCos(fwd, (obj->rotY - 0x4000) & 0xFFFF);
                Obj_ApplyVelocity(obj);
                break;
            case 5:
                anim = obj->vars.warrior.animBase + ANIM_UNK_189;
                animSpeed = speed * 256.0f;
                Obj_TurnToward(obj, gPlayer, 4);
                fwd = speed * 460.0f;
                obj->vel[0] = MulSin(fwd, (obj->rotY + 0x4000) & 0xFFFF);
                obj->vel[2] = MulCos(fwd, (obj->rotY + 0x4000) & 0xFFFF);
                Obj_ApplyVelocity(obj);
                break;
        }
    } else if (move == 4 || move == 5 || move == 3) {
        if (timer != 0) {
            timer--;
            if (timer == 0) {
                move = 0;
            }
        }
        Obj_TurnToward(obj, gPlayer, 4);
        if (move == 5) {
            anim = obj->vars.warrior.animBase + ANIM_UNK_189;
            animSpeed = speed * 256.0f;
            fwd = speed * 460.0f;
            obj->vel[0] = MulSin(fwd, (obj->rotY + 0x4000) & 0xFFFF);
            obj->vel[2] = MulCos(fwd, (obj->rotY + 0x4000) & 0xFFFF);
        } else if (move == 3) {
            anim = obj->vars.warrior.animBase + ANIM_UNK_187;
            animSpeed = speed * 256.0f;
            fwd = speed * 460.0f;
            obj->vel[0] = MulSin(fwd, (obj->rotY + 0x8000) & 0xFFFF);
            obj->vel[2] = MulCos(fwd, (obj->rotY + 0x8000) & 0xFFFF);
        } else {
            anim = obj->vars.warrior.animBase + ANIM_UNK_188;
            animSpeed = speed * 256.0f;
            fwd = speed * 460.0f;
            obj->vel[0] = MulSin(fwd, (obj->rotY - 0x4000) & 0xFFFF);
            obj->vel[2] = MulCos(fwd, (obj->rotY - 0x4000) & 0xFFFF);
        }
        Obj_ApplyVelocity(obj);
    } else {
        timer = 0;
        move = 0;
        if (gPlayer->viewAngle < 0xA80) {
            if (Warrior_ChooseAttack(obj, speed)) {
                timer = (u32)obj->vars.warrior.fight.move >> 16;
                move = obj->vars.warrior.fight.move & 0xFFFF;
            }
        } else {
            if (obj->vars.warrior.attackCooldown == 0) {
                obj->vars.warrior.attackCooldown = RandRange(8, 16);
            }
            angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
            if (obj->vid != MSLOT_ARES) {
                obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 10.0f);
            } else {
                obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed * 8.0f);
            }
            animSpeed = 160;
            anim = obj->vars.warrior.animBase + ANIM_UNK_190;
        }
    }
    if (Obj_InSectorKind(obj, 4)) {
        Obj_RestorePosKeepY(obj);
        Obj_TurnToward(obj, gPlayer, 4);
        if (guRandom() % 100 != 0) {
            animSpeed = 160;
            anim = obj->vars.warrior.animBase + ANIM_WARRIOR_STAND;
        } else {
            if (guRandom() % 3 == 0) {
                anim = obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT2;
            } else {
                anim = obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT1;
            }
            animSpeed = 256;
        }
    }
    if (animSpeed != 0) {
        if (lunge) {
            ModelActor_RestartAnim(obj, anim, animSpeed);
        } else {
            ModelActor_SetAnim(obj, anim, animSpeed);
        }
    }
    obj->vars.warrior.fight.move = (timer << 16) | move;
}
#else
INCLUDE_ASM("src/game/actors/ares", Warrior_Fight);
#endif

/* Hit sounds: the player's cry (by player type; fixed for models MSLOT_UNK_20/MSLOT_SKELETON) and the
 * actor's own cry by model. */
void Warrior_PlayHitSounds(Object *obj) {
    s32 fx;
    s32 bank = 0;

    switch (obj->vid) {
        case MSLOT_UNK_20:
            fx = SFX0_UNK_116;
            if (gPlayer->vid == MSLOT_IOLAUS_1 || gPlayer->vid == MSLOT_IOLAUS_2) {
                fx = SFX0_UNK_129;
            }
            break;
        case MSLOT_SKELETON:
            fx = SFX0_UNK_102;
            break;
        default:
            if (gPlayer->vid == MSLOT_IOLAUS_1 || gPlayer->vid == MSLOT_IOLAUS_2) {
                fx = guRandom() % 4 + SFX1_UNK_126;
                bank = 1;
            } else if (gPlayer->vid == MSLOT_HERCULES_1 || gPlayer->vid == MSLOT_HERCULES_2) {
                fx = guRandom() % 2 + SFX0_UNK_114;
            }
            break;
    }
    Audio_PlaySfxAt(fx, bank, 4000.0f, obj->worldPos, 0);
    if (obj->vid == MSLOT_UNK_20) {
        Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_113, 1, 4000.0f, obj->worldPos, 0);
    } else if (obj->vid == MSLOT_ARES) {
        Audio_PlaySfxAt(guRandom() % 3 + SFX2_ARES_HURT, 2, 6000.0f, obj->worldPos, 0);
    } else if (obj->vid == MSLOT_SKELETON) {
        Audio_PlaySfxAt(guRandom() % 3 + SFX2_UNK_87, 2, 4000.0f, obj->worldPos, 0);
    } else {
        Audio_PlaySfxAt(guRandom() % 9 + SFX1_UNK_85, 1, 4000.0f, obj->worldPos, 0);
    }
}

/* Hurt: hurt animation, hit sounds and a hit effect; when it ends goes back to
 * Warrior_Update. Ares at half health or less starts summoning (Ares_SummonWaves) instead. */
void Warrior_Hurt(Object *obj) {
    f32 speed = obj->vars.warrior.speed / 130.0f;
    s32 done;
    s32 anim;

    Obj_SavePos(obj);
    if (obj->update != Warrior_Hurt) {
        if (obj->vid == MSLOT_ARES && obj->vars.warrior.phase.ares == 0 && obj->maxHealth / 2 >= obj->health) {
            Ares_SummonWaves(obj);
            return;
        }
        anim = guRandom() % 2 + ANIM_WARRIOR_HURT1;
        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + anim, speed * 128.0f);
        Warrior_PlayHitSounds(obj);
        obj->update = Warrior_Hurt;
        ParticleGen_Create(6, obj->worldPos, 0, 16, 16, 0, (Object *)11, (Object *)(s32)(obj->height - 50.0f),
                      300, 150, -1300, (void *)15, 1);
    }
    done = ModelActor_AnimOnce(obj);
    obj->vars.warrior.downTimer = 0;
    if (done == 1) {
        obj->vars.warrior.mode.wander.heading = 0;
        obj->vars.warrior.mode.wander.timers = 0;
        obj->vars.warrior.state = (obj->vars.warrior.state & 0xFFFF0000) | 3;
        if (obj->vid == MSLOT_ARES) {
            if (obj->vars.warrior.phase.ares == done) {
                obj->update = Ares_SummonWaves;
            } else if (obj->vars.warrior.phase.ares == 2) {
                obj->update = Ares_Split;
            } else {
                obj->update = Warrior_Update;
            }
        }
        /* Overrides Ares' choice above. */
        obj->update = Warrior_Update;
    }
}

/* Knocked down: slides along throwHeading (back or forward, damageTaken -1/-2) for downTimer
 * frames, falls (ANIM_WARRIOR_FALL1/ANIM_WARRIOR_FALL2, damageTaken -3), gets up
 * (ANIM_WARRIOR_GET_UP1/ANIM_WARRIOR_GET_UP2, -4); dies (Warrior_Defeated) if out of health; then
 * stays dazed for 70 frames (ANIM_WARRIOR_DAZED, -5) unless flag.skipDaze is set. Cries when
 * falling far. */
void Warrior_KnockedDown(Object *obj) {
    s32 extra = 0;
    f32 speed = obj->vars.warrior.speed / 130.0f;
    s32 slide;
    s32 done;

    if (obj->update != Warrior_KnockedDown) {
        obj->update = Warrior_KnockedDown;
        Warrior_PlayHitSounds(obj);
    }
    Obj_SavePos(obj);
    Obj_ReleaseAttackSlot(obj);
    if (obj->vid == MSLOT_ARES && obj->vars.warrior.phase.ares == 0 && obj->maxHealth / 2 >= obj->health) {
        Ares_SummonWaves(obj);
        return;
    }
    obj->vars.warrior.fight.move = (RandRange(30, 50) << 16) | 3;
    if (obj->vars.warrior.damageTaken == -1 || obj->vars.warrior.damageTaken == -2) {
        if (gPlayer->anim == ANIM_HERCULES_CHARGE_ATTACK) {
            extra = 500;
        }
        obj->vars.warrior.downTimer--;
        if (obj->vars.warrior.damageTaken == -1) {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_UNK_198, 256);
        } else {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_UNK_203, 256);
        }
        slide = extra + 1200;
        ModelActor_AnimLoop(obj);
        obj->vel[0] = MulSin(slide, obj->vars.warrior.throwHeading);
        obj->vel[2] = MulCos(slide, obj->vars.warrior.throwHeading);
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            Obj_RestorePosKeepY(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->worldPos[1] = obj->floorY = gFloorY;
        Actor_FloorHazard(obj);
        if (obj->vars.warrior.downTimer <= 0) {
            if (obj->vars.warrior.damageTaken == -1) {
                if (!Obj_CanMoveForward(obj)) {
                    ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_FALL1, 384);
                } else {
                    ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_FALL2, 384);
                }
            } else if (Obj_CanMoveBack(obj)) {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_FALL1, 384);
            } else {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_FALL2, 384);
            }
            obj->vars.warrior.damageTaken = -3;
        }
    } else if (obj->vars.warrior.damageTaken == -3) {
        if (ModelActor_AnimOnce(obj) == 1) {
            if (obj->health <= 0) {
                Warrior_Defeated(obj);
                return;
            }
            obj->vars.warrior.damageTaken = -4;
            if (obj->anim == obj->vars.warrior.animBase + ANIM_WARRIOR_FALL2) {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_GET_UP2, speed * 256.0f);
            } else {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_GET_UP1, speed * 256.0f);
            }
        }
    } else if (obj->vars.warrior.damageTaken == -4) {
        done = ModelActor_AnimOnce(obj);
        if (done == 1) {
            if (obj->vars.warrior.flag.skipDaze != 0) {
                obj->vars.warrior.downTimer = 0;
                obj->vars.warrior.damageTaken = 0;
                if (obj->vid == MSLOT_ARES && obj->vars.warrior.phase.ares == done) {
                    obj->update = Ares_SummonWaves;
                } else if (obj->vid == MSLOT_ARES && obj->vars.warrior.phase.ares == 2) {
                    obj->update = Ares_Split;
                } else {
                    obj->update = Warrior_Update;
                }
            } else {
                obj->vars.warrior.damageTaken = -5;
                obj->vars.warrior.downTimer = 70;
                DazeFx_Spawn(obj);
            }
        }
    } else if (obj->vars.warrior.damageTaken == -5) {
        obj->vars.warrior.downTimer--;
        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_DAZED, 256);
        ModelActor_AnimLoop(obj);
        if (obj->vars.warrior.downTimer == 0) {
            obj->vars.warrior.damageTaken = 0;
        }
    } else {
        if (obj->vid == MSLOT_ARES && obj->vars.warrior.phase.ares == 1) {
            obj->update = Ares_SummonWaves;
        } else if (obj->vid == MSLOT_ARES && obj->vars.warrior.phase.ares == 2) {
            obj->update = Ares_Split;
        } else {
            obj->update = Warrior_Update;
        }
    }
    if (obj->worldPos[1] - obj->floorY > 1300.0f) {
        if (obj->vid == MSLOT_SKELETON) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX2_UNK_85, 2, 6000.0f, obj->worldPos, 0);
        } else if (guRandom() & 1) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_78, 1, 5000.0f, obj->worldPos, 0);
        } else {
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_107, 1, 5000.0f, obj->worldPos, 0);
        }
    }
}

/* Player out of reach: stands turning towards the player (state 2 for 40 frames, then 1);
 * from other states goes back to wandering (state 4, Warrior_Wander). */
void Warrior_TurnToPlayer(Object *obj) {
    f32 speed = obj->vars.warrior.speed / 130.0f;
    s32 facing;
    s32 turnTimer;
    s32 state;
    s32 stateTimer;
    s32 hi7C;
    s32 hi78;
    s32 heading;

    Obj_ReleaseAttackSlot(obj);
    facing = obj->vars.warrior.mode.wander.heading & 0xFFFF;
    turnTimer = obj->vars.warrior.mode.wander.timers & 0xFFFF;
    state = obj->vars.warrior.state & 0xFFFF;
    stateTimer = (u32)obj->vars.warrior.state >> 16;
    hi7C = (u32)obj->vars.warrior.mode.wander.heading >> 16;
    hi78 = (u32)obj->vars.warrior.mode.wander.timers >> 16;
    if (state == 3) {
        state = 2;
        stateTimer = 40;
        turnTimer = 0;
    } else if (state != 2) {
        obj->vars.warrior.state = state = 4;
        Warrior_Wander(obj, obj->vars.warrior.wanderRadius, obj->vars.warrior.homeX, obj->vars.warrior.homeZ);
        return;
    } else {
        stateTimer--;
        if (stateTimer <= 0) {
            state = 1;
        }
    }
    obj->vars.warrior.state = (stateTimer << 16) | state;
    if (turnTimer != 0) {
        heading = obj->rotY & 0xFFFF;
        turnTimer--;
        if (facing + 0x2000 >= heading && heading >= facing - 0x2000) {
            turnTimer = 0;
        } else {
            if (obj->vid == MSLOT_ARES) {
                obj->rotY = AngleApproach(facing, heading, speed * 8.0f);
            } else {
                obj->rotY = AngleApproach(facing, heading, speed * 10.0f);
            }
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_UNK_190, 160);
        }
    } else {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        heading = obj->rotY & 0xFFFF;
        if (obj->vid == MSLOT_ARES) {
            obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, heading, speed * 8.0f);
        } else {
            obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, heading, speed * 10.0f);
        }
        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_UNK_190, 160);
    }
    obj->vars.warrior.mode.wander.heading = (hi7C << 16) | facing;
    obj->vars.warrior.mode.wander.timers = (hi78 << 16) | turnTimer;
}

/* Main state: finishes attack moves (moving during the lunges
 * ANIM_WARRIOR_LUNGE1-ANIM_WARRIOR_DASH2/ANIM_WARRIOR_LUNGE3 with footsteps, swing sounds),
 * celebrates when the player is dead, otherwise wanders (Warrior_Wander) beyond fadeDist, fights
 * (Warrior_Fight) when facing the player or alerted (alerted), else turns to them
 * (Warrior_TurnToPlayer). The first time it engages, a war cry by model. Ares regenerates 5 health
 * per frame while spawnGroup < 0 and starts summoning (Ares_SummonWaves) at half health. */
void Warrior_Update(Object *obj) {
    s32 done;
    s32 dist;

    if (obj->health <= 0) {
        Obj_ReleaseAttackSlot(obj);
        Warrior_Defeated(obj);
        return;
    }
    if (obj->vid == MSLOT_ARES) {
        if (obj->vars.warrior.phase.ares == 0 && obj->maxHealth / 2 >= obj->health) {
            Ares_SummonWaves(obj);
            return;
        }
        if (obj->vars.warrior.spawnGroup < 0) {
            obj->health += 5;
            if (obj->health >= obj->maxHealth) {
                obj->health = obj->maxHealth;
            }
        }
    }
    Obj_SavePos(obj);
    obj->vars.warrior.downTimer = 0;
    obj->spellHit = 0;
    if (obj->vars.warrior.damageTaken > 0) {
        obj->vars.warrior.damageTaken -= 2;
        if (obj->vars.warrior.damageTaken < 0) {
            obj->vars.warrior.damageTaken = 0;
        }
    } else {
        obj->vars.warrior.damageTaken = 0;
    }

    switch (obj->anim) {
        case ANIM_WARRIOR_SWING1:
        case ANIM_WARRIOR_SWING2:
        case ANIM_WARRIOR_TAUNT1:
        case ANIM_WARRIOR_TAUNT2:
        case ANIM_WARRIOR_BLOCK:
        case ANIM_WARRIOR_LUNGE1:
        case ANIM_WARRIOR_LUNGE2:
        case ANIM_WARRIOR_DASH1:
        case ANIM_WARRIOR_DASH2:
        case ANIM_WARRIOR_SPECIAL1:
        case ANIM_WARRIOR_SPECIAL2:
        case ANIM_WARRIOR_LUNGE3:
        case ANIM_UNK_220:
        case ANIM_UNK_232:
        case ANIM_UNK_233:
        case ANIM_UNK_236:
        case ANIM_UNK_237:
        case ANIM_UNK_248:
        case ANIM_UNK_249:
        case ANIM_UNK_250:
        case ANIM_UNK_251:
        case ANIM_UNK_252:
            done = ModelActor_AnimOnce(obj);
            break;
        default:
            done = ModelActor_AnimLoop(obj);
            break;
    }
    Warrior_AttackMove(obj);

    if (!done) {
        switch (obj->anim) {
            case ANIM_WARRIOR_LUNGE1:
            case ANIM_WARRIOR_LUNGE2:
            case ANIM_UNK_249:
            case ANIM_UNK_250:
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 0);
                obj->worldPos[1] = obj->floorY = gFloorY;
                Actor_FloorHazard(obj);
                Obj_BumpActors(obj, 150, 300, 150, 150, 0);
                if (obj->vid == MSLOT_UNK_20) {
                    Warrior_Footsteps(obj, SFX0_UNK_73, 0);
                } else if (obj->vid == MSLOT_SKELETON) {
                    Warrior_Footsteps(obj, SFX2_UNK_90, 2);
                } else if (gFloorObject != NULL) {
                    Warrior_Footsteps(obj, gFloorObject->unk_D8, 0);
                } else {
                    Warrior_Footsteps(obj, gFootstepSfx, 0);
                }
                if (obj->cooldown == 0
                    && ((obj->animTime >= 13.0f && obj->animTime <= 16.0f)
                        || (obj->animTime >= 25.0f && obj->animTime <= 28.0f))) {
                    if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                        Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_136, 0, 4000.0f, obj->worldPos, 0);
                    }
                    obj->cooldown = 3;
                }
                if (obj->worldPos[1] - obj->floorY > 1300.0f) {
                    if (obj->vid == MSLOT_SKELETON) {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX2_UNK_85, 2, 6000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_78, 1, 5000.0f, obj->worldPos, 0);
                    }
                }
                return;
            case ANIM_WARRIOR_LUNGE3:
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 0);
                obj->worldPos[1] = obj->floorY = gFloorY;
                Actor_FloorHazard(obj);
                Obj_BumpActors(obj, 150, 300, 150, 150, 0);
                if (obj->vid == MSLOT_UNK_20) {
                    Warrior_Footsteps(obj, SFX0_UNK_73, 0);
                } else if (obj->vid == MSLOT_SKELETON) {
                    Warrior_Footsteps(obj, SFX2_UNK_90, 2);
                } else if (gFloorObject != NULL) {
                    Warrior_Footsteps(obj, gFloorObject->unk_D8, 0);
                } else {
                    Warrior_Footsteps(obj, gFootstepSfx, 0);
                }
                if (obj->cooldown == 0
                    && ((obj->animTime >= 7.0f && obj->animTime <= 11.0f)
                        || (obj->animTime >= 23.0f && obj->animTime <= 27.0f))) {
                    if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                        Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_136, 0, 4000.0f, obj->worldPos, 0);
                    }
                    obj->cooldown = 4;
                }
                if (obj->worldPos[1] - obj->floorY > 1300.0f) {
                    if (obj->vid == MSLOT_SKELETON) {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX2_UNK_85, 2, 6000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_78, 1, 5000.0f, obj->worldPos, 0);
                    }
                }
                return;
            case ANIM_UNK_220:
                if (obj->cooldown == 0
                    && ((obj->animTime >= 11.0f && obj->animTime <= 14.0f)
                        || (obj->animTime >= 21.0f && obj->animTime <= 24.0f))) {
                    if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                        Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_136, 0, 4000.0f, obj->worldPos, 0);
                    }
                    obj->cooldown = 3;
                }
                return;
            case ANIM_WARRIOR_DASH1:
            case ANIM_WARRIOR_DASH2:
            case ANIM_UNK_251:
            case ANIM_UNK_252:
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 0);
                obj->worldPos[1] = obj->floorY = gFloorY;
                Actor_FloorHazard(obj);
                Obj_BumpActors(obj, 150, 300, 150, 150, 0);
                if (obj->vid == MSLOT_UNK_20) {
                    Warrior_Footsteps(obj, SFX0_UNK_73, 0);
                } else if (obj->vid == MSLOT_SKELETON) {
                    Warrior_Footsteps(obj, SFX2_UNK_90, 2);
                } else if (gFloorObject != NULL) {
                    Warrior_Footsteps(obj, gFloorObject->unk_D8, 0);
                } else {
                    Warrior_Footsteps(obj, gFootstepSfx, 0);
                }
                if (obj->cooldown == 0) {
                    if (obj->anim == ANIM_WARRIOR_DASH2 || obj->anim == ANIM_UNK_252) {
                        if (obj->animTime >= 7.0f && obj->animTime <= 11.0f) {
                            if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                                Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_136, 0, 4000.0f, obj->worldPos, 0);
                            }
                            obj->cooldown = 3;
                        }
                    } else if (obj->animTime >= 3.0f && obj->animTime <= 7.0f) {
                        if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                            Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
                        } else {
                            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_136, 0, 4000.0f, obj->worldPos, 0);
                        }
                        obj->cooldown = 3;
                    }
                }
                if (obj->worldPos[1] - obj->floorY > 1300.0f) {
                    if (obj->vid == MSLOT_SKELETON) {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX2_UNK_85, 2, 6000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_78, 1, 5000.0f, obj->worldPos, 0);
                    }
                }
                return;
            case ANIM_WARRIOR_SWING1:
            case ANIM_UNK_232:
                if (obj->cooldown == 0 && obj->animTime >= 2.0f && obj->animTime <= 5.0f) {
                    if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                        Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_136, 0, 4000.0f, obj->worldPos, 0);
                    }
                    obj->cooldown = 3;
                }
                return;
            case ANIM_WARRIOR_SWING2:
            case ANIM_UNK_233:
                if (obj->cooldown == 0 && obj->animTime >= 4.0f && obj->animTime <= 7.0f) {
                    if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                        Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_136, 0, 4000.0f, obj->worldPos, 0);
                    }
                    obj->cooldown = 3;
                }
                return;
            case ANIM_WARRIOR_TAUNT1:
            case ANIM_WARRIOR_TAUNT2:
            case ANIM_WARRIOR_BLOCK:
            case ANIM_WARRIOR_SPECIAL1:
            case ANIM_WARRIOR_SPECIAL2:
            case ANIM_UNK_236:
            case ANIM_UNK_237:
            case ANIM_UNK_248:
                return;
        }
    } else {
        switch (obj->anim) {
            case ANIM_WARRIOR_LUNGE1:
            case ANIM_WARRIOR_LUNGE3:
                if (gPlayer->health <= 0) {
                    ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT2, 256);
                    return;
                }
                obj->vars.warrior.attackCooldown = RandRange(8, 20);
                obj->rotY = ((atan2s(obj->worldPos[0] - gPlayer->worldPos[0],
                                      obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF) + 0x8000) & 0xFFFF;
                break;
            case ANIM_WARRIOR_SWING1:
            case ANIM_WARRIOR_SWING2:
            case ANIM_WARRIOR_LUNGE2:
            case ANIM_WARRIOR_DASH1:
            case ANIM_WARRIOR_DASH2:
            case ANIM_WARRIOR_SPECIAL1:
            case ANIM_WARRIOR_SPECIAL2:
            case ANIM_UNK_220:
            case ANIM_UNK_232:
            case ANIM_UNK_233:
            case ANIM_UNK_249:
            case ANIM_UNK_250:
            case ANIM_UNK_251:
            case ANIM_UNK_252:
                if (gPlayer->health <= 0) {
                    ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT2, 256);
                    return;
                }
                obj->vars.warrior.attackCooldown = RandRange(8, 20);
                break;
        }
    }

    if (obj->vars.warrior.attackCooldown != 0) {
        obj->vars.warrior.attackCooldown--;
    }
    if (gPlayer->health <= 0 && obj->vars.warrior.fadeDist + 100 > Obj_Distance(obj, gPlayer, 1, 1)) {
        dist = obj->vars.warrior.fadeDist + 100;
    } else {
        dist = Obj_Distance(obj, gPlayer, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, obj->vars.warrior.fadeDist)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    if (gDialogActive != 0) {
        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STAND, 160);
        return;
    }
    if (dist > obj->vars.warrior.fadeDist && obj->alerted == 0) {
        obj->vars.warrior.fight.move = 0;
        obj->vars.warrior.attackCooldown = 0;
        Warrior_Wander(obj, obj->vars.warrior.wanderRadius, obj->vars.warrior.homeX, obj->vars.warrior.homeZ);
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
    } else {
        if (obj->alerted != 0 || Obj_InView(obj, gPlayer, 0x5000, 1)) {
            if (obj->vid != MSLOT_ARES && obj->vars.warrior.phase.engaged == 0) {
                obj->vars.warrior.phase.engaged = 1;
                if (!IN_RANGE(obj->vid, MSLOT_UNK_23, MSLOT_UNK_29)) {
                    if (obj->vid == MSLOT_UNK_20) {
                        Audio_PlaySfxAt(guRandom() % 4 + SFX1_UNK_109, 1, 4500.0f, obj->worldPos, 0);
                    } else if (obj->vid == MSLOT_ARES) {
                        Audio_PlaySfxAt(SFX2_UNK_58, 2, 8000.0f, obj->worldPos, 0);
                    } else if (obj->vid != MSLOT_SKELETON) {
                        Audio_PlaySfxAt(guRandom() % 5 + SFX1_UNK_80, 1, 4500.0f, obj->worldPos, 0);
                    }
                }
            }
            obj->vars.warrior.mode.wander.heading = 0;
            obj->vars.warrior.mode.wander.timers = 0;
            obj->vars.warrior.state = (obj->vars.warrior.state & 0xFFFF0000) | 3;
            Warrior_Fight(obj, dist);
        } else {
            obj->vars.warrior.fight.move = 0;
            obj->vars.warrior.attackCooldown = 0;
            Warrior_TurnToPlayer(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
    }
    obj->worldPos[1] = obj->floorY = gFloorY;
    if (gWallObject != NULL) {
        obj->vars.warrior.mode.wander.timers &= 0xFFFF0000;
    }
    Actor_FloorHazard(obj);
    Obj_BumpActors(obj, 100, 100, 100, 100, 0);
    if (obj->vid == MSLOT_UNK_20) {
        Warrior_Footsteps(obj, SFX0_UNK_73, 0);
    } else if (obj->vid == MSLOT_SKELETON) {
        Warrior_Footsteps(obj, SFX2_UNK_90, 2);
    } else if (gFloorObject != NULL) {
        Warrior_Footsteps(obj, gFloorObject->unk_D8, 0);
    } else {
        Warrior_Footsteps(obj, gFootstepSfx, 0);
    }
    if (obj->worldPos[1] - obj->floorY > 1300.0f) {
        if (obj->vid == MSLOT_SKELETON) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX2_UNK_85, 2, 6000.0f, obj->worldPos, 0);
        } else {
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_78, 1, 5000.0f, obj->worldPos, 0);
        }
    }
}

/* Collision with `other` (called from tu_304C0 and the player's attacks): during attack animations
 * hits `other` (sound by weapon model, hit effect, damage doubled for Ares, knock-back); pushes the
 * two apart within range; when `damage` is non-zero and `other` hits it: may block (canBlock,
 * Warrior_TryBlock), else takes the damage: dies (Warrior_Defeated), is knocked down
 * (Warrior_KnockedDown) once the damage taken reaches knockdownDamage or when `knockDown` is set,
 * else is hurt (Warrior_Hurt). Returns bit 0 = took a hit, bit 1 = hit `other`. */
#ifdef NON_MATCHING
/* NON_MATCHING: scheduling: the prologue saves and the pushOther load are ordered differently,
 * and the ROM sets the Obj_InView arguments before the knock-back abs() chain (as in
 * Thief_Contact). */
s32 Warrior_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8, s32 canBlock) {
    s32 arg11;
    s32 absAngle;
    s32 result = 0;
    s32 push = TRUE;
    s32 inHitFrames = FALSE;
    s32 shielded = FALSE;
    s32 canHurt = TRUE;
    s32 isAres = FALSE;
    Object *attacker;
    s32 sizeX;
    s32 sizeY;
    s32 sizeZ;
    s32 minDist;
    f32 d;
    s32 dist;
    s32 angle;

    if ((obj->vars.warrior.hold.w & 0xFFFF) > 0 || obj->health <= 0 || obj->update == Ares_SummonWaves) {
        return 0;
    }
    if (obj->vid == MSLOT_ARES) {
        isAres = TRUE;
    }
    if (other != NULL) {
        if (other->vid == MSLOT_HERCULES_1 || other->vid == MSLOT_HERCULES_2) {
            if (other->vars.hercules.guarding != 0 || gDialogActive != 0) {
                shielded = TRUE;
            }
        } else if (other->vid == MSLOT_IOLAUS_1 || other->vid == MSLOT_IOLAUS_2) {
            if (other->vars.player.busy != 0 || gDialogActive != 0) {
                shielded = TRUE;
            }
        } else if (other->vid == MSLOT_SERENA) {
            if (gDialogActive != 0) {
                shielded = TRUE;
            }
        }
        attacker = other;

        if (obj->update != Warrior_SpellHitUpdate) {
            switch (obj->anim) {
                case ANIM_WARRIOR_SWING1:
                case ANIM_UNK_232:
                    if (!(obj->animTime < 3.0) && obj->animTime < 11.0 && gPlayerInvulnTimer == 0
                        && Obj_CanHit(obj, other, 0x6000, 265)) {
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if ((obj->cooldown == 0) & !shielded) {
                            if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_0
                                || obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_130, 1, 4000.0f, obj->worldPos, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            }
                            obj->cooldown = 5;
                            arg11 = 15;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300, (void *)arg11, 1);
                        }
                        if (Obj_TakeDamage(obj, other, 25 << isAres)) {
                            other->unk_28 = 0;
                            obj->vars.warrior.state = 0;
                            obj->vars.warrior.mode.wander.timers = 0;
                            obj->vars.warrior.mode.wander.heading = 0;
                        } else {
                            result |= 2;
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_WARRIOR_SWING2:
                case ANIM_UNK_233:
                    if (!(obj->animTime < 5.0) && obj->animTime < 11.0 && gPlayerInvulnTimer == 0
                        && Obj_CanHit(obj, other, 0x3000, 265)) {
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if ((obj->cooldown == 0) & !shielded) {
                            if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_0
                                || obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_130, 1, 4000.0f, obj->worldPos, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            }
                            obj->cooldown = 4;
                            arg11 = 15;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300, (void *)arg11, 1);
                        }
                        if (Obj_TakeDamage(obj, other, 35 << isAres)) {
                            other->unk_28 = 0;
                            obj->vars.warrior.state = 0;
                            obj->vars.warrior.mode.wander.timers = 0;
                            obj->vars.warrior.mode.wander.heading = 0;
                        } else {
                            result |= 2;
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_WARRIOR_LUNGE1:
                case ANIM_WARRIOR_LUNGE2:
                case ANIM_UNK_249:
                case ANIM_UNK_250:
                    if (gPlayerInvulnTimer == 0) {
                        if (obj->anim == obj->vars.warrior.animBase + ANIM_WARRIOR_LUNGE1) {
                            if ((!(obj->animTime < 15.0) && obj->animTime < 21.0)
                                || (!(obj->animTime < 22.0) && obj->animTime < 28.0)) {
                                inHitFrames = TRUE;
                            }
                        } else if (obj->anim == obj->vars.warrior.animBase + ANIM_WARRIOR_LUNGE2) {
                            if ((!(obj->animTime < 14.0) && obj->animTime < 19.0)
                                || (!(obj->animTime < 26.0) && obj->animTime < 33.0)) {
                                inHitFrames = TRUE;
                            }
                        }
                    }
                    if (inHitFrames == TRUE && Obj_CanHit(obj, other, 0x6000, 265)) {
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if ((obj->cooldown == 0) & !shielded) {
                            if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_0
                                || obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_130, 1, 4000.0f, obj->worldPos, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            }
                            obj->cooldown = 5;
                            arg11 = 15;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300, (void *)arg11, 1);
                        }
                        if (Obj_TakeDamage(obj, other, 25 << isAres)) {
                            other->unk_28 = 0;
                            obj->vars.warrior.state = 0;
                            obj->vars.warrior.mode.wander.timers = 0;
                            obj->vars.warrior.mode.wander.heading = 0;
                        } else {
                            result |= 2;
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_WARRIOR_SPECIAL1:
                case ANIM_WARRIOR_SPECIAL2:
                    if (!(obj->animTime < 13.0) && obj->animTime < 19.0 && gPlayerInvulnTimer == 0
                        && Obj_CanHit(obj, other, 0x6000, 265)) {
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if ((obj->cooldown == 0) & !shielded) {
                            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            obj->cooldown = 5;
                            arg11 = 15;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300, (void *)arg11, 1);
                        }
                        if (Obj_TakeDamage(obj, other, 25 << isAres)) {
                            other->unk_28 = 0;
                            obj->vars.warrior.state = 0;
                            obj->vars.warrior.mode.wander.timers = 0;
                            obj->vars.warrior.mode.wander.heading = 0;
                        } else {
                            result |= 2;
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_WARRIOR_LUNGE3:
                case ANIM_UNK_220:
                    if (gPlayerInvulnTimer == 0) {
                        if (obj->anim == ANIM_WARRIOR_LUNGE3) {
                            if ((!(obj->animTime < 8.0) && obj->animTime < 14.0)
                                || (!(obj->animTime < 23.0) && obj->animTime < 28.0)) {
                                inHitFrames = TRUE;
                            }
                        } else if (obj->anim == ANIM_UNK_220) {
                            if ((!(obj->animTime < 12.0) && obj->animTime < 17.0)
                                || (!(obj->animTime < 19.0) && obj->animTime < 25.0)) {
                                inHitFrames = TRUE;
                            }
                        }
                    }
                    if (inHitFrames == TRUE && Obj_CanHit(obj, other, 0x6000, 265)) {
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if ((obj->cooldown == 0) & !shielded) {
                            if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_0
                                || obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_130, 1, 4000.0f, obj->worldPos, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            }
                            obj->cooldown = 5;
                            arg11 = 15;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300, (void *)arg11, 1);
                        }
                        if (Obj_TakeDamage(obj, other, 25 << isAres)) {
                            other->unk_28 = 0;
                            obj->vars.warrior.state = 0;
                            obj->vars.warrior.mode.wander.timers = 0;
                            obj->vars.warrior.mode.wander.heading = 0;
                        } else {
                            result |= 2;
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_WARRIOR_DASH1:
                case ANIM_UNK_251:
                    if (!(obj->animTime < 8.0) && obj->animTime < 18.0 && gPlayerInvulnTimer == 0
                        && Obj_CanHit(obj, other, 0x3900, 530)) {
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if ((obj->cooldown == 0) & !shielded) {
                            if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_0
                                || obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_130, 1, 4000.0f, obj->worldPos, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            }
                            obj->cooldown = 5;
                            arg11 = 15;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300, (void *)arg11, 1);
                        }
                        if (Obj_TakeDamage(obj, other, 38 << isAres)) {
                            other->unk_28 = 0;
                            obj->vars.warrior.state = 0;
                            obj->vars.warrior.mode.wander.timers = 0;
                            obj->vars.warrior.mode.wander.heading = 0;
                            obj->vars.warrior.fight.move = 0;
                        } else {
                            result |= 2;
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_WARRIOR_DASH2:
                case ANIM_UNK_252:
                    if (!(obj->animTime < 12.0) && obj->animTime < 19.0 && gPlayerInvulnTimer == 0
                        && Obj_CanHit(obj, other, 0x3900, 530)) {
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if ((obj->cooldown == 0) & !shielded) {
                            if (obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_0
                                || obj->vars.warrior.weapon->vid == MSLOT_WARRIOR_WEAPON_1) {
                                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_130, 1, 4000.0f, obj->worldPos, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            }
                            obj->cooldown = 5;
                            arg11 = 15;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300, (void *)arg11, 1);
                        }
                        if (Obj_TakeDamage(obj, other, 41 << isAres)) {
                            other->unk_28 = 0;
                            obj->vars.warrior.state = 0;
                            obj->vars.warrior.mode.wander.timers = 0;
                            obj->vars.warrior.mode.wander.heading = 0;
                            obj->vars.warrior.fight.move = 0;
                        } else {
                            result |= 2;
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_WARRIOR_DEATH:
                case ANIM_UNK_198:
                case ANIM_UNK_203:
                case ANIM_WARRIOR_FALL1:
                case ANIM_WARRIOR_FALL2:
                case ANIM_WARRIOR_GET_UP1:
                case ANIM_WARRIOR_GET_UP2:
                case ANIM_UNK_235:
                case ANIM_UNK_238:
                case ANIM_UNK_243:
                case ANIM_UNK_244:
                case ANIM_UNK_245:
                case ANIM_UNK_246:
                case ANIM_UNK_247:
                    pushOther = FALSE;
                    /* fallthrough */
                default:
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
            }
        } else {
            sizeX = 200;
            sizeY = 500;
            sizeZ = 200;
            minDist = 200;
        }

        d = other->worldPos[0] - obj->worldPos[0];
        if (fabsf(d) > sizeX) {
            if (damage == 0 || fabsf(d) > range[0]) {
                return result;
            }
            push = FALSE;
        }
        d = other->worldPos[2] - obj->worldPos[2];
        if (fabsf(d) > sizeZ) {
            if (damage == 0 || fabsf(d) > range[2]) {
                return result;
            }
            push = FALSE;
        }
        d = other->worldPos[1] - obj->worldPos[1];
        if (fabsf(d) > sizeY) {
            if (damage == 0 || fabsf(d) > range[1]) {
                return result;
            }
            push = FALSE;
        }
        dist = Obj_Distance(other, obj, 0, 0);
        if (dist > minDist) {
            if (damage != 0) {
                if (dist > maxDist) {
                    return result;
                }
                push = FALSE;
            } else {
                return result;
            }
        }
        if (obj->update != Warrior_SpellHitUpdate && obj->anim != ANIM_UNK_221 && obj->anim != ANIM_UNK_257) {
            obj->vars.warrior.mode.wander.timers = 0;
            obj->vars.warrior.mode.wander.heading = 0;
        }
        if (obj->update == Ares_Split) {
            pushOther = FALSE;
        }
        if (obj->update == Ares_CopyVanish) {
            pushOther = FALSE;
        }
        if (obj->update == Warrior_WaitDialog) {
            pushOther = FALSE;
        }
        if (push) {
            if (pushOther) {
                Obj_PushOut(obj, other, minDist, dist);
            } else {
                Obj_PushOut(other, obj, minDist, dist);
            }
        }
    } else {
        attacker = gPlayer;
    }

    if (obj->update == Ares_CopyVanish || obj->update == Warrior_WaitDialog) {
        return result;
    }
    if (obj->update == Warrior_KnockedDown && obj->vars.warrior.damageTaken != -5) {
        canHurt = FALSE;
    }
    if (damage != 0 && canHurt && Obj_InHitArc(other, obj, arg8, 0xA000)) {
        if (canBlock && Warrior_TryBlock(obj)) {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_BLOCK, 256);
            return result;
        }
        /* Always true: town people's dialog triggers are marked done. */
        if (obj->vid >= MSLOT_UNK_23 || obj->vid <= MSLOT_UNK_32) {
            if (obj->vars.warrior.dialogTrigger != -1) {
                gTriggers[obj->vars.warrior.dialogTrigger].done = 1;
            }
        }
        obj->unk_28 = 0xC4;
        obj->vars.warrior.flashStep = arg5;
        obj->vars.warrior.mode.wander.heading = 0;
        obj->vars.warrior.mode.wander.timers = 0;
        obj->vars.warrior.state = (obj->vars.warrior.state & 0xFFFF0000) | 3;
        if (!knockDown) {
            if (Obj_TakeDamage(other, obj, damage)) {
                Obj_ReleaseAttackSlot(obj);
                obj->unk_28 = 0;
                Warrior_PlayHitSounds(obj);
                Warrior_Defeated(obj);
                result |= 1;
                return result;
            }
        } else {
            Obj_TakeDamage(other, obj, damage);
        }
        if (obj->vars.warrior.damageTaken >= obj->vars.warrior.knockdownDamage || knockDown) {
            angle = WrapAngleS16(attacker->rotY - obj->rotY);
            absAngle = ABS(angle);
            angle = 0x4000 - absAngle;
            angle = ABS(angle);
            obj->vars.warrior.downTimer = angle >> 11;
            if (Obj_InView(obj, attacker, 0x8000, 0)) {
                obj->vars.warrior.damageTaken = -2;
                obj->vars.warrior.throwHeading = (obj->rotY + 0x8000) & 0xFFFF;
            } else {
                obj->vars.warrior.damageTaken = -1;
                obj->vars.warrior.throwHeading = obj->rotY;
            }
            obj->vars.warrior.flag.skipDaze = knockDown;
            Warrior_KnockedDown(obj);
        } else if (obj->vars.warrior.damageTaken == -5 || obj->vars.warrior.damageTaken >= 0) {
            obj->vars.warrior.damageTaken += damage;
            Warrior_Hurt(obj);
        }
        result |= 1;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/actors/ares", Warrior_Collide);
#endif

/* Town person waiting for its dialog: adds its dialog trigger (name gNpcDialogNames[variant]) once,
 * stands (ANIM_UNK_221, ANIM_UNK_257 for MSLOT_UNK_23-MSLOT_UNK_28) or walks around home
 * (Actor_Wander) unless the player came within 400; registers itself as dialog object when within
 * range. Turns hostile (Warrior_Update, loading its animations) when the dialog sets
 * gDialogVars.unk_70 to its variant. */
void Warrior_WaitDialog(Object *obj) {
    s32 dist;
    s32 anim;

    if (obj->vars.warrior.dialogTrigger == -1) {
        obj->vars.warrior.dialogTrigger = Trigger_Add(obj, 6, 1, 400, 1, gNpcDialogNames[obj->vars.warrior.variant], NULL);
    }
    dist = Obj_Distance(obj, gPlayer, 1, 1);
    if (Actor_OutOfRange(obj, dist, obj->vars.warrior.fadeDist)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    Obj_SavePos(obj);
    if (dist < 400) {
        obj->vars.warrior.flag.playerNear = 1;
    }
    gTriggers[obj->vars.warrior.dialogTrigger].range = obj->vars.warrior.range;
    if (obj->vars.warrior.sector == -1) {
        Obj_TurnToward(obj, gPlayer, 6);
    }
    if (obj->vars.warrior.range >= dist) {
        gModelSlotObj[obj->vid] = obj;
        gDialogCamTargets[12] = obj;
    }
    if (obj->dialogAnim == 1) {
        obj->dialogAnim = 0;
        return;
    }
    if (gDialogVars.unk_70 == obj->vars.warrior.variant) {
        obj->update = Warrior_Update;
        gDialogVars.unk_70 = -1;
        gTriggers[obj->vars.warrior.dialogTrigger].done = 1;
        if (obj->vid >= MSLOT_UNK_23) {
            if (obj->vid <= MSLOT_UNK_28) {
                Warrior_LoadAnimSet2();
            } else if (obj->vid <= MSLOT_UNK_32) {
                Warrior_LoadAnimSet1();
            }
        }
    } else {
        ModelActor_AnimLoop(obj);
        anim = ANIM_UNK_221;
        if (IN_RANGE(obj->vid, MSLOT_UNK_23, MSLOT_UNK_29)) {
            anim = ANIM_UNK_257;
        }
        if (obj->vars.warrior.sector != -1 && gDialogActive == 0 && obj->vars.warrior.flag.playerNear == 0) {
            Actor_Wander(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_WALK, anim, obj->vars.warrior.homeX,
                         obj->vars.warrior.homeZ);
            if (obj->vid == MSLOT_UNK_20) {
                Warrior_Footsteps(obj, SFX0_UNK_73, 0);
            } else if (obj->vid == MSLOT_SKELETON) {
                Warrior_Footsteps(obj, SFX2_UNK_90, 2);
            } else if (gFloorObject != NULL) {
                Warrior_Footsteps(obj, gFloorObject->unk_D8, 0);
            } else {
                Warrior_Footsteps(obj, gFootstepSfx, 0);
            }
        } else {
            ModelActor_RestartAnim(obj, anim, 160);
            if (obj->vars.warrior.flag.playerNear != 0) {
                Obj_TurnToward(obj, gPlayer, 6);
            }
            obj->vars.warrior.flag.playerNear = 0;
        }
    }
}

/* Called when hit: returns 1 when the hit is blocked. Already blocking (ANIM_WARRIOR_BLOCK) or
 * splitting always blocks; dazed, stunned (Warrior_SpellHitUpdate), flashStep == -1, spellHit or
 * hurt never; otherwise one time in three (MSLOT_UNK_20, Ares) or four blocks, with a spark and a
 * clang. */
s32 Warrior_TryBlock(Object *obj) {
    s32 blocked;

    if (obj->anim == obj->vars.warrior.animBase + ANIM_WARRIOR_BLOCK) {
        return 1;
    }
    if (obj->update == Ares_Split) {
        return 1;
    }
    if (obj->vars.warrior.damageTaken != -5 && obj->vars.warrior.flashStep != -1 && obj->update != Warrior_SpellHitUpdate && obj->spellHit == 0
        && (obj->anim < obj->vars.warrior.animBase + ANIM_WARRIOR_HURT1
            || obj->anim >= obj->vars.warrior.animBase + ANIM_WARRIOR_DAZED)) {
        if (obj->vid == MSLOT_UNK_20 || obj->vid == MSLOT_ARES) {
            if (guRandom() % 3 == 0) {
                blocked = TRUE;
            } else {
                blocked = FALSE;
            }
        } else {
            if ((guRandom() & 3) == 0) {
                blocked = TRUE;
            } else {
                blocked = FALSE;
            }
        }
        if (blocked) {
            Spark_Create(obj->worldPos[0], obj->worldPos[1] + obj->height - 50.0f, obj->worldPos[2]);
            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_134, 0, 4000.0f, obj->worldPos, 0);
        }
        return blocked;
    }
    return 0;
}

/* Picks an attack when close to the player. Models
 * MSLOT_UNK_14-MSLOT_UNK_18/MSLOT_UNK_23-MSLOT_UNK_32: lunge ANIM_WARRIOR_LUNGE1, swings
 * ANIM_WARRIOR_SWING1/ANIM_WARRIOR_SWING2 or the special moves
 * ANIM_WARRIOR_SPECIAL1/ANIM_WARRIOR_SPECIAL2, with a shout; while recovering (attackCooldown) one
 * time in seven starts circling (returns 1, fight.move set), else stands (rarely taunts
 * ANIM_WARRIOR_TAUNT1/ANIM_WARRIOR_TAUNT2). Others: chain ANIM_WARRIOR_LUNGE1/ANIM_WARRIOR_LUNGE3
 * into their follow-up, lunge (ANIM_WARRIOR_LUNGE1/ANIM_WARRIOR_LUNGE3) or swing, with a shout by
 * model. */
#ifdef NON_MATCHING
/* Block layout and tail merging of the animation/shout calls differ. */
s32 Warrior_ChooseAttack(Object *obj, f32 speed) {
    s32 circling = FALSE;
    s32 timer;
    s32 move;

    if (obj->vid >= MSLOT_UNK_14
        && (obj->vid <= MSLOT_UNK_18 || (obj->vid <= MSLOT_UNK_32 ? obj->vid >= MSLOT_UNK_23 : FALSE))) {
        if (obj->vars.warrior.attackCooldown == 0) {
            if (!(guRandom() & 3)) {
                ModelActor_StartAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_LUNGE1, speed * 196.0f);
                return 0;
            }
            switch (guRandom() % 5) {
                case 0:
                    ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_SWING2, speed * 196.0f);
                    break;
                case 2:
                    if (!IN_RANGE(obj->vid, MSLOT_UNK_23, MSLOT_UNK_29)) {
                        ModelActor_SetAnim(obj, ANIM_WARRIOR_SPECIAL2, speed * 300.0f);
                    } else {
                        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_SWING1, speed * 196.0f);
                    }
                    break;
                case 3:
                    if (IN_RANGE(obj->vid, MSLOT_UNK_23, MSLOT_UNK_29)) {
                        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_SWING2, speed * 196.0f);
                    } else {
                        ModelActor_SetAnim(obj, ANIM_WARRIOR_SPECIAL1, speed * 256.0f);
                    }
                    break;
                default:
                    ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_SWING1, speed * 196.0f);
                    break;
            }
            Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_75, 1, 4000.0f, obj->worldPos, 0);
            return 0;
        }
        if (guRandom() % 7 == 0) {
            timer = RandRange(10, 20);
            move = (guRandom() & 1) ? 4 : 5;
            circling = TRUE;
            obj->vars.warrior.fight.move = (timer << 16) | move;
            obj->vars.warrior.attackCooldown = 1;
        } else if (guRandom() % 100 == 0) {
            if (guRandom() % 3 == 0) {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT2, 256);
            } else {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT1, 256);
            }
        } else {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STAND, 256);
        }
        return circling;
    }
    if (obj->anim == ANIM_WARRIOR_LUNGE1 || obj->anim == ANIM_WARRIOR_LUNGE3) {
        if (guRandom() % 5 >= 3) {
            ModelActor_SetAnim(obj, obj->anim + 1, speed * 196.0f);
            return 0;
        }
        if (obj->vars.warrior.attackCooldown == 0) {
            if (guRandom() % 3 == 0) {
                ModelActor_SetAnim(obj, ANIM_WARRIOR_SWING2, speed * 196.0f);
            } else {
                ModelActor_SetAnim(obj, ANIM_WARRIOR_SWING1, speed * 196.0f);
            }
            if (obj->vid == MSLOT_ARES) {
                Audio_PlaySfxAt(guRandom() % 4 + SFX2_ARES_ATTACK, 2, 6000.0f, obj->worldPos, 0);
            } else if (obj->vid == MSLOT_SKELETON) {
                Audio_PlaySfxAt(guRandom() % 4 + SFX2_UNK_80, 2, 6000.0f, obj->worldPos, 0);
            } else {
                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_75, 1, 4000.0f, obj->worldPos, 0);
            }
            return 0;
        }
        if (guRandom() % 100 == 0) {
            if (guRandom() % 3 == 0) {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT2, 256);
            } else {
                ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT1, 256);
            }
        } else {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STAND, 256);
        }
        return circling;
    }
    if (obj->vars.warrior.attackCooldown == 0) {
        if (guRandom() % 3 == 0) {
            if (guRandom() & 1) {
                ModelActor_StartAnim(obj, ANIM_WARRIOR_LUNGE3, speed * 196.0f);
            } else {
                ModelActor_StartAnim(obj, ANIM_WARRIOR_LUNGE1, speed * 196.0f);
            }
            return 0;
        }
        if (guRandom() % 3 == 0) {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_SWING2, speed * 196.0f);
        } else {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_SWING1, speed * 196.0f);
        }
        if (obj->vid == MSLOT_ARES) {
            Audio_PlaySfxAt(guRandom() % 4 + SFX2_ARES_ATTACK, 2, 6000.0f, obj->worldPos, 0);
        } else if (obj->vid == MSLOT_SKELETON) {
            Audio_PlaySfxAt(guRandom() % 4 + SFX2_UNK_80, 2, 6000.0f, obj->worldPos, 0);
        } else {
            Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_75, 1, 4000.0f, obj->worldPos, 0);
        }
        return 0;
    }
    if (guRandom() % 100 == 0) {
        if (guRandom() % 3 == 0) {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT2, 256);
        } else {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT1, 256);
        }
    } else {
        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STAND, 256);
    }
    return circling;
}
#else
INCLUDE_ASM("src/game/actors/ares", Warrior_ChooseAttack);
#endif

/* Moves forward during the attack animations (lunges ANIM_WARRIOR_LUNGE1/ANIM_WARRIOR_LUNGE3 early,
 * ANIM_WARRIOR_LUNGE2 late, the dashes ANIM_WARRIOR_DASH1/ANIM_WARRIOR_DASH2 at speed 2500 in their
 * first 9 frames, stopping at walls). */
void Warrior_AttackMove(Object *obj) {
    f32 speed = obj->vars.warrior.speed / 130.0f;

    switch (obj->anim) {
        case ANIM_WARRIOR_LUNGE1:
        case ANIM_UNK_249:
            if (obj->animTime < 12.0) {
                Obj_SetForwardSpeed(obj, speed * 196.0f);
            }
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
            }
            break;
        case ANIM_WARRIOR_LUNGE2:
        case ANIM_UNK_250:
            if (obj->animTime > 38.0) {
                Obj_SetForwardSpeed(obj, speed * 190.0f);
            }
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
            }
            break;
        case ANIM_WARRIOR_DASH1:
        case ANIM_WARRIOR_DASH2:
        case ANIM_UNK_251:
        case ANIM_UNK_252:
            if (obj->animTime < 9.0) {
                Obj_SetForwardSpeed(obj, speed * 2500.0f);
                Obj_ApplyVelocity(obj);
                if (Obj_InSectorKind(obj, 4)) {
                    Obj_RestorePosKeepY(obj);
                    Obj_TurnToward(obj, gPlayer, 4);
                    if (guRandom() % 100 == 0) {
                        if (guRandom() % 3 == 0) {
                            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT2, 256);
                        } else {
                            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_TAUNT1, 256);
                        }
                    } else {
                        ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STAND, 160);
                    }
                }
            }
            break;
        case ANIM_WARRIOR_LUNGE3:
            if (obj->animTime < 22.0) {
                Obj_SetForwardSpeed(obj, speed * 196.0f);
            }
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
            }
            break;
    }
}

/* Hit by a spell (Hercules_Spells): frozen in Warrior_SpellHitUpdate (damage `damage`, 1 for Ares)
 * until mode.stun.spellStun is cleared, facing away from or towards the player; `arg3` != -1
 * plays a struggle animation (ANIM_WARRIOR_STRUGGLE1/ANIM_WARRIOR_STRUGGLE2). */
void Warrior_SpellHit(Object *obj, s32 damage, s32 arg2, s32 arg3) {
    s32 angle;
    s32 diff;

    Obj_ReleaseAttackSlot(obj);
    if (obj->health > 0 && obj->update != Ares_Split && obj->update != Ares_SummonWaves
        && obj->update != Ares_CopyVanish) {
        /* Always true: town people's dialog triggers are marked done. */
        if (obj->vid >= MSLOT_UNK_23 || obj->vid <= MSLOT_UNK_32) {
            if (obj->vars.warrior.dialogTrigger != -1) {
                gTriggers[obj->vars.warrior.dialogTrigger].done = 1;
            }
        }
        obj->update = Warrior_SpellHitUpdate;
        obj->vars.warrior.state = (obj->vars.warrior.state & 0xFFFF0000) | 3;
        if (obj->vid == MSLOT_ARES) {
            obj->vars.warrior.mode.stun.damage = 1;
        } else {
            obj->vars.warrior.mode.stun.damage = damage;
        }
        obj->vars.warrior.mode.stun.spellStun = arg2;
        obj->vars.warrior.flashStep = arg3;
        angle = WrapAngleS16(gPlayer->rotY - obj->rotY);
        diff = 0x4000 - ABS(angle);
        obj->vars.warrior.downTimer = ABS(diff) >> 11;
        if (Obj_InView(obj, gPlayer, 0x8000, 0)) {
            obj->vars.warrior.damageTaken = -2;
            obj->vars.warrior.throwHeading = (obj->rotY + 0x8000) & 0xFFFF;
        } else {
            obj->vars.warrior.damageTaken = -1;
            obj->vars.warrior.throwHeading = obj->rotY;
        }
        if (arg3 != -1) {
            ModelActor_SetAnim(obj, obj->vars.warrior.animBase + ANIM_WARRIOR_STRUGGLE1 + guRandom() % 2, 256);
        }
        Warrior_SpellHitUpdate(obj);
    }
}

/* Spell-stunned: flashes (unk_28) and animates while flashStep != -1; once released
 * (mode.stun.spellStun == 0) takes mode.stun.damage: dies (Warrior_Defeated) or is knocked down
 * (Warrior_KnockedDown). */
void Warrior_SpellHitUpdate(Object *obj) {
    if (obj->vars.warrior.flashStep != -1) {
        if (guRandom() % 3 == 0) {
            obj->unk_28 = RandRange(130, 190);
        } else {
            obj->unk_28 = 0;
        }
        ModelActor_AnimLoop(obj);
    }
    if (obj->vars.warrior.mode.stun.spellStun == 0) {
        obj->unk_28 = 0;
        obj->vars.warrior.flashStep = 0;
        if (Obj_TakeDamage(gPlayer, obj, obj->vars.warrior.mode.stun.damage)) {
            Obj_ReleaseAttackSlot(obj);
            obj->unk_28 = 0;
            Warrior_Defeated(obj);
            return;
        }
        obj->vars.warrior.mode.stun.damage = 0;
        obj->vars.warrior.mode.stun.spellStun = 0;
        obj->vars.warrior.flag.skipDaze = 1;
        Warrior_KnockedDown(obj);
    }
}

/* Footsteps: plays `sfx` (-1: gFootstepSfx; bank 1 for SFX0_UNK_139) and `sfx + 1` at the two step
 * frames of the walk/run/strafe and lunge animations; unk_D8 = step 2 played << 16 | step 1
 * played. */
void Warrior_Footsteps(Object *obj, s32 sfx, s32 bank) {
    s32 fx;
    s32 first;
    s32 second;
    f32 step1;
    f32 step2;

    if (obj->unk_D8 == -1) {
        obj->unk_D8 = 0;
    }
    fx = sfx;
    first = obj->unk_D8 & 0xFFFF;
    second = (u32)obj->unk_D8 >> 16;
    if (fx == -1) {
        fx = gFootstepSfx;
    }
    step1 = 0.0f;
    switch (obj->anim) {
        case ANIM_WARRIOR_WALK:
        case ANIM_UNK_190:
            step1 = 9.0f;
            step2 = 25.0f;
            break;
        case ANIM_UNK_186:
        case ANIM_UNK_226:
            step1 = 9.0f;
            step2 = 22.0f;
            break;
        case ANIM_UNK_187:
        case ANIM_UNK_227:
            step1 = 16.0f;
            step2 = 29.0f;
            break;
        case ANIM_UNK_188:
        case ANIM_UNK_189:
        case ANIM_UNK_228:
        case ANIM_UNK_229:
            step1 = 16.0f;
            step2 = 27.0f;
            break;
        case ANIM_UNK_194:
            step1 = 15.0f;
            step2 = 31.0f;
            break;
        case ANIM_WARRIOR_LUNGE1:
            step1 = 10.0f;
            step2 = 20.0f;
            break;
        case ANIM_WARRIOR_LUNGE2:
            step1 = 30.0f;
            step2 = 40.0f;
            break;
        case ANIM_WARRIOR_LUNGE3:
            step1 = 10.0f;
            step2 = 30.0f;
            break;
    }
    if (fx == SFX0_UNK_139) {
        bank = 1;
    }
    if (step1 > 0.0f) {
        if (obj->animTime >= step1 && (obj->animTime < step2) & (first == 0)) {
            first = 1;
            second = 0;
            Audio_PlaySfxAt(fx, bank, 4000.0f, obj->worldPos, 0);
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && second == 0) {
            first = 0;
            second = 1;
            Audio_PlaySfxAt(fx + 1, bank, 4000.0f, obj->worldPos, 0);
        }
        obj->unk_D8 = (second << 16) | first;
    }
}

/* Ares at half health: fades out and summons waves of four (thieves, then actors ACTOR_UNK_32,
 * ACTOR_UNK_33, ACTOR_UNK_34, ACTOR_UNK_50), each once the previous one is defeated (gAresWaveKills
 * == 4); after the last, fades back in and splits (Ares_Split). */
void Ares_SummonWaves(Object *obj) {
    Object *weapon;
    Object *point;
    Object *minion;
    s32 i;

    if (obj->update != Ares_SummonWaves) {
        obj->vars.warrior.phase.ares = 1;
        obj->vars.warrior.flashStep = 0;
        obj->unk_28 = 0;
        obj->update = Ares_SummonWaves;
        gAresWave = 0;
        obj->priority = 8;
        Audio_PlaySfxAt(SFX2_UNK_59, 2, 8000.0f, obj->worldPos, 0);
        Audio_PlaySfxAt(SFX0_UNK_100, 0, 6000.0f, obj->worldPos, 0);
    }
    switch (gAresWave) {
        case 0:
            obj->alpha -= 6;
            if (obj->alpha < 0) {
                obj->alpha = 0;
                gAresWave = 1;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&gAresLairObjects)[i];
                    minion = actor_spawn(ACTOR_THIEF, point->worldPos[0], point->worldPos[1],
                                         point->worldPos[2]);
                    Actor_SetParams(minion, NULL, ACTOR_THIEF);
                    minion->collision = 0;
                    minion->vars.actor.dropItem = 85;
                    minion->vars.actor.sector = -1;
                    Obj_TurnToward(minion, gPlayer, 1);
                }
                Audio_PlaySfxAt(SFX2_UNK_58, 2, 8000.0f, minion->worldPos, 0);
            }
            weapon = obj->vars.warrior.weapon;
            if (weapon != NULL) {
                weapon->priority = 8;
                weapon->alpha = obj->alpha;
            }
            break;
        case 1:
            if (gAresWaveKills == 4) {
                gAresWave = 2;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&gAresLairObjects)[i];
                    minion = actor_spawn(ACTOR_UNK_32, point->worldPos[0], point->worldPos[1],
                                         point->worldPos[2]);
                    Actor_SetParams(minion, NULL, ACTOR_UNK_32);
                    minion->collision = 0;
                    minion->vars.actor.dropItem = 85;
                    minion->vars.actor.sector = -1;
                    Obj_TurnToward(minion, gPlayer, 1);
                }
                Audio_PlaySfxAt(SFX2_UNK_58, 2, 8000.0f, minion->worldPos, 0);
            }
            break;
        case 2:
            if (gAresWaveKills == 4) {
                gAresWave = 3;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&gAresLairObjects)[i];
                    minion = actor_spawn(ACTOR_UNK_33, point->worldPos[0], point->worldPos[1],
                                         point->worldPos[2]);
                    Actor_SetParams(minion, NULL, ACTOR_UNK_33);
                    minion->collision = 0;
                    minion->vars.actor.dropItem = 85;
                    minion->vars.actor.sector = -1;
                    Obj_TurnToward(minion, gPlayer, 1);
                }
                Audio_PlaySfxAt(SFX2_UNK_58, 2, 8000.0f, minion->worldPos, 0);
            }
            break;
        case 3:
            if (gAresWaveKills == 4) {
                gAresWave = 4;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&gAresLairObjects)[i];
                    minion = actor_spawn(ACTOR_UNK_34, point->worldPos[0], point->worldPos[1],
                                         point->worldPos[2]);
                    Actor_SetParams(minion, NULL, ACTOR_UNK_34);
                    minion->collision = 0;
                    minion->vars.actor.dropItem = 85;
                    minion->vars.actor.sector = -1;
                    Obj_TurnToward(minion, gPlayer, 1);
                }
                Audio_PlaySfxAt(SFX2_UNK_58, 2, 8000.0f, minion->worldPos, 0);
            }
            break;
        case 4:
            if (gAresWaveKills == 4) {
                gAresWave = 5;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&gAresLairObjects)[i];
                    minion = actor_spawn(ACTOR_UNK_50, point->worldPos[0], point->worldPos[1],
                                         point->worldPos[2]);
                    Actor_SetParams(minion, NULL, ACTOR_UNK_50);
                    minion->collision = 0;
                    minion->vars.actor.dropItem = 85;
                    minion->vars.actor.sector = -1;
                    Obj_TurnToward(minion, gPlayer, 1);
                }
                Audio_PlaySfxAt(SFX2_UNK_58, 2, 8000.0f, minion->worldPos, 0);
            }
            break;
        case 5:
            if (gAresWaveKills == 4) {
                gAresWaveKills = 0;
                gAresWave = 6;
                obj->vars.warrior.flashStep = 0;
                obj->unk_28 = 0;
                Audio_PlaySfxAt(SFX2_UNK_59, 2, 8000.0f, obj->worldPos, 0);
                Audio_PlaySfxAt(SFX0_UNK_100, 0, 6000.0f, obj->worldPos, 0);
                ModelActor_SetAnim(obj, ANIM_WARRIOR_STAND, 160);
            }
            break;
        case 6:
            ModelActor_AnimLoop(obj);
            weapon = obj->vars.warrior.weapon;
            obj->alpha += 6;
            if (obj->alpha >= 0x100) {
                if (weapon != NULL) {
                    weapon->priority = 2;
                }
                obj->priority = 2;
                obj->alpha = 0xFF;
                Ares_Split(obj);
            }
            if (weapon != NULL) {
                weapon->alpha = obj->alpha;
            }
            break;
    }
}

/* Ares splits: on entry restores its health and creates two copies (sAresCopy1 phase.ares -1,
 * sAresCopy2 -2) that walk off sideways for 40 frames; then all fight (the original goes to
 * its last stand, phase.ares 3). */
#ifdef NON_MATCHING
/* Callee-saved registers of the constants and the copy store order differ. */
void Ares_Split(Object *obj) {
    Object *copy;

    if (obj->update != Ares_Split) {
        obj->vars.warrior.phase.ares = 2;
        obj->vars.warrior.fight.split = 40;
        obj->update = Ares_Split;
        obj->health = obj->maxHealth;

        copy = Warrior_Create(obj->worldPos[0], obj->worldPos[1], obj->worldPos[2], MSLOT_WARRIOR_WEAPON_0,
                              MSLOT_ARES);
        copy->update = Ares_Split;
        copy->rotY = obj->rotY;
        copy->health = obj->health;
        copy->maxHealth = obj->maxHealth;
        copy->vars.warrior.phase.ares = -1;
        copy->vars.warrior.weight = obj->vars.warrior.weight;
        copy->vars.warrior.knockdownDamage = obj->vars.warrior.knockdownDamage;
        copy->vars.warrior.wanderRadius = obj->vars.warrior.wanderRadius;
        copy->vars.warrior.speed = obj->vars.warrior.speed;
        copy->vars.warrior.dropItem = -1;
        copy->vars.warrior.fight.split = 40;
        copy->vars.warrior.range = obj->vars.warrior.range;
        sAresCopy1 = copy;

        copy = Warrior_Create(obj->worldPos[0], obj->worldPos[1], obj->worldPos[2], MSLOT_WARRIOR_WEAPON_0,
                              MSLOT_ARES);
        copy->update = Ares_Split;
        copy->rotY = obj->rotY;
        copy->health = obj->health;
        copy->maxHealth = obj->maxHealth;
        copy->vars.warrior.phase.ares = -2;
        copy->vars.warrior.weight = obj->vars.warrior.weight;
        copy->vars.warrior.knockdownDamage = obj->vars.warrior.knockdownDamage;
        copy->vars.warrior.wanderRadius = obj->vars.warrior.wanderRadius;
        copy->vars.warrior.speed = obj->vars.warrior.speed;
        sAresCopy2 = copy;
        copy->vars.warrior.dropItem = -1;
        copy->vars.warrior.fight.split = 40;
        copy->vars.warrior.range = obj->vars.warrior.range;

        Audio_PlaySfxAt(SFX2_UNK_59, 2, 8000.0f, obj->worldPos, 0);
        Audio_PlaySfxAt(SFX0_UNK_100, 0, 6000.0f, obj->worldPos, 0);
        return;
    }
    if (obj->vars.warrior.fight.split != 0) {
        obj->vars.warrior.fight.split--;
    } else {
        if (obj->vars.warrior.phase.ares > 0) {
            obj->vars.warrior.phase.ares = 3;
        }
        obj->update = Warrior_Update;
    }
    ModelActor_SetAnim(obj, ANIM_WARRIOR_STAND, 160);
    ModelActor_AnimLoop(obj);
    if (obj->vars.warrior.phase.ares < 0) {
        Obj_SavePos(obj);
        if (obj->vars.warrior.phase.ares == -1) {
            obj->vel[0] = MulSin(196, WrapAngleS16(obj->rotY - 0x4000));
            obj->vel[2] = MulCos(196, WrapAngleS16(obj->rotY - 0x4000));
        } else {
            obj->vel[0] = MulSin(196, WrapAngleS16(obj->rotY + 0x4000));
            obj->vel[2] = MulCos(196, WrapAngleS16(obj->rotY + 0x4000));
        }
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            Obj_RestorePosKeepY(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->worldPos[1] = obj->floorY = gFloorY;
    }
}
#else
INCLUDE_ASM("src/game/actors/ares", Ares_Split);
#endif

/* Ares copy (or all three after Ares is defeated) vanishing: fades out with its weapon,
 * then frees both. */
void Ares_CopyVanish(Object *obj) {
    Object *weapon = obj->vars.warrior.weapon;

    obj->health = 0;
    obj->priority = 8;
    obj->alpha -= 6;
    if (weapon != NULL) {
        weapon->priority = 8;
        weapon->alpha = obj->alpha;
    }
    if (obj->alpha <= 0) {
        obj->alpha = 0;
        weapon = obj->vars.warrior.weapon;
        if (weapon != NULL) {
            weapon->destroy(weapon);
        }
        obj->destroy(obj);
    }
}

/* Loads animation set 2 (slots ANIM_UNK_226-ANIM_UNK_256, for MSLOT_UNK_23-MSLOT_UNK_28) once. */
void Warrior_LoadAnimSet2(void) {
    if (gWarriorAnimSet2Loaded == 0) {
        Resource_LoadSka(ANIM_UNK_226, SKA_UNK_1027, 0);
        Resource_LoadSka(ANIM_UNK_227, SKA_UNK_1026, 0);
        Resource_LoadSka(ANIM_UNK_228, SKA_UNK_1028, 0);
        Resource_LoadSka(ANIM_UNK_229, SKA_UNK_1029, 0);
        Resource_LoadSka(ANIM_UNK_230, SKA_UNK_1012, 0);
        Resource_LoadSka(ANIM_UNK_232, SKA_UNK_1018, 0);
        Resource_LoadSka(ANIM_UNK_233, SKA_UNK_1017, 0);
        Resource_LoadSka(ANIM_UNK_234, SKA_UNK_1013, 0);
        Resource_LoadSka(ANIM_UNK_235, SKA_UNK_993, 0);
        Resource_LoadSka(ANIM_UNK_237, SKA_UNK_1024, 0);
        Resource_LoadSka(ANIM_UNK_238, SKA_UNK_997, 0);
        Resource_LoadSka(ANIM_UNK_239, SKA_UNK_998, 0);
        Resource_LoadSka(ANIM_UNK_240, SKA_UNK_999, 0);
        Resource_LoadSka(ANIM_UNK_241, SKA_UNK_1000, 0);
        Resource_LoadSka(ANIM_UNK_242, SKA_UNK_1019, 0);
        Resource_LoadSka(ANIM_UNK_243, SKA_UNK_1023, 0);
        Resource_LoadSka(ANIM_UNK_244, SKA_UNK_995, 0);
        Resource_LoadSka(ANIM_UNK_245, SKA_UNK_996, 0);
        Resource_LoadSka(ANIM_UNK_246, SKA_UNK_1001, 0);
        Resource_LoadSka(ANIM_UNK_247, SKA_UNK_1002, 0);
        Resource_LoadSka(ANIM_UNK_249, SKA_UNK_991, 0);
        Resource_LoadSka(ANIM_UNK_250, SKA_UNK_992, 0);
        Resource_LoadSka(ANIM_UNK_251, SKA_UNK_1010, 0);
        Resource_LoadSka(ANIM_UNK_252, SKA_UNK_1011, 0);
        Resource_LoadSka(ANIM_UNK_248, SKA_UNK_990, 0);
        Resource_LoadSka(ANIM_UNK_253, SKA_UNK_1003, 0);
        Resource_LoadSka(ANIM_UNK_254, SKA_UNK_1006, 0);
        Resource_LoadSka(ANIM_UNK_255, SKA_UNK_1004, 0);
        Resource_LoadSka(ANIM_UNK_256, SKA_UNK_1005, 0);
        Resource_LoadSka(ANIM_UNK_236, SKA_UNK_1022, 0);
        gWarriorAnimSet2Loaded = 1;
    }
}

/* Loads animation set 1 (slots ANIM_UNK_186-ANIM_UNK_220) once. */
void Warrior_LoadAnimSet1(void) {
    if (gWarriorAnimSet1Loaded == 0) {
        Resource_LoadSka(ANIM_UNK_186, SKA_UNK_1121, 0);
        Resource_LoadSka(ANIM_UNK_187, SKA_UNK_1120, 0);
        Resource_LoadSka(ANIM_UNK_188, SKA_UNK_1122, 0);
        Resource_LoadSka(ANIM_UNK_189, SKA_UNK_1123, 0);
        Resource_LoadSka(ANIM_UNK_190, SKA_UNK_1079, 0);
        Resource_LoadSka(ANIM_WARRIOR_SWING1, SKA_UNK_1035, 0);
        Resource_LoadSka(ANIM_WARRIOR_SWING2, SKA_UNK_1036, 0);
        Resource_LoadSka(ANIM_UNK_194, SKA_UNK_1086, 0);
        Resource_LoadSka(ANIM_WARRIOR_DEATH, SKA_UNK_1042, 0);
        Resource_LoadSka(ANIM_WARRIOR_TAUNT2, SKA_UNK_1118, 0);
        Resource_LoadSka(ANIM_UNK_198, SKA_UNK_1049, 0);
        Resource_LoadSka(ANIM_WARRIOR_HURT1, SKA_UNK_1050, 0);
        Resource_LoadSka(ANIM_WARRIOR_HURT2, SKA_UNK_1051, 0);
        Resource_LoadSka(ANIM_UNK_201, SKA_UNK_1052, 0);
        Resource_LoadSka(ANIM_WARRIOR_DAZED, SKA_UNK_1111, 0);
        Resource_LoadSka(ANIM_UNK_203, SKA_UNK_1117, 0);
        Resource_LoadSka(ANIM_WARRIOR_FALL1, SKA_UNK_1047, 0);
        Resource_LoadSka(ANIM_WARRIOR_FALL2, SKA_UNK_1048, 0);
        Resource_LoadSka(ANIM_WARRIOR_GET_UP1, SKA_UNK_1053, 0);
        Resource_LoadSka(ANIM_WARRIOR_GET_UP2, SKA_UNK_1054, 0);
        Resource_LoadSka(ANIM_WARRIOR_LUNGE1, SKA_UNK_1038, 0);
        Resource_LoadSka(ANIM_WARRIOR_LUNGE2, SKA_UNK_1039, 0);
        Resource_LoadSka(ANIM_WARRIOR_DASH1, SKA_UNK_1081, 0);
        Resource_LoadSka(ANIM_WARRIOR_DASH2, SKA_UNK_1082, 0);
        Resource_LoadSka(ANIM_WARRIOR_BLOCK, SKA_UNK_1037, 0);
        Resource_LoadSka(ANIM_UNK_213, SKA_UNK_1055, 0);
        Resource_LoadSka(ANIM_UNK_214, SKA_UNK_1066, 0);
        Resource_LoadSka(ANIM_WARRIOR_STRUGGLE1, SKA_UNK_1056, 0);
        Resource_LoadSka(ANIM_WARRIOR_STRUGGLE2, SKA_UNK_1057, 0);
        Resource_LoadSka(ANIM_WARRIOR_SPECIAL1, SKA_UNK_1080, 0);
        Resource_LoadSka(ANIM_WARRIOR_SPECIAL2, SKA_UNK_1065, 0);
        Resource_LoadSka(ANIM_WARRIOR_LUNGE3, SKA_UNK_1040, 0);
        Resource_LoadSka(ANIM_UNK_220, SKA_UNK_1041, 0);
        Resource_LoadSka(ANIM_WARRIOR_TAUNT1, SKA_UNK_1116, 0);
        gWarriorAnimSet1Loaded = 1;
    }
}
