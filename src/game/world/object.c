#include "common.h"
#include "ultra64.h"
#include "types/object.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static Object *sObjAltFirst;
static s32 D_800CDBD4;
static s32 sObjPool[30600];
static Object *sObjAltEnd;

#include "src/game/ui/pause.h"
#include "src/game/gfx/ska.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/world/object.h"
#include "src/game/core/main.h"

static Object *sObjPoolLimit = (void *)((u8 *)&sObjPool + 0x1DC88); /* last slot: in-use limit */
s32 gObjCount = 0; /* objects in use */
Object *gObjPoolStart = &sObjPool; /* first slot */
Object *gObjPoolEnd = &sObjPool; /* one past the last slot in use */
static Object *sObjPoolLast = (void *)((u8 *)&sObjPool + 0x1DC88); /* last slot: high-water cap */

/* Default object callback: does nothing. */
void Obj_NoOp(Object *obj) {
}

/* Start of the object range to scan: the pool, or sObjAltFirst for -1. */
Object *Obj_First(s32 arg0) {
    if (arg0 == -1) {
        return sObjAltFirst;
    } else {
        return gObjPoolStart;
    }
}

/* End of the object range to scan: the pool's high-water mark, or sObjAltEnd for -1. */
Object *Obj_End(s32 arg0) {
    if (arg0 == -1) {
        return sObjAltEnd;
    } else {
        return gObjPoolEnd;
    }
}

/* Frees every slot and empties the pool. */
void Obj_ResetPool(void) {
    Object *obj;

    for (obj = gObjPoolStart; obj <= gObjPoolEnd; obj++) {
        obj->type = OBJ_TYPE_NONE;
    }
    gObjCount = 0;
    gObjPoolEnd = gObjPoolStart;
}

/* Returns the first free slot, raising the high-water mark when the slot lies at or past it. */
Object *find_hole(void) {
    Object *obj;
    Object *end = gObjPoolEnd;

    for (obj = gObjPoolStart; obj <= end; obj++) {
        if (obj->type == OBJ_TYPE_NONE) {
            break;
        }
    }
    if (obj >= gObjPoolEnd) {
        gObjPoolEnd = obj + 1;
        if (gObjPoolEnd > sObjPoolLast) {
            gObjPoolEnd = sObjPoolLast;
            gObjCount--;
            DebugPrintf("last object used.\n");
        }
        gObjPoolEnd->type = OBJ_TYPE_NONE;
    }
    if (gObjPoolEnd >= sObjPoolLimit) {
        fatal_error("find_hole:no more OBJECTS\n");
    }
    gObjCount++;
    return obj;
}

/* Returns the first free slot from `start` on, as find_hole does. */
Object *find_hole_after(Object *start) {
    Object *obj;
    Object *end = gObjPoolEnd;

    for (obj = start; obj <= end; obj++) {
        if (obj->type == OBJ_TYPE_NONE) {
            break;
        }
    }
    if (obj >= gObjPoolEnd) {
        gObjPoolEnd = obj + 1;
        if (gObjPoolEnd > sObjPoolLast) {
            gObjPoolEnd = sObjPoolLast;
            gObjCount--;
        }
        gObjPoolEnd->type = OBJ_TYPE_NONE;
    }
    if (gObjPoolEnd >= sObjPoolLimit) {
        fatal_error("find_hole_after:no more OBJECTS\n");
    }
    gObjCount++;
    return obj;
}

/* Creates an object of `type` at (x, y, z) in a free slot, with no-op callbacks. */
Object *Obj_Create(s32 type, s32 x, s32 y, s32 z) {
    Object *obj = find_hole();

    memset((char *)obj, 0, sizeof(Object));
    obj->type = type;
    obj->vid = type;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->update = Obj_NoOp;
    obj->draw = Obj_NoOp;
    obj->destroy = Obj_Free;
    obj->draw = Obj_NoOp;
    obj->animSpeed = 0x100;
    obj->priority = 2;
    obj->dist = 0xFFFF;
    obj->collision = 0;
    obj->visible = 0;
    obj->alerted = 0;
    obj->maxHealth = 0;
    obj->unk_D8 = -1;
    obj->sound = NULL;
    obj->cooldown = 0;
    obj->spellHit = 0;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    return obj;
}

/* Runs every object's draw in priority order 0..15 (OBJ_TYPE_HUD not while paused), then
 * Shadow_Draw for gPlayer and the gShadowObjects list. */
