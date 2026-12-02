#ifndef IDS_OBJECTS_H
#define IDS_OBJECTS_H

/* Object, MOJO and actor kinds. Values in decimal, sorted by value within each list. Unidentified
 * values keep the list's format as <PREFIX>_UNK_<value>; a name from behaviour alone ends its line
 * with a comment naming the creator or evidence. */

/* Object.type (0 = free slot): set by the creator (Obj_Create, Actor_Create...). */
#define OBJ_TYPE_NONE             0
#define OBJ_TYPE_UNK_1            1  /* Obj_CreateModel, EnemyHealthBar_Create */
#define OBJ_TYPE_UNK_3            3  /* MOJO object section default (Mojo_LoadLevel); readable (vars.readable) */
#define OBJ_TYPE_UNK_6            6  /* func_8000BE98 */
#define OBJ_TYPE_CAMERA           7  /* tentative: Camera_Create (gCamera) */
#define OBJ_TYPE_UNK_8            8  /* updated while paused (Obj_RunUpdates): Pause_Update object of Game_Start, PickupItem_Create */
#define OBJ_TYPE_HUD              9  /* tentative: Hud_Create; not drawn while paused (Obj_DrawAll) */
#define OBJ_TYPE_DIALOG           10 /* tentative: Dialog_CreateObject */
#define OBJ_TYPE_UNK_11           11 /* DinarEffect_Create, Breakables_LoadModels */
#define OBJ_TYPE_PLAYER           13 /* tentative: Hercules_Create, Iolaus_Create, Serena_Create */
#define OBJ_TYPE_WOLF             15 /* tentative: Wolf_Create */
#define OBJ_TYPE_WITCH            16 /* tentative: Witch_Create */
#define OBJ_TYPE_HARPY            17 /* tentative: Harpy_Create */
#define OBJ_TYPE_MNEM             18 /* tentative: Mnem_Create */
#define OBJ_TYPE_BRAXIS           19 /* tentative: Braxis_Create */
#define OBJ_TYPE_MINOTAUR         21 /* tentative: Minotaur_Create */
#define OBJ_TYPE_CYCLOPS          22 /* tentative: Cyclops_Create */
#define OBJ_TYPE_WARRIOR          24 /* tentative: Warrior_Create */
#define OBJ_TYPE_THIEF            25 /* tentative: Thief_Create */
#define OBJ_TYPE_SATYR            27 /* tentative: Satyr_Create */
#define OBJ_TYPE_MNEM_TARGET      28 /* MOJO MNTARGT1-8 in us (MnemTarget_Update) */
#define OBJ_TYPE_MNEM_SPOUT       29 /* MOJO MNSPOUT1-4 (MnemSpout_Update) */
#define OBJ_TYPE_DUMMY            30 /* tentative: Dummy_Init */
#define OBJ_TYPE_THROWABLE        32 /* tentative: Throwable_Init */
#define OBJ_TYPE_CLIMBABLE        34 /* tentative: MOJO VINECLIM; climbed by the players (vars.climbable) */
#define OBJ_TYPE_PUSH_BLOCK       35 /* tentative: PushBlock_Init */
#define OBJ_TYPE_HERCULES_NPC     39 /* tentative: Hercules_CreateNpc */
#define OBJ_TYPE_CHIRON           40 /* tentative: Chiron_Create */
#define OBJ_TYPE_SALMONEUS        41 /* tentative: Salmoneus_Create */
#define OBJ_TYPE_IOLAUS_NPC       42 /* tentative: Iolaus_CreateNpc */
#define OBJ_TYPE_APHRODITE        43 /* tentative: Aphrodite_Create */
#define OBJ_TYPE_SCRIBE           44 /* tentative: Scribe_Create */
#define OBJ_TYPE_UNK_45           45 /* func_800597B4 */
#define OBJ_TYPE_CAT              46 /* tentative: Cat_Create */
#define OBJ_TYPE_UNK_47           47 /* func_8005A608 */
#define OBJ_TYPE_LITTLE_GIRL      48 /* tentative: LittleGirl_Create */
#define OBJ_TYPE_SERENA_NPC       49 /* tentative: Serena_CreateNpc */
#define OBJ_TYPE_MAYOR            50 /* tentative: Mayor_Create */
#define OBJ_TYPE_HEPHAESTUS       51 /* tentative: Hephaestus_Create */
#define OBJ_TYPE_BAKER            52 /* tentative: Baker_Create */
#define OBJ_TYPE_ZEUS             53 /* tentative: Zeus_Create */
#define OBJ_TYPE_FARMER           54 /* tentative: Farmer_Create */
#define OBJ_TYPE_TAILOR           55 /* tentative: Tailor_Create */
#define OBJ_TYPE_CHEST            57 /* tentative: MOJO )CHEST (Mojo_SetProperty), Chest_Update, Chest_Contact */
#define OBJ_TYPE_FROG             59 /* tentative: Frog_Create */
#define OBJ_TYPE_CRITTER          60 /* tentative: Critter_Create (MOJO_KIND_CRITTER) */
#define OBJ_TYPE_BIRD             61 /* tentative: Bird_Create */
#define OBJ_TYPE_FIRE             62 /* tentative: Fire_Create, Fire_Contact */
#define OBJ_TYPE_GENOBJ_CAMERA    63 /* "Too many GENOBJ cameras" (MOJO CAMERA) */
#define OBJ_TYPE_BREAKABLE        64 /* tentative: MOJO CRCKWAL/FOTENT (vars.breakable), Spawner_Contact, Breakable_SpellHit */
#define OBJ_TYPE_UNK_65           65 /* MOJO -OBJECT (Mojo_SetProperty); ScriptObj_Contact */
#define OBJ_TYPE_WEAPON           66 /* tentative: Weapon_Create */
#define OBJ_TYPE_CANDIDATE_MARKER 67 /* tentative: CandidateMarker_Create */
#define OBJ_TYPE_TARGET_MARKER    68 /* tentative: TargetMarker_Create */
#define OBJ_TYPE_UNK_69           69 /* prop and effect models: GosPedestal_Update, FrontEnd_Init, DazeFx_Spawn, Obj_SpawnDebris... */
#define OBJ_TYPE_PICKUP           70 /* tentative: item drop (actor.c), Pickup_Contact */
#define OBJ_TYPE_GENERIC          71 /* tentative: Obj_CreateGeneric */
#define OBJ_TYPE_SCENERY          72 /* tentative: MOJO scenery-section default (Mojo_LoadLevel), CollapsingHut_Create */
#define OBJ_TYPE_SKY              73 /* tentative: Level_SetupEnvironment sky and cloud objects */
#define OBJ_TYPE_ARROW            74 /* tentative: Arrow_Create */
#define OBJ_TYPE_WARP_IN          75 /* "Too many warpin points" (MOJO WARP) */
#define OBJ_TYPE_WARP             76 /* MOJO WARP (Warp_Update) */
#define OBJ_TYPE_FIRE_SPELL       77 /* tentative: FireSpell_Create */
#define OBJ_TYPE_SHOCKWAVE        78 /* tentative: Shockwave_Create, CyclopsShockwave_Create */
#define OBJ_TYPE_ICE_BEAM         79 /* tentative: IceBeam_Create */
#define OBJ_TYPE_LIGHTNING_BOLT   80 /* tentative: LightningBolt_Create */
#define OBJ_TYPE_UNK_81           81 /* FireSpellRing_Create, MayorGlow_Create */
#define OBJ_TYPE_SPELL_GLOW       82 /* tentative: SpellGlow_Create */
#define OBJ_TYPE_WEATHER          83 /* tentative: Weather_Create */
#define OBJ_TYPE_WARP_FX          84 /* tentative: WarpFx_CreateLayer */
#define OBJ_TYPE_PARTICLE_GEN     86 /* tentative: ParticleGen_Create */
#define OBJ_TYPE_SPELL            88 /* tentative: LightningSpell_Create, IceSpell_Create */
#define OBJ_TYPE_MNEM_DOOR        89 /* MOJO MNDOOR1-4 (MnemDoor_Update) */
#define OBJ_TYPE_MNEM_WATER       90 /* MOJO MNGWATR1-9, A-E in us (MnemWater_Update) */
#define OBJ_TYPE_SOUND_EMITTER    91 /* SoundEmitter_Create */
#define OBJ_TYPE_AMBIENT          92 /* tentative: Ambient_Create */
#define OBJ_TYPE_ICE_BLOCK        93 /* tentative: IceBlock_Create */

