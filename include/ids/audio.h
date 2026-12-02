#ifndef IDS_AUDIO_H
#define IDS_AUDIO_H

/* Songs (AUDIO_CMD_PLAY_SONG, Audio_PlayAreaSong) and sound effects. Values in decimal, sorted by
 * value within each list. Unidentified values keep the list's format as <PREFIX>_UNK_<value>; a
 * name from behaviour alone ends its line with a comment naming the evidence. */

/* Songs: indices into the music pointer bank. */
#define SONG_FARM     0  /* tentative: Audio_PlayAreaSong farm, gos */
#define SONG_NESPA    1  /* tentative: Audio_PlayAreaSong nespa */
#define SONG_UNK_2    2  /* Audio_PlayAreaSong room15, room17, room19 */
#define SONG_UNK_3    3  /* Audio_PlayAreaSong room16, room18 */
#define SONG_TRAYCUS  4  /* tentative: Audio_PlayAreaSong traycus */
#define SONG_FOREST   5  /* tentative: Audio_PlayAreaSong forest, cave, demo1, demo4, demo5 */
#define SONG_PORTICUS 6  /* tentative: Audio_PlayAreaSong porticus */
#define SONG_MINOTAUR 7  /* tentative: Minotaur_Update battle */
#define SONG_UNK_8    8  /* Cyclops_Update battle; Audio_PlayAreaSong braxlair */
#define SONG_RUINS    9  /* tentative: Audio_PlayAreaSong ruins, demo2 */
#define SONG_UNK_10   10 /* FrontEnd_LogoUpdate */
#define SONG_ARESLAIR 11 /* tentative: Audio_PlayAreaSong areslair */
#define SONG_UNK_12   12 /* Audio_PlayAreaSong room1-14, room20-25; front-end menus, story pictures */
#define SONG_THRACE   13 /* tentative: Audio_PlayAreaSong thrace, alpsius, forge */
#define SONG_MNEM     14 /* tentative: Mnem_Update */
#define SONG_RDTHRACE 15 /* tentative: Audio_PlayAreaSong rdthrace, seapath, demo3 */
#define SONG_SMPASS   16 /* tentative: Audio_PlayAreaSong smpass, labrinth, astrmaze, gigamaze */
#define SONG_OLYMPUS  17 /* tentative: Audio_PlayAreaSong olympus */
#define SONG_COUNT    18 /* gSongTable entries */

