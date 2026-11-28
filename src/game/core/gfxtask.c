#include "common.h"
#include "src/game/core/sched.h"
#include "src/game/core/main.h"
#include "src/game/core/gfxtask.h"
#include "types/gfx.h"

/* Messages of a finished graphics task, by whether it swaps the frame buffer. */
#define GFX_DONE_SWAP_MSG 2
#define GFX_DONE_MSG 4

extern GfxUcode gGfxUcodes[]; /* microcodes: [0] = F3DEX2 fifo */
extern s32 sSwapParity;            /* toggled at every frame buffer swap */
extern s32 D_800B814C;
extern u64 gDramStack[SP_DRAM_STACK_SIZE64]; /* RSP DRAM stack */
extern u64 gYieldBuffer[OS_YIELD_DATA_SIZE / 8]; /* RSP yield buffer */
extern u64 gRdpFifoBuffer[0x20000 / 8]; /* RDP output buffer */
extern ScClient sGfxClient;
extern s16 sGfxDoneMsg[2];        /* GFX_DONE_MSG, one per frame buffer */
extern OSMesg sGfxClientMsgs[8];
extern OSMesgQueue *gGfxTaskQ;  /* scheduler graphics task queue */
extern s16 sGfxSwapDoneMsg[2];        /* GFX_DONE_SWAP_MSG, one per frame buffer */
extern s32 sGfxTaskCount;           /* tasks sent, modulo 8 */
extern OSMesgQueue gGfxClientQ;   /* retrace and task-done messages */

void Gfx_InitTaskMsgs(s32 arg0) {
    sGfxSwapDoneMsg[0] = GFX_DONE_SWAP_MSG;
    sGfxSwapDoneMsg[1] = GFX_DONE_SWAP_MSG;
    sGfxDoneMsg[0] = GFX_DONE_MSG;
    sGfxDoneMsg[1] = GFX_DONE_MSG;
    D_800B814C = -1;
    sGfxTaskCount = 0;
}

/* Registers with the scheduler for retrace messages and gets its graphics task queue. */
void Gfx_InitClient(Sched *sc) {
    Gfx_InitTaskMsgs(0);
    osCreateMesgQueue(&gGfxClientQ, sGfxClientMsgs, ARRAY_COUNT(sGfxClientMsgs));
    scAddClient(sc, &sGfxClient, &gGfxClientQ);
    gGfxTaskQ = scGetGfxTaskQ(sc);
}

/* Waits until a graphics task that swaps the frame buffer has finished, then for the next
 * retrace. */
void Gfx_WaitFrame(void) {
    s32 done = FALSE;
    s32 swapped = FALSE;
    s16 *msg = NULL;

    do {
        osRecvMesg(&gGfxClientQ, (OSMesg *)&msg, OS_MESG_BLOCK);
        switch (*msg) {
            case SC_CLIENT_RETRACE_MSG:
                if (swapped == TRUE) {
                    done = TRUE;
                }
                break;
            case GFX_DONE_SWAP_MSG:
                swapped = TRUE;
                break;
#if defined(VERSION_PAL)
            case SC_CLIENT_PRE_NMI_MSG:
                /* Reset pressed: stop here. */
                while (TRUE) {
                }
#endif
        }
    } while (!done);
#if defined(VERSION_PAL)
    /* Stop here once reset is pressed. */
    do {
    } while (gPreNmi);
#endif
}

/* Sends display list `dl` (`size` bytes) to the scheduler as a graphics task with microcode
 * `ucode`; with SC_SWAPBUFFER the frame buffer is shown when it is done. */
void Gfx_SendTask(ScTask *task, Gfx *dl, s32 size, s32 ucode, s32 flags) {
    task->list.t.type = M_GFXTASK;
    task->list.t.flags = OS_TASK_DP_WAIT | OS_TASK_LOADABLE;
    task->list.t.data_ptr = (u64 *)dl;
    task->list.t.data_size = size;
    task->list.t.ucode_boot = (u64 *)rspbootTextStart;
    task->list.t.ucode_boot_size = (s32)rspbootTextEnd - (s32)rspbootTextStart;
    task->list.t.ucode = gGfxUcodes[ucode].text;
    task->list.t.ucode_data = gGfxUcodes[ucode].data;
    task->list.t.ucode_data_size = SP_UCODE_DATA_SIZE;
    task->list.t.dram_stack = gDramStack;
    task->list.t.dram_stack_size = SP_DRAM_STACK_SIZE8;
    task->list.t.output_buff = gRdpFifoBuffer;
    task->list.t.output_buff_size = gRdpFifoBuffer + ARRAY_COUNT(gRdpFifoBuffer);
    task->list.t.yield_data_ptr = gYieldBuffer;
    task->list.t.yield_data_size = OS_YIELD_DATA_SIZE;
    task->next = NULL;
    task->msgQ = &gGfxClientQ;
    task->flags = flags;
    if (flags & SC_SWAPBUFFER) {
        task->msg = &sGfxSwapDoneMsg[gFramebufferIndex];
    } else {
        task->msg = &sGfxDoneMsg[gFramebufferIndex];
    }
    task->framebuffer = gFramebuffers[gFramebufferIndex];
    osSendMesg(gGfxTaskQ, task, OS_MESG_BLOCK);
    if (flags & SC_SWAPBUFFER) {
        sSwapParity ^= 1;
        gFramebufferIndex ^= 1;
    }
    sGfxTaskCount = (sGfxTaskCount + 1) & 7;
}
