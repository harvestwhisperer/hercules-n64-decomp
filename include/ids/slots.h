#ifndef IDS_SLOTS_H
#define IDS_SLOTS_H

/* Indices of the game's global tables (docs/resources.md). Values in decimal, sorted by value
 * within each list. Unidentified values keep the list's format as <PREFIX>_UNK_<value>; a name
 * from behaviour alone ends its line with a comment naming the evidence. */

/* Model slots (0x267): Resource_LoadModel*, ModelSlot_*, ModelActor_Create, Obj_CreateModel,
 * gModelSlotObj. */
#define MSLOT_HERCULES_1               1   /* tentative: Hercules_LoadModel, player type 1 */
#define MSLOT_HERCULES_2               2   /* tentative: Hercules_LoadModel, player type 2 */
#define MSLOT_IOLAUS_1                 3   /* tentative: Iolaus_LoadModel, player type 3 */
#define MSLOT_IOLAUS_2                 4   /* tentative: Iolaus_LoadModel, player type 4 */
#define MSLOT_SERENA                   5   /* tentative: Serena_LoadModel, player type 5 */
#define MSLOT_MNEM                     6   /* tentative: Mnem_Create, actor type 25 */
#define MSLOT_UNK_7                    7   /* Mnem_Create, actor type 26 */
#define MSLOT_UNK_8                    8   /* Mnem_Create, actor type 27 */
#define MSLOT_BRAXIS                   9   /* tentative: Braxis_Create */
#define MSLOT_GIGANTUS                 10  /* tentative: Minotaur_Create, actor type 0 (gigalair); Heart of Gigantus */
#define MSLOT_ASTERIUS                 11  /* tentative: Minotaur_Create, actor type 47 (astrlair); Heart of Asterius */
#define MSLOT_GRYPHUS                  12  /* tentative: Minotaur_Create, actor type 48 (gryplair); Heart of Gryphus */
#define MSLOT_CYCLOPS                  13  /* tentative: Cyclops_Create */
#define MSLOT_UNK_14                   14  /* Warrior_Create, actor type 2 */
#define MSLOT_UNK_15                   15  /* Warrior_Create, actor type 32 */
#define MSLOT_UNK_16                   16  /* Warrior_Create, actor type 33 */
#define MSLOT_UNK_17                   17  /* Warrior_Create, actor type 34 */
#define MSLOT_UNK_18                   18  /* Warrior_Create, actor type 50 */
#define MSLOT_THIEF                    19  /* tentative: Thief_Create */
#define MSLOT_UNK_20                   20  /* Warrior_Create, actor type 7 */
#define MSLOT_SKELETON                 21  /* tentative: Warrior_Create, actor type 15; textures sbone/sribs/sspine */
#define MSLOT_ARES                     22  /* Warrior_Create, actor type 39; DLSTR06_ARES_DEFEATED */
#define MSLOT_UNK_23                   23  /* Warrior_Create, actor type 19 (town person) */
#define MSLOT_UNK_24                   24  /* Warrior_Create, actor type 43 (town person) */
#define MSLOT_UNK_25                   25  /* Warrior_Create, actor type 52 (town person) */
#define MSLOT_MORRIGAN                 26  /* tentative: Warrior_Create, actor type 44 (room17); textures mor*, DLROOM_17 */
#define MSLOT_UNK_27                   27  /* Warrior_Create, actor type 45 (town person) */
#define MSLOT_UNK_28                   28  /* Warrior_Create, actor type 51 (town person) */
#define MSLOT_UNK_29                   29  /* Warrior_Create, actor type 28 (town person) */
#define MSLOT_UNK_30                   30  /* Warrior_Create, actor type 29 (town person) */
#define MSLOT_UNK_31                   31  /* Warrior_Create, actor type 30 (town person) */
#define MSLOT_UNK_32                   32  /* Warrior_Create, actor type 42 (town person) */
#define MSLOT_WITCH                    33  /* tentative: Witch_Create */
#define MSLOT_HARPY                    34  /* tentative: Harpy_Create */
#define MSLOT_WOLF_BROWN               35  /* tentative: Wolf_Create, actor type 3; brown fur texture */
#define MSLOT_WOLF_SKELETON            36  /* tentative: Wolf_Create, actor type 17; skeleton model */
#define MSLOT_WOLF_GREY                37  /* tentative: Wolf_Create, actor type 46; grey fur texture */
#define MSLOT_SATYR                    38  /* tentative: Satyr_Create */
#define MSLOT_CHIRON                   39  /* tentative: Chiron_Create */
#define MSLOT_SALMONEUS                40  /* tentative: Salmoneus_Create */
#define MSLOT_APHRODITE                41  /* tentative: Aphrodite_Create */
#define MSLOT_SCRIBE                   42  /* tentative: Scribe_Create */
#define MSLOT_UNK_43                   43  /* func_800597B4, actor type 11 */
#define MSLOT_CAT                      44  /* tentative: Cat_Create */
#define MSLOT_UNK_45                   45  /* func_8005A608, actor type 14 */
#define MSLOT_LITTLE_GIRL              46  /* tentative: LittleGirl_Create */
#define MSLOT_MAYOR                    47  /* tentative: Mayor_Create */
#define MSLOT_HEPHAESTUS               48  /* tentative: Hephaestus_Create */
#define MSLOT_BAKER                    49  /* tentative: Baker_Create */
#define MSLOT_FROG                     50  /* tentative: Frog_Create */
#define MSLOT_BIRD                     51  /* tentative: Bird_Create */
#define MSLOT_UNK_52                   52  /* Critter_Create (Obj_CreateModel) */
#define MSLOT_ZEUS                     53  /* tentative: Zeus_Create */
#define MSLOT_FARMER                   54  /* tentative: Farmer_Create */
#define MSLOT_TAILOR                   55  /* tentative: Tailor_Create */
#define MSLOT_COLLAPSING_HUT           56  /* tentative: CollapsingHut_Create, actor type 22 */
#define MSLOT_COLLAPSING_HUT_PIECE     57  /* tentative: CollapsingHut_Create, its piece object */
#define MSLOT_CHEST_0                  58  /* tentative: Game_LoadSharedResources; chests of MOJO_KIND_CHEST_0 */
#define MSLOT_CHEST_1                  59  /* tentative: Game_LoadSharedResources; chests of MOJO_KIND_CHEST_1 */
#define MSLOT_UNK_60                   60  /* Mojo_LoadLevel: OBJ_TYPE_BREAKABLE debrisKind 1 */
#define MSLOT_UNK_61                   61  /* Mojo_LoadLevel: OBJ_TYPE_BREAKABLE debrisKind 2 */
#define MSLOT_UNK_62                   62  /* GrypLair_InitScripts (statues); Spawner_Destroyed debrisKind 3 */
#define MSLOT_UNK_63                   63  /* Mojo_LoadLevel: first Spawner_Update object */
#define MSLOT_BREAKABLE_0              64  /* tentative: Breakables_LoadModels, gBreakableActors[0] */
#define MSLOT_BREAKABLE_0_PIECES       65  /* tentative: Breakables_LoadModels, gBreakableActors[8] */
#define MSLOT_BREAKABLE_1              66  /* tentative: Breakables_LoadModels, gBreakableActors[1] */
#define MSLOT_BREAKABLE_1_PIECES       67  /* tentative: Breakables_LoadModels, gBreakableActors[9] */
#define MSLOT_BREAKABLE_2              68  /* tentative: Breakables_LoadModels, gBreakableActors[2] */
#define MSLOT_BREAKABLE_2_PIECES       69  /* tentative: Breakables_LoadModels, gBreakableActors[10] */
#define MSLOT_BREAKABLE_3              70  /* tentative: Breakables_LoadModels, gBreakableActors[3] */
#define MSLOT_BREAKABLE_4              71  /* tentative: Breakables_LoadModels, gBreakableActors[4] */
#define MSLOT_BREAKABLE_5              72  /* tentative: Breakables_LoadModels, gBreakableActors[5] */
#define MSLOT_BREAKABLE_6              73  /* tentative: Breakables_LoadModels, gBreakableActors[6] */
#define MSLOT_BREAKABLE_7_PIECES       74  /* tentative: Breakables_LoadModels, gBreakableActors[7] */
#define MSLOT_UNK_76                   76  /* Mnem_Create (MODEL_UNK_1769); Mnem_Update, model of the held rock */
#define MSLOT_CUBE                     77  /* Game_LoadSharedResources MODEL_CUBE; area exits (MOJO chunk 0x52) */
#define MSLOT_TARGET_MARKER            78  /* tentative: TargetMarker_Create; target that can be locked on */
#define MSLOT_CANDIDATE_MARKER         79  /* tentative: CandidateMarker_Create; target that can be locked on */
#define MSLOT_TARGET_MARKER_NO_LOCK    80  /* tentative: TargetMarker_Update, target that cannot be locked on */
#define MSLOT_CANDIDATE_MARKER_NO_LOCK 81  /* tentative: TargetMarker_Update, target that cannot be locked on */
#define MSLOT_DAZE_FX                  82  /* tentative: DazeFx_Spawn */
#define MSLOT_DINARS                   83  /* Pickup_Contact "%d Dinars" */
#define MSLOT_TURKEY                   84  /* tentative: Pickup_Contact "+450 Health"; textures turkskin/turkplat */
#define MSLOT_APPLE                    85  /* tentative: Pickup_Contact "+100 Health"; texture apple */
#define MSLOT_BREAD                    86  /* tentative: Pickup_Contact "+300 Health"; textures bread/bread2 */
#define MSLOT_ALE                      87  /* tentative: Pickup_Contact "+200 Health"; textures aleside/aletop/alehand */
#define MSLOT_SILVER_KEY               88  /* Pickup_Contact "Silver Key" */
#define MSLOT_EARTH_POTION             89  /* Pickup_Contact "Earth Potion" */
#define MSLOT_FIRE_POTION              90  /* Pickup_Contact "Fire Potion" */
#define MSLOT_LIGHTNING_POTION         91  /* Pickup_Contact "Lightning Potion" */
#define MSLOT_ICE_POTION               92  /* Pickup_Contact "Ice Potion" */
#define MSLOT_WARRIOR_WEAPON_0         93  /* tentative: Game_LoadSharedResources; Warrior_Create weaponModel 93 + random */
#define MSLOT_WARRIOR_WEAPON_1         94  /* tentative: Game_LoadSharedResources; Warrior_Create weaponModel */
#define MSLOT_WARRIOR_WEAPON_2         95  /* tentative: Game_LoadSharedResources; Warrior_Create weaponModel */
#define MSLOT_WARRIOR_WEAPON_3         96  /* tentative: Game_LoadSharedResources; Warrior_Create weaponModel */
#define MSLOT_WARRIOR_WEAPON_4         97  /* tentative: Game_LoadSharedResources; Warrior_Create weaponModel */
#define MSLOT_UNK_98                   98  /* Game_LoadSharedResources */
#define MSLOT_STONE1                   99  /* Game_LoadSharedResources MODEL_STONE1; EarthSpell_Create rock pieces */
#define MSLOT_STONE2                   100 /* Game_LoadSharedResources MODEL_STONE2; EarthSpell_Create rock pieces */
#define MSLOT_UNK_101                  101 /* Mnem_Create (MODEL_UNK_1768, with geometry); Mnem_Update rock */
#define MSLOT_SWITCH_PRESSED0          102 /* tentative: SwitchObj_RemovePressed pressedModel 0; forest lever */
#define MSLOT_SWITCH_PRESSED1          103 /* tentative: SwitchObj_RemovePressed pressedModel 1 */
#define MSLOT_PICKUP_ITEM              105 /* tentative: Item_ShowPickup, model of the item picked up */
#define MSLOT_FIRE_SPELL               106 /* tentative: FireSpell_Create */
#define MSLOT_SHOCKWAVE                107 /* tentative: Shockwave_Create */
#define MSLOT_UNK_108                  108 /* actor_type_load, ACTOR_CYCLOPS */
#define MSLOT_ICE_BEAM                 109 /* tentative: IceBeam_Create */
#define MSLOT_LIGHTNING_BOLT           110 /* tentative: LightningBolt_Create */
#define MSLOT_UNK_111                  111 /* FireSpellRing_Create, FireSpell_Create */
#define MSLOT_MAYOR_GLOW               112 /* tentative: Mayor_Create, MayorGlow_Create (MODEL_UNK_1498) */
#define MSLOT_SPELL_GLOW               113 /* tentative: SpellGlow_Create */
#define MSLOT_ICE_BLOCK                114 /* tentative: IceBlock_Create */
#define MSLOT_WARP_LAYER0              115 /* tentative: WarpFx_CreateLayer */
#define MSLOT_WARP_LAYER1              116 /* tentative: WarpFx_CreateLayer */
#define MSLOT_WARP_LAYER2              117 /* tentative: WarpFx_CreateLayer */
#define MSLOT_WARP_LAYER3              118 /* tentative: WarpFx_CreateLayer */
#define MSLOT_SKY                      119 /* tentative: Level_SetupEnvironment, gSkyObject */
#define MSLOT_CLOUDS                   120 /* tentative: Level_SetupEnvironment cloud layer of olympus, braxlair */
#define MSLOT_UNK_121                  121 /* ModelActor_Draw: two node matrices copied out (D_800BD300, D_800C8130) */
#define MSLOT_MEDALLION_ATHENA         123 /* tentative: GosPedestal_Update, slot + gosPedestals bit (DLOBJ_GOS_1..6) */
#define MSLOT_MEDALLION_APOLLO         124 /* tentative: GosPedestal_Update */
#define MSLOT_MEDALLION_ARTEMIS        125 /* tentative: GosPedestal_Update */
#define MSLOT_MEDALLION_DEMETER        126 /* tentative: GosPedestal_Update */
#define MSLOT_MEDALLION_PERSEPHONE     127 /* tentative: GosPedestal_Update */
#define MSLOT_MEDALLION_ZEUS           128 /* tentative: GosPedestal_Update */
#define MSLOT_GEM_AMBER                129 /* tentative: Olympus_InitScripts, olympusGems bit 0, yellow glow and texture */
#define MSLOT_GEM_SAPPHIRE             130 /* tentative: Olympus_InitScripts, bit 1, blue */
#define MSLOT_GEM_EMERALD              131 /* tentative: Olympus_InitScripts, bit 2, green */
#define MSLOT_GEM_RUBY                 132 /* tentative: Olympus_InitScripts, bit 3, red */
#define MSLOT_FRONTEND_LOGO            133 /* tentative: FrontEnd_Init */
#define MSLOT_LEVEL_MODELS             134 /* tentative: Mojo_LoadLevel, first slot of the level's models */