/* MOJO object kinds: the object chunk's kind, dispatched by Mojo_SetProperty
 * (research/decomp/mojo.md). */
#define MOJO_KIND_UNK_65        65 /* -OBJECT: sound emitter, only once gDialogVars.cyclopsState is set */
#define MOJO_KIND_SWITCH        66 /* tentative: BUTTNOUT, RDLEVRUP (SwitchObj_RemovePressed) */
#define MOJO_KIND_AFTER_CYCLOPS 67 /* tentative: CAWATR*, FOWATR*, TRWATR3*, -TRGRAIN, -C)LVINE: not created until gDialogVars.cyclopsState is set */
#define MOJO_KIND_BEFORE_CYCLOPS 68 /* tentative: -C)DVINE, )TRBOLDR: not created once gDialogVars.cyclopsState is set */
#define MOJO_KIND_CRITTER       69 /* tentative: Critter_Create */
#define MOJO_KIND_SOUND         70 /* SOUND, -OBJECT: sound emitter */
#define MOJO_KIND_MNEM_WATER    71 /* MNGWATR1-9, A-E in us */
#define MOJO_KIND_MNEM_DOOR     72 /* MNDOOR1-4 */
#define MOJO_KIND_MNEM_SPOUT    73 /* MNSPOUT1-4 */
#define MOJO_KIND_MNEM_TARGET   74 /* MNTARGT1-8 in us */
#define MOJO_KIND_MIST          75 /* MIST: ParticleGen_Create spawner */
#define MOJO_KIND_UNK_76        76 /* ParticleGen_Create spawner */
#define MOJO_KIND_UNK_77        77 /* ParticleGen_Create spawner */
#define MOJO_KIND_UNK_78        78 /* ParticleGen_Create spawner */
#define MOJO_KIND_CHEST_1       79 /* )CHEST, model slot MSLOT_CHEST_1 */
#define MOJO_KIND_MOVING_TRAP   80 /* tentative: LBBLADE*, LBSLAB*, LBSPIK* (MovingTrap_Update) */
#define MOJO_KIND_FIRE          81 /* FIRE, -OBJECT (Fire_Create) */
#define MOJO_KIND_CHEST_0       82 /* )CHEST, model slot MSLOT_CHEST_0 */
#define MOJO_KIND_WARP          83 /* WARP, CUBE */
#define MOJO_KIND_WARP_IN       84 /* WARP, CUBE: warp-in point */
#define MOJO_KIND_UNK_85        85 /* stored in gSeapathObjects[p3] in AREA_SEAPATH */
#define MOJO_KIND_FALLING_BLOCK 86 /* tentative: FallingBlock_Update */
#define MOJO_KIND_CAMERA        87 /* CAMERA: GENOBJ camera */
#define MOJO_KIND_UNK_89        89 /* sets gSpawnAsDialogTarget */
#define MOJO_KIND_SCRIPT_OBJECT 90 /* tentative: GOSPDSTL, GRSTATUE, OLKEY1, OLBLOCK, OLPED1/2, stored for the story scripts */
#define MOJO_KIND_BREAKABLE_0   91 /* CRCKWAL1/2, )ROCKWAL */
#define MOJO_KIND_BREAKABLE_1   92 /* CRCKWAL1/2, )ROCKWAL */
#define MOJO_KIND_SPAWNER       93 /* tentative: )FOTENT1/2 (Spawner_Update) */
#define MOJO_KIND_DUMMY_RUN     94 /* tentative: FADUMMY counted in gDummyRunCount */
#define MOJO_KIND_DUMMY_THROW   95 /* tentative: FADUMMY counted in gDummyThrowCount */
#define MOJO_KIND_UNK_96        96 /* FADUMMY */
#define MOJO_KIND_PUSH_BLOCK    97 /* tentative: CRATE, OLSTATUE, OLBLOCK (PushBlock_Init) */
#define MOJO_KIND_VINECLIM      98 /* VINECLIM */
#define MOJO_KIND_THROWABLE     99 /* tentative: BARREL, MILKCAN, STONE1-3 (Throwable_Init) */

