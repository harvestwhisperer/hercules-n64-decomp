#include "common.h"
#include "ultra64.h"
#include "types/audio.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static OSMesg sMotorMesgBuf[4]; /* motor command queue buffer */
static OSThread sMotorThread; /* motor thread */
static u8 sMotorStack[0x2000]; /* motor thread stack */
static OSContStatus sContStatus[MAXCONTROLLERS];
static OSMesg sSiLockMesgBuf[4];
s32 gContHeld[4]; /* buttons held */
u8 gPakPlugged; /* Controller Pak plugged, bit per port */
OSMesgQueue gSiMesgQueue; /* SI events */
u32 gContPrevButtons[4]; /* buttons held last frame */
s32 gContPressed[4]; /* buttons pressed this frame ([0]: controller 0) */
char gPakNameBuf[0x100]; /* file name conversion buffer */
s32 gPakNoteErr[16];
u8 gContConnected; /* controller connected, bit per port */
OSMesgQueue gSiLockQueue; /* SI lock (one message = free) */
OSPfs gPfs[MAXCONTROLLERS];
s32 gContStickX[4]; /* stick x ([0]: controller 0) */
s32 gContStickY[4]; /* stick y ([0]: controller 0) */
OSPfsState gPakNotes[16];
MotorCmd gMotorCmd; /* motor command */
s32 D_801038F8;
OSMesg gSiMesgBuf;
OSMesgQueue gMotorQueue; /* motor commands */
s32 gRumbleMotorOn[MAXCONTROLLERS]; /* per controller: rumble motor running */
OSContPad gContPads[MAXCONTROLLERS];

#include "src/game/core/cont.h"
#include "src/game/ui/dialog.h"
#include "src/game/core/main.h"
#include "src/game/ui/save.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "types/audio.h"

/* Controller Pak file identity: company "60", game "NHCE" (PAL "NHCP"). */
#define PAK_COMPANY_CODE 0x3630
#if defined(VERSION_PAL)
#define PAK_GAME_CODE 0x4E484350
#else
#define PAK_GAME_CODE 0x4E484345
#endif

extern s32 gSaveSlot;            /* checkpoint slot */
extern s32 gZLatch;

static u32 D_800AE000 = 0;
static s32 sRumblePakFound[MAXCONTROLLERS] = { 0, 0, 0, 0 }; /* rumble pak found, per port */
static s32 D_800AE014[MAXCONTROLLERS] = { 0, 0, 0, 0 };
s32 gPakDamaged = 0; /* Controller Pak damaged or inconsistent */
s32 gPakReady = 0; /* Controller Pak initialised */
static s32 sSiLockCreated = 0; /* SI lock queue created */
static s32 sRumbleProbeFrame = 0; /* frame of the last rumble pak probe */
static u32 D_800AE034[2] = { 0, 0xFFFFFFFF };
static s32 sPakFilesUsed = -1; /* Controller Pak: files used */
s32 gPakFreeBytes = -1; /* Controller Pak: free bytes */
static s32 sPakChanged = 0; /* Controller Pak changed */
static s32 sPakNoSaveFile = 0; /* save file not found */
static s32 sPakLockHeld = 0; /* SI lock held by the Controller Pak functions */
static char gPakCharTable[52] = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#'*+,-./:=?@"; /* Controller Pak characters from code 15 on */
static s32 sPakRepairTried = 0;

/* Creates the SI lock queue, free. */
void SiLock_Init(void) {
    sSiLockCreated = TRUE;
    osCreateMesgQueue(&gSiLockQueue, sSiLockMesgBuf, 4);
    osSendMesg(&gSiLockQueue, NULL, OS_MESG_NOBLOCK);
}

/* Takes the SI lock (blocking). */
void SiLock_Take(void) {
    OSMesg msg;

    if (!sSiLockCreated) {
        SiLock_Init();
    }
    osRecvMesg(&gSiLockQueue, &msg, OS_MESG_BLOCK);
}

