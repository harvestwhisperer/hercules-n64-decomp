#include "common.h"
#include "ultra64.h"
#include "types/sched.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static u64 sRdpFifoBuffer[0x20000 / 8]; /* RDP output buffer */
static s32 D_801785B0[16];
static ScClient sGfxClient;
static s16 sGfxDoneMsg[2]; /* GFX_DONE_MSG, one per frame buffer */
static OSMesg sGfxClientMsgs[8];
static OSMesgQueue *sGfxTaskQ; /* scheduler graphics task queue */
static s32 D_80178624;
static s32 D_80178628[13];
static s16 sGfxSwapDoneMsg[2]; /* GFX_DONE_SWAP_MSG, one per frame buffer */
static s32 sGfxTaskCount; /* tasks sent, modulo 8 */
static OSMesgQueue sGfxClientQ; /* retrace and task-done messages */
#if defined(VERSION_US) || defined(VERSION_P1999) || defined(VERSION_P2000)
static s32 D_80178680[2157];
#endif
#if defined(VERSION_PAL)
s32 gPreNmi; /* set by prenmi_proc after blanking the screen */
#endif
#if defined(VERSION_PAL)
s32 D_pal_80178CA4;
#endif
#if defined(VERSION_PAL)
s32 D_pal_80178CA8[2155];
#endif

#include "src/game/core/sched.h"
#include "src/game/core/main.h"
#include "src/game/core/gfxtask.h"
#include "types/gfx.h"

/* Messages of a finished graphics task, by whether it swaps the frame buffer. */
#define GFX_DONE_SWAP_MSG 2
#define GFX_DONE_MSG 4

extern u64 gDramStack[SP_DRAM_STACK_SIZE64]; /* RSP DRAM stack */
extern u64 gYieldBuffer[OS_YIELD_DATA_SIZE / 8]; /* RSP yield buffer */

static GfxUcode gGfxUcodes[1] = { { gspF3DEX2_fifoTextStart, gspF3DEX2_fifoDataStart } }; /* microcodes: [0] = F3DEX2 fifo */
static s32 sSwapParity = 0; /* toggled at every frame buffer swap */
static s32 D_800B814C = -1;
static u32 D_800B8150 = 0;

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
    osCreateMesgQueue(&sGfxClientQ, sGfxClientMsgs, ARRAY_COUNT(sGfxClientMsgs));
    scAddClient(sc, &sGfxClient, &sGfxClientQ);
    sGfxTaskQ = scGetGfxTaskQ(sc);
}

/* Waits until a graphics task that swaps the frame buffer has finished, then for the next
 * retrace. */
void Gfx_WaitFrame(void) {
    s32 done = FALSE;
    s32 swapped = FALSE;
    s16 *msg = NULL;

    do {
        osRecvMesg(&sGfxClientQ, (OSMesg *)&msg, OS_MESG_BLOCK);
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
    task->list.t.output_buff = sRdpFifoBuffer;
    task->list.t.output_buff_size = sRdpFifoBuffer + ARRAY_COUNT(sRdpFifoBuffer);
    task->list.t.yield_data_ptr = gYieldBuffer;
    task->list.t.yield_data_size = OS_YIELD_DATA_SIZE;
    task->next = NULL;
    task->msgQ = &sGfxClientQ;
    task->flags = flags;
    if (flags & SC_SWAPBUFFER) {
        task->msg = &sGfxSwapDoneMsg[gFramebufferIndex];
    } else {
        task->msg = &sGfxDoneMsg[gFramebufferIndex];
    }
    task->framebuffer = gFramebuffers[gFramebufferIndex];
    osSendMesg(sGfxTaskQ, task, OS_MESG_BLOCK);
    if (flags & SC_SWAPBUFFER) {
        sSwapParity ^= 1;
        gFramebufferIndex ^= 1;
    }
    sGfxTaskCount = (sGfxTaskCount + 1) & 7;
}
