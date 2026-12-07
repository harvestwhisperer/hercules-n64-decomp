/* ROM layout: tools/mkldscript.py turns this into the linker script (see its docstring).
 * Preprocessed with the version macro (VERSION_US, ...); $(BUILD_DIR) and $(VERSION) are substituted. */

beginseg
    name "header"
#if defined(VERSION_P2000)
    /* its internal name is blank, which splat's header segment cannot write: a bin */
    include "$(BUILD_DIR)/assets/$(VERSION)/header.o"
#else
    include "$(BUILD_DIR)/asm/$(VERSION)/header.o"
#endif
endseg

beginseg
    name "ipl3"
    include "$(BUILD_DIR)/assets/$(VERSION)/ipl3.o"
endseg

beginseg
    name "entry"
    address 0x80000400
    order .rodata .text .data
    romalign 16
    include "$(BUILD_DIR)/boot/entry.o"
endseg

beginseg
    name "main"
    after "entry"
    order .rodata .text .data
    romalign 16
#if defined(SHIFT_PAD)
    pad SHIFT_PAD
#endif
    include "$(BUILD_DIR)/lib/libsn/src/host_io.o"
    include "$(BUILD_DIR)/lib/libsn/src/host_exc.o"
    include "$(BUILD_DIR)/src/game/world/game.o"
    include "$(BUILD_DIR)/src/game/core/memory.o"
    include "$(BUILD_DIR)/src/game/gfx/dlconv.o"
    include "$(BUILD_DIR)/src/game/gfx/objdraw.o"
    include "$(BUILD_DIR)/src/game/gfx/renderstate.o"
    include "$(BUILD_DIR)/src/game/math/matrix.o"
    include "$(BUILD_DIR)/src/game/world/object.o"
    include "$(BUILD_DIR)/src/game/core/main.o"
    include "$(BUILD_DIR)/src/game/core/resource.o"
    include "$(BUILD_DIR)/src/game/math/mathutil.o"
    include "$(BUILD_DIR)/src/game/core/heap.o"
    include "$(BUILD_DIR)/src/game/core/rsc.o"
    include "$(BUILD_DIR)/src/game/core/cont.o"
    include "$(BUILD_DIR)/src/game/core/string.o"
    include "$(BUILD_DIR)/src/game/gfx/draw2d.o"
    include "$(BUILD_DIR)/src/game/gfx/texstate.o"
    include "$(BUILD_DIR)/src/game/core/sprintf.o"
    include "$(BUILD_DIR)/src/game/core/audio.o"
    include "$(BUILD_DIR)/src/game/gfx/spritetex.o"
    include "$(BUILD_DIR)/src/game/core/rumble.o"
    include "$(BUILD_DIR)/src/game/world/motion.o"
    include "$(BUILD_DIR)/src/game/math/vecmath.o"
    include "$(BUILD_DIR)/src/game/gfx/lights.o"
    include "$(BUILD_DIR)/src/game/world/setup.o"
    include "$(BUILD_DIR)/src/game/gfx/fade.o"
    include "$(BUILD_DIR)/src/game/core/zlib_hook.o"
    include "$(BUILD_DIR)/src/game/ui/save.o"
    include "$(BUILD_DIR)/src/game/gfx/camera.o"
    include "$(BUILD_DIR)/src/game/world/collision.o"
    include "$(BUILD_DIR)/src/game/world/actor.o"
    include "$(BUILD_DIR)/src/game/world/level.o"
    include "$(BUILD_DIR)/src/game/gfx/model.o"
    include "$(BUILD_DIR)/src/game/gfx/ska.o"
    include "$(BUILD_DIR)/src/game/actors/mnem.o"
    include "$(BUILD_DIR)/src/game/actors/braxis.o"
    include "$(BUILD_DIR)/src/game/actors/minotaur.o"
    include "$(BUILD_DIR)/src/game/actors/cyclops.o"
    include "$(BUILD_DIR)/src/game/actors/ares.o"
    include "$(BUILD_DIR)/src/game/actors/thief.o"
    include "$(BUILD_DIR)/src/game/actors/wolf.o"
    include "$(BUILD_DIR)/src/game/actors/satyr.o"
    include "$(BUILD_DIR)/src/game/actors/npc.o"
    include "$(BUILD_DIR)/src/game/world/geometry.o"
    include "$(BUILD_DIR)/src/game/math/mtxf.o"
    include "$(BUILD_DIR)/src/game/world/mojo.o"
    include "$(BUILD_DIR)/src/game/world/pushblock.o"
    include "$(BUILD_DIR)/src/game/math/quat.o"
    include "$(BUILD_DIR)/src/game/ui/dialog.o"
    include "$(BUILD_DIR)/src/game/world/trigger.o"
    include "$(BUILD_DIR)/src/game/player/iolaus.o"
    include "$(BUILD_DIR)/src/game/player/hercules.o"
    include "$(BUILD_DIR)/src/game/player/serena.o"
    include "$(BUILD_DIR)/src/game/ui/pause.o"
    include "$(BUILD_DIR)/src/game/core/sched.o"
    include "$(BUILD_DIR)/src/game/core/gfxtask.o"
    include "$(BUILD_DIR)/src/game/gfx/effects.o"
    include "$(BUILD_DIR)/src/game/actors/witch.o"
    include "$(BUILD_DIR)/src/game/actors/harpy.o"
    include "$(BUILD_DIR)/asm/$(VERSION)/data/rsp/rspboot.o"
    include "$(BUILD_DIR)/asm/$(VERSION)/data/rsp/gspF3DEX_fifo.o"
    include "$(BUILD_DIR)/asm/$(VERSION)/data/rsp/gspF3DEX2_Rej_fifo.o"
    include "$(BUILD_DIR)/asm/$(VERSION)/data/rsp/gspF3DEX2_fifo.o"
    include "$(BUILD_DIR)/asm/$(VERSION)/data/rsp/gspF3DLX2_Rej_fifo.o"
    include "$(BUILD_DIR)/asm/$(VERSION)/data/rsp/aspMain.o"
    include "$(BUILD_DIR)/asm/$(VERSION)/data/rsp/gspF3DLP_Rej_fifo.o"
    include "$(BUILD_DIR)/src/tu_8DA70.o"
    include "$(BUILD_DIR)/lib/libmus/src/player.o"
    include "$(BUILD_DIR)/lib/libmus/src/player_fx.o"
    include "$(BUILD_DIR)/lib/libmus/src/aud_dma.o"
    include "$(BUILD_DIR)/lib/libmus/src/aud_sched.o"
    include "$(BUILD_DIR)/lib/libmus/src/aud_thread.o"
    include "$(BUILD_DIR)/lib/libmus/src/aud_samples.o"
    include "$(BUILD_DIR)/lib/libmus/src/lib_memory.o"
    include "$(BUILD_DIR)/lib/zlib/src/uncompr.o"
    include "$(BUILD_DIR)/lib/zlib/src/inflate.o"
    include "$(BUILD_DIR)/lib/zlib/src/adler32.o"
    include "$(BUILD_DIR)/lib/zlib/src/infblock.o"
    include "$(BUILD_DIR)/lib/zlib/src/infcodes.o"
    include "$(BUILD_DIR)/lib/zlib/src/inftrees.o"
    include "$(BUILD_DIR)/lib/zlib/src/infutil.o"
    include "$(BUILD_DIR)/lib/zlib/src/inffast.o"
    include "$(BUILD_DIR)/lib/zlib/src/zutil.o"
    includesection .rodata "$(BUILD_DIR)/lib/gcc/src/libgcc.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/sqrtf.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/cosf.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/libm_vals.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/coss.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/lookatref.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/lookathil.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/mtxutil.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/mtxcatl.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/mtxcatf.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/perspective.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/scale.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/sinf.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/sins.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/translate.o"
    include "$(BUILD_DIR)/lib/libultra/src/gu/random.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/invaldcache.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/parameters.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/setintmask.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/writebackdcacheall.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/createmesgqueue.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/createthread.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/exceptasm.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/interrupt.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/destroythread.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/gettime.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/getcount.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/initialize.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/getsr.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/invalicache.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/setfpccsr.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/setsr.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/writebackdcache.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/maptlbrdb.o"
    include "$(BUILD_DIR)/lib/libultra/src/debug/kdebugserver.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/getcause.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/recvmesg.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/sendmesg.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/seteventmesg.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/setthreadpri.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/settimer.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/startthread.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/thread.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/timerintr.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/setcompare.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/virtualtophysical.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/probetlb.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/yieldthread.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/initrdb.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/rdbsend.o"
    include "$(BUILD_DIR)/lib/libultra/src/host/readhost.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/drvrnew.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/load.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/auxbus.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/env.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/filter.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/mainbus.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/resample.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/reverb.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/save.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/sl.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/heapinit.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/heapalloc.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/copy.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synthesizer.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/syndelete.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synaddplayer.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synallocvoice.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synstopvoice.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synstartvoice.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synsetpitch.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synsetvol.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synsetfxmix.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synsetpan.o"
    include "$(BUILD_DIR)/lib/libultra/src/audio/synallocfx.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/aigetlen.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/aigetstat.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/aisetfreq.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/aisetnextbuf.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/ai.o"
