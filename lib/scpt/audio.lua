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
    "town_dungeon",
    "Bree",
    "Gondolin",
    "MinasAnor",
    "Lothlorien",
    "Khazaddum",

    "Valinor",

    "wilderness_generic_day",
    "wilderness_generic_night",--10

    "dungeon_generic",
    "dungeon_generic_nodeath",
    "dungeon_generic_ironman",
    "dungeon_generic_forcedownhellish",

    "TheTrainingTower",
    "BarrowDowns",
    "Mordor",
    "ThePathsoftheDead",
    "Angband",

    "TheOrcCave",--20
    "MountDoom",
    "NetherRealm",
    "TheHelcaraxe",
    "TheLandofRhun",
    "TheSandwormLair",
    "TheHallsofMandos",
    "TheOldForest",
    "TheHeartoftheEarth",
    "TheMinesofMoria",
    "CirithUngol",--30
    "TheSmallWaterCave",
    "Mirkwood",
    "DeathFate",
    "DolGuldur",
    "SubmergedRuins",
    "Erebor",
    "TheIllusoryCastle",
    "TheSacredLandofMountains",
    "TheMaze",

    "boss_specialunique",--40
    "boss_dungeon",
    "boss_Nazgul",
    "boss_Sauron",
    "boss_Morgoth",
    "boss_ZuAon",

    "feeling_Terrifying",

    "event_Highlander_deathmatch",
    "event_ArenaMonsterChallenge",

    "town_generic_night",
    "Bree_night",--50
    "Gondolin_night",
    "MinasAnor_night",
    "Lothlorien_night",
    "Khazaddum_night",

    "event_Halloween",
    "TheCloudPlanes",

    "Menegroth",
    "Nargothrond",

    "title",
    "account",--60
    "tomb",

    "event_Highlander_dungeon",
    "event_Highlander_dungeon_final",
    "event_DungeonKeeper",
    "event_DungeonKeeper_final",
    "event_PvP_arena",
    "event_Xmas",

    "tavern_town_generic",
    "tavern_town_generic_night",
    "tavern_Bree",--70
    "tavern_Bree_night",
    "tavern_Gondolin",
    "tavern_Gondolin_night",
    "tavern_MinasAnor",
    "tavern_MinasAnor_night",
    "tavern_Lothlorien",
    "tavern_Lothlorien_night",
    "tavern_Khazaddum",
    "tavern_Khazaddum_night",
    "tavern_town_dungeon",--80
    "tavern_Menegroth",
    "tavern_Nargothrond",

    "season_halloween",
    "season_xmas",
    "season_newyearseve",

    "sickbay",
    "jail",
    "winner",
    "ghost",
    "dungeonboss_slain",--90
    "Sauron_slain",
    "ZuAon_slain",

    "store_town",
    "store_blackmarket",
    "store_dungeon",
    "store_casino",
    "store_service",
    "extra",
    "misc",

    "specialunique_slain",--100
    "Nazgul_slain",
    "all_Nazgul_slain",
    "tomb_insanity",
    "wilderness_spring_day",
    "wilderness_spring_night",
    "wilderness_summer_day",
    "wilderness_summer_night",
    "wilderness_autumn_day",
    "wilderness_autumn_night",
    "wilderness_winter_day",--110
    "wilderness_winter_night",

    "wilderness_grass_day",
    "wilderness_grass_night",
    "wilderness_forest_day",
    "wilderness_forest_night",
    "wilderness_mountain_day",
    "wilderness_mountain_night",
    "wilderness_ocean_day",
    "wilderness_ocean_night",
    "wilderness_lake_day",--120
    "wilderness_lake_night",
    "wilderness_swamp_day",
    "wilderness_swamp_night",
    "wilderness_waste_day",
    "wilderness_waste_night",
    "wilderness_desert_day",
    "wilderness_desert_night",
    "wilderness_icywaste_day",
    "wilderness_icywaste_night",

    "town_generic_spring_day",--130
    "town_generic_spring_night",
    "Bree_spring_day",
    "Bree_spring_night",
    "Gondolin_spring_day",
    "Gondolin_spring_night",
    "MinasAnor_spring_day",
    "MinasAnor_spring_night",
    "Lothlorien_spring_day",
    "Lothlorien_spring_night",
    "Khazaddum_spring_day",--140
    "Khazaddum_spring_night",

    "town_generic_summer_day",
    "town_generic_summer_night",
    "Bree_summer_day",
    "Bree_summer_night",
    "Gondolin_summer_day",
    "Gondolin_summer_night",
    "MinasAnor_summer_day",
    "MinasAnor_summer_night",
    "Lothlorien_summer_day",--150
    "Lothlorien_summer_night",
    "Khazaddum_summer_day",
    "Khazaddum_summer_night",

    "town_generic_autumn_day",
    "town_generic_autumn_night",
    "Bree_autumn_day",
    "Bree_autumn_night",
    "Gondolin_autumn_day",
    "Gondolin_autumn_night",
    "MinasAnor_autumn_day",--160
    "MinasAnor_autumn_night",
    "Lothlorien_autumn_day",
    "Lothlorien_autumn_night",
    "Khazaddum_autumn_day",
    "Khazaddum_autumn_night",

    "town_generic_winter_day",
    "town_generic_winter_night",
    "Bree_winter_day",
    "Bree_winter_night",
    "Gondolin_winter_day",--170
    "Gondolin_winter_night",
    "MinasAnor_winter_day",
    "MinasAnor_winter_night",
    "Lothlorien_winter_day",
    "Lothlorien_winter_night",
    "Khazaddum_winter_day",
    "Khazaddum_winter_night",

    "jail_dungeon",
    "meta",
    "season_xmas_day",
    "season_xmas_night",

    "boss_BarrowDowns",--182
    "boss_ThePathsoftheDead",
    "boss_TheOrcCave",
    "boss_TheHelcaraxe",
    "boss_TheLandofRhun",
    "boss_TheSandwormLair",
    "boss_TheOldForest",
    "boss_TheHeartoftheEarth",
    "boss_TheMinesofMoria",--190
    "boss_CirithUngol",
    "boss_TheSmallWaterCave",
    "boss_Mirkwood",
    "boss_DolGuldur",
    "boss_SubmergedRuins",
    "boss_Erebor",
    "boss_TheIllusoryCastle",
    "boss_TheSacredLandofMountains",
    "boss_TheMaze",
    "boss_TheCloudPlanes",--200

    "specialunique_Michael",
    "specialunique_TikSrvzllat",
    "specialunique_Bahamut",
    "specialunique_Hellraiser",
    "specialunique_Dor",--205

    "boss_BarrowDowns_slain",
    "boss_ThePathsoftheDead_slain",
    "boss_TheOrcCave_slain",
    "boss_TheHelcaraxe_slain",
    "boss_TheLandofRhun_slain",--210
    "boss_TheSandwormLair_slain",
    "boss_TheOldForest_slain",
    "boss_TheHeartoftheEarth_slain",
    "boss_TheMinesofMoria_slain",
    "boss_CirithUngol_slain",
    "boss_TheSmallWaterCave_slain",
    "boss_Mirkwood_slain",
    "boss_DolGuldur_slain",
    "boss_SubmergedRuins_slain",
    "boss_Erebor_slain",--220
    "boss_TheIllusoryCastle_slain",
    "boss_TheSacredLandofMountains_slain",
    "boss_TheMaze_slain",
    "boss_TheCloudPlanes_slain",

    "specialunique_Michael_slain",
    "specialunique_TikSrvzllat_slain",
    "specialunique_Bahamut_slain",
    "specialunique_Hellraiser_slain",
    "specialunique_Dor_slain",

    "Nazgul_Uvatha",--230
    "Nazgul_Adunaphel",
    "Nazgul_Akhorahil",
    "Nazgul_Ren",
    "Nazgul_Ji",
    "Nazgul_Dwar",
    "Nazgul_Hoarmurath",
    "Nazgul_Khamul",
    "Nazgul_Witchking",

    "Nazgul_Uvatha_slain",
    "Nazgul_Adunaphel_slain",--240
    "Nazgul_Akhorahil_slain",
    "Nazgul_Ren_slain",
    "Nazgul_Ji_slain",
    "Nazgul_Dwar_slain",
    "Nazgul_Hoarmurath_slain",
    "Nazgul_Khamul_slain",
    "Nazgul_Witchking_slain",

    "event_Halloween_done",--248
}
function get_music_name(idx)
    if audio_bgm[idx + 1] == nil then return "" end
--    if getn(audio_bgm) < idx then return "" end
    return (audio_bgm[idx + 1])
end
--just for do_cmd_options_mus_sdl():
function get_music_index(name)
    local i

    for i = 1, getn(audio_bgm) do
        if audio_bgm[i] == name then
            return(i - 1)
        end
    end
    return (-1)
end
