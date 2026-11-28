# Semantic-review cuts (research/tu/review/batch_*.md), applied per block: tools/tu_split.py <block> <spec>
# block src/game/gfx/objdraw
src/game/gfx/objdraw func_80012940 candidate pad; Draw* routines
src/game/gfx/renderstate func_80016A20 candidate semantic review (medium): render-state API with its own .data run
src/game/math/matrix func_80017120 candidate MATRIX.c __FILE__ (func_80017128 func_8001727C func_8001751C func_80017A50); .rodata starts 16-aligned at D_80000F60
# block src/game/world/object
src/game/world/object func_80017EA0 candidate pad; object pool (find_hole)
src/game/core/main func_80018850 candidate .rodata pad before 0x80001040 and .data pad before 0x800A88B0; boot/idle/main threads and main loop
# block src/game/core/resource
src/game/core/resource func_8001ABA0 candidate pad; RESOURCE.c __FILE__ user (func_8001AF54)
src/game/math/mathutil func_8001BBE0 candidate .data pad before 0x800ADED0; math helpers, no calls to or from the resource code
# block src/game/core/rsc
src/game/core/rsc func_8001CF90 candidate pad; .RSC archive loader
src/game/core/cont func_8001D2A0 candidate .data pad after D_800ADFF0 and .bss gap; controllers/rumble/Controller Pak
# block src/game/world/motion
src/game/world/motion func_80025910 candidate pad
src/game/math/vecmath func_80025D30 candidate .rodata pad 0x80001834-0x8000183F; float vec3/3x3 matrix math
# block src/game/gfx/fade
src/game/gfx/fade func_80026B50 candidate pad; screen fade
src/game/core/zlib_hook func_800272E0 candidate semantic review (medium): zlib yield hook called only from zlib
# block src/game/world/collision
src/game/world/collision func_8002D480 candidate pad; world collision
src/game/world/actor func_8002F8C0 candidate .rodata zero word at 0x80001BDC (cut is here or at func_8002F9F0); distance helpers and object interaction
src/game/world/level func_80035610 candidate .data pad after D_800B5480; level table/setup/scripts/front end/demo/story
# block src/game/actors/cyclops
src/game/actors/cyclops func_800494E0 candidate pad; boss actor (DLCYKE_* dialog)
src/game/actors/ares func_8004B750 candidate .rodata D_80003280 and .data D_800B5B20 16-aligned; Ares boss actor
# block src/game/actors/satyr
src/game/actors/satyr func_80055A10 candidate pad; AI actor
src/game/actors/npc func_800587F0 candidate .bss pad before 0x801465A0; NPCs (Chiron dialog)
src/game/world/geometry func_8005C390 candidate .rodata D_80004170 and .data D_800B5C60 16-aligned; geometry/collision buffers