/* Releases the SI lock. */
void SiLock_Release(void) {
    osSendMesg(&gSiLockQueue, NULL, OS_MESG_NOBLOCK);
}

/* Motor thread: starts or stops the rumble pak motor of a port on each command. */
void Rumble_MotorThread(void *arg) {
    MotorCmd *msg;
    s32 start;
    s32 port;

    while (TRUE) {
        osRecvMesg(&gMotorQueue, (OSMesg *)&msg, OS_MESG_BLOCK);
        SiLock_Take();
        start = msg->start;
        port = msg->port;
        switch (start) {
            case 1:
                if (sRumblePakFound[port] && osMotorStart(&gPfs[port]) == 0) {
                    gRumbleMotorOn[port] = TRUE;
                }
                break;
            case 0:
                if (sRumblePakFound[port]) {
                    osMotorInit(&gSiMesgQueue, &gPfs[port], port);
                    if (osMotorStop(&gPfs[port]) == 0) {
                        gRumbleMotorOn[port] = FALSE;
                    }
                }
                break;
        }
        SiLock_Release();
    }
}

/* Starts the motor of a port; at most every 300 frames first probes the rumble pak again,
 * and posts mempak command 101 when it is gone. */
void Rumble_MotorOn(s32 port) {
    if (gFrameCount - sRumbleProbeFrame > 300) {
        sRumbleProbeFrame = gFrameCount;
        Rumble_Probe(port);
        if (sRumblePakFound[port] != 1) {
            gDialogVars.mempakCommand = 101;
        }
    }
    if (sRumblePakFound[port] == 1) {
        gMotorCmd.start = 1;
        gMotorCmd.port = port;
        osSendMesg(&gMotorQueue, &gMotorCmd, OS_MESG_BLOCK);
    }
}

/* Stops the motor of a port. */
void Rumble_MotorOff(s32 port) {
    gMotorCmd.start = 0;
    gMotorCmd.port = port;
    osSendMesg(&gMotorQueue, &gMotorCmd, OS_MESG_BLOCK);
}

/* Stops the motor of a port directly (pre-NMI). */
void Rumble_StopNow(s32 port) {
    OSPfs *pfs = &gPfs[port];

    if (osMotorInit(&gSiMesgQueue, pfs, port) == 0) {
        osMotorStop(pfs);
    }
}

/* Reads the controllers; for controller 0 updates the held, pressed and stick globals.
 * Returns the connected-controller bits. */
u8 Cont_Read(s32 port) {
    u32 buttons;

    if (port < 0) {
        return 0;
    }
    SiLock_Take();
    osContStartReadData(&gSiMesgQueue);
    osRecvMesg(&gSiMesgQueue, NULL, OS_MESG_BLOCK);
    SiLock_Release();
    osContGetReadData(gContPads);
    if (gContConnected & 1) {
        u32 *prev;

        buttons = gContPads[CONTROLLER_1].button;
        prev = &gContPrevButtons[CONTROLLER_1];
        gContHeld[CONTROLLER_1] = buttons;
        gContStickX[CONTROLLER_1] = gContPads[CONTROLLER_1].stick_x;
        gContStickY[CONTROLLER_1] = gContPads[CONTROLLER_1].stick_y;
        gContPressed[CONTROLLER_1] = (buttons ^ *prev) & buttons;
        *prev = buttons;
    }
    if (gContPressed[CONTROLLER_1] & Z_TRIG) {
        gZLatch = TRUE;
    }
    return gContConnected;
}

/* Initialises the controllers, the motor thread and the Controller Pak of port 0. */
void Cont_Init(void) {
    osCreateMesgQueue(&gSiMesgQueue, &gSiMesgBuf, 1);
    osSetEventMesg(OS_EVENT_SI, &gSiMesgQueue, (OSMesg)1);
    osCreateMesgQueue(&gMotorQueue, sMotorMesgBuf, 1);
    osCreateThread(&sMotorThread, 8, Rumble_MotorThread, NULL, sMotorStack + sizeof(sMotorStack), 15);
    osStartThread(&sMotorThread);
    osContInit(&gSiMesgQueue, &gContConnected, sContStatus);
    osPfsIsPlug(&gSiMesgQueue, &gPakPlugged);
    gPakReady = FALSE;
    Pak_Identify();
}

