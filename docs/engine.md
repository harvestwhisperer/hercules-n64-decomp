# Engine overview

How the Hercules engine works: how the program runs, which data formats it uses, and how the
code is organised. This page explains the design. The other docs hold the details:
- `docs/resources.md`: byte-level resource formats.
- `docs/rom_layout.md`: the ROM layout.
- `docs/assets.md`: extracted assets.
- `research/decomp/<tu>.md`: per-function evidence.

Most game-side names are atlas `tentative`, inferred from behaviour (`atlas/README.md`). Names
backed by evidence are:
- the `__FILE__` strings `MEMORY.c`, `RESOURCE.c` and `MATRIX.c`;
- the error strings (`find_hole`, `ska_load`, `MOJO`…);
- everything in libultra, libmus and zlib.

Statements below are from the code unless marked *(inferred)*. Function names are the current
atlas names. Look them up with `tools/atlas/atlas.py show`.

## At a glance

- **A single resident program.** IPL3 copies the 1 MB main segment to `0x80000400` at boot.
  There are no overlays and no later code DMA. The game uses 4 MB of RAM; it does not use the
  Expansion Pak.
- **One object pool runs everything.** The player, enemies, NPCs, scenery, the camera, the HUD,
  the pause screen, effects and sound emitters are all `Object`s. Each frame runs every object's
  `update` in slot order, then every object's `draw` in 16 priority passes.
- **Data comes from one zlib-compressed archive.** Models, animations, levels (`MOJO`), texture
  banks, dialog scripts, images and strings are entries in the `.RSC` archive, addressed by
  entry index. Audio banks and songs sit outside it, as plain libmus data.
- **Levels are data, scripts are C.** A MOJO file places scenery, objects and actors. Per-area C
  functions add triggers and behaviour. Dialog files carry story logic: variable and item
  changes, conditions, camera cuts.
- **The CPU does much of the rendering work.** Models are converted to F3DEX2 display lists at
  load time. Object positions and rotations are put into camera space on the CPU before being
  loaded as `G_MTX_MODELVIEW`. Only one graphics microcode is used: F3DEX2 fifo.
- **Variable frame rate.** Logic scales by measured time (`gDeltaTime`, `gDeltaTicks`).
  Animation runs at a 33.3 fps base rate.
- **Toolchain.** SN Systems GCC 2.7.2 (`-O2 -G0`) and the SN linker, with libultra 2.0I,
  libmus 3.14 (patched), zlib 1.0.8 (patched) and SN's libsn host-debug library
  (`docs/compiler.md`).

## Code structure

### Libraries

| Library | Where | What the game uses it for |
|---|---|---|
| libultra 2.0I | linked from the ultralib archive (`ultralib/`) | OS, threads, PI/SI/VI, controllers, Controller Pak, Rumble Pak, `gu` math, the RSP microcodes |
| libmus 3.14 (minus three dated changes) | `lib/libmus/src` (patched, installed by `tools/setup/setup_libmus.py`) | the music and sound-effect player; its own synthesis thread and audio RSP task |
| zlib 1.0.8 (plus ten yield-hook calls) | `lib/zlib/src` (vendored, patched) | `uncompress` for every archive entry |
| libgcc | `lib/gcc/src` | 64-bit division (`__udivdi3`…) |
| libsn | `lib/libsn/src` | SN host I/O and exception stub for the PC-linked dev kit (unused on retail hardware) |

Six RSP microcodes are linked: rspboot, F3DEX 1.23, F3DEX2 / F3DLX2 / F3DLP variants, and
aspMain. Only F3DEX2 fifo (graphics) and aspMain (audio, through libmus) are referenced.

### Game code

The `src/game/<group>/` folders are this project's grouping. The ROM's `__FILE__` strings show a
flat source tree (`D:/Dev/Hercules/MEMORY.c`). The link order, which is also the ROM order,
starts with `game` and `memory`. It interleaves subsystems, so the folders do not follow it.

| Group | TUs | Role |
|---|---|---|
| `core` | `main`, `sched`, `gfxtask`, `heap`, `memory`, `resource`, `rsc`, `zlib_hook`, `audio`, `cont`, `rumble`, `string`, `sprintf` | boot, threads, frame loop, scheduler, heap, resources, input, audio commands, Controller Pak, private libc |
| `math` | `matrix`, `mathutil`, `vecmath`, `mtxf`, `quat` | rotation matrices into `Mtx`, fixed-point 3×3, float vectors and 3×3 matrices, 4×4 float, quaternions |
| `gfx` | `objdraw`, `model`, `ska`, `renderstate`, `texstate`, `draw2d`, `spritetex`, `effects`, `lights`, `fade`, `camera`, `dlconv` | draw callbacks, model conversion and drawing, skeletal animation, RDP state, 2D and text, particles and effects, lights, fades, camera modes |
| `world` | `object`, `actor`, `game`, `level`, `setup`, `mojo`, `trigger`, `collision`, `geometry`, `motion`, `pushblock` | object pool, actor toolkit, area lifecycle and HUD, per-area setup and front end, level loader, triggers, collision, motion |
| `player` | `hercules`, `iolaus`, `serena` | the three playable characters |
| `actors` | `ares`, `braxis`, `cyclops`, `harpy`, `minotaur`, `mnem`, `npc`, `satyr`, `thief`, `witch`, `wolf` | enemies, bosses, NPCs |
| `ui` | `dialog`, `pause`, `save` | dialog interpreter, pause screens, boot-time Controller Pak screens and saving |

