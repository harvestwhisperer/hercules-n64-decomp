# Semantic-review cuts (research/tu/review/batch_*.md), applied per block: tools/tu_split.py <block> <spec>
# block src/game/tu_13540
src/game/tu_13540 func_80012940 candidate pad; Draw* routines
src/game/tu_17620 func_80016A20 candidate semantic review (medium): render-state API with its own .data run
src/game/matrix func_80017120 candidate MATRIX.c __FILE__ (func_80017128 func_8001727C func_8001751C func_80017A50); .rodata starts 16-aligned at D_80000F60
# block src/game/tu_18AA0
src/game/tu_18AA0 func_80017EA0 candidate pad; object pool (find_hole)
src/game/tu_19450 func_80018850 candidate .rodata pad before 0x80001040 and .data pad before 0x800A88B0; boot/idle/main threads and main loop
# block src/game/tu_1B7A0
src/game/tu_1B7A0 func_8001ABA0 candidate pad; RESOURCE.c __FILE__ user (func_8001AF54)
src/game/tu_1C7E0 func_8001BBE0 candidate .data pad before 0x800ADED0; math helpers, no calls to or from the resource code
# block src/game/tu_1DB90
src/game/tu_1DB90 func_8001CF90 candidate pad; .RSC archive loader
src/game/tu_1DEA0 func_8001D2A0 candidate .data pad after D_800ADFF0 and .bss gap; controllers/rumble/Controller Pak
# block src/game/tu_26510
src/game/tu_26510 func_80025910 candidate pad
src/game/tu_26930 func_80025D30 candidate .rodata pad 0x80001834-0x8000183F; float vec3/3x3 matrix math
# block src/game/tu_27750
src/game/tu_27750 func_80026B50 candidate pad; screen fade
src/game/tu_27EE0 func_800272E0 candidate semantic review (medium): zlib yield hook called only from zlib
# block src/game/tu_2E080
src/game/tu_2E080 func_8002D480 candidate pad; world collision
src/game/tu_304C0 func_8002F8C0 candidate .rodata zero word at 0x80001BDC (cut is here or at func_8002F9F0); distance helpers and object interaction
src/game/tu_36210 func_80035610 candidate .data pad after D_800B5480; level table/setup/scripts/front end/demo/story
# block src/game/tu_4A0E0
src/game/tu_4A0E0 func_800494E0 candidate pad; boss actor (DLCYKE_* dialog)
src/game/tu_4C350 func_8004B750 candidate .rodata D_80003280 and .data D_800B5B20 16-aligned; Ares boss actor
# block src/game/tu_56610
src/game/tu_56610 func_80055A10 candidate pad; AI actor
src/game/tu_593F0 func_800587F0 candidate .bss pad before 0x801465A0; NPCs (Chiron dialog)
src/game/tu_5CF90 func_8005C390 candidate .rodata D_80004170 and .data D_800B5C60 16-aligned; geometry/collision buffers
