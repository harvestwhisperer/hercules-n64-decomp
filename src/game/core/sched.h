#ifndef SRC_GAME_CORE_SCHED_H
#define SRC_GAME_CORE_SCHED_H

#include "ultra64.h"
#include "types/sched.h"

void scCreate(Sched *sc, u8 viMode, u8 numFields);
OSMesgQueue *scGetAudioTaskQ(Sched *sc);
OSMesgQueue *scGetGfxTaskQ(Sched *sc);
void scEventThread(void *arg);
void scAddClient(Sched *sc, ScClient *client, OSMesgQueue *msgQ);
void scRemoveClient(Sched *sc, ScClient *client);
void scBroadcast(Sched *sc, s16 *msg);
void scAudioThread(void *arg);
void scGfxThread(void *arg);
void scWaitFramebuffer(Sched *sc, ScTask *task);

#endif
