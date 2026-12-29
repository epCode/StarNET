--[[ 'audio.lua'
 * Purpose: Bind numerical indices for sound fx and background music, used for
 * efficient network transmissions, to actual strings, for human-readability
 * and easy user-made modification of sound.cfg and music.cfg; this file is for
 * the new SDL-based sound system (snd-sdl.c, USE_SOUND_2010) - C. Blue
]]

-- Sound FX
-- StarNET: In sound.cfg an event can have more sets of files, for example "gun_e11.far" for shots
-- from far away or "saber_swing.17" for one certain lightsaber. See lib/xtra/starnet-sounds/sound.cfg.
audio_sfx = {
    --[player/alert]
    "bell", --0
    "page",
    "greeting",
    "warning",
    "gong",
    "success",
    "failure",

    --[weather]
    "rain_soft",
    "rain_storm",
    "snow_soft", --nothing really
    "snow_storm", --10

    "thunder",

    --[player]
    --commands
    "activate",
    "aim_wand",
    "bash",
    "bash_door_hold",
    "bash_door_break",
    "browse",
    "browse_book",
    "cast",
    "cloak", --20
    "close_door",
    "close_window",
    "disarm",
    "eat",
    "fuel",
    "open_chest",
    "open_door",
    "open_door_stuck",
    "open_pick",
    "open_window", --30
    "quaff_potion",
    "read_scroll",
    "staircase",
    "staircase_fly",
    "staircase_pad",
    "staircase_slither",
    "staircase_scuttle",
    "staircase_rider",
    "use_staff",
    "throw", --40
    "tunnel_rock",
    "tunnel_rubble",
    "tunnel_tree",
    "hit_floor",
    "zap_rod",

    "drop_gold",
    "pickup_gold",

    "cough",
    "cough_male",
    "cough_female", --50
    "shout",
    "shout_male",
    "shout_female",
    "scream",
    "scream_male",
    "scream_female",

    "taunt_male",
    "taunt_female",
    "flash_bomb",
    "spin", --60
    "berserk_male",
    "berserk_female",
    "shadow_run",

    "flare_missile",
    "barrage_shot",
    "barrage_arrow",
    "barrage_bolt",

    "slap",
    "snowball",
    "applaud", --70

    "knock",
    "knock_castle",
    "knock_window",

    --game
    "playing_cards",
    "playing_cards_shuffle",
    "playing_cards_dealer",
    "dice_roll",
    "coin_flip",
    "go_stone",
    "ball_pass", --80
    "game_piece",

    --misc
    "grow_trees",
    "insanity",
    "inventory",
    "levelup",
    "jailed",
    "receive_xo",

    "death", --everyone's favourite DOOM scream....
    "death_male",
    "death_female", --90

    --[combat]
    "hit",
    "hit_weapon",
    "hit_sword",
    "hit_blunt",
    "hit_whip",
    "hit_axe",
    "hit_polearm",

    "miss",
    "miss_weapon",
    "miss_projectile", --100
    "parry",
    "parry_weapon",
    "block_shield",
    "block_shield_projectile",
    "disarm_weapon",

    "fire_shot",
    "fire_arrow",
    "fire_bolt",
    "fire_boomerang",
    "fire_missile", --110
    "throw_boulder",

    --[magic]
    "breath",
    "cast_ball",
    "cast_bolt",
    "cast_beam",
    "cast_cloud",
    "cast_wall",
    "cast_wave",
    "blink",
    "phase_door", --120
    "puff",
    "teleport",
    "recall",
    "curse",
    "heal",
    "summon",
    "rocket",

    --[monsters]
    "death_monster", --smack/smash sound (floating eye, insects, molds, jellies, all other stuff..)
    "death_monster_animal", --hiss
    "death_monster_animal_small", --hiss --130
    "death_monster_animal_large", --roar
    "death_monster_animal_aquatic", --bubbling
    "death_monster_CZ", --howl
    "death_monster_humanoid", --scream/ugh/silence/whatever
    "death_monster_oOTP", --roar/scream
    "death_monster_A", --probably nothing, really
    "death_monster_dragon_low", --hiss
    "death_monster_dragon_high", --roar
    "death_monster_demon_low", --squeak
    "death_monster_demon_high", --scream --140
    "death_monster_undead_low", --pulverize
    "death_monster_undead_high", --ghostly dissolve
    "death_monster_nonliving", --breakdown (construct)
    "death_monster_Ev", --swushsh (elementals and vortices dissolve)

    "monster_beg",
    "monster_bite",
    "monster_butt",
    "monster_charge",
    "monster_claw",
    "monster_crawl", --150
    "monster_crush",
    "monster_drool",
    "monster_engulf",
    "monster_explode",
    "monster_gaze",
    "monster_insult",
    "monster_kick",
    "monster_moan",
    "monster_punch",
    "monster_show", --160
    "monster_spit",
    "monster_spore",
    "monster_sting",
    "monster_touch",
    "monster_wail",
    "monster_whisper",

    "monster_stirring",
    "monster_roar",
    -- 'notice' sfx by priority, from lowest to highest:
    "monster_notice_animal_small", --hiss
    "monster_notice_animal_large", --growl --170
    "monster_notice_humanoid", --speech-like
    "monster_notice_grunt", --orcs, trolls, ogres, giants, hybrids maybe
    "monster_notice_undead",
    "monster_notice_demon",
    "monster_notice_dragon",

    --[misc]
    "shriek",
    "earthquake",
    "destruction",
    "detonation",
    "trap_setoff", --180
    "hollow_noise",
    "stirring",
    "stone_wall",
    "shatter_potion",
    "am_field",
    "fireworks_big",
    "fireworks_norm",
    "fireworks_small",
    "fireworks_launch",

    --[store]
    "casino_inbetween", --190
    "casino_craps",
    "casino_wheel",
    "casino_slots_init",
    "casino_slots",
    "casino_rules",
    "casino_win",
    "casino_lose",
    "home_extend",
    "store_doorbell_enter",
    "store_doorbell_leave", --200
    "store_paperwork",
    "store_cancel",
    "store_repair",
    "store_food_and_drink",
    "store_redeem",
    "store_rest",
    "store_listen",
    "store_prayer",
    "store_enchant",
    "store_recharge", --210
    "store_id",
    "store_curing",
    "store_recall",

    --[item]
    "item_food",
    "item_weapon",
    "item_sword",
    "item_blunt",
    "item_whip",
    "item_axe",
    "item_polearm", --220
    "item_magestaff",
    "item_boomerang",
    "item_bow",
    "item_shot",
    "item_arrow",
    "item_bolt",
    "item_ring",
    "item_amulet",
    "item_lightsource",
    "item_armour_light", --230
    "item_armour_heavy",
    "item_tool",
    "item_tool_digger",

    "item_book",
    "item_scroll",
    "item_bottle",
    "item_potion",
    "item_rune",
    "item_skeleton",
    "item_firestone", --240
    "item_spike",
    "item_chest",
    "item_junk",
    "item_trapkit",
    "item_staff",
    "item_wand",
    "item_rod",
    "item_key",
    "item_golem_wood",
    "item_golem_metal", --250
    "item_golem_misc",
    "item_seal",

    --[ambient]
    "ambient_fireplace",
    "ambient_shore",
    "ambient_lake",
    "ambient_fire",

    "ambient_store_general",
    "ambient_store_armour",
    "ambient_store_weapon",
    "ambient_store_temple", --260
    "ambient_store_alchemy",
    "ambient_store_magic",
    "ambient_store_black",
    "ambient_store_book",
    "ambient_store_rune",
    "ambient_store_merchants",
    "ambient_store_official",
    "ambient_store_casino",
    "ambient_store_misc",

    "animal_bird", --270
    "animal_owl",
    "animal_seagull",
    "animal_toad",
    "animal_wolf",
    "animal_birdofprey",

    --[StarNET: blasters]
    "gun_pistol",
    "gun_rifle",
    "gun_heavy",
    "gun_sniper",
    "gun_cycler", --280
    "gun_scatter",
    "gun_shock",
    "gun_bowcaster",
    "gun_rocket",
    "gun_disruptor",

    --[StarNET: lightsabers]
    "saber_on",
    "saber_off",
    "saber_swing",
    "saber_hit",
    "saber_clash", --290
    "saber_deflect",
    "saber_form",
    "saber_throw",

    --[StarNET: the Force]
    "force_push",
    "force_speed",
    "force_mind",
    "force_sense",
    "force_heal",
    "force_protect",
    "force_lightning", --300
    "force_choke",
    "force_crush",
    "force_rage",
    "force_drain",

    --[StarNET: droids]
    "droid_beep",
    "droid_voice",
    "droid_die",

    --[StarNET: every gun can have a sound of its own; without one it uses the sound of its kind, see above]
    "gun_dl18",
    "gun_rg4d",
    "gun_se14c", --310
    "gun_dh17",
    "gun_s5",
    "gun_defender",
    "gun_dt12",
    "gun_dc17",
    "gun_blurrg1120",
    "gun_se44",
    "gun_se44c",
    "gun_glie44",
    "gun_a180", --320
    "gun_x8",
    "gun_k16",
    "gun_dt29",
    "gun_dl44",
    "gun_e5",
    "gun_a280c",
    "gun_e11",
    "gun_ee4",
    "gun_cr2",
    "gun_dc15", --330
    "gun_a280",
    "gun_el16",
    "gun_e11d",
    "gun_f11d",
    "gun_stw48",
    "gun_ee3",
    "gun_dc15a",
    "gun_el16hfe",
    "gun_rt97c",
    "gun_t21", --340
    "gun_dlt19",
    "gun_e5c",
    "gun_m45",
    "gun_t21b",
    "gun_dc15le",
    "gun_fwmb10",
    "gun_tl50",
    "gun_fwmb10k",
    "gun_valken38x",
    "gun_dlt20a", --350
    "gun_e5s",
    "gun_relbyv10",
    "gun_a280cfe",
    "gun_dlt19x",
    "gun_iqa11",
    "gun_dlt19d",
    "gun_nt242",
    "gun_de10",
    "gun_dxr6",

    --[StarNET: the shots of droids]
    "gun_droid", --360

    --[StarNET: more lightsaber sounds: the killing blow, and hitting the ground]
    "saber_kill",
    "saber_sparks",

    --[StarNET: more guns that players can have]
    "gun_a300",
    "gun_e11s",
    "gun_ll30",
    "gun_westar35",
    "gun_z6",
    "gun_hbowcaster",
    "gun_rbowcaster",

    --[StarNET: guns that only enemies have: super battle droids, droidekas, commando droids, scout troopers, officers, thugs, walkers..]
    "gun_b2",
    "gun_droideka",
    "gun_e5bx",
    "gun_scout",
    "gun_rk3",
    "gun_k23",
    "gun_uwing",
    "gun_f11aba",
    "gun_walker",
    "gun_dc17m",

    --[StarNET: special shots: stun packs, ion packs (together with the shot), Precision Shot]
    "gun_stun",
    "gun_ion",
    "gun_deadeye",

    --[StarNET: around a shot: its echo, one that misses you, bounces off, hits a wall, hits an enemy, hits you]
    "gun_echo",
    "gun_passby",
    "gun_ricochet",
    "gun_wall",
    "gun_hit",
    "gun_hurt",

    --[StarNET: power packs: a new one, not enough power, the last one is empty, it jams]
    "gun_reload",
    "gun_empty",
    "gun_overheat",
    "gun_jam",

    --[StarNET: bows of the Ewoks, and thrown blades and discs]
    "ewok_bow",
    "arrow_hit",

    --[StarNET: flamethrowers and fire]
    "flamethrower",
    "flame_ball",
    "flame_punch",

    --[StarNET: close combat of enemies (together with "bash"), a weapon hits a droid]
    "bash_miss",
    "hit_metal",

    --[StarNET: a thrown lightsaber comes back]
    "saber_return",

    --[StarNET: things that break]
    "break_glass",
    "break_metal",
    "break_wood",
    "break_ceramic",
    "break_rock",
    "break_tree",
    "break_water",
    "break_sparks",

    --[StarNET: gadgets: scanning, setting a charge, something works, something burns out]
    "scan",
    "charge_set",
    "gadget_ok",
    "gadget_fail",

    --[StarNET: a walker breaks down]
    "walker_die",

    --[StarNET: the ground-shaking charge]
    "seismic",
}
function get_sound_name(idx)
    if audio_sfx[idx + 1] == nil then return "" end