/* Actor types: actor_type_load / actor_spawn (the MOJO spawner's p9). */
#define ACTOR_GIGANTUS       0  /* tentative: Minotaur_Create, model slot 10, gBoss; placed in gigalair */
#define ACTOR_CYCLOPS        1  /* tentative: actor_spawn Cyclops_Create, gBoss */
#define ACTOR_UNK_2          2  /* Warrior_Create, model slot 14 */
#define ACTOR_UNK_3          3  /* Wolf_Create, model slot 35 */
#define ACTOR_CHIRON         4  /* tentative: actor_spawn Chiron_Create */
#define ACTOR_SALMONEUS      5  /* tentative: actor_spawn Salmoneus_Create */
#define ACTOR_UNK_7          7  /* Warrior_Create, model slot 20 */
#define ACTOR_THIEF          8  /* tentative: actor_spawn Thief_Create */
#define ACTOR_APHRODITE      9  /* tentative: actor_spawn Aphrodite_Create */
#define ACTOR_SCRIBE         10 /* tentative: actor_spawn Scribe_Create */
#define ACTOR_UNK_11         11 /* func_800597B4 */
#define ACTOR_CAT            12 /* tentative: actor_spawn Cat_Create */
#define ACTOR_SATYR          13 /* tentative: actor_spawn Satyr_Create */
#define ACTOR_UNK_14         14 /* func_8005A608 */
#define ACTOR_SKELETON       15 /* tentative: Warrior_Create, model slot 21; placed in gigamaze, astrmaze, labrinth */
#define ACTOR_LITTLE_GIRL    16 /* tentative: actor_spawn LittleGirl_Create */
#define ACTOR_UNK_17         17 /* Wolf_Create, model slot 36 */
#define ACTOR_UNK_19         19 /* Warrior_Create, model slot 23 */
#define ACTOR_MAYOR          21 /* tentative: actor_spawn Mayor_Create */
#define ACTOR_COLLAPSING_HUT 22 /* tentative: actor_spawn CollapsingHut_Create */
#define ACTOR_HEPHAESTUS     23 /* tentative: actor_spawn Hephaestus_Create */
#define ACTOR_BRAXIS         24 /* tentative: actor_spawn Braxis_Create, gBoss */
#define ACTOR_UNK_25         25 /* Mnem_Create, model slot 6, gBoss */
#define ACTOR_UNK_26         26 /* Mnem_Create, model slot 7, gBoss */
#define ACTOR_UNK_27         27 /* Mnem_Create, model slot 8, gBoss */
#define ACTOR_UNK_28         28 /* Warrior_Create, model slot 29 */
#define ACTOR_UNK_29         29 /* Warrior_Create, model slot 30 */
#define ACTOR_UNK_30         30 /* Warrior_Create, model slot 31 */
#define ACTOR_WITCH          31 /* tentative: actor_spawn Witch_Create */
#define ACTOR_UNK_32         32 /* Warrior_Create, model slot 15 */
#define ACTOR_UNK_33         33 /* Warrior_Create, model slot 16 */
#define ACTOR_UNK_34         34 /* Warrior_Create, model slot 17 */
#define ACTOR_HARPY          35 /* tentative: actor_spawn Harpy_Create */
#define ACTOR_BAKER          36 /* tentative: actor_spawn Baker_Create */
#define ACTOR_FROG           37 /* tentative: actor_spawn Frog_Create */
#define ACTOR_BIRD           38 /* tentative: actor_spawn Bird_Create */
#define ACTOR_UNK_39         39 /* Warrior_Create, model slot 22, gBoss */
#define ACTOR_ZEUS           40 /* tentative: actor_spawn Zeus_Create */
#define ACTOR_FARMER         41 /* tentative: actor_spawn Farmer_Create */
#define ACTOR_UNK_42         42 /* Warrior_Create, model slot 32 */
#define ACTOR_UNK_43         43 /* Warrior_Create, model slot 24 */
#define ACTOR_MORRIGAN       44 /* tentative: Warrior_Create, model slot 26; placed in room17 (DLROOM_17 "Morrigan!") */
#define ACTOR_UNK_45         45 /* Warrior_Create, model slot 27 */
#define ACTOR_UNK_46         46 /* Wolf_Create, model slot 37 */
#define ACTOR_ASTERIUS       47 /* tentative: Minotaur_Create, model slot 11, gBoss; placed in astrlair */
#define ACTOR_GRYPHUS        48 /* tentative: Minotaur_Create, model slot 12, gBoss; placed in gryplair */
#define ACTOR_TAILOR         49 /* tentative: actor_spawn Tailor_Create */
#define ACTOR_UNK_50         50 /* Warrior_Create, model slot 18 */
#define ACTOR_UNK_51         51 /* Warrior_Create, model slot 28 */
#define ACTOR_UNK_52         52 /* Warrior_Create, model slot 25 */

#endif