/* Identifies the pak in port 0: 0 none, 1 Controller Pak, 2 rumble pak, 3 damaged pak. */
s32 Pak_Identify(void) {
    s32 port = CONTROLLER_1;
    s32 result = 0;
    s32 ret;

    sRumblePakFound[port] = FALSE;
    gRumbleMotorOn[port] = FALSE;
    D_800AE014[port] = 0;
    if (gPakPlugged & (1 << port)) {
        ret = osPfsInitPak(&gSiMesgQueue, &gPfs[port], port);
        if (ret == PFS_ERR_ID_FATAL || ret == PFS_ERR_DEVICE) {
            if (ret == PFS_ERR_ID_FATAL) {
                gPakDamaged = TRUE;
                result = 3;
            } else {
                gPakDamaged = FALSE;
            }
            gPakPlugged &= ~(1 << port);
            if (osMotorInit(&gSiMesgQueue, &gPfs[port], port) == 0) {
                result = 2;
                Rumble_MotorOff(port);
                sRumblePakFound[port] = TRUE;
                gPakDamaged = FALSE;
            }
            return result;
        }
        gPakReady = result = 1;
    }
    return result;
}

/* Rescans the Controller Pak and returns the number of files used. */
s32 Pak_GetFilesUsed(s32 init) {
    Pak_Scan(init);
    return sPakFilesUsed;
}

/* Controller connected in a port. */
s32 Cont_IsConnected(s32 port) {
    return gContConnected & (1 << port);
}

/* Controller Pak plugged in a port. */
s32 Pak_IsPlugged(s32 port) {
    return gPakPlugged & (1 << port);
}

/* Rumble pak found in a port. */
s32 Rumble_IsPresent(s32 port) {
    return sRumblePakFound[port];
}

/* Polls the pak bits and returns whether a pak is plugged in a port. */
s32 Pak_PollPlugged(s32 port) {
    Pak_Lock();
    osPfsIsPlug(&gSiMesgQueue, &gPakPlugged);
    Pak_Unlock();
    return Pak_IsPlugged(port);
}

/* Polls the pak bits and probes for a rumble pak in a port; returns whether one was found. */
s32 Rumble_Probe(s32 port) {
    Pak_Lock();
    osPfsIsPlug(&gSiMesgQueue, &gPakPlugged);
    Pak_Unlock();
    if (osMotorInit(&gSiMesgQueue, &gPfs[port], port) == 0) {
        Rumble_MotorOff(port);
        sRumblePakFound[port] = TRUE;
        gPakDamaged = FALSE;
        gPakPlugged &= ~(1 << port);
    } else {
        sRumblePakFound[port] = FALSE;
    }
    return Rumble_IsPresent(port);
}

/* Clears the pak bit of a port. */
void Pak_ClearPlugged(s32 port) {
    gPakPlugged &= ~(1 << port);
}

s32 Rumble_MotorInit(s32 port) {
    return osMotorInit(&gSiMesgQueue, &gPfs[port], port);
}

/* Runs osPfsChecker on the pak of a port. */
s32 Pak_Check(s32 port) {
    s32 ret;

    Pak_Lock();
    ret = osPfsChecker(&gPfs[port]);
    Pak_Unlock();
    return ret;
}

/* Repairs the pak of a port, rescans it and looks for the save file again; returns whether
 * it is still damaged. */
s32 Pak_Repair(s32 port) {
    Pak_Lock();
    osPfsChecker(&gPfs[port]);
    Pak_Unlock();
    Pak_Lock();
    Pak_Scan(TRUE);
    Pak_Unlock();
    if (gPakDamaged) {
        return TRUE;
    }
    Pak_FindSaveFile();
    if (gPakDamaged) {
        return TRUE;
    }
    return FALSE;
}