Each TU's prototypes and exported globals are in its `<tu>.h`. All struct, union and enum
bodies are in `include/types/`. Game constants (areas, object kinds, model and animation slots,
resource IDs, songs) are in `include/ids/`.

## Runtime

### Boot

1. **`boot/entry.s`**: sets `$sp`, zeroes `.bss`, jumps to `boot`.
2. **`boot`**: calls `osInitialize`, then starts the idle thread.
3. **`idle`**: starts the PI manager, the main thread (`mainproc`, priority 14) and a pre-NMI
   thread (`prenmi_proc`, which stops the rumble motors and audio on reset). It then idles at
   priority 0.
4. **`mainproc`** runs:
   1. `SetAllocTag(16)`;
   2. framebuffer pointers;
   3. `scCreate` (VI mode from the TV type; a us console of any other region shows a black
      screen forever, and PAL always uses `OS_VI_PAL_LPN1`);
   4. `Audio_Init`, `Gfx_InitClient`, `Cont_Init`, `Rumble_Init`;
   5. the `"CODE TOO BIG"` check of `.bss` against the Z buffer;
   6. `Rsc_LoadIndex`;
   7. `Game_Init` (heap and resource tables, then the base objects);
   8. `Game_InitGlobals`;
   9. the first `Gfx_BeginFrame`.

   It then calls `Game_Update` forever. A `Game_Reset`/`Game_Reinit` path exists, but nothing
   sets its flag (`sRestartRequested`).

### Threads

| Thread | Priority | Job |
|---|---|---|
| idle | 0 (PAL 10) | starts the others |
| main (`mainproc`) | 14 | game logic and display-list building |
| audio command | 15 | `Audio_ThreadMain`: the only caller of libmus |
| rumble pulse, motor | 15 | 25 ms timer pulses, `osMotorStart`/`Stop` |
| scheduler graphics / audio / event | 100 / 110 / 120 | `sched.c` |
| libmus synthesis | 119 | inside libmus |
| pre-NMI | 125 (PAL 127) | reset handling |

The scheduler (`sched.c`) is the game's own. Its thread structure follows NuSystem's
`nusched.c`; its client API and message values are SGI's *(identification inferred)*.

| Scheduler thread | What it does |
|---|---|
| event | counts retraces and broadcasts them to clients |
| audio | yields a running graphics task, runs the audio task, then resumes the graphics task |
| graphics | waits until the target framebuffer is neither the current nor the next VI buffer, runs the task, swaps |

So audio pre-empts graphics.

### The frame

`Game_Update` (`src/game/core/main.c`) is one frame:

```
dialog-posted commands  (camera cut/restore, Controller Pak command, demo, music/SFX fades,
                         story command, player switch, area warp: Area_ChangeStep)
ScreenShake_End
Cont_Read(0)            controller 1: gContHeld / gContPressed / stick
Obj_RunUpdates          every live object's update(), slot order
Obj_DrawAll             every object's draw(), priority 0..15; then drop shadows
Frame_Advance           Gfx_EndFrame (fade overlay, full sync, wait for the previous swap,
                        send the task) → Gfx_BeginFrame (next display list) → projection,
                        fog → frame timing
```

- **Buffering.** The display list for the next frame is opened at the end of the current one,
  so `update` callbacks may also emit graphics commands. The camera's update does: it sets the
  view.
- **Double-buffered state:**
  - display lists (`gDisplayListBuffers`, 0x18000 bytes each);
  - framebuffers (RGBA16 320×240);
  - lights, view matrices and the dynamic vertex stack.

  At most one frame is in flight: the CPU builds frame N+1 while the RCP draws frame N.
- **Timing.** `Frame_Advance` measures the frame with `osGetTime`. It sets:
  - `gDeltaTime`: seconds, clamped to 0.01–0.2;
  - `gDeltaTicks`: 10 ms units, at most 10;
  - `gDeltaFrames`: 16 ms units;
  - `gFrameCount`.

  Motion integrates per 100 ticks. Animations advance `speed/256 × gDeltaTime / 0.03` frames.

