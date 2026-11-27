#include "common.h"

INCLUDE_ASM("lib/libmus/src/player_fx", CustomInit);

INCLUDE_ASM("lib/libmus/src/player_fx", CustomSynNew);

INCLUDE_ASM("lib/libmus/src/player_fx", CustomAllocFX);

INCLUDE_ASM("lib/libmus/src/player_fx", CustomFxNew);

INCLUDE_ASM("lib/libmus/src/player_fx", CustomFxSet);

INCLUDE_ASM("lib/libmus/src/player_fx", SetForCustom);

INCLUDE_ASM("lib/libmus/src/player_fx", GetFxMostSections);

INCLUDE_ASM("lib/libmus/src/player_fx", GetFxLongest);

INCLUDE_ASM("lib/libmus/src/player_fx", ChangeCustomEffect);
