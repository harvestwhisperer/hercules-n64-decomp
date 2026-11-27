#include "common.h"
#include "src/game/rumble.h"
#include "src/game/tu_1DEA0.h"
#include "types/unknown.h"

extern s32 D_800B4B40;        /* pulse: ticks the motor stays off */
extern s32 D_800B4B44;        /* pulse: ticks the motor stays on */
extern s32 gRumblePulseTimes[2][10]; /* off and on ticks per pulse strength 0..9 */
extern s32 D_800B4B98;        /* pulse: ticks left in the current phase */
extern s32 D_800B4B9C;        /* rumble running */
extern s32 D_800B4BA0;        /* ticks left */
extern s32 D_800B4BA4;        /* pulsed (otherwise continuous) */

extern OSThread D_801453D0;         /* thread, followed by its 0x800-byte stack */
extern Unk_80104440 D_80145D80[4];  /* command ring; its address is the stack top */
extern s32 D_80145DA0;              /* next command slot */
extern s32 D_80145DA4;
extern Unk_80104440 D_80145DA8;     /* timer tick message (command 0) */
extern s32 D_80145DB0;              /* controller port */
extern OSMesg D_80145DB8[4];
extern OSTimer D_80145DC8;
extern OSMesgQueue gRumbleQueue;      /* commands and timer ticks */

/* Starts the thread and its 25 ms tick. */
void Rumble_Init(void) {
    D_80145DA4 = 0;
    D_80145DA0 = 0;
    D_80145DA8.cmd = 0;
    D_80145DA8.arg = 0;
    osCreateMesgQueue(&gRumbleQueue, D_80145DB8, 4);
    osCreateThread(&D_801453D0, 5, Rumble_ThreadMain, NULL, D_80145D80, 15);
    osStartThread(&D_801453D0);
    osSetTimer(&D_80145DC8, OS_USEC_TO_CYCLES(25000), OS_USEC_TO_CYCLES(25000), &gRumbleQueue, &D_80145DA8);
}

/* Posts a command: 1 = pulse strength, 2 = duration in ticks, 3 = pulsed, 4 = start, 5 = stop. */
void Rumble_SendCmd(s32 cmd, s32 arg) {
    D_80145D80[D_80145DA0].arg = arg;
    D_80145D80[D_80145DA0].cmd = cmd;
    osSendMesg(&gRumbleQueue, &D_80145D80[D_80145DA0], OS_MESG_BLOCK);
    D_80145DA0++;
    if (D_80145DA0 == 4) {
        D_80145DA0 = 0;
    }
}

/* Runs the commands; on each tick switches the motor on or off and counts the duration down. */
void Rumble_ThreadMain(void *arg) {
    Unk_80104440 *msg;
    s32 cmd;
    s32 val;

    while (TRUE) {
        osRecvMesg(&gRumbleQueue, (OSMesg *)&msg, OS_MESG_BLOCK);
        cmd = msg->cmd;
        D_80145DB0 = 0;
        val = msg->arg;
        switch (cmd) {
            case 0:
                if (!D_800B4B9C) {
                    break;
                }
                if (--D_800B4BA0 != 0) {
                    if (D_800B4BA4) {
                        if (D_80103918[D_80145DB0]) {
                            if (D_800B4B98 == 0) {
                                Rumble_MotorOff(D_80145DB0);
                                D_800B4B98 = D_800B4B40;
                            } else {
                                D_800B4B98--;
                            }
                        } else {
                            if (D_800B4B98 == 0) {
                                Rumble_MotorOn(D_80145DB0);
                                D_800B4B98 = D_800B4B44;
                            } else {
                                D_800B4B98--;
                            }
                        }
                    } else if (!D_80103918[D_80145DB0]) {
                        Rumble_MotorOn(D_80145DB0);
                    }
                } else {
                    D_800B4B9C = 0;
                    D_800B4BA4 = 0;
                    D_800B4BA0 = 0;
                    D_800B4B98 = 0;
                    D_800B4B44 = 0;
                    D_800B4B40 = 0;
                    Rumble_MotorOff(D_80145DB0);
                }
                break;
            case 1:
                D_800B4B40 = gRumblePulseTimes[0][val];
                D_800B4B44 = gRumblePulseTimes[1][val];
                break;
            case 2:
                D_800B4BA0 = val;
                break;
            case 3:
                D_800B4BA4 = val;
                break;
            case 4:
                D_800B4B9C = 1;
                break;
            case 5:
                D_800B4B9C = 0;
                D_800B4BA0 = 0;
                D_800B4BA4 = 0;
                D_800B4B40 = 0;
                D_800B4B44 = 0;
                Rumble_MotorOff(D_80145DB0);
                break;
            case 6:
                break;
        }
    }
}
