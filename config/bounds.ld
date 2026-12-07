/* Limits a build that moves code must keep (linked in every build). */

/* The IPL3 copies 1 MiB from ROM 0x1000 to the entry point: the code and data past it would not be
   loaded (there is no further code DMA). */
ASSERT(main_ROM_END <= 0x101000, "main segment ends past the 1 MiB the IPL3 loads");

/* The heap starts at main_BSS_END and Heap_Init reserves 0x801B5000..0x80296000 for the frame and
   Z buffers (src/game/core/heap.c); the game itself stops with "CODE TOO BIG" past the Z buffer. */
ASSERT(main_BSS_END <= 0x801B5000, "main .bss runs into the buffers reserved at 0x801B5000");