/* Animation slots: gSkaSlots indices, loaded by Resource_LoadSka(slot, SKA_..., ...) and played by
 * ModelActor_SetAnim and the other ModelActor_*Anim* calls. */
#define ANIM_UNK_2                   2   /* CollapsingHut_Create (MSLOT_COLLAPSING_HUT) */
#define ANIM_UNK_3                   3   /* Breakables_LoadModels */
#define ANIM_UNK_4                   4   /* Breakables_LoadModels */
#define ANIM_UNK_5                   5   /* Breakables_LoadModels */
#define ANIM_UNK_6                   6   /* Breakables_LoadModels */
#define ANIM_CHEST_OPEN              7   /* tentative: Chest_Update, gDialogVars.chestOpen */
#define ANIM_CHEST_CLOSE             8   /* tentative: Chest_Update, gDialogVars.chestClose */
#define ANIM_UNK_9                   9   /* Mojo_LoadLevel: OBJ_TYPE_BREAKABLE debrisKind 1 (MSLOT_UNK_60) */
#define ANIM_UNK_10                  10  /* Mojo_LoadLevel: OBJ_TYPE_BREAKABLE debrisKind 2 (MSLOT_UNK_61) */
#define ANIM_UNK_11                  11  /* GrypLair_InitScripts (statues); Spawner_Destroyed debrisKind 3 (MSLOT_UNK_62) */
#define ANIM_UNK_12                  12  /* Mojo_LoadLevel: Spawner_Update objects (MSLOT_UNK_63) */
#define ANIM_UNK_13                  13  /* Mojo_LoadLevel: Spawner_Update objects (MSLOT_UNK_63) */
#define ANIM_UNK_14                  14  /* Mojo_LoadLevel: Spawner_Update objects (MSLOT_UNK_63) */
#define ANIM_UNK_15                  15  /* Mojo_LoadLevel: Spawner_Update objects (MSLOT_UNK_63) */
#define ANIM_UNK_16                  16  /* Farmer (actor_type_load) */
#define ANIM_UNK_17                  17  /* Farmer (actor_type_load) */
#define ANIM_UNK_18                  18  /* Farmer (actor_type_load) */
#define ANIM_UNK_19                  19  /* Farmer (actor_type_load) */
#define ANIM_UNK_20                  20  /* Tailor (actor_type_load) */
#define ANIM_UNK_21                  21  /* Tailor (actor_type_load) */
#define ANIM_UNK_22                  22  /* Tailor (actor_type_load) */
#define ANIM_UNK_23                  23  /* Tailor (actor_type_load) */
#define ANIM_UNK_24                  24  /* Zeus (actor_type_load) */
#define ANIM_UNK_25                  25  /* Zeus (actor_type_load) */
#define ANIM_UNK_26                  26  /* Baker (actor_type_load) */
#define ANIM_UNK_27                  27  /* Baker (actor_type_load) */
#define ANIM_UNK_28                  28  /* Baker (actor_type_load) */
#define ANIM_UNK_29                  29  /* Baker (actor_type_load) */
#define ANIM_UNK_30                  30  /* Frog (actor_type_load) */
#define ANIM_UNK_31                  31  /* Bird (actor_type_load) */
#define ANIM_WITCH_MOVE              32  /* tentative: Witch_Create, Witch_Update */
#define ANIM_WITCH_ATTACK            33  /* tentative: Witch_Update, Witch_Contact hit frames */
#define ANIM_WITCH_HURT              34  /* tentative: Witch_Hurt, Witch_Defeated */
#define ANIM_HARPY_HOVER             35  /* tentative: Harpy_Create, Harpy_Update */
#define ANIM_HARPY_DEAD              36  /* tentative: Harpy_Defeated, lying on the floor */
#define ANIM_HARPY_ATTACK            37  /* tentative: Harpy_Update, Harpy_Contact hit */
#define ANIM_HARPY_SWOOP_START       38  /* tentative: Harpy_Update */
#define ANIM_HARPY_SWOOP             39  /* tentative: Harpy_Update */
#define ANIM_HARPY_DEATH             40  /* tentative: Harpy_Defeated */
#define ANIM_HARPY_FALL              41  /* tentative: Harpy_Defeated, falling to the floor */
#define ANIM_HARPY_FLY_BACK          42  /* tentative: Harpy_Update, back to its wander point */
#define ANIM_HARPY_HURT              43  /* tentative: Harpy_Hurt */
#define ANIM_UNK_44                  44  /* Mnem: Mnem_Create */
#define ANIM_MNEM_HURT               45  /* tentative: Mnem_Hurt */
#define ANIM_MNEM_RISE               46  /* tentative: Mnem_Update, rising from below */
#define ANIM_MNEM_PALM_ATTACK        47  /* tentative: Mnem_Update, projectile from gMnemPalmMtxLocal */
#define ANIM_MNEM_THROW              48  /* tentative: Mnem_Update, picks up and throws a rock */
#define ANIM_MNEM_DEATH              49  /* tentative: Mnem_Defeated */
#define ANIM_MNEM_HEAD_ATTACK        50  /* tentative: Mnem_Update, projectile from gMnemHeadMtxLocal */
#define ANIM_BRAXIS_IDLE             54  /* tentative: Braxis_Create, Braxis_Update close to the player */
#define ANIM_UNK_55                  55  /* Braxis: turning (Braxis_Update state 3) */
#define ANIM_UNK_56                  56  /* Braxis: turning (Braxis_Update state 4) */
#define ANIM_BRAXIS_ATTACK           57  /* tentative: Braxis_Update, spawns its breath attack */
#define ANIM_UNK_58                  58  /* Braxis: Braxis_Update state 1, player far */
#define ANIM_BRAXIS_HURT             59  /* tentative: Braxis_Hurt */
#define ANIM_BRAXIS_DEATH            60  /* tentative: Braxis_Defeated */
#define ANIM_UNK_61                  61  /* Braxis: Braxis_Defeated after ANIM_BRAXIS_DEATH */
#define ANIM_UNK_62                  62  /* Hephaestus (actor_type_load) */
#define ANIM_UNK_63                  63  /* Hephaestus (actor_type_load) */
#define ANIM_UNK_64                  64  /* Hephaestus (actor_type_load) */
#define ANIM_UNK_65                  65  /* Hephaestus (actor_type_load) */
#define ANIM_HEPHAESTUS_IDLE         66  /* tentative: played while his dialog runs */
#define ANIM_UNK_67                  67  /* Hephaestus (actor_type_load) */
#define ANIM_HEPHAESTUS_STRIKE       68  /* tentative: hammer sound at frames 14-17 */
#define ANIM_UNK_69                  69  /* Hephaestus (actor_type_load) */
#define ANIM_UNK_70                  70  /* Mayor (actor_type_load) */
#define ANIM_UNK_71                  71  /* Mayor (actor_type_load) */
#define ANIM_UNK_72                  72  /* Mayor (actor_type_load) */
#define ANIM_UNK_73                  73  /* Mayor (actor_type_load) */
#define ANIM_UNK_74                  74  /* Mayor (actor_type_load) */
#define ANIM_UNK_75                  75  /* Mayor (actor_type_load) */
#define ANIM_UNK_76                  76  /* Mayor (actor_type_load) */
#define ANIM_UNK_77                  77  /* Mayor (actor_type_load) */
#define ANIM_UNK_78                  78  /* Mayor (actor_type_load) */
#define ANIM_UNK_79                  79  /* LittleGirl (actor_type_load) */
#define ANIM_UNK_80                  80  /* LittleGirl (actor_type_load) */
#define ANIM_UNK_81                  81  /* LittleGirl (actor_type_load) */
#define ANIM_UNK_82                  82  /* LittleGirl (actor_type_load) */
#define ANIM_UNK_83                  83  /* Cat (actor_type_load) */
#define ANIM_UNK_84                  84  /* Cat (actor_type_load) */
#define ANIM_UNK_85                  85  /* func_800597B4, ACTOR_UNK_11 (actor_type_load) */
#define ANIM_UNK_86                  86  /* func_800597B4, ACTOR_UNK_11 (actor_type_load) */
#define ANIM_UNK_87                  87  /* func_800597B4, ACTOR_UNK_11 (actor_type_load) */
#define ANIM_UNK_88                  88  /* Aphrodite (actor_type_load) */
#define ANIM_UNK_89                  89  /* Aphrodite (actor_type_load) */
#define ANIM_UNK_90                  90  /* Aphrodite (actor_type_load) */
#define ANIM_UNK_91                  91  /* Aphrodite (actor_type_load) */
#define ANIM_UNK_92                  92  /* Scribe (actor_type_load) */
#define ANIM_UNK_93                  93  /* Scribe (actor_type_load) */
#define ANIM_UNK_94                  94  /* Scribe (actor_type_load) */
#define ANIM_UNK_95                  95  /* Serena: Serena_LoadModel, Serena_LoadPlayer */
#define ANIM_SERENA_WALK             96  /* tentative: Serena_Actions */
#define ANIM_SERENA_RUN              97  /* tentative: Serena_Actions, Serena_WalkPath */
#define ANIM_SERENA_IDLE             98  /* tentative: Serena_NpcUpdate, Serena_Actions */
#define ANIM_SERENA_STRAFE_FORWARD   99  /* tentative: Serena_Actions, locked on */
#define ANIM_SERENA_STRAFE_BACK      100 /* tentative: Serena_Actions, locked on */
#define ANIM_SERENA_STRAFE_SIDE_1    101 /* tentative: Serena_Actions, locked on */
#define ANIM_SERENA_STRAFE_SIDE_2    102 /* tentative: Serena_Actions, locked on */
#define ANIM_SERENA_DRAW_BOW         103 /* tentative: Serena_Actions, B */
#define ANIM_SERENA_AIM              104 /* tentative: Serena_Actions, B held */
#define ANIM_UNK_105                 105 /* Serena: Serena_LoadPlayer */
#define ANIM_SERENA_DEATH            106 /* tentative: Serena_Die */
#define ANIM_SERENA_STAGGER          107 /* tentative: Serena_TakeHit */
#define ANIM_SERENA_KNOCKDOWN_FRONT  108 /* tentative: Serena_TakeHit, hit from the front */
#define ANIM_SERENA_KNOCKDOWN_BACK   109 /* tentative: Serena_TakeHit */
#define ANIM_SERENA_GETUP_FRONT      110 /* tentative: Serena_Update after ANIM_SERENA_KNOCKDOWN_FRONT */
#define ANIM_SERENA_GETUP_BACK       111 /* tentative: Serena_Update after ANIM_SERENA_KNOCKDOWN_BACK */
#define ANIM_SERENA_SWIM             112 /* tentative: Serena_Update, in water and moving */
#define ANIM_SERENA_SWIM_IDLE        113 /* tentative: Serena_Update, in water */
#define ANIM_SERENA_JUMP             114 /* tentative: Serena_Jump */
#define ANIM_IOLAUS_IDLE             115 /* tentative: Iolaus_LoadModel, Iolaus_Actions */
#define ANIM_IOLAUS_DEATH            116 /* tentative: Iolaus_Die */
#define ANIM_IOLAUS_FALL             117 /* tentative: Iolaus_Update, jump/fall loop */
#define ANIM_IOLAUS_KNOCKDOWN_1      118 /* tentative: Iolaus_TakeHit */
#define ANIM_IOLAUS_KNOCKDOWN_2      119 /* tentative: Iolaus_TakeHit; also Iolaus_Die */
#define ANIM_IOLAUS_STAGGER          120 /* tentative: Iolaus_TakeHit */
#define ANIM_IOLAUS_JOG              121 /* tentative: Iolaus_Actions */
#define ANIM_IOLAUS_JUMP             122 /* tentative: Iolaus_Jump */
#define ANIM_IOLAUS_LAND             123 /* tentative: Iolaus_Update */
#define ANIM_IOLAUS_RUN              124 /* tentative: Iolaus_Actions */
#define ANIM_IOLAUS_WALK             125 /* tentative: Iolaus_Actions */
#define ANIM_UNK_126                 126 /* Iolaus: Iolaus_LoadModel */
#define ANIM_IOLAUS_VINE_HOLD        127 /* tentative: Iolaus_Actions, Iolaus_AnimMove */
#define ANIM_IOLAUS_VINE_UP          128 /* tentative: Iolaus_AnimMove */
#define ANIM_IOLAUS_VINE_DOWN        129 /* tentative: Iolaus_AnimMove */
#define ANIM_IOLAUS_VINE_OVER        130 /* tentative: Iolaus_Update, over the top */
#define ANIM_IOLAUS_GETUP_1          131 /* tentative: Iolaus_Update after ANIM_IOLAUS_KNOCKDOWN_1 */
#define ANIM_IOLAUS_GETUP_2          132 /* tentative: Iolaus_Update after ANIM_IOLAUS_KNOCKDOWN_2 */
#define ANIM_IOLAUS_COMBO_1          133 /* tentative: Iolaus_Attack, B combo */
#define ANIM_IOLAUS_COMBO_2          134 /* tentative: Iolaus_Attack, B combo */
#define ANIM_IOLAUS_COMBO_3          135 /* tentative: Iolaus_Attack, B combo */
#define ANIM_IOLAUS_COMBO_4          136 /* tentative: Iolaus_Attack, B combo */
#define ANIM_IOLAUS_SPIN_ATTACK      137 /* tentative: Iolaus_Attack, C-left */
#define ANIM_IOLAUS_JUMP_ATTACK      138 /* tentative: Iolaus_Attack, B while jumping */
#define ANIM_IOLAUS_SWIM             139 /* tentative: Iolaus_Update, in water and moving */
#define ANIM_IOLAUS_SWIM_IDLE        140 /* tentative: Iolaus_Update, in water */
#define ANIM_IOLAUS_GUARD_START      141 /* tentative: Iolaus_Actions, C-down */
#define ANIM_IOLAUS_DODGE_BACK       142 /* tentative: Iolaus_Actions, C-down + stick */
#define ANIM_IOLAUS_DODGE_SIDE_1     143 /* tentative: Iolaus_Actions, C-down + stick */
#define ANIM_IOLAUS_DODGE_SIDE_2     144 /* tentative: Iolaus_Actions, C-down + stick */
#define ANIM_IOLAUS_GUARD            145 /* tentative: Iolaus_Actions, C-down held, after a dodge */
#define ANIM_IOLAUS_NPC_IDLE         146 /* tentative: Iolaus_LoadModel, Iolaus_NpcUpdate */
#define ANIM_IOLAUS_DASH_ATTACK      147 /* tentative: Iolaus_Actions, A into an enemy */
#define ANIM_MINOTAUR_WALK           148 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_STAND          149 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_SWING          150 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_RUN            151 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_LUNGE          152 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_DEATH          153 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_VICTORY        154 /* tentative: research/decomp/minotaur.md */
#define ANIM_UNK_155                 155 /* Minotaur (actor_type_load) */
#define ANIM_MINOTAUR_HURT1          156 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_HURT2          157 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_KNOCKED_DOWN   158 /* tentative: research/decomp/minotaur.md */
#define ANIM_UNK_159                 159 /* Minotaur (actor_type_load) */
#define ANIM_UNK_160                 160 /* Minotaur (actor_type_load) */
#define ANIM_MINOTAUR_RUSH           161 /* tentative: research/decomp/minotaur.md */
#define ANIM_MINOTAUR_BLOCK_END      162 /* tentative: research/decomp/minotaur.md */
#define ANIM_UNK_163                 163 /* Minotaur (actor_type_load) */
#define ANIM_MINOTAUR_BLOCK          164 /* tentative: research/decomp/minotaur.md */
#define ANIM_CYCLOPS_WALK            165 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_STAND           166 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_ATTACK1         167 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_RUN             168 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_DEATH           169 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_VICTORY         170 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_HURT            171 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_KNOCKED_BACK    172 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_TURN            173 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_FALL            174 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_WAKE_UP2        175 /* tentative: research/decomp/cyclops.md */
#define ANIM_UNK_176                 176 /* Cyclops (actor_type_load) */
#define ANIM_CYCLOPS_ASLEEP          177 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_WAKE_UP1        178 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_GET_UP          179 /* tentative: research/decomp/cyclops.md */
#define ANIM_UNK_180                 180 /* Cyclops (actor_type_load) */
#define ANIM_UNK_181                 181 /* Cyclops (actor_type_load) */
#define ANIM_UNK_182                 182 /* Cyclops (actor_type_load) */
#define ANIM_CYCLOPS_ATTACK2         183 /* tentative: research/decomp/cyclops.md */
#define ANIM_CYCLOPS_BLOCK           184 /* tentative: research/decomp/cyclops.md */
#define ANIM_WARRIOR_WALK            185 /* tentative: research/decomp/ares.md */
#define ANIM_UNK_186                 186 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_UNK_187                 187 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_UNK_188                 188 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_UNK_189                 189 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_UNK_190                 190 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_WARRIOR_STAND           191 /* tentative: research/decomp/ares.md */
#define ANIM_WARRIOR_SWING1          192 /* tentative: Warrior_ChooseAttack swing */
#define ANIM_WARRIOR_SWING2          193 /* tentative: Warrior_ChooseAttack swing */
#define ANIM_UNK_194                 194 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_WARRIOR_DEATH           195 /* tentative: Warrior_Defeated */
#define ANIM_WARRIOR_TAUNT1          196 /* tentative: Warrior_ChooseAttack taunt */
#define ANIM_WARRIOR_TAUNT2          197 /* tentative: Warrior_ChooseAttack taunt */
#define ANIM_UNK_198                 198 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_WARRIOR_HURT1           199 /* tentative: Warrior_Hurt */
#define ANIM_WARRIOR_HURT2           200 /* tentative: Warrior_Hurt */
#define ANIM_UNK_201                 201 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_WARRIOR_DAZED           202 /* tentative: Warrior_KnockedDown, dazed 70 frames */
#define ANIM_UNK_203                 203 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_WARRIOR_FALL1           204 /* tentative: Warrior_Defeated, Warrior_KnockedDown fall */
#define ANIM_WARRIOR_FALL2           205 /* tentative: Warrior_Defeated, Warrior_KnockedDown fall */
#define ANIM_WARRIOR_GET_UP1         206 /* tentative: Warrior_KnockedDown after ANIM_WARRIOR_FALL1 */
#define ANIM_WARRIOR_GET_UP2         207 /* tentative: Warrior_KnockedDown after ANIM_WARRIOR_FALL2 */
#define ANIM_WARRIOR_BLOCK           208 /* tentative: Warrior_TryBlock */
#define ANIM_WARRIOR_LUNGE1          209 /* tentative: Warrior_ChooseAttack, Warrior_AttackMove lunge */
#define ANIM_WARRIOR_LUNGE2          210 /* tentative: Warrior_AttackMove lunge */
#define ANIM_WARRIOR_DASH1           211 /* tentative: Warrior_Fight dash */
#define ANIM_WARRIOR_DASH2           212 /* tentative: Warrior_Fight dash */
#define ANIM_UNK_213                 213 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_UNK_214                 214 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_WARRIOR_STRUGGLE1       215 /* tentative: Warrior_SpellHit struggle */
#define ANIM_WARRIOR_STRUGGLE2       216 /* tentative: Warrior_SpellHit struggle */
#define ANIM_WARRIOR_SPECIAL1        217 /* tentative: Warrior_ChooseAttack special move */
#define ANIM_WARRIOR_SPECIAL2        218 /* tentative: Warrior_ChooseAttack special move */
#define ANIM_WARRIOR_LUNGE3          219 /* tentative: Warrior_ChooseAttack, Warrior_AttackMove lunge */
#define ANIM_UNK_220                 220 /* Warrior (Warrior_LoadAnimSet1) */
#define ANIM_UNK_221                 221 /* Warrior_Create, actor types 28-30, 32-34, 39, 42 (actor_type_load) */
#define ANIM_UNK_222                 222 /* Warrior_Create, actor types 28-30, 32-34, 39, 42 (actor_type_load) */
#define ANIM_UNK_223                 223 /* Warrior_Create, actor types 28-30, 32-34, 39, 42 (actor_type_load) */
#define ANIM_UNK_224                 224 /* Warrior_Create, actor types 28-30, 32-34, 39, 42 (actor_type_load) */
#define ANIM_UNK_225                 225 /* Warrior_Create, actor types 19, 43-45, 51, 52 (actor_type_load) */
#define ANIM_UNK_226                 226 /* Warrior: slot 186 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_227                 227 /* Warrior: slot 187 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_228                 228 /* Warrior: slot 188 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_229                 229 /* Warrior: slot 189 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_230                 230 /* Warrior: slot 190 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_231                 231 /* Warrior_Create, actor types 19, 43-45, 51, 52 (actor_type_load) */
#define ANIM_UNK_232                 232 /* Warrior: slot 192 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_233                 233 /* Warrior: slot 193 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_234                 234 /* Warrior: slot 194 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_235                 235 /* Warrior: slot 195 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_236                 236 /* Warrior: slot 196 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_237                 237 /* Warrior: slot 197 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_238                 238 /* Warrior: slot 198 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_239                 239 /* Warrior: slot 199 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_240                 240 /* Warrior: slot 200 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_241                 241 /* Warrior: slot 201 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_242                 242 /* Warrior: slot 202 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_243                 243 /* Warrior: slot 203 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_244                 244 /* Warrior: slot 204 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_245                 245 /* Warrior: slot 205 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_246                 246 /* Warrior: slot 206 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_247                 247 /* Warrior: slot 207 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_248                 248 /* Warrior: slot 208 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_249                 249 /* Warrior: slot 209 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_250                 250 /* Warrior: slot 210 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_251                 251 /* Warrior: slot 211 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_252                 252 /* Warrior: slot 212 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_253                 253 /* Warrior: slot 213 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_254                 254 /* Warrior: slot 214 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_255                 255 /* Warrior: slot 215 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_256                 256 /* Warrior: slot 216 + 40 (Warrior_LoadAnimSet2) */
#define ANIM_UNK_257                 257 /* Warrior_Create, actor types 19, 43-45, 51, 52 (actor_type_load) */
#define ANIM_UNK_258                 258 /* Warrior_Create, actor types 19, 43-45, 51, 52 (actor_type_load) */
#define ANIM_UNK_259                 259 /* Warrior_Create, actor types 19, 43-45, 51, 52 (actor_type_load) */
#define ANIM_THIEF_WALK              260 /* tentative: Thief_Wander */
#define ANIM_THIEF_STAND             261 /* tentative: Thief_Create, Thief_Wander, Thief_Approach */
#define ANIM_THIEF_ATTACK            262 /* tentative: Thief_Approach, Thief_Contact hit frames */
#define ANIM_THIEF_RUN               263 /* tentative: Thief_Approach */
#define ANIM_THIEF_LUNGE             264 /* tentative: Thief_Approach, Thief_Contact hit frames */
#define ANIM_THIEF_VICTORY           265 /* tentative: Thief_Update, after the player died */
#define ANIM_THIEF_KNOCKED_BACK      266 /* tentative: Thief_KnockedDown */
#define ANIM_THIEF_HURT              267 /* tentative: Thief_Hurt */
#define ANIM_THIEF_DAZED             268 /* tentative: Thief_KnockedDown */
#define ANIM_THIEF_KNOCKED_FORWARD   269 /* tentative: Thief_KnockedDown */
#define ANIM_THIEF_FALL1             270 /* tentative: Thief_KnockedDown, Thief_Update */
#define ANIM_THIEF_FALL2             271 /* tentative: Thief_KnockedDown, Thief_Update */
#define ANIM_THIEF_GET_UP1           272 /* tentative: Thief_KnockedDown */
#define ANIM_THIEF_GET_UP2           273 /* tentative: Thief_KnockedDown */
#define ANIM_THIEF_TURN              274 /* tentative: Thief_Wander, Thief_TurnToPlayer */
#define ANIM_THIEF_FLEE              275 /* tentative: Thief_Update, runs off after a steal */
#define ANIM_THIEF_STEAL             276 /* tentative: Thief_Approach, Thief_Update */
#define ANIM_UNK_277                 277 /* Thief (actor_type_load) */
#define ANIM_UNK_278                 278 /* Thief (actor_type_load) */
#define ANIM_WOLF_WALK1              279 /* tentative: Wolf_Wander, one of three walks */
#define ANIM_WOLF_STAND              280 /* tentative: Wolf_Create, Wolf_Wander, Wolf_Fight */
#define ANIM_WOLF_LEAP               281 /* tentative: Wolf_Fight, Wolf_Update, Wolf_Contact hit frames */
#define ANIM_WOLF_RUN                282 /* tentative: Wolf_Fight, at 1200 */
#define ANIM_WOLF_DEATH              283 /* tentative: Wolf_Defeated */
#define ANIM_WOLF_VICTORY            284 /* tentative: Wolf_Update, after killing the player */
#define ANIM_WOLF_KNOCKED_BACK       285 /* tentative: Wolf_Contact, Wolf_Hurt: hit during a leap */
#define ANIM_WOLF_RECOVER            286 /* tentative: Wolf_Hurt, after ANIM_WOLF_KNOCKED_BACK */
#define ANIM_WOLF_WALK2              288 /* tentative: Wolf_Wander, one of three walks */
#define ANIM_WOLF_WALK3              289 /* tentative: Wolf_Wander, one of three walks */
#define ANIM_WOLF_HURT1              290 /* tentative: Wolf_Contact, player behind */
#define ANIM_WOLF_HURT2              291 /* tentative: Wolf_Contact, player in front */
#define ANIM_SATYR_DEATH             292 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_LYING             293 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_DRAW              294 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_SHOOT             295 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_HURT              296 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_GET_UP1           297 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_GET_UP2           298 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_STAND             299 /* tentative: research/decomp/satyr.md */
#define ANIM_UNK_300                 300 /* Satyr (actor_type_load) */
#define ANIM_SATYR_FALL1             301 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_FALL2             302 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_KNOCKED_BACK      303 /* tentative: research/decomp/satyr.md */
#define ANIM_UNK_304                 304 /* Satyr (actor_type_load) */
#define ANIM_SATYR_RUN               305 /* tentative: research/decomp/satyr.md */
#define ANIM_SATYR_KNOCKED_FORWARD   306 /* tentative: research/decomp/satyr.md */
#define ANIM_UNK_307                 307 /* Satyr (actor_type_load) */
#define ANIM_SATYR_WALK              308 /* tentative: research/decomp/satyr.md */
#define ANIM_UNK_309                 309 /* Chiron (actor_type_load) */
#define ANIM_CHIRON_WALK             310 /* tentative: Chiron_WalkPath, Npc_Footsteps */
#define ANIM_UNK_311                 311 /* Salmoneus (actor_type_load) */
#define ANIM_UNK_312                 312 /* Salmoneus (actor_type_load) */
#define ANIM_UNK_313                 313 /* Salmoneus (actor_type_load) */
#define ANIM_UNK_314                 314 /* Salmoneus (actor_type_load) */
#define ANIM_HERCULES_DEATH          315 /* tentative: Hercules_Die */
#define ANIM_HERCULES_JUMP           316 /* tentative: Hercules_Jump */
#define ANIM_HERCULES_FALL           317 /* tentative: Hercules_Update, falling */
#define ANIM_HERCULES_KNOCKDOWN_1    318 /* tentative: Hercules_TakeHit */
#define ANIM_HERCULES_KNOCKDOWN_2    319 /* tentative: Hercules_TakeHit; also Hercules_Die */
#define ANIM_HERCULES_GETUP_1        320 /* tentative: Hercules_Update after ANIM_HERCULES_KNOCKDOWN_1 */
#define ANIM_HERCULES_GETUP_2        321 /* tentative: Hercules_Update after ANIM_HERCULES_KNOCKDOWN_2 */
#define ANIM_HERCULES_LAND           322 /* tentative: Hercules_Update, landing from a jump or fall */
#define ANIM_HERCULES_CLIMB_HOLD     326 /* tentative: Hercules_Actions, Hercules_AnimMove */
#define ANIM_HERCULES_CLIMB_UP       327 /* tentative: Hercules_AnimMove */
#define ANIM_HERCULES_CLIMB_DOWN     328 /* tentative: Hercules_AnimMove */
#define ANIM_HERCULES_CLIMB_OVER     329 /* tentative: Hercules_Update, over the top */
#define ANIM_HERCULES_STAGGER_1      330 /* tentative: Hercules_TakeHit */
#define ANIM_HERCULES_STAGGER_2      331 /* tentative: Hercules_TakeHit */
#define ANIM_HERCULES_CHARGE_START   332 /* tentative: Hercules_Attack, B held */
#define ANIM_HERCULES_CHARGE         333 /* tentative: Hercules_Attack, Hercules_AnimMove */
#define ANIM_HERCULES_CHARGE_MOVE    334 /* tentative: Hercules_AnimMove, moved by the stick */
#define ANIM_HERCULES_CHARGE_ATTACK  335 /* tentative: Hercules_Update, B released while charging */
#define ANIM_HERCULES_LUNGE          336 /* tentative: Hercules_Attack, B + R */
#define ANIM_HERCULES_PUSH           337 /* tentative: Hercules_Actions, pushes a block */
#define ANIM_HERCULES_PUNCH_1        339 /* tentative: Hercules_Attack, B combo */
#define ANIM_HERCULES_PUNCH_2        340 /* tentative: Hercules_ComboNext, B combo */
#define ANIM_HERCULES_PUNCH_3        341 /* tentative: Hercules_ComboNext, B combo */
#define ANIM_HERCULES_IDLE           342 /* tentative: Hercules_LoadModel, Hercules_NpcUpdate, Hercules_Actions */
#define ANIM_HERCULES_WALK           343 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_RUN            344 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_SPRINT         345 /* tentative: Hercules_Actions, Hercules_WalkPath */
#define ANIM_HERCULES_THROW          346 /* tentative: Hercules_Actions; +6, +12: the other object sizes */
#define ANIM_HERCULES_GRAB           347 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_PICK_UP        348 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_LIFT           349 /* tentative: Hercules_Actions, lift gauge */
#define ANIM_HERCULES_CARRY_WALK     350 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_CARRY_IDLE     351 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_THROW_2        352 /* tentative: Hercules_Actions, throwable kind < 3 */
#define ANIM_HERCULES_GRAB_2         353 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_PICK_UP_2      354 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_LIFT_2         355 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_CARRY_WALK_2   356 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_CARRY_IDLE_2   357 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_THROW_3        358 /* tentative: Hercules_Actions, throwable kind 3-5 */
#define ANIM_HERCULES_GRAB_3         359 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_PICK_UP_3      360 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_LIFT_3         361 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_CARRY_WALK_3   362 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_CARRY_IDLE_3   363 /* tentative: Hercules_Actions */
#define ANIM_HERCULES_CAST_EARTH     364 /* tentative: Hercules_Spells, C-left */
#define ANIM_HERCULES_CAST_LIGHTNING 365 /* tentative: Hercules_Spells, C-right */
#define ANIM_HERCULES_CAST_FIRE      366 /* tentative: Hercules_Spells, C-up */
#define ANIM_HERCULES_CAST_ICE       367 /* tentative: Hercules_Spells, C-down */
#define ANIM_HERCULES_C_ATTACK       368 /* tentative: Hercules_Attack, C-left */
#define ANIM_HERCULES_SPECIAL        369 /* tentative: Hercules_Attack, B + R costing health */
#define ANIM_HERCULES_SWIM           370 /* tentative: Hercules_Update, in water and moving */
#define ANIM_HERCULES_SWIM_IDLE      371 /* tentative: Hercules_Update, in water */
#define ANIM_HERCULES_SWING_HELD     372 /* tentative: Hercules_Attack, swings the held actor */
#define ANIM_HERCULES_GRAB_ATTACK    373 /* tentative: Hercules_Attack, Actor_Grabbed */
#define ANIM_HERCULES_WADE           374 /* tentative: Hercules_Actions, coloured ground */
#define ANIM_HERCULES_GUARD_START    375 /* tentative: Hercules_Actions, C-down */
#define ANIM_HERCULES_DODGE_BACK     376 /* tentative: Hercules_Actions, C-down + stick */
#define ANIM_HERCULES_DODGE_SIDE_1   377 /* tentative: Hercules_Actions, C-down + stick */
#define ANIM_HERCULES_DODGE_SIDE_2   378 /* tentative: Hercules_Actions, C-down + stick */
#define ANIM_HERCULES_GUARD          379 /* tentative: Hercules_Actions, C-down */

