#ifndef TYPES_SCHED_H
#define TYPES_SCHED_H

#include "ultra64.h"
#include "macros.h"

/* Messages the scheduler queues receive from the VI and RCP events (values of SGI sched.c). */
#define SC_VIDEO_MSG    666
#define SC_RSP_DONE_MSG 667
#define SC_RDP_DONE_MSG 668
#define SC_PRE_NMI_MSG  669

/* Values of Sched.retraceMsg / Sched.prenmiMsg, sent (by address) to every client. */
#define SC_CLIENT_RETRACE_MSG 1
#define SC_CLIENT_PRE_NMI_MSG 3

/* ScTask.flags: swap to the task's framebuffer when it is done (as OS_SC_SWAPBUFFER). */
#define SC_SWAPBUFFER 0x40

#define SC_MAX_MESGS 8

/* Retrace client (layout of SGI OSScClient). */
typedef struct ScClient {
    /* 0x0 */ struct ScClient *next;
    /* 0x4 */ OSMesgQueue *msgQ; /* receives the retrace / pre-NMI messages */
} ScClient;
SIZE_ASSERT(ScClient, 0x8);

/* RSP task sent to the scheduler (layout of SGI OSScTask built with _FINALROM). */
typedef struct ScTask {
    /* 0x00 */ struct ScTask *next;
    /* 0x04 */ u32 state;
    /* 0x08 */ u32 flags;
    /* 0x0C */ void *framebuffer; /* graphics tasks: shown when done if SC_SWAPBUFFER */
    /* 0x10 */ OSTask list;
    /* 0x50 */ OSMesgQueue *msgQ; /* gets `msg` when the task is done */
    /* 0x54 */ OSMesg msg;
} ScTask;
SIZE_ASSERT(ScTask, 0x58);

/* Scheduler: an event thread, an audio task thread and a graphics task thread. */
typedef struct Sched {
    /* 0x000 */ s16 retraceMsg;
    /* 0x002 */ s16 prenmiMsg;
    /* 0x004 */ OSMesgQueue audioTaskQ;
    /* 0x01C */ OSMesg audioTaskBuf[SC_MAX_MESGS];
    /* 0x03C */ OSMesgQueue gfxTaskQ;
    /* 0x054 */ OSMesg gfxTaskBuf[SC_MAX_MESGS];
    /* 0x074 */ OSMesgQueue retraceQ; /* VI retrace (and pre-NMI) events */
    /* 0x08C */ OSMesg retraceBuf[SC_MAX_MESGS];
    /* 0x0AC */ OSMesgQueue rspQ; /* SP task done / yielded */
    /* 0x0C4 */ OSMesg rspBuf[SC_MAX_MESGS];
    /* 0x0E4 */ OSMesgQueue rdpQ; /* DP full sync */
    /* 0x0FC */ OSMesg rdpBuf[SC_MAX_MESGS];
    /* 0x11C */ OSMesgQueue waitQ; /* framebuffer-free retraces; audio task done */
    /* 0x134 */ OSMesg waitBuf[SC_MAX_MESGS];
    /* 0x154 */ u8 pad_154[0x4];
    /* 0x158 */ OSThread eventThread;
    /* 0x308 */ OSThread audioThread;
    /* 0x4B8 */ OSThread gfxThread;
    /* 0x668 */ ScClient *clientList;
    /* 0x66C */ ScTask *curGfxTask;
    /* 0x670 */ ScTask *curAudioTask;
    /* 0x674 */ ScTask *suspendedGfxTask; /* waiting for the audio task to finish */
    /* 0x678 */ s32 screenBlack; /* the screen is blanked until the first graphics task ends */
} Sched;
SIZE_ASSERT(Sched, 0x680);

#endif