/* Effects of bank 0 (ROM bank2; Audio_PlaySfxAt(fx, 0, ...), AUDIO_CMD_PLAY_SFX0...). */
#define SFX0_UNK_14       14  /* AstrLair_InitScripts, GrypLair_InitScripts */
#define SFX0_UNK_15       15  /* GrypLair_InitScripts */
#define SFX0_UNK_21       21  /* Mnem_Update sound emitter, Shockwave_Create, FallingBlock_Update */
#define SFX0_UNK_35       35  /* Wolf_Update, after killing the player */
#define SFX0_UNK_36       36  /* Hephaestus_Update (36-37) */
#define SFX0_UNK_37       37  /* save menus (save.c): select */
#define SFX0_UNK_40       40  /* Serena_Actions: first-person shot without a target (40-41) */
#define SFX0_UNK_41       41  /* Arrow_CreatePlayer */
#define SFX0_UNK_43       43  /* FrontEnd_LanguageMenuUpdate, FrontEnd_MenuUpdate */
#define SFX0_UNK_45       45  /* Serena_Actions: arrow shot (45-46) */
#define SFX0_UNK_47       47  /* Warrior_Update, Minotaur_Update */
#define SFX0_UNK_48       48  /* Cat_Update */
#define SFX0_UNK_49       49  /* Hercules_Footsteps: climbing a surface (49-50) */
#define SFX0_UNK_51       51  /* Thief_Update, attack swing */
#define SFX0_UNK_52       52  /* OlympusPedestal_Update, sinking (52-53) */
#define SFX0_UNK_54       54  /* Cyclops_Update, Cyclops_KnockedDown, Cyclops_Defeated */
#define SFX0_UNK_55       55  /* Cyclops_Update, Cyclops_KnockedDown */
#define SFX0_UNK_57       57  /* CollapsingHut_Update */
#define SFX0_UNK_59       59  /* OlympusBlock_Update, OlympusKeyWarp_Update, OlympusPedestal_Update */
#define SFX0_UNK_60       60  /* Minotaur_Update */
#define SFX0_UNK_61       61  /* footstep: gFootstepSfx of Level_SetupEnvironment */
#define SFX0_UNK_65       65  /* footstep: gFootstepSfx of Level_SetupEnvironment */
#define SFX0_UNK_67       67  /* Actor_PlayFootstep default; Throwable_Fly landing */
#define SFX0_UNK_68       68  /* Actor_PlayFootstep on SFX0_UNK_65/SFX0_UNK_71 ground */
#define SFX0_UNK_69       69  /* Actor_PlayFootstep on SFX0_UNK_75 ground */
#define SFX0_UNK_70       70  /* Actor_PlayFootstep on SFX0_UNK_139 ground */
#define SFX0_UNK_71       71  /* footstep: gFootstepSfx of Level_SetupEnvironment */
#define SFX0_UNK_73       73  /* Warrior_Footsteps (73-74) */
#define SFX0_UNK_75       75  /* footstep: gFootstepSfx of Level_SetupEnvironment */
#define SFX0_UNK_77       77  /* footstep on coloured ground (77-78): the players' Footsteps, Actor_PlayFootstep */
#define SFX0_UNK_91       91  /* Pickup_Contact: dinars (gDinarEffect) */
#define SFX0_UNK_92       92  /* Pickup_Contact: +200 health */
#define SFX0_UNK_93       93  /* Pickup_Contact: +100 health */
#define SFX0_UNK_94       94  /* GosWarp_Update, the Olympus*Warp_Update functions, OlympusPedestal_Update */
#define SFX0_UNK_96       96  /* Pause_Update: cursor moved */
#define SFX0_UNK_99       99  /* Warp_Update */
#define SFX0_UNK_100      100 /* Ares_Split, Ares_SummonWaves */
#define SFX0_UNK_101      101 /* GosPedestal_Update, OlympusKey_Update */
#define SFX0_UNK_102      102 /* Warrior_PlayHitSounds, model MSLOT_SKELETON */
#define SFX0_UNK_103      103 /* Npc_Footsteps on SFX0_UNK_61 ground (103-104) */
#define SFX0_UNK_105      105 /* Npc_Footsteps on SFX0_UNK_65 ground (105-106) */
#define SFX0_UNK_107      107 /* Npc_Footsteps on SFX0_UNK_71 ground (107-108) */
#define SFX0_UNK_109      109 /* Npc_Footsteps on SFX0_UNK_75 ground (109-110) */
#define SFX0_UNK_111      111 /* Npc_Footsteps on SFX0_UNK_139 ground (111-112) */
#define SFX0_UNK_114      114 /* FrontEnd_MenuUpdate; Actor_HeldHit (114-115) */
#define SFX0_UNK_116      116 /* HitEffect_Create: hit by player types 1, 2, 5 */
#define SFX0_UNK_117      117 /* Hercules_ScanContacts: hitting a breakable or a throwable */
#define SFX0_UNK_118      118 /* Witch_Update attack swing (118-119), Hercules_AnimMove */
#define SFX0_UNK_120      120 /* Hercules_ScanContacts: hitting a chest */
#define SFX0_UNK_122      122 /* Throwable_Fly breaking, Obj_PutDown, Obj_SpawnDebris */
#define SFX0_UNK_123      123 /* Throwable_Fly, Throwable_Update */
#define SFX0_UNK_128      128 /* OlympusKeyWarp_Update */
#define SFX0_UNK_129      129 /* HitEffect_Create: hit by player types 3, 4 */
#define SFX0_UNK_130      130 /* Iolaus_ScanContacts: hit */
#define SFX0_IOLAUS_SWING 131 /* tentative: Iolaus_AnimMove, staff swings (131-132) */
#define SFX0_UNK_133      133 /* Thief_Update: gDinarEffect sound of a steal */
#define SFX0_UNK_134      134 /* FrontEnd_MenuUpdate */
#define SFX0_UNK_136      136 /* FrontEnd_LanguageMenuUpdate, FrontEnd_MenuUpdate */
#define SFX0_UNK_137      137 /* FrontEnd_MenuUpdate */
#define SFX0_UNK_139      139 /* footstep: gFootstepSfx of Level_SetupEnvironment */
#define SFX0_UNK_140      140 /* Obj_PlayAnimCycleSfx: harpy attack (140-141) */
#define SFX0_UNK_142      142 /* Obj_PlayAnimCycleSfx: harpy wing beats (142-143) */
#define SFX0_UNK_144      144 /* Hercules/Iolaus/Serena_Update: the attacker slots were taken 300+ frames */