void Obj_DrawAll(void) {
    Object *obj;
    s32 prio;
    s32 i;

    for (prio = 0; prio < 16; prio++) {
        for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
            if (obj->type != OBJ_TYPE_NONE && obj->priority == prio) {
                if (obj->type != OBJ_TYPE_HUD || gPauseScreen == 0) {
                    obj->draw(obj);
                }
            }
        }
    }
    if (gPauseScreen == 0 && gDialogActive == 0) {
        if (gPlayer != NULL && gPlayer->type != OBJ_TYPE_NONE && gPlayer->health > 0 &&
            gPlayer->alpha == 0xFF) {
            Shadow_Draw(gPlayer->worldPos, gPlayer->shadowSize, 0);
        }
        if (gDialogActive == 0 && gGameOver == 0) {
            for (i = 0; i < gShadowCount; i++) {
                obj = gShadowObjects[i];
                if (obj->type != OBJ_TYPE_NONE && obj->health > 0 && obj->alpha > 0x40) {
                    Shadow_Draw(obj->worldPos, obj->shadowSize, 0);
                }
            }
        }
    }
    gShadowCount = 0;
}

/* Runs every object's update callback and its timers; while paused, only OBJ_TYPE_UNK_8's callback. */
void Obj_RunUpdates(void) {
    Object *obj;

    if (gPauseScreen != 0) {
        for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
            if (obj->type == OBJ_TYPE_UNK_8) {
                obj->update(obj);
            }
        }
    } else {
        for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
            if (obj->type != OBJ_TYPE_NONE) {
                obj->update(obj);
                if (obj->cooldown != 0) {
                    obj->cooldown--;
                }
                if (obj->hitDamage != 0 && obj->hitFrames >= 3) {
                    obj->hitDamage = 0;
                }
                obj->hitFrames++;
            }
        }
    }
}

/* Destroys every object of `type`. */
void Obj_DestroyType(s32 type) {
    Object *obj;

    for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
        if (obj->type == type) {
            obj->destroy(obj);
            obj->type = OBJ_TYPE_NONE;
        }
    }
}

/* Destroys every slot whose type lies outside lo..hi. */
void Obj_DestroyOutsideRange(s32 lo, s32 hi) {
    Object *obj;

    for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
        if (obj->type < lo || obj->type > hi) {
            obj->destroy(obj);
        }
    }
}

/* Destroys every object. */
void Obj_DestroyAll(void) {
    Object *obj;

    for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
        if (obj->type != OBJ_TYPE_NONE) {
            obj->destroy(obj);
            obj->type = OBJ_TYPE_NONE;
        }
    }
}

/* Default destroy: resets the callbacks and frees the slot. */
void Obj_Free(Object *obj) {
    if (obj->type != OBJ_TYPE_NONE) {
        obj->draw = Obj_NoOp;
        obj->update = Obj_NoOp;
        obj->destroy = Obj_Free;
        gObjCount--;
    }
    obj->type = OBJ_TYPE_NONE;
}

/* Next object after `prev` (from the start if NULL) of `type`, or any slot for 999999. */
Object *Obj_FindType(s32 type, Object *prev) {
    Object *obj;

    if (prev == NULL) {
        prev = gObjPoolStart;
    } else {
        prev++;
    }
    for (obj = prev; obj < gObjPoolEnd; obj++) {
        if (obj->type == type || type == 999999) {
            return obj;
        }
    }
    return NULL;
}

/* Next object after `prev` (from the start if NULL) with lo <= type < hi (any type if
 * either is 999999). Types 20..32 also need alpha > 0 and hold state (low half of hold.w) < 2; with `flag`,
 * types 31..35 are skipped. */
Object *Obj_FindTypeRange(s32 lo, s32 hi, Object *prev, s32 flag) {
    Object *obj;
    s32 count;
    s32 wild;

    if (prev == NULL) {
        prev = gObjPoolStart;
    } else {
        prev++;
    }
    for (obj = prev; obj < gObjPoolEnd; obj++) {
        wild = lo == 999999 || hi == 999999;
        if (flag) {
            if ((obj->type < lo || obj->type >= hi) && !wild) {
                continue;
            }
            if (obj->type >= 31) {
                if (obj->type < 36) {
                    continue;
                }
            }
            if (obj->type < 20) {
                goto ret;
            }
            if (obj->type <= 32) {
                goto check;
            }
            goto ret;
        } else {
            if ((obj->type < lo || obj->type >= hi) && !wild) {
                continue;
            }
            if (obj->type < 20) {
                goto ret;
            }
            if (obj->type <= 32) {
            check:
                if (obj->alpha <= 0) {
                    continue;
                }
                count = (u16)obj->vars.actor.hold.w;
                if (count >= 2) {
                    continue;
                }
            }
        ret:
            return obj;
        }
    }
    return NULL;
}