#if defined(VERSION_PAL)
    include "$(BUILD_DIR)/lib/libultra/src/io/spsetpc.o"
#endif
    include "$(BUILD_DIR)/lib/libultra/src/io/sptask.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/sp.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/spsetstat.o"
#if !defined(VERSION_PAL)
    include "$(BUILD_DIR)/lib/libultra/src/io/spsetpc.o"
#endif
    include "$(BUILD_DIR)/lib/libultra/src/io/sprawdma.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/sptaskyield.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/sptaskyielded.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/spgetstat.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/vigetcurrframebuf.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/vi.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/vigetnextframebuf.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/vimgr.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/vitbl.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/getthreadpri.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/vigetcurrcontext.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/visetevent.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/visetmode.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/visetspecial.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/visetyscale.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/viswapbuf.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/viswapcontext.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/viblack.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/sirawread.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/si.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/sirawwrite.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/contreaddata.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/sirawdma.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/siacs.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/controller.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfschecker.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/contramread.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/crc.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/contramwrite.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/contpfs.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsallocatefile.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsdeletefile.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsreadwritefile.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsfilestate.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfssearchfile.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsisplug.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsfreeblocks.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsnumfiles.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsinitpak.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pfsgetstatus.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/motor.o"
    include "$(BUILD_DIR)/lib/libultra/src/vimodes/vimodentsclan1.o"
    include "$(BUILD_DIR)/lib/libultra/src/vimodes/vimodepallan1.o"
    include "$(BUILD_DIR)/lib/libultra/src/vimodes/vimodempallan1.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pigetstat.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pirawread.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pimgr.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pirawdma.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/epirawdma.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/epidma.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/jammesg.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pigetcmdq.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/cartrominit.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/leodiskinit.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/leointerrupt.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/devmgr.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/resetglobalintmask.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/setglobalintmask.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/epirawread.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/epirawwrite.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/piacs.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/pidma.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmonsio.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmoncmds.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmonbrk.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/getactivequeue.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmonmem.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/sprawread.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/sprawwrite.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmonmisc.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmonregs.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmonrcp.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmontask.o"
    include "$(BUILD_DIR)/lib/libultra/src/os/stopthread.o"
    include "$(BUILD_DIR)/lib/libultra/src/rmon/rmonmain.o"
    include "$(BUILD_DIR)/lib/libultra/src/libc/bcopy.o"
    include "$(BUILD_DIR)/lib/libultra/src/libc/bzero.o"
    include "$(BUILD_DIR)/lib/libultra/src/sched/sched.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/dpsetnextbuf.o"
    include "$(BUILD_DIR)/lib/libultra/src/io/dp.o"
    include "$(BUILD_DIR)/lib/gcc/src/libgcc.o"