/* Takes the SI lock unless already held. */
void Pak_Lock(void) {
    if (!sPakLockHeld) {
        SiLock_Take();
    }
    sPakLockHeld = TRUE;
}

/* Releases the SI lock if held. */
void Pak_Unlock(void) {
    if (sPakLockHeld == TRUE) {
        SiLock_Release();
    }
    sPakLockHeld = FALSE;
}

static const char sPakExtName[] = "";

/* Writes slot `slot` (`size` bytes) of the file `name` on the Controller Pak of port 0,
 * creating it with room for three slots; returns the bytes written, 0 on failure. */
s32 Pak_WriteFile(char *name, void *buf, s32 size, s32 slot) {
    s32 fileNo;
    s32 ret;
    s32 offset;

    Pak_Lock();
    Pak_Scan(TRUE);
    ret = osPfsFindFile(&gPfs[CONTROLLER_1], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName(name), (u8 *)sPakExtName,
                        &fileNo);
    offset = slot * size;
    if (ret == PFS_ERR_INVALID) {
        if (osPfsAllocateFile(&gPfs[CONTROLLER_1], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName(name),
                              (u8 *)sPakExtName, size * 3, &fileNo) == PFS_ERR_EXIST) {
            fatal_error("file exists");
        }
        ret = osPfsFindFile(&gPfs[CONTROLLER_1], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName(name), (u8 *)sPakExtName,
                            &fileNo);
        if (ret == PFS_ERR_INVALID) {
            Pak_Unlock();
            return 0;
        }
    }
    ret = osPfsReadWriteFile(&gPfs[CONTROLLER_1], fileNo, PFS_WRITE, offset, size, buf);
    Pak_Unlock();
    return ret == 0 ? size : 0;
}

/* Deletes note `fileNo` of the Controller Pak of port 0 and refreshes its state. */
s32 Pak_DeleteNote(s32 fileNo) {
    Pak_Lock();
    Pak_DecodeName((u8 *)gPakNotes[fileNo].game_name, 16);
    if (osPfsDeleteFile(&gPfs[CONTROLLER_1], gPakNotes[fileNo].company_code, gPakNotes[fileNo].game_code,
                        (u8 *)gPakNotes[fileNo].game_name, (u8 *)gPakNotes[fileNo].ext_name) != 0) {
        return FALSE;
    }
    gPakNotes[fileNo].game_name[0] = 15;
    gPakNoteErr[fileNo] = osPfsFileState(&gPfs[CONTROLLER_1], fileNo, &gPakNotes[fileNo]);
    Pak_Unlock();
    return TRUE;
}

/* Reads `size` bytes of the file `name` from the Controller Pak of port 0 (`buf` is filled
 * with '*' first); returns the bytes read, 0 on failure. */
s32 Pak_ReadFile(char *name, void *buf, s32 size) {
    s32 fileNo;
    s32 ret;

    Pak_Lock();
    ret = osPfsFindFile(&gPfs[CONTROLLER_1], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName(name), (u8 *)sPakExtName,
                        &fileNo);
    if (ret == PFS_ERR_INVALID) {
        Pak_Unlock();
        return 0;
    }
    memset((char *)buf, '*', size);
    ret = osPfsReadWriteFile(&gPfs[CONTROLLER_1], fileNo, PFS_READ, 0, size, buf);
    Pak_Unlock();
    return ret == 0 ? size : 0;
}

/* Looks for the "HERCULES" file and sets the pak changed / file missing / inconsistent flags. */
s32 Pak_FindSaveFile(void) {
    s32 fileNo;
    s32 ret;

    Pak_Lock();
    ret = osPfsFindFile(&gPfs[CONTROLLER_1], PAK_COMPANY_CODE, PAK_GAME_CODE, (u8 *)Pak_EncodeName("HERCULES"), (u8 *)sPakExtName,
                        &fileNo);
    if (ret == PFS_ERR_NEW_PACK) {
        sPakChanged = TRUE;
    } else {
        sPakChanged = FALSE;
    }
    if (ret == PFS_ERR_INVALID) {
        sPakNoSaveFile = TRUE;
    } else {
        sPakNoSaveFile = FALSE;
    }
    if (ret == PFS_ERR_INCONSISTENT) {
        gPakDamaged = TRUE;
    } else {
        gPakDamaged = FALSE;
    }
    Pak_Unlock();
    return TRUE;
}

