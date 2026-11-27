#include "common.h"

INCLUDE_ASM("lib/libmus/src/player", Fstop);

INCLUDE_ASM("lib/libmus/src/player", Fwave);

INCLUDE_ASM("lib/libmus/src/player", Fport);

INCLUDE_ASM("lib/libmus/src/player", Fportoff);

INCLUDE_ASM("lib/libmus/src/player", Fdefa);

INCLUDE_ASM("lib/libmus/src/player", Ftempo);

INCLUDE_ASM("lib/libmus/src/player", Fendit);

INCLUDE_ASM("lib/libmus/src/player", Fcutoff);

INCLUDE_ASM("lib/libmus/src/player", Fvibup);

INCLUDE_ASM("lib/libmus/src/player", Fvibdown);

INCLUDE_ASM("lib/libmus/src/player", Fviboff);

INCLUDE_ASM("lib/libmus/src/player", Flength);

INCLUDE_ASM("lib/libmus/src/player", Fignore);

INCLUDE_ASM("lib/libmus/src/player", Ftrans);

INCLUDE_ASM("lib/libmus/src/player", Fignore_trans);

INCLUDE_ASM("lib/libmus/src/player", Fdistort);

INCLUDE_ASM("lib/libmus/src/player", Fenvelope);

INCLUDE_ASM("lib/libmus/src/player", Fenvoff);

INCLUDE_ASM("lib/libmus/src/player", Fenvon);

INCLUDE_ASM("lib/libmus/src/player", Ftroff);

INCLUDE_ASM("lib/libmus/src/player", Ftron);

INCLUDE_ASM("lib/libmus/src/player", Ffor);

INCLUDE_ASM("lib/libmus/src/player", Fnext);

INCLUDE_ASM("lib/libmus/src/player", Fwobble);

INCLUDE_ASM("lib/libmus/src/player", Fwobbleoff);

INCLUDE_ASM("lib/libmus/src/player", Fvelon);

INCLUDE_ASM("lib/libmus/src/player", Fveloff);

INCLUDE_ASM("lib/libmus/src/player", Fvelocity);

INCLUDE_ASM("lib/libmus/src/player", Fpan);

INCLUDE_ASM("lib/libmus/src/player", Fstereo);

INCLUDE_ASM("lib/libmus/src/player", Fdrums);

INCLUDE_ASM("lib/libmus/src/player", Fdrumsoff);

INCLUDE_ASM("lib/libmus/src/player", Fprint);

INCLUDE_ASM("lib/libmus/src/player", Fgoto);

INCLUDE_ASM("lib/libmus/src/player", Freverb);

INCLUDE_ASM("lib/libmus/src/player", FrandNote);

INCLUDE_ASM("lib/libmus/src/player", FrandVolume);

INCLUDE_ASM("lib/libmus/src/player", FrandPan);

INCLUDE_ASM("lib/libmus/src/player", Fvolume);

INCLUDE_ASM("lib/libmus/src/player", Fstartfx);

INCLUDE_ASM("lib/libmus/src/player", Fbendrange);

INCLUDE_ASM("lib/libmus/src/player", Fsweep);

INCLUDE_ASM("lib/libmus/src/player", Fchangefx);

INCLUDE_ASM("lib/libmus/src/player", Fmarker);

INCLUDE_ASM("lib/libmus/src/player", Flength0);

INCLUDE_ASM("lib/libmus/src/player", MusInitialize);

INCLUDE_ASM("lib/libmus/src/player", MusSetMasterVolume);

INCLUDE_ASM("lib/libmus/src/player", MusStartSong);

INCLUDE_ASM("lib/libmus/src/player", MusStartSongFromMarker);

INCLUDE_ASM("lib/libmus/src/player", MusStartEffect);

INCLUDE_ASM("lib/libmus/src/player", MusStartEffect2);

INCLUDE_ASM("lib/libmus/src/player", MusStop);

INCLUDE_ASM("lib/libmus/src/player", MusAsk);

INCLUDE_ASM("lib/libmus/src/player", MusHandleStop);

INCLUDE_ASM("lib/libmus/src/player", MusHandleAsk);

INCLUDE_ASM("lib/libmus/src/player", MusHandleSetVolume);

INCLUDE_ASM("lib/libmus/src/player", MusHandleSetPan);

INCLUDE_ASM("lib/libmus/src/player", MusHandleSetFreqOffset);

