-- Sith Mastery: Sith Masters only

SMDRAIN = add_spell {
	["name"] = 	"Drain Life",
	["name2"] = 	"DrainLife",
	["school"] = 	{SCHOOL_SITH_MASTERY},
	["level"] = 	20,
	["mana"] = 	22,
	["mana_max"] = 	22,
	["fail"] = 	-67,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			drain_life(Ind, args.dir, 12 + get_level(Ind, SMDRAIN, 20))
			hp_player(Ind, player.ret_dam / 3, FALSE, FALSE)
			player.ret_dam = 0
	end,
	["info"] = 	function()
			return "drains "..(12 + get_level(Ind, SMDRAIN, 20)).."%, heals 1/3"
	end,
	["desc"] = 	{
		"Rips the life out of an enemy and heals you with it.",
	}
}

SMCRUSH = add_spell {
	["name"] = 	"Mass Crush",
	["name2"] = 	"MCrush",
	["school"] = 	{SCHOOL_SITH_MASTERY},
	["level"] = 	30,
	["mana"] = 	38,
	["mana_max"] = 	38,
	["fail"] = 	-90,
	["spell"] = 	function()
			project_los(Ind, GF_FORCE, 90 + get_level(Ind, SMCRUSH, 500), "crushes you")
	end,
	["info"] = 	function()
			return "dam "..(90 + get_level(Ind, SMCRUSH, 500))
	end,
	["desc"] = 	{
		"Crushes every enemy you can see.",
	}
}

SMSTORM = add_spell {
	["name"] = 	"Force Storm",
	["name2"] = 	"FStorm",
	["school"] = 	{SCHOOL_SITH_MASTERY},
	["level"] = 	36,
	["mana"] = 	55,
	["mana_max"] = 	55,
	["fail"] = 	-94,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			fire_cloud(Ind, GF_ELEC, args.dir, 110 + get_level(Ind, SMSTORM, 240), 3 + get_level(Ind, SMSTORM, 2), 8 + get_level(Ind, SMSTORM, 6), 9, " calls down a Force storm for")
	end,
	["info"] = 	function()
			return "dam "..(110 + get_level(Ind, SMSTORM, 240)).." rad "..(3 + get_level(Ind, SMSTORM, 2)).." dur "..(8 + get_level(Ind, SMSTORM, 6))
	end,
	["desc"] = 	{
		"A raging storm that keeps tearing at an area.",
	}
}

SMDARK = add_spell {
	["name"] = 	"Unlimited Power",
	["name2"] = 	"UPower",
	["school"] = 	{SCHOOL_SITH_MASTERY},
	["level"] = 	46,
	["mana"] = 	85,
	["mana_max"] = 	85,
	["fail"] = 	-104,
	["spell"] = 	function()
			fire_ball(Ind, GF_ELEC, 0, 380 + get_level(Ind, SMDARK, 700), 6, " screams with rage, blasting you for")
			set_fury(Ind, 12 + rand_int(6))
	end,
	["info"] = 	function()
			return "dam "..(380 + get_level(Ind, SMDARK, 700)).." rad 6"
	end,
	["bonus"] = 	"At level 50, time itself cannot hurt you.",
	["desc"] = 	{
		"Everything around you burns. Then you go berserk.",
	}
}
