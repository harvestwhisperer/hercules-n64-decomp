#include "common.h"
#include "src/game/audio.h"
#include "src/game/collision.h"
#include "src/game/object.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_63160.h"
#include "src/game/tu_66480.h"
#include "src/game/vecmath.h"

/* Per-frame update of a pushable object (type 0x23): when its push countdown reaches 1 it
 * starts sliding along unk_9C, slowing to a stop, and settles on the floor below it. */
void PushBlock_Update(Object *obj) {
    f32 heading;
    s32 dir;
    f32 scale;
    f32 velX;
    f32 velZ;

    func_8000B6C8(obj);
    if (obj->unk_30 != 0 && obj->unk_60 > 0) {
        obj->unk_60--;
    }
    if (obj->unk_60 == 1) {
        if (D_800BD2D0->unk_10 == 3 || D_800BD2D0->unk_10 == 4) {
            Audio_PlaySfxAt(0x82, 0, 4000.0f, D_800BD2D0->unk_FC, 0);
        }
        obj->unk_60 = 0;
        obj->unk_138 = obj->unk_FC[1];
        if (D_800BCC58 == 0x12 && (obj == D_80151EF0 || obj == D_80151EF8 || obj == D_80151EFC)) {
            /* Push straight along z, scaled down as the player's heading turns away from it. */
            heading = fabsf(D_800BD2D0->unk_8);
            if (heading <= 8192.0f) {
                dir = 0;
                obj->unk_9C = 0;
            } else if (heading >= 24576.0f) {
                dir = 1;
                obj->unk_9C = 0x8000;
            } else {
                dir = -1;
            }
        }
        obj->vel[0] = func_8001C724(0x600, obj->unk_9C);
        if (fabsf(obj->vel[0]) < 16.0f) {
            obj->vel[0] = 0.0f;
        }
        obj->vel[2] = func_8001C6E4(0x600, obj->unk_9C);
        if (fabsf(obj->vel[2]) < 16.0f) {
            obj->vel[2] = 0.0f;
        }
        if (obj == D_80151EF0 || obj == D_80151EF8 || obj == D_80151EFC) {
            obj->unk_12C = 50.0f;
            obj->unk_128 = 125.0f;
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
        } else if (D_800BCC58 == 0x12 && obj->unk_94 == 0) {
            obj->accel[1] = 0.0f;
            obj->unk_94 = 1;
        } else {
            obj->accel[1] = -11500.0f;
        }
        if (obj->vel[0] != 0.0f || obj->vel[2] != 0.0f) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x34, 0, 5000.0f, obj->unk_FC, 0);
        }
        obj->unk_30 = 0;
        obj->unk_34 = 1;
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
        obj->unk_C0 = 0;
        D_800BCC84 = obj->unk_138;
        func_8002D5B4(obj, 0);
        if (D_800BCC58 == 0x12 && (obj == D_80151EF0 || obj == D_80151EF8 || obj == D_80151EFC) &&
            obj->unk_98 < obj->unk_FC[1]) {
            func_8000B6FC(obj);
        }
        obj->unk_138 = D_800BCC84;
        if (obj->unk_FC[1] < D_800BCC84) {
            obj->unk_FC[1] = D_800BCC84;
        }
        obj->unk_C0 = 1;
        if (D_800BCCEC != 0) {
            obj->accel[0] = 0.0f;
            obj->accel[1] = 0.0f;
            obj->accel[2] = 0.0f;
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
        }
        if (D_800BDA00 != NULL && D_800BDA00->unk_8C == -999) {
            obj->unk_170 = Obj_NoOp;
            obj->update = Obj_NoOp;
            obj->destroy(obj);
        }
    } else if (obj->unk_34 != 0) {
        /* Came to rest: drop onto the floor. */
        obj->unk_34 = 0;
        obj->unk_C0 = 0;
        D_800BCC84 = obj->unk_138;
        func_8002D5B4(obj, 0);
        obj->unk_C0 = 1;
        obj->accel[0] = 0.0f;
        obj->accel[1] = 0.0f;
        obj->accel[2] = 0.0f;
        obj->vel[0] = 0.0f;
        obj->vel[1] = 0.0f;
        obj->vel[2] = 0.0f;
        obj->unk_138 = D_800BCC84;
        obj->unk_FC[1] = D_800BCC84;
    }
}
