# Batch E: TU cut review

TUs: tu_42CF0, tu_46700, tu_47630, tu_47E30, tu_4A0E0, tu_525B0, tu_54760, tu_56610, tu_5E9E0, tu_5EF90.

Result: 3 cuts (tu_4A0E0 at Warrior_Draw; tu_56610 at Npc_PushOut and Geom_GatherSubset). All other
`ro ok` candidates are rejected.

## Tool issue (affects every batch)

`tools/tu_evidence.py` `ro_feasible` compares the 16-aligned boundary with the **start** of the
earlier part's last .rodata label, not its end. So a later part whose first label is not
16-aligned can still get "ro ok". Example: `Actor_SetParams` (tu_5EF90) is marked `ro ok`, but its
`jtbl_80004AB8` follows `jtbl_800049E0` (actor_spawn, 53 entries + one zero word of 8-byte
padding) directly, at `0x80004AB8`, which is not 16-aligned (us/p1999/p2000; pal `0x80004AE8`).
A safer test: the later part's lowest label is 16-aligned and is at or above the end of the
earlier part's highest label (label end = next dlabel).

Two alignment facts that help with judging cuts:
- Inside one object, jump tables are padded to 8 (`.align 3`; the zero word at `0x80004AB4`). So
  a 4-byte .rodata pad before an 8-aligned label is not evidence of a boundary. An 8-byte pad
  (as before tu_47E30 at `0x80002F88`) is.
- Static .bss pieces in the TU-ordered region also start 16-aligned per object, one piece per
  object here: `80146550` tu_46700, `80146560` tu_47E30, `80146570` Ares, `80146580` tu_56610 AI,
  `801465A0` tu_56610 NPC.

---

## src/game/gfx/ska

1. SKA skeletal animation: loads and checks a SKA ("SKA is version %d.%02d - expecting version",
   "SKA has %d nodes - parser has %d nodes", ska_load), sets up and frees the animation
   player's per-node arrays (ska_anim_init / ska_anim_free), blends (ska_anim_blend), evaluates
   keyframes (ska_decode_key), builds node matrices (Model_BuildNodeMatrices: sinf/cosf/mtxutil) and draws
   (Shadow_Draw, called from tu_18AA0, uses tu_56610 collision-subset code). Static .bss
   `80146180-8014619F`; .data `sSkaDefaultScaleRange/AC8/AF8`.

2. Spec:
   ```
   src/game/gfx/ska ska_error candidate SKA animation (SKA version/node strings)
   ```

3. Rejected:
   - ska_anim_init (`ro ok`): ska_error would end up alone in its own object. It is a
     variadic stub (stores a0-a3, calls fatal_error) whose only caller is ska_load. It
     belongs to the SKA file as a static error helper. Confidence high.
   - ska_anim_free (`ro ok`): 0x3C free function that undoes ska_anim_init (frees `unk20`). It
     cannot be split from its init. High.
   - ska_decode_key and Shadow_Draw (`ro ok`): **ruled out by .data**. `sSkaDefaultScaleRange`
     (ska_load, 8 bytes), `sIdentity3` (Model_BuildNodeMatrices, a 3x4 identity matrix) and
     `sShadowFrame` (Shadow_Draw) sit inside one 16-byte-aligned run. AC8 and AF8 are not
     16-aligned, so these three functions share an object. High.

4. Names (suggestions): TU `src/game/gfx/ska` (strings); ska_load `ska_parse` or `ska_load`
   (checks version and node count, then calls the ska_anim_set_time parser); ska_error
   `ska_error` (variadic stub that forwards to fatal_error); ska_anim_init `ska_anim_init`,
   ska_anim_free `ska_anim_free` (paired alloc/free of the 0xE4*nodes block). The last two are
   behaviour-based, medium.

## src/game/actors/mnem