### Memory

| Range | Use |
|---|---|
| `0x80000400`–`main_BSS_END` (us `0x80184FB0`) | code, data, `.bss` |
| `main_BSS_END`–`0x803FFFF0` | heap |
| `0x801B5000`–`0x80296000` (reserved inside the heap) | six 320×240×16-bit slots: Z buffer `0x801DA800`, framebuffers `0x80200000` and `0x80225800`; three slots unused |

- **Heap** (`heap.c`): first-fit over a block list.
  - Each block has an 8-byte header: `size | free` and an allocation tag.
  - The list ends with `-2`.
  - Allocation splits blocks; `free` coalesces adjacent free blocks.
  - Running out is fatal (`"OUT OF MEMORY !!!"`).
- **Tags replace arenas.** `SetAllocTag(t)` stamps new heap blocks and resources with `t`, and
  `Resource_FreeTag(t)` frees everything with that tag at once. Tags seen in the code
  *(meanings inferred from call sites)*:

  | Tag | Use |
  |---|---|
  | 16 | boot |
  | 0 | game-wide shared resources |
  | 1 | per area |
  | `area + 17` | the level |
  | 3 | pause screens |
  | 5 / 7 / 9 | Hercules / Iolaus / Serena |
  | 11, 12 | dialog |
  | 13 | effects |
  | 14 | front end |

  `Area_Leave` frees the per-area tags.
- **Per-frame scratch** (`memory.c`):
  - the dynamic vertex stack `gDynVtx` (512 `Vtx` per frame);
  - the rotation-matrix pool `gRotMats` (320 per frame; overflow is fatal).
- **No overflow check on display lists.** A display-list limit (`sDisplayListLimit`) is
  computed but never checked.

## Resources

- **Archive** (`docs/rom_layout.md`): one little-endian index of `{offset, size}` pairs in ROM,
  then one zlib stream per entry. `Rsc_LoadIndex` reads the index once at boot.
- **IDs.** A resource ID is the entry index. Resources refer to each other by big-endian `u16`
  ID. Code names IDs with `RES(us, pal)` macros from `include/ids/rsc.h` (generated by
  `tools/rsc.py ids`), because PAL renumbered the archive.
- **Loading.**
  - `Resource_Load(id)` loads the entry only if it is not already loaded.
  - It DMAs the compressed bytes, inflates them into a `malloc`ed buffer and records
    `{data, size, tag}` in `gResources[2230]`.
  - `rsc_get_data(id)` returns the data (fatal if not loaded).
  - There is no reference counting: resources are freed by ID, by tag or all at once.
- **Typed slots** sit on top of the table:
  - **Model slots** (615, `gModelSlot*`): `ModelSlot_Load*` converts a model to a display list
    in place, records its bounds, and for level geometry also builds collision triangles.
    Loading a model that is already in a slot shares it.
  - **Animation slots** (`gSkaSlots`).
  - **The level texture bank** (`TexBank_Set`/`TexBank_Get`).
  - Slot numbers are constants in `include/ids/slots.h` (`MSLOT_*`, `ANIM_*`).

## Objects

`Object` (`include/types/object.h`, 0x198 bytes) is the engine's only entity type.

| Part | Fields |
|---|---|
| header | `type`, rotation (16-bit angles), `vid` (model slot; for the player, the character), `renderState`, `alpha`, `priority` (draw pass), timers |
| `vars` | a 0x74-byte union of about 100 per-type views (`include/types/vars_*.h`); the first eleven words double as the level file's parameters p0–p10 |
| gameplay block | animation, health, hit window, `collision` (1 solid, −1 floor only, 0 none), visibility, alert, cooldown |
| physics block | `worldPos`, `vel`, `accel`, radius, height, floor height and normal, `viewPos` (camera space), `scale` (256 = 1.0), `prevPos` |
| callbacks | `draw`, `update`, `destroy` |
| render | `skaAnim`, `dl`, `mtx`, `nodeMtx`, attached sound emitter |

- **Pool** (`object.c`): 300 slots, where `type == 0` means free.
  - There are no linked lists. Every pass is a linear scan up to a high-water mark.
  - `find_hole` takes the first free slot; running out is fatal.
  - Searches go by type: `Obj_FindType`, `Obj_FindTypeRange`.
  - Well-known objects are kept in globals: `gPlayer`, `gCamera`, `gBoss`, the shadow queue,
    warp-in points, and the story-script slots.
- **Creation is code.**
  - `Obj_Create` fills defaults: no-op `draw`/`update`, `Obj_Free` as `destroy`, priority 2,
    scale 1.
  - `ModelActor_Create` adds a skinned model and skeletal animation state.
  - Each `X_Create` then sets `type` and the callbacks.
  - There is no spawn table: the level file and code create everything.
