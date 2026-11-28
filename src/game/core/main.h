#ifndef SRC_GAME_CORE_MAIN_H
#define SRC_GAME_CORE_MAIN_H

#include "ultra64.h"
#include "types/sched.h"
#include "types/gfx.h"

extern s32 gClearFramebuffer;         /* clear the whole framebuffer each frame */
extern s32 gDeltaTicks;         /* time elapsed this frame (10 ms units, at most 10) */
extern s32 gTimeTicks;         /* sum of gDeltaTicks */
extern s32 gDisplayListIndex;         /* display list buffer index (0 or 1) */
extern s32 gFramebufferIndex;         /* framebuffer index (0 or 1) */
extern s32 gDeltaFrames;         /* frame time in 16 ms units, at least 1 */
extern f32 gDeltaTime;         /* frame time in seconds, 0.01..0.2 */
extern Light gLight1[2];    /* light 1, by display list buffer */
extern Light gLight2[2];    /* light 2, by display list buffer */
extern Sched gSched;           /* game scheduler */
extern OSMesgQueue gDmaMesgQueue; /* PI DMA completion queue */
extern Gfx *gDisplayListHead;        /* display list write pointer */
extern u16 *gFramebuffers[2];     /* framebuffers */
extern u32 gAmbientColor;         /* ambient light color */
extern u8 gTexGenTexture[];         /* texture for render-state texture generation */

void boot(void *arg);
void idle(void *arg);
void ViMode_RestorePal(void);
void prenmi_proc(void *arg);
void mainproc(void *arg);
void Game_Update(void);
void Mempak_RunCommand(s32 cmd);
void Checkpoint_Restore(void);
void Area_Load(s32 area);
void Area_ChangeStep(s32 area);
void Frame_Advance(void);
void SetClearColor(s32 r, s32 g, s32 b);
void Gfx_BeginFrame(s32 messageBox);
void Gfx_EndFrame(void);
void Gfx_LoadProjection(ViewMatrices *m);
s32 Time_ElapsedMs(OSTime *last);
void DebugPrintf(const char *fmt, ...);
void fatal_error(char *fmt, ...);
void Gfx_SetupView(void);
void Gfx_SetHiliteTile(void);
void Game_Reset(void);
void Game_Reinit(void);
void Viewport_Reset(s32 setMode);
void ScreenShake(s32 amplitude);
void ScreenShake_End(void);
s32 ScreenShake_GetLast(void);

#endif