1. A boss/enemy actor: init Mnem_Create (spawned by tu_5EF90 actor_spawn), state machine
   Mnem_Update, "defeated" helper Mnem_Defeated (string `DLHIND_MNEM_DEFEATED`), two entry
   points called from tu_0A450. Static .bss `sMnemHurtTimer`.

2. Spec:
   ```
   src/game/actors/mnem Mnem_Create candidate actor (DLHIND_MNEM_DEFEATED)
   ```

3. Rejected: Mnem_Update (`ro ok`). Mnem_Defeated, the static "defeated" helper before it,
   is called only by Mnem_Update. Mnem_Create also calls Mnem_Update. High.

4. Names: possibly `hind` (dialog key prefix DLHIND). Low, identity not confirmed.

## src/game/actors/braxis

1. Boss actor Braxis: init Braxis_Create (tu_5EF90), "defeated" helper Braxis_Defeated
   (`DLSTR04_BRAXIS_DEFEATED`), state machine Braxis_Update, entry Braxis_Hurt (tu_72FD0).

2. Spec:
   ```
   src/game/actors/braxis Braxis_Create candidate Braxis actor (DLSTR04_BRAXIS_DEFEATED)
   ```

3. Rejected: Braxis_Hurt (`ro ok`). Static helper Braxis_Defeated (before the cut) is called
   only from Braxis_Hurt/Braxis_Update (after it), and init Braxis_Create calls
   Braxis_Update. High.

4. Names: TU `braxis` (string), medium.

## src/game/actors/minotaur

1. Minotaur actor (`DLMINO_ASTRLAIR`, `DLMINO_GIGALAIR`, `DLMINO_LABRINTH` in Minotaur_Defeated):
   init Minotaur_Create, AI Minotaur_Update, update Minotaur_Collide (called from tu_2E080, tu_56610,
   tu_66C50, tu_6BA50 and tu_72FD0, the common actor-update caller set). .data
   `D_800B5B00-0F`, .bss `D_80146560`. The existing start is good: .rodata has an 8-byte zero pad
   at `0x80002F88` (more than 8-alignment needs) in all versions.

2. Spec:
   ```
   src/game/actors/minotaur Minotaur_Create candidate Minotaur actor (DLMINO_* strings)
   ```

3. Rejected:
   - Minotaur_Hurt and Minotaur_KnockedDown (`ro ok`): .data `D_800B5B00` (Minotaur_Defeated) and
     `D_800B5B04/06` (Minotaur_TurnToPlayer) are in one 16-byte block, so Minotaur_Defeated..Minotaur_TurnToPlayer
     share an object. Also Minotaur_PlayHitSounds is a static helper called only by these two
     functions. High.
   - Minotaur_TryBlock (`ro ok`): last function, called only by Minotaur_Collide, so it is a static
     helper. High.

4. Names: TU `minotaur` (strings), medium.

## src/game/actors/cyclops → 2 TUs

1. Two boss actors, each with the standard layout (init called from tu_5EF90 actor_spawn,
   then helpers, then an update called by the common actor-update caller set):
   - Cyclops_Create..Cyclops_Footsteps: **Cyclops?** (`DLCYKE_AWAKEN`, `DLCYKE_DEFEATED`), update
     Cyclops_Collide, .data `D_800B5B10`.
   - Warrior_Draw..Warrior_LoadAnimSet1: **Ares** (`DLSTR06_ARES_DEFEATED` in Warrior_Defeated), init
     Warrior_Create, update Warrior_Collide, .data `gAresWave`, static .bss
     `sAresCopy1/74`.

2. Spec:
   ```
   src/game/actors/cyclops Cyclops_Create candidate actor DLCYKE (Cyclops?)
   src/game/actors/ares Warrior_Draw candidate Ares actor (DLSTR06_ARES_DEFEATED)
   ```