- **Behaviour comes from callbacks, not from `type`.** `type` is used only to find objects and
  to dispatch contacts. An object's state machine is usually which function sits in `update`
  (`Thief_Update` → `Thief_Hurt` → `Thief_Defeated`). Sub-states live in `vars`.
- **Pause.** While paused only type-8 objects update: the pause screen and the pickup display.
- **Destruction.** `destroy` is the single exit. Bulk helpers (`Obj_DestroyType`,
  `Obj_DestroyAll`) call it. `ModelActor_Destroy` frees the node matrices and animation state.
- **Kinds.** `include/ids/objects.h` holds three ID spaces:
  - `OBJ_TYPE_*`: `Object.type`;
  - `MOJO_KIND_*`: the level file's object kind;
  - `ACTOR_*`: actor types for `actor_type_load`/`actor_spawn`.

## Game flow

1. **Boot screens.** `Game_CreateBaseObjects` creates the save-menu object, the camera and one
   object of unknown purpose (type 6). The save menu runs a table of 15 states:
   - no controller;
   - Controller Pak check, damaged, repair, full and the note manager;
   - the Rumble Pak prompt;
   - the legal and developer screens.

   PAL adds a region-lockout state.
2. **`Game_Start`** creates the pause object, the HUD and the dialog object, loads the shared
   resources (tag 0) and enters `AREA_TITLELEV`.
3. **Front end.** The title area's setup runs `FrontEnd_Init`, which drives:
   - the main menu with three save slots, volume bars and erase;
   - in PAL, the language menu;
   - the attract demos (`gDemoPlaying`).

   A new game resets items and progress. Loading a slot runs Controller Pak command 100
   (`Checkpoint_Restore`).
4. **Areas.** `Area_Enter(area, atStart)`:
   1. stops rumble and audio;
   2. keeps the player's health per character;
   3. `Area_Leave`: destroys every object except types 4–12 (camera, pause, HUD, dialog) and
      frees the per-area tags;
   4. resets per-area state (triggers, sectors, shadows, cameras, `areaVars`);
   5. creates the player;
   6. `Level_SetupEnvironment` (sky, fog, lights, clear colour, draw range);
   7. `Mojo_LoadLevel`;
   8. `Level_InitScripts`;
   9. the camera preset, the area song and ambience.

   There are 64 areas (`gLevelTable`, `include/ids/areas.h`).
5. **Transitions.**
   - Area exits (`AreaExit_Update`) switch at once.
   - Warps (`Warp_Update`) fade first.
   - Dialogs and the level select post `gDialogVars.warpArea`, which `Area_ChangeStep` runs
     over several frames: fade out, `Area_Enter`, fade in.
6. **Pause and game over.**
   - START opens the pause object's screens.
   - Death installs `GameOver_Update`. It shows the game-over picture, then after 120 frames
     resets items and progress and returns to the title.
7. **Fatal errors.** `fatal_error` draws the message for three frames, then hangs.

### Scripting and story state

There is no bytecode VM. Story logic lives in three places.

- **C per area.** `Level_InitScripts` dispatches to `<Area>_InitScripts`, which add triggers
  and give `update` functions to MOJO objects of kind `MOJO_KIND_SCRIPT_OBJECT`.
- **Triggers** (`trigger.c`, 25 entries). Each holds an object, a kind, a range, a dialog name,
  a callback and a repeat flag. `Trigger_Update`, called from the player update, tests each
  unfired trigger:

  | Kind | Fires when |
  |---|---|
  | 1 | a script set the trigger's flag |
  | 2 | A is pressed |
  | 3 | the player is in range and the object is in view |
  | 4 | the player is within an XZ distance of a point |
  | 5 | the player is within a 3D distance of a point |
  | 6 | A is pressed, in range, object in view (the usual "talk") |
  | 7 | A is pressed, player and object facing each other |

  A trigger that fires starts its dialog and calls its callback.
- **Dialog files.** Besides pages and choices, each dialog carries operations
  (`value = value × mul + add`) on `gDialogVars` words and `gItems` counts. It also carries
  conditions that jump to other dialogs, animations and camera cuts. `Dialog_Update` interprets
  them.
- **Story state.** `gDialogVars` (`DialogVars`, 0x170 bytes) holds:
  - lesson and gate progress, chests, maze switches, boss steps;
  - command words (`warpArea`, `cameraCut`, `storyCommand`, `mempakCommand`, `playerType`) that
    `Game_Update` consumes.

  So a dialog warps the player, saves the game or switches the character by writing a word.

## Levels (MOJO)

A level is a `mojo` resource: `"MOJO"`, then `{u16 type; u16 length}` chunks
(`docs/resources.md`; the chunk table is in `research/decomp/mojo.md`). `Mojo_LoadLevel` builds
instances from a template `Object`.

