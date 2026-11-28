# game .text TUs: <tu> <first function> <status> <evidence>
# start evidence: pad = zero padding before it in some version; rodata = .rodata object padding
# (research/tu/game_text.tsv, tools/tu_scan.py). All may still hold pad-less splits.
lib/libsn/src/host_io func_80008090 candidate start; compiled code
lib/libsn/src/tu_09BD0 func_80008FD0 candidate hand-written run (libsn exception/host-I/O, cache loops); may be several .s objects
src/game/world/game func_80009850 candidate pad
src/game/core/memory func_80011070 candidate pad MEMORY.c __FILE__ string (func_800110C4)
src/game/gfx/dlconv func_80011280 candidate pad
src/game/gfx/objdraw func_80012940 candidate pad holds MATRIX.c __FILE__ users (func_80017128...)
src/game/world/object func_80017EA0 candidate pad
src/game/core/resource func_8001ABA0 candidate pad holds RESOURCE.c __FILE__ user (func_8001AF54)
src/game/core/heap func_8001C980 candidate pad
src/game/core/rsc func_8001CF90 candidate pad
src/game/core/string func_8001E7B0 candidate pad
src/game/gfx/draw2d func_8001F0A0 candidate pad
src/game/gfx/texstate func_80023040 candidate pad
src/game/core/sprintf func_80023480 candidate pad
src/game/core/audio func_80023670 candidate pad
src/game/gfx/spritetex func_80024EE0 candidate pad
src/game/core/rumble func_80025530 candidate pad
src/game/world/motion func_80025910 candidate pad
src/game/gfx/lights func_80026550 candidate pad
src/game/world/setup func_800266F0 candidate pad
src/game/gfx/fade func_80026B50 candidate pad
src/game/ui/save func_80027310 candidate pad pal appends func_pal_8002A08C/8002A0F8 at its end
src/game/gfx/camera func_80029FE0 candidate pad
src/game/world/collision func_8002D480 candidate pad
src/game/gfx/model func_8003D660 candidate pad
src/game/gfx/ska func_800420F0 candidate pad
src/game/actors/mnem func_80045B00 candidate pad
src/game/actors/braxis func_80046A30 candidate pad
src/game/actors/minotaur func_80047230 candidate rodata
src/game/actors/cyclops func_800494E0 candidate pad
src/game/actors/thief func_800519B0 candidate pad
src/game/actors/quadruped func_80053B60 candidate pad
src/game/actors/satyr func_80055A10 candidate pad
src/game/math/mtxf func_8005DDE0 candidate pad
src/game/world/mojo func_8005E390 candidate pad
src/game/world/pushblock func_80062560 candidate pad
src/game/math/quat func_80062A90 candidate pad
src/game/ui/dialog func_80063270 candidate pad
src/game/world/trigger func_80065880 candidate pad
src/game/player/iolaus func_80066050 candidate pad
src/game/player/hercules func_8006AE50 candidate pad
src/game/player/serena func_800723D0 candidate pad
src/game/ui/pause func_80076550 candidate pad
src/game/core/sched func_80079310 candidate pad
src/game/core/gfxtask func_800799D0 candidate pad
src/game/gfx/effects func_80079CB0 candidate pad
src/game/actors/witch func_80083E90 candidate rodata
src/game/actors/harpy func_80085010 candidate pad