3. Cut at Warrior_Draw: **high**.
   - Calls: no call in either direction between the two groups. Each group has its own init
     (both called from tu_5EF90) and its own update (both called from tu_2E080, tu_56610,
     tu_66C50, tu_6BA50, tu_72FD0), so they are two parallel copies of the actor layout.
   - Strings and dialog keys differ (DLCYKE_* vs DLSTR06_ARES_*).
   - .data: Cyclops `D_800B5B10` (16 bytes), then Ares `gAresWave`, which starts 16-aligned.
     .bss: only Ares has statics (`80146570`, its own 16-aligned piece).
   - .rodata: Cyclops ends with `D_80003278` (to `0x3280` with a zero word at `0x327C`). Ares
     starts at `D_80003280`, 16-aligned in all four versions (pal `0x800032B0`).

   Rejected:
   - Cyclops_Wander (`ro ok`): Cyclops_Defeated (before) and Cyclops_Update (after) call each
     other, and init Cyclops_Create calls Cyclops_Update. High.
   - Cyclops_Hurt (`ro ok`): static Cyclops_PlayHitSounds (before) is called only from Cyclops_Hurt,
     Cyclops_KnockedDown and Cyclops_Collide (all after). High.

4. Names: `ares` for tu_4C350 (string), medium. `cyclops` for tu_4A0E0 is a guess from "CYKE";
   low, keep `tu_4A0E0` unless the game script confirms it.

## src/game/actors/thief

1. Enemy actor that steals money ("5 Dinars stolen!" in Thief_Update): init Thief_Create,
   AI Thief_Update, update Thief_Contact (common caller set). Shares the common global
   `gAresWaveKills` with Ares.

2. Spec:
   ```
   src/game/actors/thief Thief_Create candidate thief actor ("5 Dinars stolen!")
   ```

3. Rejected: Thief_Wander and Thief_Approach (`ro ok`). Static Thief_Defeated (before both) is
   called only from Thief_KnockedDown, Thief_Update and Thief_Contact (all after), and init
   Thief_Create calls Thief_Update. High.

4. Names: possibly `thief`, from the string. Low-medium.

## src/game/actors/quadruped

1. Enemy actor, no strings: init Quadruped_Create, AI Quadruped_Update, update Quadruped_Contact
   (common caller set).

2. Spec:
   ```
   src/game/actors/quadruped Quadruped_Create candidate actor (no strings)
   ```

3. Rejected: Quadruped_Update (`ro ok`). Init Quadruped_Create calls Quadruped_Update. Static
   Quadruped_Defeated is called by Quadruped_Update/Quadruped_Contact, and Quadruped_Wander by
   Quadruped_TurnToPlayer/Quadruped_Update, so both sides are tied. High.

## src/game/actors/satyr → 3 TUs

1. Three unrelated blocks:
   - Satyr_InitRanges..Satyr_Footsteps: AI-state-machine actor ("Unknown AI state:%d\n" in
     Satyr_Update). Init Satyr_Create; update Satyr_Collide (common caller set). Distance
     classes come from Satyr_InitRanges/Satyr_DistanceClass (thresholds 1000/1700/5000/6000 in static
     .bss `D_80146580-90`). Arrow_Update is a type switch into every actor's update.
   - Npc_PushOut..Critter_Update: town NPCs. Init per NPC, all spawned by tu_5EF90:
     `DLSALMO_SHOPPING`, Chiron (.data `gChironDialogs` -> `DLCHER_DIALOG`, `DLCHER_ALPSIUS`),
     `DLAPHRO_FIRSTCONTACT`, `DLSCRIB_FIRST`/`DLSCRIB_SAVE`, `DLCAT_START`, `DLLG_START`,
     `DLMAYOR_START`, `DLHEPH_START`, `DLBAKER_START`, `DLZEUS_START`, `DLFARMR_START`.
     Shared talk helper Npc_Update; NPC update Dummy_Hit; proximity check by NPC type
     Npc_PushOut.
   - Geom_GatherSubset..Geom_InitTri: geometry/collision ("Subset buffer overflow",
     "intersections array overflow!", "RSP decode error"). Called from tu_2E080, tu_42CF0
     (SKA) and tu_1B7A0.