1. A section chunk starts one of four sections, in this order: player start, scenery, objects,
   actors.
2. Chunks then set the template:
   - `0x04`: the draw class;
   - `0x11`/`0x21`: a model name and resource ID;
   - `0x31`: an actor type, whose models and animations `actor_type_load` loads once;
   - `0x03`: `key, value` properties (key 4 is the object kind, keys 11–21 are p0–p10).
3. Each position chunk creates one instance from the template. A following `0x02` rotates it.
   Actors also get per-type defaults from `Actor_SetParams`, which level values override.

The characters of a model's name select special handling:
- `#`, `@`, `(`, `'`: 2D sector polygons and point lists;
- `-`: no collision;
- `)`: cut-out;
- `$`, `%`, `~`: deadly or water floors and other slot variants.

`0x13` selects the level's texture bank.

- **Scenery** is ordinary objects (type 72) whose model slot carries collision triangles.
- **Sectors** (`Sector`) are closed XZ polygons with a kind (normal, camera, not for the player,
  weather) and a camera preset. They bound actor wandering and choose camera presets.

## Actors and AI

`actor.c` is a toolkit that every actor TU calls, not a base class.

| Area | Helpers |
|---|---|
| damage | `Obj_TakeDamage`: clamps health, feeds the enemy health bar, applies player invulnerability and rumble |
| hit windows | a 3-frame `hitDamage` window, expired by `Obj_RunUpdates` |
| spell stun | `Actor_SpellHit` |
| perception | distances, `Obj_InView` (cone plus line of sight), `Obj_UpdateVisible`, `Actor_OutOfRange` |
| movement | `Actor_Wander` (within the actor's sector), `Obj_TurnToward`, `Obj_MoveTowards`, sector tests |
| attacker slots | `Obj_TakeAttackSlot`: how many enemies attack the player at once (2 against Hercules, 1 against Serena) |
| interaction | push-out and bumping, pick-up/carry/throw, grab and hold, item drops and pickups, floor hazards |

**Enemy TU pattern** (thief, Minotaur, Cyclops, wolf, warrior; satyr, witch and harpy with
variations):
- `X_Create`: `ModelActor_Create`, then type, sizes, home position, `update`, the idle
  animation.
- `X_Update`:
  1. if health ≤ 0, switch to `X_Defeated`;
  2. save the position and advance the animation;
  3. act on animation windows (lunge, swing);
  4. choose wander, approach or turn by distance and facing;
  5. `Obj_MoveAndLand`, bump, footsteps.
- `X_Hurt`, `X_KnockedDown`, `X_Defeated`: the last counts the kill for its spawn group, fades
  out and drops an item.
- `X_Collide`/`X_Contact`: called by the attacker. See below.

**Combat is resolved in one call per pair.**
1. A player's `*_ScanContacts` sets the hit window of the current attack (animation frames,
   damage, force, hit box).
2. It then calls the target type's collide function.
3. That function checks both the enemy's own attack frames against the player and the player's
   attack against the enemy. It returns bit 0 for "took a hit" and bit 1 for "dealt a hit".

Arrows, spells and `Obj_BumpActors` use the same entry points. Attack windows are animation-time
ranges: for example, the Minotaur's swing hits during frames 21–33 and 36–41.

**Bosses** use the same machinery. They add a `gBoss` slot, battle music, large health, a defeat
dialog and story hooks:
- The Minotaur TU serves three lair bosses.
- The Cyclops follows `gDialogVars.cyclopsState`.
- Mnemosyne is staged by arena objects in `game.c`.
- Ares summons waves of four and splits.

**Spawners** (`Spawner_Update`, MOJO `)FOTENT`) replace killed members of a spawn group.

## Players

- **Characters.** `gPlayer->vid` is the character:
  - 1–2: Hercules (2 is the cold-weather model);
  - 3–4: Iolaus;
  - 5: Serena.

  `Area_SelectPlayerType` picks the area's model variant.
- **Two forms per character.** Each character TU has an NPC form (`*_InitNpc`/`*_NpcUpdate`,
  idle in the world with a dialog trigger) and a player form (`*_Init`/`*_Update`).
- **Switching.** A switch dialog sets `gDialogVars.playerType`. `Dialog_End` starts
  `Player_Switch`, which swaps the two objects' forms over two frames and frees the old
  character's tag. Health is kept per character (`gPlayerHealthByType`).
- **The update.** `*_Update` reads the pad and scales the stick. It then runs:
  1. animation-driven movement;
  2. contacts, jump, turning;
  3. the combo windows and actions;
  4. floor and water handling;
  5. `Trigger_Update` and the sector update.

  `actionState` holds the action (combo stage, busy, hold, lift). `groundState` holds the
  ground: ground, air, climbing, water.
