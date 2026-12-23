#include "common.h"
#include "ultra64.h"
#include "types/audio.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static OSThread sRumbleThread; /* thread, followed by its 0x800-byte stack */
static s32 sRumbleStack[512] ALIGNED(8);
static ThreadCmd sRumbleCmdRing[4]; /* command ring */
static s32 sRumbleCmdNext; /* next command slot */
static s32 D_80145DA4;
static ThreadCmd sRumbleTickMsg; /* timer tick message (command 0) */
static s32 sRumblePort; /* controller port */
static OSMesg sRumbleMesgBuf[4];
static OSTimer sRumbleTimer;
static OSMesgQueue sRumbleQueue; /* commands and timer ticks */
static s32 D_80145E00[13];

#include "src/game/core/rumble.h"
#include "src/game/core/cont.h"
#include "types/audio.h"

static s32 sRumbleOffTicks = 0; /* pulse: ticks the motor stays off */
static s32 sRumbleOnTicks = 0; /* pulse: ticks the motor stays on */
static s32 gRumblePulseTimes[2][10] = { { 11, 5, 3, 0, 1, 0, 1, 1, 0, 0 }, { 0, 0, 0, 0, 0, 1, 1, 5, 15, 19 } }; /* off and on ticks per pulse strength 0..9 */
static s32 sRumblePhaseTicks = 0; /* pulse: ticks left in the current phase */
static s32 sRumbleActive = 0; /* rumble running */
static s32 sRumbleTicksLeft = 0; /* ticks left */
static s32 sRumblePulsed = 0; /* pulsed (otherwise continuous) */
static u32 D_800B4BA8[5] = { 0, 0, 0, 0, 1 };
s32 D_800B4BBC = 0;

/* Starts the thread and its 25 ms tick. */
void Rumble_Init(void) {
    D_80145DA4 = 0;
    sRumbleCmdNext = 0;
    sRumbleTickMsg.cmd = 0;
    sRumbleTickMsg.arg = 0;
    osCreateMesgQueue(&sRumbleQueue, sRumbleMesgBuf, 4);
    osCreateThread(&sRumbleThread, 5, Rumble_ThreadMain, NULL, sRumbleStack + ARRAY_COUNT(sRumbleStack), 15);
    osStartThread(&sRumbleThread);
    osSetTimer(&sRumbleTimer, OS_USEC_TO_CYCLES(25000), OS_USEC_TO_CYCLES(25000), &sRumbleQueue, &sRumbleTickMsg);
}

/* Posts a command: 1 = pulse strength, 2 = duration in ticks, 3 = pulsed, 4 = start, 5 = stop. */
void Rumble_SendCmd(s32 cmd, s32 arg) {
    sRumbleCmdRing[sRumbleCmdNext].arg = arg;
    sRumbleCmdRing[sRumbleCmdNext].cmd = cmd;
    osSendMesg(&sRumbleQueue, &sRumbleCmdRing[sRumbleCmdNext], OS_MESG_BLOCK);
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
        osRecvMesg(&sRumbleQueue, (OSMesg *)&msg, OS_MESG_BLOCK);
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