2. Spec:
   ```
   src/game/actors/satyr Satyr_InitRanges candidate AI state-machine actor ("Unknown AI state")
   src/game/actors/npc Npc_PushOut candidate town NPCs (DLSALMO/DLCHER/DLMAYOR/... strings)
   src/game/world/geometry Geom_GatherSubset candidate geometry/collision (subset/intersections/RSP decode)
   ```

3. Cut at **Geom_GatherSubset: high**.
   - Different subsystem: no AI or NPC calls, its own error strings.
   - No calls between it and the NPC block. Its callers are tu_2E080, tu_42CF0 and tu_1B7A0.
   - .data `gGeomSubsetCount` (Geom_GatherSubset/Geom_IntersectSegment) is 16-aligned after the NPC .data
     (`gNpcStepAPlayed/50`).
   - .rodata `D_80004170` is 16-aligned in all versions (pal `0x800041A0`).
   - Static .bss is far from the NPC block's (`8014E3B0..`, `8014FFB0..`).

   Cut at **Npc_PushOut: high** (between the AI block and the NPC block).
   - .bss: the AI block's statics `D_80146580..D_80146593` (Satyr_InitRanges/A50/E18/56464) are
     followed by 12 bytes of padding, and the NPC statics start at `gCatHome`
     (Cat_Update, Chiron_Create, Chiron_WalkPath). That is a new 16-aligned piece between two
     4-byte variables, the same per-object pattern as tu_46700/tu_47E30/Ares just before. So an
     object boundary lies between Satyr_Stranded and Chiron_Create. Only Npc_PushOut and
     Salmoneus_Create are `ro ok` there.
   - .rodata picks Npc_PushOut over Salmoneus_Create. The strings `DLCHER_ALPSIUS` (`0x3EF0`)
     and `DLCHER_DIALOG` (`0x3F00`) are pointed to only by .data `gChironDialogs`, which only
     Chiron_Create (Chiron init) uses. They come **before** Npc_PushOut's `jtbl_80003F10` and
     Salmoneus_Create's `DLSALMO_SHOPPING`. This is a file-scope initialized table, emitted where
     it is declared. It sits at the head of the object's .rodata (`0x3EF0`, 16-aligned), so
     the object starts with Npc_PushOut. A cut at Salmoneus_Create would put Chiron's strings
     in the previous object's .rodata.
   - Npc_PushOut switches on NPC type ids (0x27..0x3C). It shares the global
     `D_801507BC` only with NPC functions Mayor_Create and Npc_Update. It has no tie to the
     AI block.
   - Calls: the only call between the two blocks is Arrow_Update → Dummy_Hit, which is
     non-static (also called from tu_2E080, tu_66C50, tu_6BA50, tu_72FD0).

   Rejected:
   - Satyr_DistanceClass (`ro ok`): shares the static .bss thresholds `D_80146580-90` with
     Satyr_InitRanges (writer). Also static: only callers are Satyr_Walk..Satyr_ChargeBlocked. High.
   - Satyr_FacePlayer (`ro ok`): static Satyr_DistanceClass (before) is called from both sides. High.
   - Salmoneus_Create (`ro ok`): see above. The DLCHER .rodata/.data ties Npc_PushOut to
     Chiron_Create. Salmoneus_Create is an ordinary NPC init like the others, using the same
     per-NPC global pair pattern (`D_800BCAxx` / `D_80145Fxx`). High.
   - Cat_Update (`ro ok`): static helper Npc_Update is called from both sides
     (Aphrodite_Create/595FC/597B4 vs Mayor_Create/5B41C/...). Chiron_Update (before) calls
     Npc_Footsteps (after). Cat_Update's .bss (`801465A0-B8`, `801466A0`) brackets
     Chiron_Create's (`801465C0-658`). High.
   - Mayor_Create (`ro ok`): .data `gCatTarget/48` (Cat_Update) and `gNpcStepAPlayed/50`
     (Npc_Footsteps) share a 16-byte block, and Npc_Update ties both sides. High.

   Oddity: Cat_Update reads `D_800B6088` (owners.tsv "conflict"). It is in tu_63E70's .data
   at `D_800B6040`+0x48, almost certainly a field of that global struct, not NPC data. Suggest
   folding it into `D_800B6040` rather than treating it as a label of its own.