/* gIconTable indices: PAL has two more entries before the sprite animation frames. */
#if defined(VERSION_PAL)
#define ICON(us) ((us) + 2)
#else
#define ICON(us) (us)
#endif
#define ICON_HUD_BAR_FRAME       0  /* tentative: Hud_LoadPictures; frame of the green bar (Hud_DrawHealthBar) */
#define ICON_HUD_SMALL_BAR_FRAME 1  /* tentative: Hud_LoadPictures; frame of the small red bar (Hud_DrawHealthBar) */
#define ICON_HUD_GAUGE_FRAME     2  /* tentative: Hud_LoadPictures; frame of Hud_DrawLiftGauge, Hud_DrawAimGauge */
#define ICON_UNK_3               3  /* Hercules_LoadPlayer HUD image (TLUT at +1); game.c HUD */
#define ICON_UNK_5               5  /* Hercules_LoadPlayer HUD image (TLUT at +1) */
#define ICON_UNK_7               7  /* Hercules_LoadPlayer HUD image (TLUT at +1) */
#define ICON_UNK_9               9  /* Hercules_LoadPlayer HUD image (TLUT at +1) */
#define ICON_UNK_11              11 /* Hercules_LoadPlayer HUD image (TLUT at +1) */
#define ICON_HUD_ITEM            13 /* icon of the current item, 0 = load it again */
#define ICON_UNK_15              15 /* Hud_LoadPictures; drawn by Hud_Update as player.interactIcon */
#define ICON_UNK_16              16 /* Hud_LoadPictures; drawn by Hud_Update as player.interactIcon */
#define ICON_UNK_17              17 /* Hud_LoadPictures; drawn by Hud_Update as player.interactIcon */
#define ICON_UNK_18              18 /* Hud_LoadPictures; drawn by Hud_Update as player.interactIcon */
#define ICON_UNK_19              19 /* Hud_LoadPictures; Hud_Update's player.interactIcon while groundState is -1 */
#define ICON_UNK_20              20 /* Hud_LoadPictures; drawn by Hud_Update as player.interactIcon */
#define ICON_UNK_21              21 /* Hud_LoadPictures; drawn by Hud_Update as player.interactIcon */
#define ICON_INTERACT_TLUT       22 /* tentative: Hud_LoadPictures; TLUT of the player.interactIcon images 15-21 */
#define ICON_DINAR_0             23 /* tentative: Hud_LoadPictures; frames 23-26 of DinarEffect_Create */
#define ICON_DINAR_1             24 /* tentative: DinarEffect_Create frame */
#define ICON_DINAR_2             25 /* tentative: DinarEffect_Create frame */
#define ICON_DINAR_3             26 /* tentative: DinarEffect_Create frame */
#define ICON_SHADOW              27 /* tentative: Game_LoadSharedResources I8 texture of Shadow_Draw */
#define ICON_DIALOG_BOX_TLUT     31 /* dialog box TLUT */
#define ICON_DIALOG_BOX          34 /* dialog box image */
#define ICON_DIALOG_MORE         37 /* dialog "more" marker */
#define ICON_DIALOG_END          38 /* dialog "end" marker */
#define ICON_DIALOG_CHOICE       39 /* dialog choice marker */
#define ICON_STATS_BG            41 /* Vital Statistics background (TLUT at +1) */
#define ICON_PORTRAIT            43 /* Vital Statistics portrait of the player (TLUT at +1) */
#define ICON_UNK_45              45 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_47              47 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_49              49 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_51              51 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_53              53 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_55              55 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_57              57 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_59              59 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_61              61 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_63              63 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_65              65 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_67              67 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_69              69 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_71              71 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_UNK_73              73 /* Pause_OpenStats image (TLUT at +1) */
#define ICON_MAP_BG              75 /* map background (TLUT at +1) */
#define ICON_MAP_MARKER          77 /* map marker of the player (RGBA image) */
#if defined(VERSION_PAL)
#define ICON_PAUSE_TITLE 78 /* PAL only: title of the pause screens in the current language (TLUT at +1) */
#endif
#define ICON_TAB_R         ICON(78)  /* pause R tab, drawn while R is held (TLUT at +1) */
#define ICON_TAB_Z         ICON(80)  /* pause Z tab, drawn while Z is held (TLUT at +1) */
#define ICON_GAME_OVER     ICON(82)  /* tentative: GameOver_Update; 320x31 picture shown once the screen has faded out (TLUT at +1) */
#define ICON_INV_BG        ICON(84)  /* inventory background (TLUT at +1) */
#define ICON_ITEM_55       ICON(148) /* icon of item 55 (TLUT at +1) */
#define ICON_ARROW_UP      ICON(224) /* inventory: more items above */
#define ICON_ARROW_DOWN    ICON(225) /* inventory: more items below */
#define ICON_ARROW_TLUT    ICON(226) /* TLUT of both arrows */
#define ICON_UNK_227       ICON(227) /* Serena_LoadPlayer HUD image */
#define ICON_UNK_228       ICON(228) /* Serena_LoadPlayer HUD image */
#define ICON_UNK_229       ICON(229) /* Serena_LoadPlayer HUD image */
#define ICON_UNK_230       ICON(230) /* Serena_LoadPlayer HUD image */
#define ICON_UNK_231       ICON(231) /* Serena_LoadPlayer HUD TLUT */
#define ICON_UNK_232       ICON(232) /* Serena_LoadPlayer HUD TLUT */
#define ICON_SPARK_0       ICON(233) /* tentative: Spark_Create frames 0-7 */
#define ICON_SPARK_1       ICON(234)
#define ICON_SPARK_2       ICON(235)
#define ICON_SPARK_3       ICON(236)
#define ICON_SPARK_4       ICON(237)
#define ICON_SPARK_5       ICON(238)
#define ICON_SPARK_6       ICON(239)
#define ICON_SPARK_7       ICON(240)
#define ICON_HIT_SPARK_0   ICON(241) /* tentative: HitSpark_Create frames 0-3 */
#define ICON_HIT_SPARK_1   ICON(242)
#define ICON_HIT_SPARK_2   ICON(243)
#define ICON_HIT_SPARK_3   ICON(244)
#define ICON_FIRE_BIG_0    ICON(245) /* tentative: Fire_Create frames 0-7 of the big fire */
#define ICON_FIRE_BIG_1    ICON(246)
#define ICON_FIRE_BIG_2    ICON(247)
#define ICON_FIRE_BIG_3    ICON(248)
#define ICON_FIRE_BIG_4    ICON(249)
#define ICON_FIRE_BIG_5    ICON(250)
#define ICON_FIRE_BIG_6    ICON(251)
#define ICON_FIRE_BIG_7    ICON(252)
#define ICON_FIRE_0        ICON(253) /* tentative: Fire_Create frames 0-7 of the small fire */
#define ICON_FIRE_1        ICON(254)
#define ICON_FIRE_2        ICON(255)
#define ICON_FIRE_3        ICON(256)
#define ICON_FIRE_4        ICON(257)
#define ICON_FIRE_5        ICON(258)
#define ICON_FIRE_6        ICON(259)
#define ICON_FIRE_7        ICON(260)
#define ICON_WADE_RIPPLE_0 ICON(261) /* tentative: WadeRipple_Show frames 0-7 */
#define ICON_WADE_RIPPLE_1 ICON(262)
#define ICON_WADE_RIPPLE_2 ICON(263)
#define ICON_WADE_RIPPLE_3 ICON(264)
#define ICON_WADE_RIPPLE_4 ICON(265)
#define ICON_WADE_RIPPLE_5 ICON(266)
#define ICON_WADE_RIPPLE_6 ICON(267)
#define ICON_WADE_RIPPLE_7 ICON(268)
#define ICON_RIPPLE        ICON(269) /* tentative: Ripple_Create */
#define ICON_SPLASH_0      ICON(270) /* tentative: Splash_Create frames 0-3 */
#define ICON_SPLASH_1      ICON(271)
#define ICON_SPLASH_2      ICON(272)
#define ICON_SPLASH_3      ICON(273)
#define ICON_COUNT         ICON(274)

#endif