INCLUDE_ASM("lib/libmus/src/player", MusHandleSetTempo);

INCLUDE_ASM("lib/libmus/src/player", MusHandleSetReverb);

INCLUDE_ASM("lib/libmus/src/player", MusPtrBankInitialize);

INCLUDE_ASM("lib/libmus/src/player", MusPtrBankSetSingle);

INCLUDE_ASM("lib/libmus/src/player", MusPtrBankSetCurrent);

INCLUDE_ASM("lib/libmus/src/player", MusPtrBankGetCurrent);

INCLUDE_ASM("lib/libmus/src/player", MusHandleGetPtrBank);

INCLUDE_ASM("lib/libmus/src/player", MusHandlePause);

INCLUDE_ASM("lib/libmus/src/player", MusHandleUnPause);

INCLUDE_ASM("lib/libmus/src/player", MusSetFxType);

INCLUDE_ASM("lib/libmus/src/player", MusSetSongFxChange);

INCLUDE_ASM("lib/libmus/src/player", MusFxBankInitialize);

INCLUDE_ASM("lib/libmus/src/player", MusFxBankNumberOfEffects);

INCLUDE_ASM("lib/libmus/src/player", MusFxBankSetCurrent);

INCLUDE_ASM("lib/libmus/src/player", MusFxBankSetSingle);

INCLUDE_ASM("lib/libmus/src/player", MusFxBankGetCurrent);

INCLUDE_ASM("lib/libmus/src/player", MusFxBankSetPtrBank);

INCLUDE_ASM("lib/libmus/src/player", MusFxBankGetPtrBank);

INCLUDE_ASM("lib/libmus/src/player", MusSetScheduler);

INCLUDE_ASM("lib/libmus/src/player", MusHandleWaveCount);

INCLUDE_ASM("lib/libmus/src/player", MusHandleWaveAddress);

INCLUDE_ASM("lib/libmus/src/player", MusSetMarkerCallback);

INCLUDE_ASM("lib/libmus/src/player", __MusIntFifoOpen);

INCLUDE_ASM("lib/libmus/src/player", __MusIntFifoProcess);

INCLUDE_ASM("lib/libmus/src/player", __MusIntFifoProcessCommand);

INCLUDE_ASM("lib/libmus/src/player", __MusIntFifoAddCommand);

INCLUDE_ASM("lib/libmus/src/player", __MusIntMain);

INCLUDE_ASM("lib/libmus/src/player", __MusIntGetNewNote);

INCLUDE_ASM("lib/libmus/src/player", __MusIntFlushPending);

INCLUDE_ASM("lib/libmus/src/player", __MusIntSetVolumeAndPan);

INCLUDE_ASM("lib/libmus/src/player", __MusIntSetPitch);

INCLUDE_ASM("lib/libmus/src/player", __MusIntInitEnvelope);

INCLUDE_ASM("lib/libmus/src/player", __MusIntProcessEnvelope);

INCLUDE_ASM("lib/libmus/src/player", __MusIntInitSweep);

INCLUDE_ASM("lib/libmus/src/player", __MusIntProcessSweep);

INCLUDE_ASM("lib/libmus/src/player", __MusIntProcessWobble);

INCLUDE_ASM("lib/libmus/src/player", __MusIntProcessVibrato);

INCLUDE_ASM("lib/libmus/src/player", __MusIntProcessContinuousVolume);

INCLUDE_ASM("lib/libmus/src/player", __MusIntProcessContinuousPitchBend);

INCLUDE_ASM("lib/libmus/src/player", __MusIntPowerOf2);

INCLUDE_ASM("lib/libmus/src/player", __MusIntRemapPtrBank);

INCLUDE_ASM("lib/libmus/src/player", __MusIntRandom);

INCLUDE_ASM("lib/libmus/src/player", __MusIntInitialiseChannel);

INCLUDE_ASM("lib/libmus/src/player", __MusIntFindChannel);

INCLUDE_ASM("lib/libmus/src/player", __MusIntRemapPtrs);

INCLUDE_ASM("lib/libmus/src/player", __MusIntStartEffect);

INCLUDE_ASM("lib/libmus/src/player", __MusIntFindChannelAndStart);

INCLUDE_ASM("lib/libmus/src/player", __MusIntStartSong);

INCLUDE_ASM("lib/libmus/src/player", __MusIntHandleSetFlag);
