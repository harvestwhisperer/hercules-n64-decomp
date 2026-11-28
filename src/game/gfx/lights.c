#include "common.h"
#include "src/game/gfx/lights.h"
#include "src/game/core/main.h"

/* Sets the scene lights from 15 values: ambient color (r, g, b), light 1 direction (x, y, z)
 * and color, light 2 direction and color; both display list buffers of each light. */
void Lights_Set(s32 *params) {
    s32 x = params[3];
    s32 y = params[4];
    s32 z = params[5];

    gLight1[0].l.colc[0] = gLight1[0].l.col[0] = params[6];
    gLight1[0].l.colc[1] = gLight1[0].l.col[1] = params[7];
    gLight1[0].l.colc[2] = gLight1[0].l.col[2] = params[8];
    gLight1[1].l.colc[0] = gLight1[1].l.col[0] = params[6];
    gLight1[1].l.colc[1] = gLight1[1].l.col[1] = params[7];
    gLight1[1].l.colc[2] = gLight1[1].l.col[2] = params[8];
    gLight1[0].l.dir[0] = x;
    gLight1[0].l.dir[1] = y;
    gLight1[0].l.dir[2] = z;
    gLight1[1].l.dir[0] = x;
    gLight1[1].l.dir[1] = y;
    gLight1[1].l.dir[2] = z;

    x = params[9];
    y = params[10];
    z = params[11];
    gLight2[0].l.dir[0] = x;
    gLight2[0].l.dir[1] = y;
    gLight2[0].l.dir[2] = z;
    gLight2[1].l.dir[0] = x;
    gLight2[1].l.dir[1] = y;
    gLight2[1].l.dir[2] = z;
    gLight2[0].l.colc[0] = gLight2[0].l.col[0] = params[12];
    gLight2[0].l.colc[1] = gLight2[0].l.col[1] = params[13];
    gLight2[0].l.colc[2] = gLight2[0].l.col[2] = params[14];
    gLight2[1].l.colc[0] = gLight2[1].l.col[0] = params[12];
    gLight2[1].l.colc[1] = gLight2[1].l.col[1] = params[13];
    gLight2[1].l.colc[2] = gLight2[1].l.col[2] = params[14];

    gAmbientColor = (params[0] << 24) | (params[1] << 16) | (params[2] << 8);
}
