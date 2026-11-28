#ifndef TYPES_LIBMUS_H
#define TYPES_LIBMUS_H

#include "ultra64.h"
#include "macros.h"

/* libmus 3.14 public API types (Software Creations' N64 music library). */

/* MusInitialize configuration. */
typedef struct musConfig {
    /* 0x00 */ unsigned long control_flag; /* MUSCONTROL_* */
    /* 0x04 */ int channels;
    /* 0x08 */ void *sched;                 /* OSSched for the default scheduler callbacks */
    /* 0x0C */ int thread_priority;
    /* 0x10 */ unsigned char *heap;
    /* 0x14 */ int heap_length;
    /* 0x18 */ unsigned char *ptr;          /* sample pointer bank (RAM) */
    /* 0x1C */ unsigned char *wbk;          /* wave bank (cartridge address) */
    /* 0x20 */ void *default_fxbank;
    /* 0x24 */ int fifo_length;
    /* 0x28 */ int syn_updates;
    /* 0x2C */ int syn_output_rate;
    /* 0x30 */ int syn_rsp_cmds;
    /* 0x34 */ int syn_retraceCount;
    /* 0x38 */ int syn_num_dma_bufs;
    /* 0x3C */ int syn_dma_buf_size;
    /* 0x40 */ OSPiHandle *diskrom_handle;
} musConfig;
SIZE_ASSERT(musConfig, 0x44);

/* musConfig.control_flag */
#define MUSCONTROL_RAM (1 << 0)

/* MusSetMasterVolume / MusStop / MusAsk channel type flags */
#define MUSFLAG_EFFECTS 1
#define MUSFLAG_SONGS 2

typedef enum musBool {
    MUSBOOL_OFF,
    MUSBOOL_ON
} musBool;

/* Audio RSP task handed to the scheduler's dotask callback. */
typedef struct musTask {
    /* 0x00 */ u64 *data;
    /* 0x04 */ int data_size;
    /* 0x08 */ u64 *ucode;
    /* 0x0C */ u64 *ucode_data;
} musTask;
SIZE_ASSERT(musTask, 0x10);

/* Handle of a playing song or effect (0 = none). */
typedef unsigned long musHandle;

typedef void (*LIBMUScb_marker)(musHandle, int);
typedef void (*LIBMUScb_install)(void);
typedef void (*LIBMUScb_waitframe)(void);
typedef void (*LIBMUScb_dotask)(musTask *);

/* Scheduler callbacks (MusSetScheduler). */
typedef struct musSched {
    /* 0x00 */ LIBMUScb_install install;     /* once, when the audio thread starts */
    /* 0x04 */ LIBMUScb_waitframe waitframe; /* wait for the next retrace */
    /* 0x08 */ LIBMUScb_dotask dotask;       /* run an audio task on the RSP and wait */
} musSched;
SIZE_ASSERT(musSched, 0x0C);

#endif
