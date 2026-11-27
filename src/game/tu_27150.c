#include "common.h"
#include "src/game/tu_27150.h"
#include "src/game/main.h"

/* Sets the scene lights from 15 values: ambient color (r, g, b), light 1 direction (x, y, z)
 * and color, light 2 direction and color; both display list buffers of each light. */
void Lights_Set(s32 *params) {
    s32 x = params[3];
    s32 y = params[4];
    s32 z = params[5];

    D_800A9598[0].l.colc[0] = D_800A9598[0].l.col[0] = params[6];
    D_800A9598[0].l.colc[1] = D_800A9598[0].l.col[1] = params[7];
    D_800A9598[0].l.colc[2] = D_800A9598[0].l.col[2] = params[8];
    D_800A9598[1].l.colc[0] = D_800A9598[1].l.col[0] = params[6];
    D_800A9598[1].l.colc[1] = D_800A9598[1].l.col[1] = params[7];
    D_800A9598[1].l.colc[2] = D_800A9598[1].l.col[2] = params[8];
    D_800A9598[0].l.dir[0] = x;
    D_800A9598[0].l.dir[1] = y;
    D_800A9598[0].l.dir[2] = z;
    D_800A9598[1].l.dir[0] = x;
    D_800A9598[1].l.dir[1] = y;
    D_800A9598[1].l.dir[2] = z;

    x = params[9];
    y = params[10];
    z = params[11];
    D_800A95B8[0].l.dir[0] = x;
    D_800A95B8[0].l.dir[1] = y;
    D_800A95B8[0].l.dir[2] = z;
    D_800A95B8[1].l.dir[0] = x;
    D_800A95B8[1].l.dir[1] = y;
    D_800A95B8[1].l.dir[2] = z;
    D_800A95B8[0].l.colc[0] = D_800A95B8[0].l.col[0] = params[12];
    D_800A95B8[0].l.colc[1] = D_800A95B8[0].l.col[1] = params[13];
    D_800A95B8[0].l.colc[2] = D_800A95B8[0].l.col[2] = params[14];
    D_800A95B8[1].l.colc[0] = D_800A95B8[1].l.col[0] = params[12];
    D_800A95B8[1].l.colc[1] = D_800A95B8[1].l.col[1] = params[13];
    D_800A95B8[1].l.colc[2] = D_800A95B8[1].l.col[2] = params[14];

    D_800F2EEC = (params[0] << 24) | (params[1] << 16) | (params[2] << 8);
}
