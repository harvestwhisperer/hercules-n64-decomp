#ifndef LIB_LIBMUS_SRC_PLAYER_H
#define LIB_LIBMUS_SRC_PLAYER_H

#include "ultra64.h"
#include "types/libmus.h"

/* libmus 3.14 public API (signatures from the library's documented interface). */
int MusInitialize(musConfig *config);
void MusSetMasterVolume(unsigned long flags, int volume);
musHandle MusStartSong(void *addr);
musHandle MusStartSongFromMarker(void *addr, int marker);
musHandle MusStartEffect(int number);
musHandle MusStartEffect2(int number, int volume, int pan, int restartflag, int priority);
void MusStop(unsigned long flags, int speed);
int MusAsk(unsigned long flags);
int MusHandleStop(musHandle handle, int speed);
int MusHandleAsk(musHandle handle);
int MusHandleSetVolume(musHandle handle, int volume);
int MusHandleSetPan(musHandle handle, int pan);
int MusHandleSetFreqOffset(musHandle handle, float offset);
int MusHandleSetTempo(musHandle handle, int tempo);
int MusHandleSetReverb(musHandle handle, int reverb);
void MusPtrBankInitialize(void *pbank, void *wbank);
void *MusPtrBankSetSingle(void *ipbank);
void MusPtrBankSetCurrent(void *ipbank);
void *MusPtrBankGetCurrent(void);
void *MusHandleGetPtrBank(musHandle handle);
int MusHandlePause(musHandle handle);
int MusHandleUnPause(musHandle handle);
int MusSetFxType(int fxtype);
int MusSetSongFxChange(musBool onoff);
void MusFxBankInitialize(void *fxbank);
int MusFxBankNumberOfEffects(void *ifxbank);
void MusFxBankSetCurrent(void *ifxbank);
void MusFxBankSetSingle(void *ifxbank);
void *MusFxBankGetCurrent(void);
void MusFxBankSetPtrBank(void *ifxbank, void *ipbank);
void *MusFxBankGetPtrBank(void *ifxbank);
void MusSetScheduler(musSched *sched_list);
int MusHandleWaveCount(musHandle handle);
unsigned short *MusHandleWaveAddress(musHandle handle);
void MusSetMarkerCallback(void *callback);

#endif