/* Effects of bank 1 (ROM bank3). */
#define SFX1_UNK_0                0   /* Thief_Approach steal, Thief_Update when alerted (0-3) */
#define SFX1_UNK_4                4   /* Cyclops_Update, woken up */
#define SFX1_UNK_5                5   /* Cyclops_Defeated, with SFX1_UNK_6 */
#define SFX1_UNK_6                6   /* Cyclops_Defeated, with SFX1_UNK_5 */
#define SFX1_CYCLOPS_HURT         7   /* tentative: Cyclops_PlayHitSounds (7-9) */
#define SFX1_UNK_10               10  /* Cyclops_Fight */
#define SFX1_UNK_11               11  /* Cyclops_KnockedDown */
#define SFX1_UNK_16               16  /* Cyclops_Footsteps while asleep (16-17) */
#define SFX1_UNK_18               18  /* Cyclops_Update attacks, Cyclops_KnockedDown getting up */
#define SFX1_UNK_19               19  /* Mnem_Update, palm attack */
#define SFX1_UNK_20               20  /* Mnem_Update, head attack */
#define SFX1_MNEM_DEATH           21  /* tentative: Mnem_Defeated */
#define SFX1_MNEM_HURT            22  /* tentative: Mnem_Hurt (22-25) */
#define SFX1_UNK_26               26  /* Serena_Die in mnemlair */
#define SFX1_UNK_27               27  /* Mnem_Update, rising */
#define SFX1_UNK_28               28  /* Mnem_Update, rock throw */
#define SFX1_UNK_29               29  /* LittleGirl_Update, at random */
#define SFX1_HARPY_ATTACK         31  /* tentative: Harpy_Update, starting its attack (31-32) */
#define SFX1_HARPY_DEATH          33  /* tentative: Harpy_Defeated */
#define SFX1_HARPY_HURT           34  /* tentative: Harpy_Hurt (34-35) */
#define SFX1_CLIMB                36  /* tentative: Hercules_Update, Iolaus_Update: climbing (36-37) */
#define SFX1_HERCULES_DEATH       38  /* tentative: Hercules_Die (38-39) */
#define SFX1_HERCULES_FALL        40  /* tentative: Hercules_Update, long fall */
#define SFX1_UNK_41               41  /* Hercules_Update, Iolaus_Update: landing after a fall */
#define SFX1_HERCULES_HURT        42  /* tentative: Hercules_ScanContacts, hit taken (42-44) */
#define SFX1_HERCULES_JUMP        45  /* tentative: Hercules_Jump */
#define SFX1_HERCULES_C_ATTACK    46  /* tentative: Hercules_Attack, C-left */
#define SFX1_HERCULES_LIFT        47  /* tentative: Hercules_Actions, lifting (47-48) */
#define SFX1_HERCULES_LIFT_HEAVY  49  /* tentative: Hercules_Actions, lifting weight > 1000 (49-50) */
#define SFX1_HERCULES_GRUNT       51  /* tentative: Hercules attacks and dodges (51-54) */
#define SFX1_HERCULES_THROW       55  /* tentative: Hercules_Actions, throw */
#define SFX1_HERCULES_THROW_HEAVY 56  /* tentative: Hercules_Actions, throw of weight > 1000 */
#define SFX1_SERENA_DEATH         57  /* tentative: Serena_Update, death (57-58) */
#define SFX1_SERENA_FALL          59  /* tentative: Serena_Update, long fall */
#define SFX1_SERENA_HURT          60  /* tentative: Serena_ScanContacts, hit taken (60-63) */
#define SFX1_IOLAUS_GRUNT         64  /* tentative: Iolaus attacks (64-67) */
#define SFX1_IOLAUS_DEATH         68  /* tentative: Iolaus_Update, death (68-69) */
#define SFX1_IOLAUS_FALL          70  /* tentative: Iolaus_Update, long fall */
#define SFX1_IOLAUS_HURT          71  /* tentative: Iolaus_ScanContacts, hit taken (71-73) */
#define SFX1_IOLAUS_JUMP          74  /* tentative: Iolaus_Jump */
#define SFX1_UNK_75               75  /* Warrior_ChooseAttack, Warrior_Fight: attack shout (75-77) */
#define SFX1_UNK_78               78  /* Warrior_Update, Warrior_KnockedDown (78-79) */
#define SFX1_UNK_80               80  /* Warrior_Update, on noticing the player (80-84) */
#define SFX1_UNK_85               85  /* Warrior_PlayHitSounds (85-93) */
#define SFX1_MINOTAUR_DEATH       94  /* tentative: Minotaur_Defeated (94-96) */
#define SFX1_MINOTAUR_HURT        97  /* tentative: Minotaur_PlayHitSounds (97-99) */
#define SFX1_UNK_100              100 /* Minotaur_Wander, Minotaur_Fight, Minotaur_TurnToPlayer (100-101) */
#define SFX1_UNK_102              102 /* Minotaur_Fight, Minotaur_Update (102-103) */
#define SFX1_UNK_104              104 /* Minotaur_Fight, swing (104-106) */
#define SFX1_UNK_107              107 /* Warrior_KnockedDown (107-108) */
#define SFX1_UNK_109              109 /* Warrior_Update, MSLOT_UNK_20 on noticing the player (109-112) */
#define SFX1_UNK_113              113 /* Warrior_PlayHitSounds, MSLOT_UNK_20 (113-115) */
#define SFX1_UNK_116              116 /* Wolf_Fight, leap (116-117) */
#define SFX1_WOLF_HURT            118 /* tentative: Wolf_PlayHitSounds, Wolf_Defeated */
#define SFX1_UNK_119              119 /* Wolf_Update (119-120) */
#define SFX1_UNK_121              121 /* Wolf_Update, Wolf_Hurt recovering (121-122) */
#define SFX1_UNK_123              123 /* Wolf_Update, at random when alerted (123-125) */
#define SFX1_UNK_126              126 /* the enemies' *_PlayHitSounds (126-129) */
#define SFX1_UNK_128              128 /* Hercules_Spells (no charges left), Spawner_Contact hits (128..129) */
#define SFX1_UNK_130              130 /* Minotaur_Collide, Warrior_Update: attack hit (130-132) */
#define SFX1_UNK_133              133 /* FrontEnd_PressStartUpdate, Fade_Update */
#define SFX1_UNK_134              134 /* OlympusBlockWarp_Update */
#define SFX1_UNK_135              135 /* Mayor_Create sound emitter */
#define SFX1_UNK_136              136 /* Pickup_Contact: +300 health (136-137) */
#define SFX1_UNK_138              138 /* Pickup_Contact: +450 health */
#define SFX1_UNK_141              141 /* IceBlock_Update */
#define SFX1_UNK_142              142 /* IceSpell_Create */
#define SFX1_CAST_ICE             143 /* tentative: Hercules_Spells, ice */
#define SFX1_CAST                 144 /* tentative: Hercules_Spells, fire and earth */
#define SFX1_UNK_145              145 /* Obj_DropItem (145-146) */
#define SFX1_UNK_147              147 /* HitEffect_Create (147-148) */

