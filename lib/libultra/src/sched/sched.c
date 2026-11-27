#include "common.h"

INCLUDE_ASM("lib/libultra/src/sched/sched", osCreateScheduler);

INCLUDE_ASM("lib/libultra/src/sched/sched", osScAddClient);

INCLUDE_ASM("lib/libultra/src/sched/sched", osScRemoveClient);

INCLUDE_ASM("lib/libultra/src/sched/sched", osScGetCmdQ);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scMain);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scHandleRetrace);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scHandleRSP);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scHandleRDP);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scTaskReady);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scTaskComplete);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scAppendList);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scExec);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scYield);

INCLUDE_ASM("lib/libultra/src/sched/sched", __scSchedule);
