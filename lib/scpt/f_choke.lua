-- Choke: Sith only

function get_choke_dam(Ind, s)
	local lev = get_level(Ind, s, 50)

	if s == FCCHOKE_I then return 5 + lev / 3, 5 + lev / 5 end
	return 11 + (lev * 13) / 20, 10 + lev / 3
end

FCCHOKE_I = add_spell {
	["name"] = 	"Force Choke",
	["name2"] = 	"Choke",
	["school"] = 	{SCHOOL_CHOKE},
	["level"] = 	1,
	["mana"] = 	4,
	["mana_max"] = 	4,
	["fail"] = 	5,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_DISP_LIVING, args.dir, damroll(get_choke_dam(Ind, FCCHOKE_I)), " chokes you for")
			if has_passive(Ind, TIGHT_GRIP) == 1 then fire_grid_bolt(Ind, GF_OLD_SLOW, args.dir, 40 + player.lev, "") end
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_choke_dam(Ind, FCCHOKE_I)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"Squeezes an enemy's throat from across the room.",
		"Does nothing to droids or anything else that does not breathe.",
	}
}

FCCHOKE_II = add_spell {
	["name"] = 	"Force Strangle",
	["name2"] = 	"Strangle",
	["school"] = 	{SCHOOL_CHOKE},
	["level"] = 	22,
	["mana"] = 	12,
	["mana_max"] = 	12,
	["fail"] = 	-20,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_DISP_LIVING, args.dir, damroll(get_choke_dam(Ind, FCCHOKE_II)), " chokes you for")
			if has_passive(Ind, TIGHT_GRIP) == 1 then fire_grid_bolt(Ind, GF_OLD_SLOW, args.dir, 40 + player.lev, "") end
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_choke_dam(Ind, FCCHOKE_II)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"A much tighter grip.",
		"Does nothing to droids or anything else that does not breathe.",
	}
}

FCHOLD = add_spell {
	["name"] = 	"Hold in Place",
	["name2"] = 	"Hold",
	["school"] = 	{SCHOOL_CHOKE},
	["level"] = 	9,
	["mana"] = 	8,
	["mana_max"] = 	8,
	["fail"] = 	0,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_OLD_SLEEP, args.dir, 10 + get_level(Ind, FCHOLD, 120), "freezes you in place")
			fire_grid_bolt(Ind, GF_OLD_SLOW, args.dir, 10 + get_level(Ind, FCHOLD, 120), "")
	end,
	["info"] = 	function()
			return "power "..(10 + get_level(Ind, FCHOLD, 120))
	end,
	["desc"] = 	{
		"Freezes one enemy in place until something hurts them,",
		"and leaves them slow afterwards.",
	}
}

FCCRUSH = add_spell {
	["name"] = 	"Force Crush",
	["name2"] = 	"Crush",
	["school"] = 	{SCHOOL_CHOKE},
	["level"] = 	30,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-35,
	["direction"] = TRUE,
	["ftk"] = 	2,
	["spell"] = 	function(args)
			fire_ball(Ind, GF_FORCE, args.dir, 130 + get_level(Ind, FCCRUSH, 390), 1, " crushes you for")
			if has_passive(Ind, TIGHT_GRIP) == 1 then fire_grid_bolt(Ind, GF_OLD_SLOW, args.dir, 40 + player.lev, "") end
	end,
	["info"] = 	function()
			return "dam "..(130 + get_level(Ind, FCCRUSH, 390)).." rad 1"
	end,
	["desc"] = 	{
		"Crumples an enemy like a ration tin. Works on droids too.",
	}
}

FCALL = add_spell {
	["name"] = 	"Strangle the Room",
	["name2"] = 	"Room",
	["school"] = 	{SCHOOL_CHOKE},
	["level"] = 	38,
	["mana"] = 	45,
	["mana_max"] = 	45,
	["fail"] = 	-50,
	["spell"] = 	function()
			project_los(Ind, GF_DISP_LIVING, 60 + get_level(Ind, FCALL, 300), "strangles you")
			if has_passive(Ind, TIGHT_GRIP) == 1 then project_los(Ind, GF_OLD_SLOW, 40 + player.lev, "") end
	end,
	["info"] = 	function()
			return "dam "..(60 + get_level(Ind, FCALL, 300))
	end,
	["desc"] = 	{
		"Chokes every living enemy you can see.",
	}
}
