#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/world/object.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/pushblock.h"
#include "src/game/world/trigger.h"
#include "src/game/math/vecmath.h"

/* Per-frame update of a pushable object (OBJ_TYPE_PUSH_BLOCK): when its push countdown reaches 1 it
 * starts sliding along pushHeading, slowing to a stop, and settles on the floor below it. */
void PushBlock_Update(Object *obj) {
    f32 heading;
    s32 dir;
    f32 scale;
    f32 velX;
    f32 velZ;

    Obj_SavePos(obj);
    if (obj->vars.pushBlock.pushRequested != 0 && obj->vars.pushBlock.pushDelay > 0) {
        obj->vars.pushBlock.pushDelay--;
    }
    if (obj->vars.pushBlock.pushDelay == 1) {
        if (gPlayer->vid == 3 || gPlayer->vid == 4) {
            Audio_PlaySfxAt(SFX0_UNK_130, 0, 4000.0f, gPlayer->worldPos, 0);
        }
        obj->vars.pushBlock.pushDelay = 0;
        obj->floorY = obj->worldPos[1];
        if (gCurrentArea == AREA_OLYMPUS && (obj == gOlympusBlock1 || obj == gOlympusBlock2 || obj == gOlympusBlock3)) {
            /* Push straight along z, scaled down as the player's heading turns away from it. */
            heading = fabsf(gPlayer->rotY);
            if (heading <= 8192.0f) {
                dir = 0;
                obj->vars.pushBlock.pushHeading = 0;
            } else if (heading >= 24576.0f) {
                dir = 1;
                obj->vars.pushBlock.pushHeading = 0x8000;
            } else {
                dir = -1;
            }
        }
        obj->vel[0] = MulSin(1536, obj->vars.pushBlock.pushHeading);
        if (fabsf(obj->vel[0]) < 16.0f) {
            obj->vel[0] = 0.0f;
        }
        obj->vel[2] = MulCos(1536, obj->vars.pushBlock.pushHeading);
        if (fabsf(obj->vel[2]) < 16.0f) {
            obj->vel[2] = 0.0f;
        }
        if (obj == gOlympusBlock1 || obj == gOlympusBlock2 || obj == gOlympusBlock3) {
            obj->height = 50.0f;
            obj->radius = 125.0f;
            if (dir == -1) {
                obj->vel[0] = obj->vel[2] = 0.0f;
            } else {
                if (dir != 0) {
                    scale = (heading - 24576.0f) / 8192.0f;
                } else {
                    scale = (8192.0f - heading) / 8192.0f;
                }
                obj->vel[0] *= scale;
                obj->vel[2] *= scale;
            }
        } else if (gCurrentArea == AREA_OLYMPUS && obj->vars.pushBlock.olympus.noGravity == 0) {
            obj->accel[1] = 0.0f;
            obj->vars.pushBlock.olympus.noGravity = 1;
        } else {
            obj->accel[1] = -11500.0f;
        }
        if (obj->vel[0] != 0.0f || obj->vel[2] != 0.0f) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_52, 0, 5000.0f, obj->worldPos, 0);
        }
        obj->vars.pushBlock.pushRequested = 0;
        obj->vars.pushBlock.sliding = 1;
        obj->accel[0] = -obj->vel[0];
        obj->accel[2] = -obj->vel[2];
    }

    velX = obj->vel[0];
    velZ = obj->vel[2];
    Obj_ApplyAccel(obj);
    Obj_ApplyVelocity(obj);
    /* Friction must not reverse the motion. */
    if (sign(obj->vel[0]) != sign(velX)) {
        obj->vel[0] = 0.0f;
        obj->accel[0] = 0.0f;
    }
    if (sign(obj->vel[2]) != sign(velZ)) {
        obj->vel[2] = 0.0f;
        obj->accel[2] = 0.0f;
    }

    if (obj->vel[0] != 0.0f || obj->vel[2] != 0.0f) {
        obj->collision = 0;
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        if (gCurrentArea == AREA_OLYMPUS && (obj == gOlympusBlock1 || obj == gOlympusBlock2 || obj == gOlympusBlock3) &&
            obj->vars.pushBlock.maxY < obj->worldPos[1]) {
            Obj_RestorePos(obj);
        }
        obj->floorY = gFloorY;
        if (obj->worldPos[1] < gFloorY) {
            obj->worldPos[1] = gFloorY;
        }
        obj->collision = 1;
        if (gWallObject != NULL) {
            obj->accel[0] = 0.0f;
            obj->accel[1] = 0.0f;
            obj->accel[2] = 0.0f;
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
        }
        if (gFloorObject != NULL && gFloorObject->vars.prop.floorKind == -999) {
            obj->update = Obj_NoOp;
            obj->draw = Obj_NoOp;
            obj->destroy(obj);
        }
    } else if (obj->vars.pushBlock.sliding != 0) {
        /* Came to rest: drop onto the floor. */
        obj->vars.pushBlock.sliding = 0;
        obj->collision = 0;
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->collision = 1;
        obj->accel[0] = 0.0f;
        obj->accel[1] = 0.0f;
        obj->accel[2] = 0.0f;
        obj->vel[0] = 0.0f;
        obj->vel[1] = 0.0f;
        obj->vel[2] = 0.0f;
        obj->floorY = gFloorY;
        obj->worldPos[1] = gFloorY;
    }
}