/* Effects of bank 2 (ROM bank4). */
#define SFX2_UNK_3         3  /* ForestGate_Update */
#define SFX2_UNK_11        11 /* Mnem_Update, starts rising */
#define SFX2_UNK_12        12 /* Mnem_Update, palm attack */
#define SFX2_UNK_13        13 /* Mnem_Update, head attack */
#define SFX2_UNK_14        14 /* MnemSpout_Update */
#define SFX2_UNK_15        15 /* Mnem_Update, rock throw */
#define SFX2_UNK_16        16 /* Mnem_RockUpdate */
#define SFX2_UNK_17        17 /* Mnem_Defeated (17-19) */
#define SFX2_UNK_20        20 /* Mnem_Hurt */
#define SFX2_UNK_21        21 /* MnemWater_Update */
#define SFX2_UNK_22        22 /* ScriptObj_Contact */
#define SFX2_EARTH_SPELL   23 /* tentative: EarthSpell_Create */
#define SFX2_UNK_24        24 /* FireSpell_Create */
#define SFX2_UNK_25        25 /* GosPedestal_Update, OlympusKey_Update */
#define SFX2_UNK_29        29 /* GrypLair_InitScripts */
#define SFX2_SWIM          30 /* tentative: the players' Footsteps, swimming (30-31) */
#define SFX2_SWIM_IDLE     33 /* tentative: the players' Footsteps, in water (33-34) */
#define SFX2_ARES_ATTACK   48 /* tentative: Warrior_ChooseAttack, Warrior_Fight for MSLOT_ARES (48-51) */
#define SFX2_ARES_DEATH    53 /* tentative: Warrior_Defeated for MSLOT_ARES (53-54) */
#define SFX2_ARES_HURT     55 /* tentative: Warrior_PlayHitSounds for MSLOT_ARES (55-57) */
#define SFX2_UNK_58        58 /* Ares_SummonWaves, Warrior_Update for MSLOT_ARES */
#define SFX2_UNK_59        59 /* Ares_Split, Ares_SummonWaves */
#define SFX2_BRAXIS_ATTACK 60 /* tentative: Braxis_Update, with its breath attack */
#define SFX2_BRAXIS_DEATH  62 /* tentative: Braxis_Defeated */
#define SFX2_UNK_63        63 /* Obj_PlayAnimCycleSfx: Braxis ANIM_BRAXIS_IDLE (63-64) */
#define SFX2_UNK_64        64 /* SpawnerModel_Update */
#define SFX2_UNK_65        65 /* Braxis_Update, close to the player (65-66) */
#define SFX2_BRAXIS_HURT   67 /* tentative: Braxis_Hurt (67-69) */
#define SFX2_UNK_80        80 /* Warrior_ChooseAttack, Warrior_Fight for MSLOT_SKELETON (80-83) */
#define SFX2_UNK_84        84 /* Warrior_Defeated for MSLOT_SKELETON */
#define SFX2_UNK_85        85 /* Warrior_Update, Warrior_KnockedDown for MSLOT_SKELETON (85-86) */
#define SFX2_UNK_87        87 /* Warrior_PlayHitSounds for MSLOT_SKELETON (87-89) */
#define SFX2_UNK_90        90 /* Warrior_Footsteps for MSLOT_SKELETON (90-91) */
#define SFX2_UNK_92        92 /* MnemDoor_Update */
#define SFX2_UNK_93        93 /* Witch_Update, Witch_Hurt: at random while moving */

#endif