- **Moves:**

  | Character | Weapon | Moves |
  |---|---|---|
  | Hercules | fists | three-punch combo on B, charge attack, specials, grab and throw, lift and carry (A-mash gauge), four potion spells in magic mode (C-up) |
  | Iolaus | staff | combo, spin, jump attack, dash; climbs vines |
  | Serena | bow | draws and fires arrows; in the first-person camera she fires at an aim target |

  All three guard or dodge on C-down and lock on with Z.
- **Control hand-off.** `Player_TakeControl`/`Player_GiveControl` swap in a locked update for
  dialogs, warps and cutscenes.

## Collision and motion

- **Data.** Each model slot that collides has `GeomTri {v[3], flags}`:
  - floor: |ny| ≥ 0.65 and facing up;
  - wall.

  Each triangle also has an XZ bounding box in 128-unit cells. There is no BSP and no world
  grid.
- **Queries gather a subset first.** `Geom_GatherSubset` scans the object pool for colliding
  objects. It rejects them by model box, then by triangle box, and keeps at most 4000
  candidates. Tests run in object-relative space, because level models are placed by translation
  only.
  - `Geom_IntersectSegment` intersects a segment with the subset.
  - `Collision_SegmentBlocked` answers line of sight for AI and the camera.
  - `Geom_CastDown` is used for shadows.
- **`Obj_MoveAndLand`** is the walk step for every walker:
  1. moves from `prevPos` to `worldPos`;
  2. slides along walls and pushes out to the radius;
  3. casts down for the floor and handles ceilings.

  It returns its results in globals (`gFloorY`, `gFloorObject`, `gWallObject`…). Floors can be
  marked deadly (−999) or water (−998).
- **No general object-vs-object solver.** Pairs are handled case by case: push-out, box
  push-out for traps, bumping, contact functions.
- **Motion** (`motion.c`). `Obj_ApplyVelocity`/`Obj_ApplyAccel` integrate per 100 ticks.
  Gravity is a per-caller constant (typically −11500). Push blocks (`pushblock.c`) move along a
  heading with friction until they hit a wall.

## Camera

`gCamera` is an object (type 7). Its `update` is the current mode function, chosen from
`gCameraModes[20]` by `Camera_SetMode`.

| Mode | Function |
|---|---|
| most | follow (`Camera_UpdateFollow`) |
| 3 | first person |
| 4 | Serena's aim |
| 10 | sector-eye |
| 11 | move to a clear view |
| 12 | fixed eye |
| 18 | approach |
| 19 | boss |

C-right cycles the follow modes.

- **Follow mode.** The distance is picked by player speed. The camera orbits with quaternion
  slerps toward the wanted pitch and yaw (`quat.c` serves only this). It supports look-behind
  and free modes.
- **Obstruction.** `Camera_RaysBlocked` casts nine rays. After a run of blocked frames
  `Camera_ResolveBlockedView` tries 16 offset positions and moves to a clear one. If none is
  clear it falls back to mode 2.
- **Presets** (`ModifyCamera`, ten of them) are applied per area and per sector.
- **Placed cameras** (MOJO GENOBJ objects) give area-start and dialog-cut shots.
- **The view rotation.** Every mode ends in `Camera_SetViewRotation`, which builds the
  rotation that all draw callbacks use.

## Rendering

### A frame's display list

`Gfx_BeginFrame` sets up the frame:
- segments, the viewport, the static RDP and RSP init lists;
- two directional lights plus ambient;
- a 256-colour TLUT;
- a Z clear, and optionally a colour clear.

Then `Obj_DrawAll` emits the scene in priority passes:

| Priority | Contents |
|---|---|
| 0 | sky and clouds |
| 2 | default: opaque scenery, actors |
| 3 | actors fading out with distance |
| 5 | scrolling scenery |
| 7 | translucent scenery, most effects |
| 8 | particle generators, trails |
| 13–15 | HUD, dialog, pause, sparks |
| −1 | never drawn |

- **Translucency** is ordered only by pass. There is no depth sort.
- **Shadows** come after the passes: projected onto the collision triangles under the player
  and the queued objects.
- **Fade** (`Fade_Update`) is drawn last, from `Gfx_EndFrame`.

### Camera space on the CPU

- **Projection.** It uses `guPerspective` with aspect **−4/3**, which mirrors X, and geometry
  is culled with `G_CULL_FRONT`. The model data is wound for that mirror: the title logo reads
  correctly only when mirrored.
- **View.** The view matrix is a fixed `guLookAtHilite` at the origin, kept for its lighting
  and highlight data.