/* Rescans the Controller Pak of port 0 (initialising it first if `init`): file count, the
 * state of all 16 notes and the free space. Returns 0 if the pak is missing, damaged or new. */
s32 Pak_Scan(s32 init) {
    s32 maxFiles = 16;
    s32 ret;
    s32 i;
    s32 result;

    osPfsIsPlug(&gSiMesgQueue, &gPakPlugged);
    if (init) {
        gPakReady = FALSE;
        ret = osPfsInitPak(&gSiMesgQueue, &gPfs[CONTROLLER_1], CONTROLLER_1);
        if (ret == PFS_ERR_ID_FATAL || ret == PFS_ERR_DEVICE) {
            if (ret == PFS_ERR_ID_FATAL) {
                gPakDamaged = TRUE;
            } else {
                gPakDamaged = FALSE;
            }
            gPakPlugged &= ~1;
            return FALSE;
        }
        gPakDamaged = FALSE;
        gPakReady = TRUE;
    }
    ret = osPfsNumFiles(&gPfs[CONTROLLER_1], &maxFiles, &sPakFilesUsed);
    if (ret != 0) {
        if (ret == PFS_ERR_NEW_PACK) {
            return FALSE;
        }
    }
    for (i = 0; i < 16; i++) {
        gPakNoteErr[i] = osPfsFileState(&gPfs[CONTROLLER_1], i, &gPakNotes[i]);
    }
    ret = osPfsFreeBlocks(&gPfs[CONTROLLER_1], &gPakFreeBytes);
    result = TRUE;
    if (ret != 0) {
        result = ret != PFS_ERR_NEW_PACK;
    }
    return result;
}

/* Converts an ASCII name to Controller Pak characters in gPakNameBuf (lower case as upper
 * case, unknown characters as code 0x30). */
char *Pak_EncodeName(char *src) {
    char *dst = gPakNameBuf;
    char *p;
    u8 c;
    u8 upper;

    do {
        c = *src++;
        if (c == 0) {
            break;
        }
        upper = c;
        if (c >= 'a' && c <= 'z') {
            upper = c - 0x20;
        }
        p = (upper != 0) ? strchr(gPakCharTable, upper) : NULL;
        /* p now holds the output code */
        p = (p != NULL) ? (char *)(p - gPakCharTable + 15) : (char *)0x30;
        *dst++ = (s32)p;
    } while (c != 0);
    return gPakNameBuf;
}

/* Converts up to `len` Controller Pak characters to ASCII in gPakNameBuf. */
char *Pak_DecodeName(u8 *src, s32 len) {
    char *dst;
    char ch;
    s32 i;
    u8 c;
    u8 *p;

    i = 0;
    memset(gPakNameBuf, 0, sizeof(gPakNameBuf));
    for (p = src, dst = gPakNameBuf; i < len; i++) {
        c = *p++;
        if (c == 0) {
            break;
        }
        ch = (c >= 15 && c < 15 + 51) ? gPakCharTable[c - 15] : 0;
        *dst++ = ch;
        *dst = '\0';
    }
    return gPakNameBuf;
}

/* Free bytes on the Controller Pak of port 0. */
s32 Pak_GetFreeBytes(void) {
    s32 freeBytes = 0;

    SiLock_Take();
    osPfsFreeBlocks(&gPfs[CONTROLLER_1], &freeBytes);
    SiLock_Release();
    return freeBytes;
}

/* Mempak command 1: 4 rumble pak, 5 Controller Pak, 2 nothing in port 0. */
s32 Mempak_CheckPak(void) {
    s32 result;

    Pak_PollPlugged(CONTROLLER_1);
    Rumble_Probe(CONTROLLER_1);
    if (Rumble_IsPresent(CONTROLLER_1)) {
        result = 4;
    } else if (Pak_IsPlugged(CONTROLLER_1)) {
        result = 5;
    } else {
        result = 2;
    }
    return result;
}