--    if getn(audio_sfx) < idx then return "" end
    return (audio_sfx[idx + 1])
end
function get_sound_index(name)
    for i = 1, getn(audio_sfx) do
        if audio_sfx[i] == name then
            return(i - 1)
        end
    end
    return (-1)
end

-- Background Music
audio_bgm = {
    "generic",--0
    "town_generic",
    "town_DungeonTown",
    "town_Anchorhead_day",
    "town_ToscheStation_day",
    "town_MosEisley_day",
    "town_JawaCamp_day",
    "town_MosEspa_day",
    "place_QuietOasis",
    "wilderness_generic_day",
    "wilderness_generic_night",--10
    "dungeon_generic",
    "dungeon_generic_nodeath",
    "dungeon_generic_ironman",
    "dungeon_generic_forcedownhellish",
    "dungeon_TrainingTower",
    "dungeon_MoistureFarmCellars",
    "dungeon_ImperialGarrison",
    "dungeon_WreckedSandcrawler",
    "dungeon_JabbasPalace",
    "dungeon_FortTusken",--20
    "MountDoom",
    "dungeon_TheDeathStar",
    "dungeon_SlotCanyons",
    "dungeon_SmugglersTunnels",
    "dungeon_WompRatDens",
    "TheHallsofMandos",
    "TheOldForest",
    "dungeon_SpiceDen",
    "dungeon_OldMines",
    "dungeon_InsideTheSarlacc",--30
    "dungeon_MosEisleySewers",
    "dungeon_JundlandCaves",
    "dungeon_TheDarkHole",
    "dungeon_TuskenStronghold",
    "dungeon_UndergroundLake",
    "dungeon_KraytDragonLair",
    "dungeon_BuriedShipwreck",
    "dungeon_GladiatorPits",
    "dungeon_PodraceArenaTunnels",
    "fight_NamedEnemy",--40
    "fight_DungeonBoss",
    "fight_Lieutenant",
    "fight_BobaFett",
    "fight_JabbaTheHutt",
    "fight_DarthVader",
    "floor_Terrifying",
    "event_ArenaTournamentFight",
    "event_ArenaChallenge",
    "town_generic_night",
    "town_Anchorhead_night",--50
    "town_ToscheStation_night",
    "town_MosEisley_night",
    "town_JawaCamp_night",
    "town_MosEspa_night",
    "fight_GreatHubbaGourd",
    "TheCloudPlanes",
    "Menegroth",
    "Nargothrond",
    "title",
    "account",--60
    "tomb",
    "event_ArenaTournamentDungeon",
    "event_ArenaTournamentDungeon_final",
    "event_DungeonKeeper",
    "event_DungeonKeeper_final",
    "event_PvP_arena",
    "fight_LifeDayClaus",
    "cantina_generic_day",
    "cantina_generic_night",
    "cantina_Anchorhead_day",--70
    "cantina_Anchorhead_night",
    "cantina_ToscheStation_day",
    "cantina_ToscheStation_night",
    "cantina_MosEisley_day",
    "cantina_MosEisley_night",
    "cantina_JawaCamp_day",
    "cantina_JawaCamp_night",
    "cantina_MosEspa_day",
    "cantina_MosEspa_night",
    "cantina_DungeonTown",--80
    "tavern_Menegroth",
    "tavern_Nargothrond",
    "festival_Gourd",
    "festival_LifeDay",
    "festival_NewYearsEve",
    "store_MedClinic",
    "place_Jail",
    "victory_Jabba",
    "MedDrone",
    "victory_DungeonBoss",--90
    "victory_BobaFett",
    "victory_DarthVader",
    "store_Town",
    "store_BlackMarket",
    "store_Dungeon",
    "store_SabaccDen",
    "store_Service",
    "place_SecretParty",
    "misc",
    "victory_GreatEnemy",--100
    "victory_Lieutenant",
    "victory_AllLieutenants",
    "tomb_insanity",
    "wilderness_spring_day",
    "wilderness_spring_night",
    "wilderness_summer_day",
    "wilderness_summer_night",
    "wilderness_autumn_day",
    "wilderness_autumn_night",
    "wilderness_winter_day",--110
    "wilderness_winter_night",
    "wilderness_OpenDesert_day",
    "wilderness_OpenDesert_night",
    "wilderness_RockyScrubland_day",
    "wilderness_RockyScrubland_night",
    "wilderness_Mountains_day",
    "wilderness_Mountains_night",
    "wilderness_ocean_day",
    "wilderness_ocean_night",
    "wilderness_lake_day",--120
    "wilderness_lake_night",
    "wilderness_swamp_day",
    "wilderness_swamp_night",
    "wilderness_SaltFlats_day",
    "wilderness_SaltFlats_night",
    "wilderness_DuneSea_day",
    "wilderness_DuneSea_night",
    "wilderness_icywaste_day",
    "wilderness_icywaste_night",
    "town_generic_spring_day",--130
    "town_generic_spring_night",
    "town_Anchorhead_spring_day",
    "town_Anchorhead_spring_night",
    "town_ToscheStation_spring_day",
    "town_ToscheStation_spring_night",
    "town_MosEisley_spring_day",
    "town_MosEisley_spring_night",
    "town_JawaCamp_spring_day",
    "town_JawaCamp_spring_night",
    "town_MosEspa_spring_day",--140
    "town_MosEspa_spring_night",
    "town_generic_summer_day",
    "town_generic_summer_night",
    "town_Anchorhead_summer_day",
    "town_Anchorhead_summer_night",
    "town_ToscheStation_summer_day",
    "town_ToscheStation_summer_night",
    "town_MosEisley_summer_day",
    "town_MosEisley_summer_night",
    "town_JawaCamp_summer_day",--150
    "town_JawaCamp_summer_night",
    "town_MosEspa_summer_day",
    "town_MosEspa_summer_night",
    "town_generic_autumn_day",
    "town_generic_autumn_night",
    "town_Anchorhead_autumn_day",
    "town_Anchorhead_autumn_night",
    "town_ToscheStation_autumn_day",
    "town_ToscheStation_autumn_night",
    "town_MosEisley_autumn_day",--160
    "town_MosEisley_autumn_night",
    "town_JawaCamp_autumn_day",
    "town_JawaCamp_autumn_night",
    "town_MosEspa_autumn_day",
    "town_MosEspa_autumn_night",
    "town_generic_winter_day",
    "town_generic_winter_night",
    "town_Anchorhead_winter_day",
    "town_Anchorhead_winter_night",
    "town_ToscheStation_winter_day",--170
    "town_ToscheStation_winter_night",
    "town_MosEisley_winter_day",
    "town_MosEisley_winter_night",
    "town_JawaCamp_winter_day",
    "town_JawaCamp_winter_night",
    "town_MosEspa_winter_day",
    "town_MosEspa_winter_night",
    "dungeon_JailEscapeTunnel",
    "meta",
    "festival_LifeDay_day",--180
    "festival_LifeDay_night",
    "fight_SlugQueen",
    "fight_Vorta",
    "fight_AYark",
    "fight_Thorwing",
    "fight_UlgoTheBlack",
    "fight_WompRatKing",
    "fight_MoffJerjer",
    "fight_ArPhaz",
    "fight_WalkerOfTheOldMines",--190
    "fight_HeartOfTheSarlacc",
    "fight_BotchedExperiment",
    "fight_Saen",
    "fight_Tron",
    "fight_Dianoga",
    "fight_GoldenKrayt",
    "fight_CommanderInYellow",
    "fight_Baff",
    "fight_Sebulba",
    "boss_TheCloudPlanes",--200
    "fight_MaceWindu",
    "specialunique_TikSrvzllat",
    "specialunique_Bahamut",
    "specialunique_Hellraiser",
    "specialunique_Dor",
    "victory_SlugQueen",
    "victory_Vorta",
    "victory_AYark",
    "victory_Thorwing",
    "victory_UlgoTheBlack",--210
    "victory_WompRatKing",
    "victory_MoffJerjer",
    "victory_ArPhaz",
    "victory_WalkerOfTheOldMines",
    "victory_HeartOfTheSarlacc",
    "victory_BotchedExperiment",
    "victory_Saen",
    "victory_Tron",
    "victory_Dianoga",
    "victory_GoldenKrayt",--220
    "victory_CommanderInYellow",
    "victory_Baff",
    "victory_Sebulba",
    "boss_TheCloudPlanes_slain",
    "victory_MaceWindu",
    "specialunique_TikSrvzllat_slain",
    "specialunique_Bahamut_slain",
    "specialunique_Hellraiser_slain",
    "specialunique_Dor_slain",
    "fight_SalaciousCrumb",--230
    "fight_Zuckuss",
    "fight_Greedo",
    "fight_IG88",
    "Nazgul_Ji",
    "fight_Dengar",
    "fight_Bossk",
    "fight_Rancor",
    "fight_BibFortuna",
    "victory_SalaciousCrumb",
    "victory_Zuckuss",--240
    "victory_Greedo",
    "victory_IG88",
    "Nazgul_Ji_slain",
    "victory_Dengar",
    "victory_Bossk",
    "victory_Rancor",
    "victory_BibFortuna",
    "victory_GreatHubbaGourd",

    -- StarNET: the rest is new. The places are in src/server/music.c, too.
    "temple_Jedi",
    "temple_Sith",--250
    "place_LockedVault",
    "town_RebelLandingCamp_day",
    "town_RebelLandingCamp_night",
    "town_BrightTreeVillage_day",
    "town_BrightTreeVillage_night",
    "town_Kachirho_day",
    "town_Kachirho_night",
    "town_TrandoshanOutpost_day",
    "town_TrandoshanOutpost_night",
    "town_Fralideja_day",--260
    "town_Fralideja_night",
    "town_MensixMiningFacility_day",
    "town_MensixMiningFacility_night",
    "town_CoruscantSpaceport_day",
    "town_CoruscantSpaceport_night",
    "town_CoCoTown_day",
    "town_CoCoTown_night",
    "town_UscruDistrict_day",
    "town_UscruDistrict_night",
    "town_SenateDistrict_day",--270
    "town_SenateDistrict_night",
    "town_FinancialDistrict_day",
    "town_FinancialDistrict_night",
    "town_TheWorks_day",
    "town_TheWorks_night",
    "town_Level1313_day",
    "town_Level1313_night",
    "town_MonumentPlaza_day",
    "town_MonumentPlaza_night",
    "town_JediTemplePrecinct_day",--280
    "town_JediTemplePrecinct_night",
    "dungeon_GoraxCave",
    "dungeon_ScoutTrooperOutpost",
    "dungeon_ATSTYard",
    "dungeon_ShieldGeneratorBunker",
    "dungeon_TheShadowlands",
    "dungeon_TheOriginTree",
    "dungeon_ImperialRefinery",
    "dungeon_TrandoshanLodge",
    "dungeon_TheLavaMines",--290
    "dungeon_BlackSunFortress",
    "dungeon_CorvaxFortress",
    "dungeon_FortressVader",
    "dungeon_TheWorksFactories",
    "dungeon_Level1313Depths",
    "dungeon_TheGalacticMuseum",
    "dungeon_CentralDetentionCenter",
    "dungeon_TheImperialAcademy",
    "dungeon_ISBHeadquarters",
    "dungeon_JediTempleRuins",--300
    "dungeon_TheGrandAdmiralsCommand",
    "dungeon_TheUndercity",
    "dungeon_TheImperialPalace",
    "dungeon_ThePit",
    "wilderness_Endor_day",
    "wilderness_Endor_night",
    "wilderness_EndorMeadows",
    "wilderness_EndorStreamsAndLakes",
    "wilderness_EndorHills",
    "wilderness_Kashyyyk_day",--310
    "wilderness_Kashyyyk_night",
    "wilderness_Shadowlands",
    "wilderness_KashyyykBeachAndSea",
    "wilderness_KashyyykMarshes",
    "wilderness_Mustafar_day",
    "wilderness_Mustafar_night",
    "wilderness_MustafarLavaFields",
    "wilderness_MustafarVolcanoes",
    "wilderness_MustafarCanyons",
    "wilderness_MustafarLavaRivers",--320
    "wilderness_ResidentialTowers_day",
    "wilderness_ResidentialTowers_night",
    "wilderness_SkyscrapersOfTheRich_day",
    "wilderness_SkyscrapersOfTheRich_night",
    "wilderness_Factories_day",
    "wilderness_Factories_night",
    "wilderness_Slums_day",
    "wilderness_Slums_night",
    "wilderness_ParksAndPlazas_day",
    "wilderness_ParksAndPlazas_night",--330
    "wilderness_LandingFields_day",
    "wilderness_LandingFields_night",
    "wilderness_EntertainmentQuarters_day",
    "wilderness_EntertainmentQuarters_night",
    "fight_GeneralGrievous",
    "fight_CountDooku",
    "fight_DarthMaul",
    "fight_MasterTrial",
    "fight_Gorax",
    "fight_ColonelDyer",--340
    "fight_Tempest1",
    "fight_CommanderIgar",
    "fight_WebweaverQueen",
    "fight_NinthSister",
    "fight_GrandMoffTolruck",
    "fight_Garnac",
    "fight_GreatLavaEel",
    "fight_ZitonMoj",
    "fight_BlackBishop",
    "fight_GrandInquisitor",--350
    "fight_DarthMomin",
    "fight_RogueForemanDroid",
    "fight_LomPyke",
    "fight_MuseumSecurityDroid",
    "fight_MoraloEval",
    "fight_GeneralVeers",
    "fight_MajorPartagaz",
    "fight_FifthBrother",
    "fight_GrandAdmiralThrawn",
    "fight_ClonedZilloBeast",--360
    "fight_MasAmedda",
    "fight_SlyMoore",
    "fight_EmperorPalpatine",
    "fight_PitChampion",
    "fight_WantedCriminal",
    "store_OutlanderClub",
    "store_79sCloneBar",
    "store_SabaccCasino",
    "store_CrimsonDawnLounge",
    "store_DexsDiner",--370
    "store_BlackSunDen",
    "store_PykeDen",
}

