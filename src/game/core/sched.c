#include "common.h"
#include "ultra64.h"

static u64 sScGfxStack[0x400]; /* graphics thread stack */
static u64 sScAudioStack[0x400]; /* audio thread stack */
static u64 sScEventStack[0x400]; /* event thread stack */

#include "src/game/core/sched.h"

extern OSViMode osViModeTable[]; /* VI mode table */

static u32 gScRetraceCount = 0; /* retrace counter */

/* Sets up the queues, the VI manager and events (screen blanked), and starts the three threads. */
void scCreate(Sched *sc, u8 viMode, u8 numFields) {
    sc->screenBlack = TRUE;
    sc->retraceMsg = SC_CLIENT_RETRACE_MSG;
    sc->curGfxTask = NULL;
    sc->curAudioTask = NULL;
    sc->suspendedGfxTask = NULL;
    sc->clientList = NULL;
    sc->prenmiMsg = SC_CLIENT_PRE_NMI_MSG;

    osCreateMesgQueue(&sc->retraceQ, sc->retraceBuf, SC_MAX_MESGS);
    osCreateMesgQueue(&sc->rspQ, sc->rspBuf, SC_MAX_MESGS);
    osCreateMesgQueue(&sc->rdpQ, sc->rdpBuf, SC_MAX_MESGS);
    osCreateMesgQueue(&sc->gfxTaskQ, sc->gfxTaskBuf, SC_MAX_MESGS);
    osCreateMesgQueue(&sc->audioTaskQ, sc->audioTaskBuf, SC_MAX_MESGS);
    osCreateMesgQueue(&sc->waitQ, sc->waitBuf, SC_MAX_MESGS);

    osCreateViManager(OS_PRIORITY_VIMGR);
    osViSetMode(&osViModeTable[viMode]);
    osViBlack(TRUE);
    osViSetEvent(&sc->retraceQ, (OSMesg)SC_VIDEO_MSG, numFields);
    osSetEventMesg(OS_EVENT_SP, &sc->rspQ, (OSMesg)SC_RSP_DONE_MSG);
    osSetEventMesg(OS_EVENT_DP, &sc->rdpQ, (OSMesg)SC_RDP_DONE_MSG);

    osCreateThread(&sc->eventThread, 19, scEventThread, sc, sScEventStack + ARRAY_COUNT(sScEventStack), 120);
    osStartThread(&sc->eventThread);
    osCreateThread(&sc->audioThread, 18, scAudioThread, sc, sScAudioStack + ARRAY_COUNT(sScAudioStack), 110);
    osStartThread(&sc->audioThread);
    osCreateThread(&sc->gfxThread, 17, scGfxThread, sc, sScGfxStack + ARRAY_COUNT(sScGfxStack), 100);
    osStartThread(&sc->gfxThread);
}

/* Returns the queue that takes audio tasks. */
OSMesgQueue *scGetAudioTaskQ(Sched *sc) {
    return &sc->audioTaskQ;
}

/* Returns the queue that takes graphics tasks. */
OSMesgQueue *scGetGfxTaskQ(Sched *sc) {
    return &sc->gfxTaskQ;
}

/* Event thread: counts VI events and forwards retrace / pre-NMI to the clients. */
void scEventThread(void *arg) {
    Sched *sc = arg;
    OSMesg msg = NULL;

    while (TRUE) {
        osRecvMesg(&sc->retraceQ, &msg, OS_MESG_BLOCK);
        gScRetraceCount++;
        switch ((s32)msg) {
            case SC_VIDEO_MSG:
                scBroadcast(sc, &sc->retraceMsg);
                break;
            case SC_PRE_NMI_MSG:
                scBroadcast(sc, &sc->prenmiMsg);
                break;
        }
    }
}

/* Adds a client whose queue gets the retrace messages. */
void scAddClient(Sched *sc, ScClient *client, OSMesgQueue *msgQ) {
    OSIntMask mask = osSetIntMask(OS_IM_NONE);

    client->msgQ = msgQ;
    client->next = sc->clientList;
    sc->clientList = client;
    osSetIntMask(mask);
}