endseg

beginseg
    name "rsc"
    include "$(BUILD_DIR)/assets/$(VERSION)/rsc.o"
endseg

beginseg
    name "audio_bank1_ptr"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank1_ptr.o"
endseg

beginseg
    name "audio_bank1_wave"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank1_wave.o"
endseg

beginseg
    name "audio_bank2_ptr"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank2_ptr.o"
endseg

beginseg
    name "audio_bank2_wave"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank2_wave.o"
endseg

beginseg
    name "audio_bank2_tbl"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank2_tbl.o"
endseg

beginseg
    name "audio_bank3_ptr"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank3_ptr.o"
endseg

beginseg
    name "audio_bank3_wave"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank3_wave.o"
endseg

beginseg
    name "audio_bank3_tbl"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank3_tbl.o"
endseg

beginseg
    name "audio_bank4_ptr"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank4_ptr.o"
endseg

beginseg
    name "audio_bank4_wave"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank4_wave.o"
endseg

beginseg
    name "audio_bank4_tbl"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/bank4_tbl.o"
endseg

beginseg
    name "audio_seq_00"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_00.o"
endseg

beginseg
    name "audio_seq_01"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_01.o"
endseg

beginseg
    name "audio_seq_02"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_02.o"
endseg

beginseg
    name "audio_seq_03"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_03.o"
endseg

beginseg
    name "audio_seq_04"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_04.o"
endseg

beginseg
    name "audio_seq_05"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_05.o"
endseg

beginseg
    name "audio_seq_06"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_06.o"
endseg

beginseg
    name "audio_seq_07"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_07.o"
endseg

beginseg
    name "audio_seq_08"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_08.o"
endseg

beginseg
    name "audio_seq_09"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_09.o"
endseg

beginseg
    name "audio_seq_10"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_10.o"
endseg

beginseg
    name "audio_seq_11"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_11.o"
endseg

beginseg
    name "audio_seq_12"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_12.o"
endseg

beginseg
    name "audio_seq_13"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_13.o"
endseg

beginseg
    name "audio_seq_14"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_14.o"
endseg

beginseg
    name "audio_seq_15"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_15.o"
endseg

beginseg
    name "audio_seq_16"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_16.o"
endseg

beginseg
    name "audio_seq_17"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/seq_17.o"
endseg

#if defined(VERSION_P1999)
beginseg
    name "audio_p1999_extra"
    include "$(BUILD_DIR)/assets/$(VERSION)/audio/p1999_extra.o"
endseg
#endif

/* Filler up to the cartridge size; a shiftable build pads the ROM itself (tools/romfix.py). */
#if !defined(SHIFTABLE)
beginseg
    name "rom_pad"
    include "$(BUILD_DIR)/assets/$(VERSION)/rom_pad.o"
endseg
#endif