-- StarNET: What TomeNET calls them. Music packs for TomeNET still use these names.
audio_bgm_old = {
    ["town_dungeon"] = "town_DungeonTown",
    ["Bree"] = "town_Anchorhead_day",
    ["Gondolin"] = "town_ToscheStation_day",
    ["MinasAnor"] = "town_MosEisley_day",
    ["Lothlorien"] = "town_JawaCamp_day",
    ["Khazaddum"] = "town_MosEspa_day",
    ["Valinor"] = "place_QuietOasis",
    ["TheTrainingTower"] = "dungeon_TrainingTower",
    ["BarrowDowns"] = "dungeon_MoistureFarmCellars",
    ["Mordor"] = "dungeon_ImperialGarrison",
    ["ThePathsoftheDead"] = "dungeon_WreckedSandcrawler",
    ["Angband"] = "dungeon_JabbasPalace",
    ["TheOrcCave"] = "dungeon_FortTusken",
    ["NetherRealm"] = "dungeon_TheDeathStar",
    ["TheHelcaraxe"] = "dungeon_SlotCanyons",
    ["TheLandofRhun"] = "dungeon_SmugglersTunnels",
    ["TheSandwormLair"] = "dungeon_WompRatDens",
    ["TheHeartoftheEarth"] = "dungeon_SpiceDen",
    ["TheMinesofMoria"] = "dungeon_OldMines",
    ["CirithUngol"] = "dungeon_InsideTheSarlacc",
    ["TheSmallWaterCave"] = "dungeon_MosEisleySewers",
    ["Mirkwood"] = "dungeon_JundlandCaves",
    ["DeathFate"] = "dungeon_TheDarkHole",
    ["DolGuldur"] = "dungeon_TuskenStronghold",
    ["SubmergedRuins"] = "dungeon_UndergroundLake",
    ["Erebor"] = "dungeon_KraytDragonLair",
    ["TheIllusoryCastle"] = "dungeon_BuriedShipwreck",
    ["TheSacredLandofMountains"] = "dungeon_GladiatorPits",
    ["TheMaze"] = "dungeon_PodraceArenaTunnels",
    ["boss_specialunique"] = "fight_NamedEnemy",
    ["boss_dungeon"] = "fight_DungeonBoss",
    ["boss_Nazgul"] = "fight_Lieutenant",
    ["boss_Sauron"] = "fight_BobaFett",
    ["boss_Morgoth"] = "fight_JabbaTheHutt",
    ["boss_ZuAon"] = "fight_DarthVader",
    ["feeling_Terrifying"] = "floor_Terrifying",
    ["event_Highlander_deathmatch"] = "event_ArenaTournamentFight",
    ["event_ArenaMonsterChallenge"] = "event_ArenaChallenge",
    ["Bree_night"] = "town_Anchorhead_night",
    ["Gondolin_night"] = "town_ToscheStation_night",
    ["MinasAnor_night"] = "town_MosEisley_night",
    ["Lothlorien_night"] = "town_JawaCamp_night",
    ["Khazaddum_night"] = "town_MosEspa_night",
    ["event_Halloween"] = "fight_GreatHubbaGourd",
    ["event_Highlander_dungeon"] = "event_ArenaTournamentDungeon",
    ["event_Highlander_dungeon_final"] = "event_ArenaTournamentDungeon_final",
    ["event_Xmas"] = "fight_LifeDayClaus",
    ["tavern_town_generic"] = "cantina_generic_day",
    ["tavern_town_generic_night"] = "cantina_generic_night",
    ["tavern_Bree"] = "cantina_Anchorhead_day",
    ["tavern_Bree_night"] = "cantina_Anchorhead_night",
    ["tavern_Gondolin"] = "cantina_ToscheStation_day",
    ["tavern_Gondolin_night"] = "cantina_ToscheStation_night",
    ["tavern_MinasAnor"] = "cantina_MosEisley_day",
    ["tavern_MinasAnor_night"] = "cantina_MosEisley_night",
    ["tavern_Lothlorien"] = "cantina_JawaCamp_day",
    ["tavern_Lothlorien_night"] = "cantina_JawaCamp_night",
    ["tavern_Khazaddum"] = "cantina_MosEspa_day",
    ["tavern_Khazaddum_night"] = "cantina_MosEspa_night",
    ["tavern_town_dungeon"] = "cantina_DungeonTown",
    ["season_halloween"] = "festival_Gourd",
    ["season_xmas"] = "festival_LifeDay",
    ["season_newyearseve"] = "festival_NewYearsEve",
    ["sickbay"] = "store_MedClinic",
    ["jail"] = "place_Jail",
    ["winner"] = "victory_Jabba",
    ["ghost"] = "MedDrone",
    ["dungeonboss_slain"] = "victory_DungeonBoss",
    ["Sauron_slain"] = "victory_BobaFett",
    ["ZuAon_slain"] = "victory_DarthVader",
    ["store_town"] = "store_Town",
    ["store_blackmarket"] = "store_BlackMarket",
    ["store_dungeon"] = "store_Dungeon",
    ["store_casino"] = "store_SabaccDen",
    ["store_service"] = "store_Service",
    ["extra"] = "place_SecretParty",
    ["specialunique_slain"] = "victory_GreatEnemy",
    ["Nazgul_slain"] = "victory_Lieutenant",
    ["all_Nazgul_slain"] = "victory_AllLieutenants",
    ["wilderness_grass_day"] = "wilderness_OpenDesert_day",
    ["wilderness_grass_night"] = "wilderness_OpenDesert_night",
    ["wilderness_forest_day"] = "wilderness_RockyScrubland_day",
    ["wilderness_forest_night"] = "wilderness_RockyScrubland_night",
    ["wilderness_mountain_day"] = "wilderness_Mountains_day",
    ["wilderness_mountain_night"] = "wilderness_Mountains_night",
    ["wilderness_waste_day"] = "wilderness_SaltFlats_day",
    ["wilderness_waste_night"] = "wilderness_SaltFlats_night",
    ["wilderness_desert_day"] = "wilderness_DuneSea_day",
    ["wilderness_desert_night"] = "wilderness_DuneSea_night",
    ["Bree_spring_day"] = "town_Anchorhead_spring_day",
    ["Bree_spring_night"] = "town_Anchorhead_spring_night",
    ["Gondolin_spring_day"] = "town_ToscheStation_spring_day",
    ["Gondolin_spring_night"] = "town_ToscheStation_spring_night",
    ["MinasAnor_spring_day"] = "town_MosEisley_spring_day",
    ["MinasAnor_spring_night"] = "town_MosEisley_spring_night",
    ["Lothlorien_spring_day"] = "town_JawaCamp_spring_day",
    ["Lothlorien_spring_night"] = "town_JawaCamp_spring_night",
    ["Khazaddum_spring_day"] = "town_MosEspa_spring_day",
    ["Khazaddum_spring_night"] = "town_MosEspa_spring_night",
    ["Bree_summer_day"] = "town_Anchorhead_summer_day",
    ["Bree_summer_night"] = "town_Anchorhead_summer_night",
    ["Gondolin_summer_day"] = "town_ToscheStation_summer_day",
    ["Gondolin_summer_night"] = "town_ToscheStation_summer_night",
    ["MinasAnor_summer_day"] = "town_MosEisley_summer_day",
    ["MinasAnor_summer_night"] = "town_MosEisley_summer_night",
    ["Lothlorien_summer_day"] = "town_JawaCamp_summer_day",
    ["Lothlorien_summer_night"] = "town_JawaCamp_summer_night",
    ["Khazaddum_summer_day"] = "town_MosEspa_summer_day",
    ["Khazaddum_summer_night"] = "town_MosEspa_summer_night",
    ["Bree_autumn_day"] = "town_Anchorhead_autumn_day",
    ["Bree_autumn_night"] = "town_Anchorhead_autumn_night",
    ["Gondolin_autumn_day"] = "town_ToscheStation_autumn_day",
    ["Gondolin_autumn_night"] = "town_ToscheStation_autumn_night",
    ["MinasAnor_autumn_day"] = "town_MosEisley_autumn_day",
    ["MinasAnor_autumn_night"] = "town_MosEisley_autumn_night",
    ["Lothlorien_autumn_day"] = "town_JawaCamp_autumn_day",
    ["Lothlorien_autumn_night"] = "town_JawaCamp_autumn_night",
    ["Khazaddum_autumn_day"] = "town_MosEspa_autumn_day",
    ["Khazaddum_autumn_night"] = "town_MosEspa_autumn_night",
    ["Bree_winter_day"] = "town_Anchorhead_winter_day",
    ["Bree_winter_night"] = "town_Anchorhead_winter_night",
    ["Gondolin_winter_day"] = "town_ToscheStation_winter_day",
    ["Gondolin_winter_night"] = "town_ToscheStation_winter_night",
    ["MinasAnor_winter_day"] = "town_MosEisley_winter_day",
    ["MinasAnor_winter_night"] = "town_MosEisley_winter_night",
    ["Lothlorien_winter_day"] = "town_JawaCamp_winter_day",
    ["Lothlorien_winter_night"] = "town_JawaCamp_winter_night",
    ["Khazaddum_winter_day"] = "town_MosEspa_winter_day",
    ["Khazaddum_winter_night"] = "town_MosEspa_winter_night",
    ["jail_dungeon"] = "dungeon_JailEscapeTunnel",
    ["season_xmas_day"] = "festival_LifeDay_day",
    ["season_xmas_night"] = "festival_LifeDay_night",
    ["boss_BarrowDowns"] = "fight_SlugQueen",
    ["boss_ThePathsoftheDead"] = "fight_Vorta",
    ["boss_TheOrcCave"] = "fight_AYark",
    ["boss_TheHelcaraxe"] = "fight_Thorwing",
    ["boss_TheLandofRhun"] = "fight_UlgoTheBlack",
    ["boss_TheSandwormLair"] = "fight_WompRatKing",
    ["boss_TheOldForest"] = "fight_MoffJerjer",
    ["boss_TheHeartoftheEarth"] = "fight_ArPhaz",
    ["boss_TheMinesofMoria"] = "fight_WalkerOfTheOldMines",
    ["boss_CirithUngol"] = "fight_HeartOfTheSarlacc",
    ["boss_TheSmallWaterCave"] = "fight_BotchedExperiment",
    ["boss_Mirkwood"] = "fight_Saen",
    ["boss_DolGuldur"] = "fight_Tron",
    ["boss_SubmergedRuins"] = "fight_Dianoga",
    ["boss_Erebor"] = "fight_GoldenKrayt",
    ["boss_TheIllusoryCastle"] = "fight_CommanderInYellow",
    ["boss_TheSacredLandofMountains"] = "fight_Baff",
    ["boss_TheMaze"] = "fight_Sebulba",
    ["specialunique_Michael"] = "fight_MaceWindu",
    ["boss_BarrowDowns_slain"] = "victory_SlugQueen",
    ["boss_ThePathsoftheDead_slain"] = "victory_Vorta",
    ["boss_TheOrcCave_slain"] = "victory_AYark",
    ["boss_TheHelcaraxe_slain"] = "victory_Thorwing",
    ["boss_TheLandofRhun_slain"] = "victory_UlgoTheBlack",
    ["boss_TheSandwormLair_slain"] = "victory_WompRatKing",
    ["boss_TheOldForest_slain"] = "victory_MoffJerjer",
    ["boss_TheHeartoftheEarth_slain"] = "victory_ArPhaz",
    ["boss_TheMinesofMoria_slain"] = "victory_WalkerOfTheOldMines",
    ["boss_CirithUngol_slain"] = "victory_HeartOfTheSarlacc",
    ["boss_TheSmallWaterCave_slain"] = "victory_BotchedExperiment",
    ["boss_Mirkwood_slain"] = "victory_Saen",
    ["boss_DolGuldur_slain"] = "victory_Tron",
    ["boss_SubmergedRuins_slain"] = "victory_Dianoga",
    ["boss_Erebor_slain"] = "victory_GoldenKrayt",
    ["boss_TheIllusoryCastle_slain"] = "victory_CommanderInYellow",
    ["boss_TheSacredLandofMountains_slain"] = "victory_Baff",
    ["boss_TheMaze_slain"] = "victory_Sebulba",
    ["specialunique_Michael_slain"] = "victory_MaceWindu",
    ["Nazgul_Uvatha"] = "fight_SalaciousCrumb",
    ["Nazgul_Adunaphel"] = "fight_Zuckuss",
    ["Nazgul_Akhorahil"] = "fight_Greedo",
    ["Nazgul_Ren"] = "fight_IG88",
    ["Nazgul_Dwar"] = "fight_Dengar",
    ["Nazgul_Hoarmurath"] = "fight_Bossk",
    ["Nazgul_Khamul"] = "fight_Rancor",
    ["Nazgul_Witchking"] = "fight_BibFortuna",
    ["Nazgul_Uvatha_slain"] = "victory_SalaciousCrumb",
    ["Nazgul_Adunaphel_slain"] = "victory_Zuckuss",
    ["Nazgul_Akhorahil_slain"] = "victory_Greedo",
    ["Nazgul_Ren_slain"] = "victory_IG88",
    ["Nazgul_Dwar_slain"] = "victory_Dengar",
    ["Nazgul_Hoarmurath_slain"] = "victory_Bossk",
    ["Nazgul_Khamul_slain"] = "victory_Rancor",
    ["Nazgul_Witchking_slain"] = "victory_BibFortuna",
    ["event_Halloween_done"] = "victory_GreatHubbaGourd",
}
function get_music_name(idx)
    if audio_bgm[idx + 1] == nil then return "" end
--    if getn(audio_bgm) < idx then return "" end
    return (audio_bgm[idx + 1])
end
--just for do_cmd_options_mus_sdl():
function get_music_index(name)
    local i

    if audio_bgm_old[name] then name = audio_bgm_old[name] end
    for i = 1, getn(audio_bgm) do
        if audio_bgm[i] == name then
            return(i - 1)
        end
    end
    return (-1)
end