/* Unlinks a client. */
void scRemoveClient(Sched *sc, ScClient *client) {
    ScClient *c = sc->clientList;
    ScClient *prev = NULL;
    OSIntMask mask = osSetIntMask(OS_IM_NONE);

    while (c != NULL) {
        if (c == client) {
            if (prev != NULL) {
                prev->next = client->next;
            } else {
                sc->clientList = client->next;
            }
            break;
        }
        prev = c;
        c = c->next;
    }
    osSetIntMask(mask);
}

/* Sends msg to every client (no wait). */
void scBroadcast(Sched *sc, s16 *msg) {
    ScClient *client;

    for (client = sc->clientList; client != NULL; client = client->next) {
        osSendMesg(client->msgQ, msg, OS_MESG_NOBLOCK);
    }
}

/* Audio thread: runs each audio task at once, yielding a running graphics task and resuming it after. */
void scAudioThread(void *arg) {
    Sched *sc = arg;
    OSMesg msg = NULL;
    ScTask *task = NULL;
    ScTask *gfxTask;
    s32 yield;

    while (TRUE) {
        osRecvMesg(&sc->audioTaskQ, (OSMesg *)&task, OS_MESG_BLOCK);
        osWritebackDCacheAll();
        yield = 0;
        gfxTask = sc->curGfxTask;
        if (gfxTask != NULL) {
            osSpTaskYield();
            yield = 2;
            osRecvMesg(&sc->rspQ, &msg, OS_MESG_BLOCK);
            if (osSpTaskYielded(&gfxTask->list)) {
                yield = 1;
            }
        }
        sc->curAudioTask = task;
        osSpTaskStart(&task->list);
        osRecvMesg(&sc->rspQ, &msg, OS_MESG_BLOCK);
        sc->curAudioTask = NULL;
        if (sc->suspendedGfxTask != NULL) {
            osSendMesg(&sc->waitQ, &msg, OS_MESG_BLOCK);
        }
        if (yield == 1) {
            /* the graphics task yielded: restart it */
            osSpTaskStart(&gfxTask->list);
        } else if (yield == 2) {
            /* it finished before yielding: pass its done message on */
            osSendMesg(&sc->rspQ, &msg, OS_MESG_BLOCK);
        }
        osSendMesg(task->msgQ, task->msg, OS_MESG_BLOCK);
    }
}

/* Graphics thread: runs each graphics task once its framebuffer is free and no audio task runs. */
void scGfxThread(void *arg) {
    Sched *sc = arg;
    ScTask *task;
    OSMesg msg = NULL;

    while (TRUE) {
        osRecvMesg(&sc->gfxTaskQ, (OSMesg *)&task, OS_MESG_BLOCK);
        scWaitFramebuffer(sc, task);
        if (sc->curAudioTask != NULL) {
            sc->suspendedGfxTask = task;
            osRecvMesg(&sc->waitQ, &msg, OS_MESG_BLOCK);
            sc->suspendedGfxTask = NULL;
        }
        sc->curGfxTask = task;
        osSpTaskStart(&task->list);
        osRecvMesg(&sc->rspQ, &msg, OS_MESG_BLOCK);
        sc->curGfxTask = NULL;
        osRecvMesg(&sc->rdpQ, &msg, OS_MESG_BLOCK);
        if (sc->screenBlack) {
            osViBlack(FALSE);
            sc->screenBlack = FALSE;
        }
        if (task->flags & SC_SWAPBUFFER) {
            osViSwapBuffer(task->framebuffer);
        }
        osSendMesg(task->msgQ, task->msg, OS_MESG_BLOCK);
    }
}

/* Waits for retraces while the task's framebuffer is being shown or is next to be shown. */
void scWaitFramebuffer(Sched *sc, ScTask *task) {
    ScClient client;
    OSMesg msg = NULL;
    void *fb = task->framebuffer;

    while (osViGetCurrentFramebuffer() == fb || osViGetNextFramebuffer() == fb) {
        scAddClient(sc, &client, &sc->waitQ);
        osRecvMesg(&sc->waitQ, &msg, OS_MESG_BLOCK);
        scRemoveClient(sc, &client);
    }
}