- **Objects.** Each draw callback:
  1. subtracts the camera position;
  2. rotates the result by `gViewRot` into `obj->viewPos`;
  3. composes the object's rotation with the view rotation (`RotMat_LoadObj`);
  4. loads the result as the modelview matrix.

  Translations are clamped to ±32767, the integer range of `Mtx`. Keeping coordinates
  camera-relative keeps them inside that range *(inferred)*.
- **Culling.** Draw callbacks cull by distance and by a per-axis box in view space.

### Render state

- **`RenderState_Pack`** packs a mode word that objects keep from creation:
  - lighting;
  - smooth shading;
  - render mode (opaque, translucent, texture-edge, custom, cloud);
  - combiner;
  - fog;
  - texture generation (environment map or highlight);
  - dither.
- **`RenderState_Set`** always re-emits the full state.
- **`TexState_Set`** is the real cache: it emits filter, perspective, TLUT type and texture
  on/off only when they change.
- **Fog.** The fog bit selects 2-cycle fog modes. `Fog_Apply` sets the colour and range once a
  frame; each area sets its own fog in `Level_SetupEnvironment`.

### Models

- **Conversion at load.** `Model_Convert` translates a model's byte command stream into F3DEX2
  words after the file:
  - node matrix loads (segment 1);
  - vertex loads;
  - vertex colour and ST edits;
  - one or two triangles;
  - texture loads: CI4/CI8 with TLUT, RGBA16, RGBA32.

  Textures come from the model or from the level texture bank. `Model_ConvertMode2` serves
  scrolling water and clouds.
- **Rigid skinning.** Each vertex belongs to the node whose matrix was loaded before it. One
  model format serves level geometry, props, characters and placement markers (4-vertex
  `FIRE`, `WARP`, `SOUND`, `#` sector and `@` camera markers).
- **Drawing a skinned actor** (`ModelActor_Draw`):
  1. distance fade or cull;
  2. queue the shadow;
  3. build the node matrices from the current pose (`Model_BuildNodeMatrices`);
  4. multiply them by the object matrix;
  5. export some nodes (weapon, sheath) to `gRotMats` for attachments;
  6. set segment 1 and call the display list.
- **`dlconv.c`** holds five converters for an older 16-bit command format. Nothing calls them in
  any version.

### Skeletal animation (`ska`)

- **Format.** A `ska` resource is a bit-packed stream of per-node scale, rotation and
  translation values, coded as second differences from the bind pose (`docs/resources.md`).
- **Decoding.** `ska_anim_set_time` decodes keys forward, keeping the last two cached, and
  rewinds when time wraps. It interpolates linearly, Euler angles included. There are no
  quaternions in animation.
- **Blending.** `ska_anim_blend` blends from a snapshot of the previous pose over a set number
  of calls.
- **Hierarchy.** Rotations accumulate as summed Euler angles down the hierarchy; translations
  are rotated and scaled by the parent.
- **Driving it.** Actors call `ModelActor_SetAnim(obj, animSlot, speed)` and
  `ModelActor_AnimLoop`/`AnimOnce`. Gameplay branches on `anim` and `animTime`.

### 2D, text and effects

- **2D** (`draw2d.c`): screen-space images (CI8 with a 256-colour TLUT, RGBA16, RGBA32) drawn
  in TMEM-sized strips at a primitive depth.
- **Text.** Bitmap fonts: font 0 has 16×12 I8 cells with widths measured from the cells, and
  there is an 8×10 digit font. The palette's alpha bits are switched to show, hide and dissolve
  images.
- **HUD.** `Hud_Update` is the HUD object's draw callback. It draws health bars, the current
  item, gauges, the interaction icon, dinars, messages and the race timer.
- **Effects** (`effects.c`). Every effect is an object. Spells are built from model beams,
  glows, discs and trails.
  - The particle generator (`ParticleGen_*`, about 30 callers) allocates its particles and
    vertices on the heap.
  - It runs a per-type updater: rise, bounce, ring, smoke, dust, sparks, boss shots.
  - It draws view-space quads culled to a 90° cone.
  - Weather and ambient particles use grids of cells that wrap around the camera.
- **Lights.** Two directional lights plus ambient, from `gSceneLights` (`Lights_Set`). The sky
  object runs per-area light effects: dimming, flicker, lightning.
- **Fades** (`fade.c`): a black fill with a scaled "H" emblem mask, a palette dissolve, or a
  Gouraud quad.

### Math

| What | Representation | Where |
|---|---|---|
| fixed-point rotations | 1.15 `s32[3][3]` (0x7FFF = 1.0), 16-bit binary angles | `mathutil.c` |
| float vectors and 3×3 matrices | column vectors, radians | `vecmath.c` |
| writing into `Mtx` | hand-packed (integer and fraction halves), transposed to the N64's row-vector order | `matrix.c` |
| 4×4 float | `MtxF`, row-vector | `mtxf.c`, camera only |
| quaternions | `{w, x, y, z}` | `quat.c`, camera follow only |
| trig | libultra `sins`/`coss`/`sinf`/`cosf`, a 65-entry tangent table for integer `iatan2`, a series `atanf` | |
| random | `guRandom` | |