/* Mempak command 3: saves checkpoint gSaveSlot and checks the save file; 17 if all is well,
 * else 8. */
s32 Mempak_SaveCheckpoint(void) {
    if (gPakDamaged) {
        return 8;
    }
    Save_WriteSlot(gSaveSlot);
    Pak_Lock();
    Pak_Scan(TRUE);
    Pak_Unlock();
    Pak_FindSaveFile();
    if (sPakChanged || sPakNoSaveFile || gPakDamaged) {
        return 8;
    }
    return 17;
}

/* Mempak command 5: checks port 0 for a usable Controller Pak and the save file. */
s32 Mempak_CheckSave(void) {
    s32 result = 0;
    s32 ok;

    if (Rumble_Probe(CONTROLLER_1)) {
        gPakDamaged = FALSE;
        result = 4;
    } else if (!Pak_PollPlugged(CONTROLLER_1)) {
        gPakDamaged = FALSE;
        result = 2;
    } else if (gPakDamaged) {
        result = sPakRepairTried ? 10 : 8;
    } else if (!gPakReady) {
        result = 5;
        Pak_Lock();
        Pak_Scan(TRUE);
        Pak_Unlock();
    } else {
        Pak_FindSaveFile();
        Pak_Lock();
        ok = Pak_Scan(sPakChanged | sPakNoSaveFile | gPakDamaged);
        Pak_Unlock();
        if (sPakNoSaveFile) {
            if (gPakFreeBytes / 256 < 16 || sPakFilesUsed == 16) {
                result = 13;
            } else {
                result = 12;
            }
        } else if (sPakChanged) {
            result = 11;
        } else if (ok) {
            result = 3;
        }
    }
    return result;
}

/* Mempak command 7: 14 if a rumble pak is in port 0, else 6. */
s32 Mempak_CheckRumble(void) {
    s32 result;

    if (Rumble_Probe(CONTROLLER_1)) {
        sPakRepairTried = FALSE;
        result = 14;
    } else {
        result = 6;
    }
    return result;
}

/* Mempak command 9: repairs the Controller Pak of port 0 (10 if still damaged, else 5). */
s32 Mempak_Repair(void) {
    s32 ok;

    if (Pak_Repair(CONTROLLER_1)) {
        Pak_Lock();
        Pak_Scan(TRUE);
        Pak_Unlock();
        Pak_ClearPlugged(CONTROLLER_1);
        sPakRepairTried = TRUE;
        return 10;
    }
    Pak_Lock();
    ok = Pak_Scan(TRUE);
    Pak_Unlock();
    if (ok) {
        sPakRepairTried = TRUE;
    } else {
        sPakRepairTried = FALSE;
    }
    return 5;
}

/* Mempak command 15. */
s32 Mempak_ClearDamaged(void) {
    gPakDamaged = FALSE;
    return 5;
}

/* Mempak command 16. */
s32 Mempak_ClearFlags(void) {
    sPakRepairTried = FALSE;
    gPakDamaged = FALSE;
    return 14;
}

/* Mempak command 20 ("KillPak"): forgets the pak in port 0. */
s32 Mempak_KillPak(s32 cmd) {
    Pak_ClearPlugged(CONTROLLER_1);
    if (cmd != 20) {
        fatal_error("Bad KillPak command:%d\n", cmd);
    }
    return 2;
}

/* Mempak command 101: probes for a rumble pak in a port; returns whether one was found. */
s32 Rumble_Reinit(s32 port) {
    s32 found = FALSE;

    if (osMotorInit(&gSiMesgQueue, &gPfs[port], port) == 0) {
        Rumble_MotorOff(port);
        sRumblePakFound[port] = TRUE;
        gPakDamaged = FALSE;
        found = TRUE;
    }
    return found;
}
