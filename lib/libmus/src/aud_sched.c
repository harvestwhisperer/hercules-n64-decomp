#include "common.h"

INCLUDE_ASM("lib/libmus/src/aud_sched", __MusIntSchedInit);

INCLUDE_ASM("lib/libmus/src/aud_sched", __OsSchedInstall);

INCLUDE_ASM("lib/libmus/src/aud_sched", __OsSchedWaitFrame);

INCLUDE_ASM("lib/libmus/src/aud_sched", __OsSchedDoTask);