4. Names: tu_593F0 `npc` or `townfolk` (dialog-key strings). tu_5CF90 `collision` or `geometry`
   (overflow strings; no `__FILE__` found). Satyr_Update `ai_state_update` (string).
   Satyr_InitRanges `ai_range_init`, Satyr_DistanceClass `ai_range_class` (behaviour). Npc_Update is
   the shared NPC talk/start-dialog helper (behaviour; no name proposed). All low-medium.

## src/game/math/mtxf

1. Small f32 4x4 matrix helpers: mtxf_rotate_x builds a rotation about X (rows
   `[1 0 0 0][0 c s 0][0 -s c 0][0 0 0 1]`), mtxf_rotate_y a rotation about Y,
   mtxf_mul multiplies `res = a*b` (guMtxCatF semantics), mtxf_premul does `m = a*m`
   through it, and mtxf_get_translation copies the translation row into a vec3.

2. Spec:
   ```
   src/game/math/mtxf mtxf_rotate_x candidate f32 matrix helpers
   ```

3. Rejected: mtxf_premul (`ro ok`). It is the same small matrix-utility family (ordinary
   gcc code, each function has its own 1.0f constant). Nothing separates the rotation builders
   from the multiply. Medium.

4. Names: mtxf_rotate_x `mtxf_rotate_x`, mtxf_rotate_y `mtxf_rotate_y`, mtxf_mul
   `mtxf_mul` (only caller mtxf_premul, likely static), mtxf_premul `mtxf_premul`,
   mtxf_get_translation `mtxf_get_translation`. Medium (clear behaviour).

## src/game/world/mojo

1. MOJO level/object loader. Mojo_LoadLevel (called from tu_0A450) walks level objects ("Too
   many warpin points.  Max %d.", "Too many GENOBJ cameras:%d", "Too many shadows. Max %d").
   Mojo_SetProperty decodes MOJO entries ("Undefined type in mojo!"). Three switches on actor type
   (< 0x35): actor_type_load loads per-type assets once (flag array `gActorTypeLoaded`), actor_spawn
   spawns by type (calls every actor/NPC init in tu_46700..tu_56610, tu_84A90, tu_85C10), and
   Actor_SetParams sets per-type fields.

2. Spec:
   ```
   src/game/world/mojo Mojo_SetDrawClass candidate MOJO level loader + actor type tables
   ```

3. Rejected:
   - Actor_SetParams (`ro ok`, **false positive**): its `jtbl_80004AB8` is not 16-aligned in
     any version and directly follows actor_spawn's jump table plus an 8-alignment pad. It
     cannot start an object. Certain.
   - actor_spawn (`ro ok`): .rodata-feasible (`jtbl_800049E0` at `0x49E0`), but the only
     evidence is purpose. actor_type_load (`no`, cannot start a TU) is the same kind of
     type-switch as actor_spawn/Actor_SetParams, and Actor_SetParams must stay with
     actor_spawn. A cut would split that type-switch group. No .data/.bss supports it.
     Low; recommend no cut.

4. Names: TU `mojo` or `level_load` ("mojo" string, MOJO resources). actor_spawn
   `actor_spawn` (type switch calling every actor init), actor_type_load `actor_type_load`
   (load-once per type). Medium-low.
