#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

/* INCLUDE_ASM("lib/libsn/src/host_io", host_lock) pulls in
 * asm/<version>/nonmatchings/lib/libsn/src/host_io/host_lock.s, so one C file serves every version.
 * gp=64: hand-written asm uses 64-bit ld/sd, which gas would otherwise split under o32.
 * Both macros restore the section that was current before them: cc1n64 does not know about
 * them, and only emits a section directive when its own idea of the current section changes. */

#if defined(VERSION_US)
#define VERSION_DIR "us"
#elif defined(VERSION_PAL)
#define VERSION_DIR "pal"
#elif defined(VERSION_P1999)
#define VERSION_DIR "p1999"
#elif defined(VERSION_P2000)
#define VERSION_DIR "p2000"
#else
#error "define one of VERSION_US, VERSION_PAL, VERSION_P1999, VERSION_P2000"
#endif

#if !defined(M2CTX) && !defined(PERMUTER)

#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".pushsection .text\n" \
        "    .set noat\n" \
        "    .set noreorder\n" \
        "    .set gp=64\n" \
        "    .include \"asm/" VERSION_DIR "/nonmatchings/" FOLDER "/" #NAME ".s\"\n" \
        "    .set gp=default\n" \
        "    .set reorder\n" \
        "    .set at\n" \
        ".popsection\n" \
    )

#define INCLUDE_RODATA(FOLDER, NAME) \
    __asm__( \
        ".pushsection .rodata\n" \
        "    .include \"asm/" VERSION_DIR "/nonmatchings/" FOLDER "/" #NAME ".s\"\n" \
        ".popsection\n" \
    )

__asm__(".include \"include/macro.inc\"\n");

#else

#define INCLUDE_ASM(FOLDER, NAME)
#define INCLUDE_RODATA(FOLDER, NAME)

#endif

#endif
