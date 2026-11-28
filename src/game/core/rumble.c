#include "common.h"
#include "src/game/core/rumble.h"
#include "src/game/core/cont.h"
#include "types/audio.h"

extern s32 sRumbleOffTicks;        /* pulse: ticks the motor stays off */
extern s32 sRumbleOnTicks;        /* pulse: ticks the motor stays on */
extern s32 gRumblePulseTimes[2][10]; /* off and on ticks per pulse strength 0..9 */
extern s32 sRumblePhaseTicks;        /* pulse: ticks left in the current phase */
extern s32 sRumbleActive;        /* rumble running */
extern s32 sRumbleTicksLeft;        /* ticks left */
extern s32 sRumblePulsed;        /* pulsed (otherwise continuous) */

extern OSThread sRumbleThread;         /* thread, followed by its 0x800-byte stack */
extern ThreadCmd sRumbleCmdRing[4];  /* command ring; its address is the stack top */
extern s32 sRumbleCmdNext;              /* next command slot */
extern s32 D_80145DA4;
extern ThreadCmd sRumbleTickMsg;     /* timer tick message (command 0) */
extern s32 sRumblePort;              /* controller port */
extern OSMesg sRumbleMesgBuf[4];
extern OSTimer sRumbleTimer;
extern OSMesgQueue gRumbleQueue;      /* commands and timer ticks */

/* Starts the thread and its 25 ms tick. */
void Rumble_Init(void) {
    D_80145DA4 = 0;
    sRumbleCmdNext = 0;
    sRumbleTickMsg.cmd = 0;
    sRumbleTickMsg.arg = 0;
    osCreateMesgQueue(&gRumbleQueue, sRumbleMesgBuf, 4);
    osCreateThread(&sRumbleThread, 5, Rumble_ThreadMain, NULL, sRumbleCmdRing, 15);
    osStartThread(&sRumbleThread);
    osSetTimer(&sRumbleTimer, OS_USEC_TO_CYCLES(25000), OS_USEC_TO_CYCLES(25000), &gRumbleQueue, &sRumbleTickMsg);
}

/* Posts a command: 1 = pulse strength, 2 = duration in ticks, 3 = pulsed, 4 = start, 5 = stop. */
void Rumble_SendCmd(s32 cmd, s32 arg) {
    sRumbleCmdRing[sRumbleCmdNext].arg = arg;
    sRumbleCmdRing[sRumbleCmdNext].cmd = cmd;
    osSendMesg(&gRumbleQueue, &sRumbleCmdRing[sRumbleCmdNext], OS_MESG_BLOCK);
    sRumbleCmdNext++;
    if (sRumbleCmdNext == 4) {
        sRumbleCmdNext = 0;
    }
}

/* Runs the commands; on each tick switches the motor on or off and counts the duration down. */
void Rumble_ThreadMain(void *arg) {
    ThreadCmd *msg;
    s32 cmd;
    s32 val;

    while (TRUE) {
        osRecvMesg(&gRumbleQueue, (OSMesg *)&msg, OS_MESG_BLOCK);
        cmd = msg->cmd;
        sRumblePort = CONTROLLER_1;
        val = msg->arg;
        switch (cmd) {
            case 0:
                if (!sRumbleActive) {
                    break;
                }
                if (--sRumbleTicksLeft != 0) {
                    if (sRumblePulsed) {
                        if (gRumbleMotorOn[sRumblePort]) {
                            if (sRumblePhaseTicks == 0) {
                                Rumble_MotorOff(sRumblePort);
                                sRumblePhaseTicks = sRumbleOffTicks;
                            } else {
                                sRumblePhaseTicks--;
                            }
                        } else {
                            if (sRumblePhaseTicks == 0) {
                                Rumble_MotorOn(sRumblePort);
                                sRumblePhaseTicks = sRumbleOnTicks;
                            } else {
                                sRumblePhaseTicks--;
                            }
                        }
                    } else if (!gRumbleMotorOn[sRumblePort]) {
                        Rumble_MotorOn(sRumblePort);
                    }
                } else {
                    sRumbleActive = 0;
                    sRumblePulsed = 0;
                    sRumbleTicksLeft = 0;
                    sRumblePhaseTicks = 0;
                    sRumbleOnTicks = 0;
                    sRumbleOffTicks = 0;
                    Rumble_MotorOff(sRumblePort);
                }
                break;
            case 1:
                sRumbleOffTicks = gRumblePulseTimes[0][val];
                sRumbleOnTicks = gRumblePulseTimes[1][val];
                break;
            case 2:
                sRumbleTicksLeft = val;
                break;
            case 3:
                sRumblePulsed = val;
                break;
            case 4:
                sRumbleActive = 1;
                break;
            case 5:
                sRumbleActive = 0;
                sRumbleTicksLeft = 0;
                sRumblePulsed = 0;
                sRumbleOffTicks = 0;
                sRumbleOnTicks = 0;
                Rumble_MotorOff(sRumblePort);
                break;
            case 6:
                break;
        }
    }
}
