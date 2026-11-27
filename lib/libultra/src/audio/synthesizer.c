#include "common.h"

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", alSynNew);

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", alAudioFrame);

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", __allocParam);

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", __freeParam);

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", _collectPVoices);

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", _freePVoice);

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", _timeToSamplesNoRound);

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", _timeToSamples);

INCLUDE_ASM("lib/libultra/src/audio/synthesizer", __nextSampleTime);