Object scale is 256 = 1.0.

## Audio

- **One command thread.** `Audio_ThreadMain` is the only code that calls libmus. Game code posts
  `{cmd, arg}` to a 16-entry ring with `Audio_SendCmd`.
- **Setup.** At start the thread:
  - calls `MusInitialize`: 24 channels, a 0x20020-byte heap, bank 1 as the instrument bank,
    22050 Hz;
  - loads banks 2–4 as libmus sound-effect banks.
- **Commands:** volumes, song start and stop (each of the 18 songs is DMAed from `gSongTable`),
  effect starts with volume, pan and reverb, tempo, and sound-emitter objects.
- **Scheduling.** libmus runs its own synthesis thread. Its RSP task goes through the game
  scheduler via `MusSetScheduler` callbacks, so audio pre-empts graphics.
- **Game-side helpers:** positional one-shots (`Audio_PlaySfxAt`), `SoundEmitter_*` objects with
  distance and pan falloff, area songs, and fades updated from `Game_Update`.

## Input, rumble, saving

- **Input.** `Cont_Read` reads controller 1 only, under an SI mutex.
- **Rumble.**
  - `rumble.c` pulses the motor on a 25 ms timer from per-strength on/off tables.
  - `cont.c` drives `osMotorStart`/`Stop` and checks for the Rumble Pak again at most every 300
    frames.
- **Saving uses the Controller Pak only.** There is no EEPROM code outside libultra.
  - The note is `"HERCULES"`, holding three `SaveSlot`s of 0x520 bytes (`include/types/save.h`),
    each starting with the magic `hercdatafile44`.
  - Each slot holds:
    - the area and player type, the three characters' health, position and rotation;
    - volumes, the 91 item counts and the whole `gDialogVars`;
    - a copy of the camera object and camera globals;
    - the language.
  - Saving is triggered by dialogs (the scribe; Serena's save dialog), which post
    `mempakCommand` 3 → `Save_WriteSlot`. `Checkpoint_Restore` reverses it through
    `Area_Enter`.

## Data formats

| Format | Container | Reader | Converted by `tools/libherc/extract.py` to | Details |
|---|---|---|---|---|
| `.RSC` archive | ROM, little-endian index + zlib streams | `Rsc_LoadIndex`, `Rsc_Read` | per-resource files (`make split`, `assets/<ver>/rsc/`) | `docs/rom_layout.md` |
| `model` (v0x0103) | archive | `Model_Convert`, `Sector_Load`, `Geom_BuildModelTris` | glTF | `docs/resources.md` |
| `ska` (v1.00) | archive | `ska_load`, `ska_decode_key` | JSON, glTF animation | `docs/resources.md` |
| `mojo` | archive | `Mojo_LoadLevel` | object lists | `docs/resources.md`, `research/decomp/mojo.md` |
| `texbank` | archive | `TexBank_Set`/`Get` | PNG | `docs/resources.md` |
| `image` (16-byte header), `ci8`, `tlut`, `i8` | archive | `DrawImage*`, `DrawI8Mask` | PNG | `docs/resources.md` |
| `dialog` (one per language) | archive | `Dialog_LoadByName`, `Dialog_Relocate`, `Dialog_Update` | script text | `docs/resources.md` |
| `strings` (one per language) | archive | `Strings_Get` | text | `docs/resources.md` |
| libmus instrument and effect banks | ROM, outside the archive | `MusInitialize`, `MusFxBankInitialize` | AIFC, WAV, SoundFont | `docs/resources.md` |
| libmus songs | ROM, `gSongTable` | `MusStartSong` | MIDI | `docs/resources.md` |
| save file | Controller Pak | `Save_WriteSlot`, `Save_ReadFile` | — | `include/types/save.h` |

Content in the archive is big-endian. The archive index is little-endian (built on the PC).
Text is single-byte, with accented letters remapped onto ASCII cells of font 0. Languages are
consecutive resources: `base + gLanguage`.

## Open questions

- Who was meant to set `sRestartRequested` (the unused restart path).
- The purpose of the type-6 base object, several `OBJ_TYPE_UNK_*` values, and alloc tags 6, 8,
  10 and 15.
- Whether the camera is guaranteed to update before the player. It is created first at boot,
  so it probably sits in a lower slot.
- What the `dlconv.c` command format belonged to.
- What the per-texture flag passed to `func_80042004` controls.
- How maze switch states are reapplied on area entry.
