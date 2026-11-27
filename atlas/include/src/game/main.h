#ifndef SRC_GAME_MAIN_H
#define SRC_GAME_MAIN_H

#include "ultra64.h"
#include "types/sched.h"
#include "types/unknown.h"

extern s32 D_800A9310;         /* clear the whole framebuffer each frame */
extern s32 D_800A9528;         /* time elapsed this frame (10 ms units, at most 10) */
extern s32 D_800A952C;         /* sum of D_800A9528 */
extern s32 gDisplayListIndex;         /* display list buffer index (0 or 1) */
extern s32 gFramebufferIndex;         /* framebuffer index (0 or 1) */
extern s32 D_800A9554;         /* frame time in 16 ms units, at least 1 */
extern f32 gDeltaTime;         /* frame time in seconds, 0.01..0.2 */
extern Light D_800A9598[2];    /* light 1, by display list buffer */
extern Light D_800A95B8[2];    /* light 2, by display list buffer */
extern Sched gSched;           /* game scheduler */
extern OSMesgQueue D_800F0E30; /* PI DMA completion queue */
extern Gfx *gDisplayListHead;        /* display list write pointer */
extern u16 *gFramebuffers[2];     /* framebuffers */
extern u32 D_800F2EEC;         /* ambient light color */
extern u8 D_800A88B8[];         /* texture for render-state texture generation */

void boot(void *arg);
void idle(void *arg);
void func_800189EC(void);
void prenmi_proc(void *arg);
void mainproc(void *arg);
void Game_Update(void);
void Mempak_RunCommand(s32 cmd);
void Checkpoint_Restore(void);
void func_80019598(s32 area);
void func_80019684(s32 area);
void Frame_Advance(void);
void SetClearColor(s32 r, s32 g, s32 b);
void Gfx_BeginFrame(s32 messageBox);
void Gfx_EndFrame(void);
void func_8001A23C(Unk_800F1A98 *m);
s32 Time_ElapsedMs(OSTime *last);
void DebugPrintf(const char *fmt, ...);
void fatal_error(char *fmt, ...);
void func_8001A64C(void);
void func_8001A978(void);
void func_8001A9F0(void);
void func_8001AA30(void);
void func_8001AA58(s32 setMode);
void ScreenShake(s32 amplitude);
void func_8001AB4C(void);
s32 func_8001AB84(void);

#endif
