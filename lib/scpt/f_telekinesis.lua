-- Telekinesis: move things, and enemies, with the Force

function get_push_dam(Ind, s)
	local lev = get_level(Ind, s, 50)

	if s == FPUSH_I then return 4 + lev / 3, 2 + (lev * 2) / 5 end
	if s == FPUSH_II then return 8 + (lev * 5) / 8, 6 + (lev * 2) / 5 end
	return 16 + (lev * 5) / 4, 10 + (lev * 2) / 5
end

FPUSH_I = add_spell {
	["name"] = 	"Force Push",
	["name2"] = 	"Push",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	1,
	["mana"] = 	3,
	["mana_max"] = 	3,
	["fail"] = 	5,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_bolt(Ind, GF_FORCE, args.dir, damroll(get_push_dam(Ind, FPUSH_I)), " pushes with the Force for")
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_push_dam(Ind, FPUSH_I)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"Shoves an enemy with the Force.",
	}
}

FPUSH_II = add_spell {
	["name"] = 	"Force Blast",
	["name2"] = 	"FBlast",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	20,
	["mana"] = 	10,
	["mana_max"] = 	10,
	["fail"] = 	-20,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_bolt(Ind, GF_FORCE, args.dir, damroll(get_push_dam(Ind, FPUSH_II)), " pushes with the Force for")
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_push_dam(Ind, FPUSH_II)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"A much harder shove that can knock an enemy senseless.",
	}
}

FPUSH_III = add_spell {
	["name"] = 	"Force Hammer",
	["name2"] = 	"FHammer",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	40,
	["mana"] = 	25,
	["mana_max"] = 	25,
	["fail"] = 	-75,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_bolt(Ind, GF_FORCE, args.dir, damroll(get_push_dam(Ind, FPUSH_III)), " pushes with the Force for")
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_push_dam(Ind, FPUSH_III)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"Slams an enemy with crushing force.",
	}
}

FUNLOCK = add_spell {
	["name"] = 	"Force Unlock",
	["name2"] = 	"Unlock",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	5,
	["mana"] = 	4,
	["mana_max"] = 	4,
	["fail"] = 	10,
	["spell"] = 	function()
			destroy_traps_touch(Ind, 1 + get_level(Ind, FUNLOCK, 4, 0))
	end,
	["info"] = 	function()
			return "rad "..(1 + get_level(Ind, FUNLOCK, 4, 0))
	end,
	["desc"] = 	{
		"Breaks traps and pops locks open without touching them.",
	}
}

FPULL = add_spell {
	["name"] = 	"Force Pull",
	["name2"] = 	"Pull",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	8,
	["mana"] = 	6,
	["mana_max"] = 	6,
	["fail"] = 	0,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			fire_bolt(Ind, GF_TELE_TO, args.dir, 0, " pulls you in with the Force")
	end,
	["info"] = 	function()
			return ""
	end,
	["desc"] = 	{
		"Yanks an enemy over to you.",
	}
}

FDEBRIS = add_spell {
	["name"] = 	"Throw Debris",
	["name2"] = 	"Debris",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	12,
	["mana"] = 	8,
	["mana_max"] = 	8,
	["fail"] = 	-5,
	["direction"] = TRUE,
	["ftk"] = 	2,
	["spell"] = 	function(args)
			fire_ball(Ind, GF_SHARDS, args.dir, 30 + get_level(Ind, FDEBRIS, 290), 2 + get_level(Ind, FDEBRIS, 2), " hurls debris for")
	end,
	["info"] = 	function()
			return "dam "..(30 + get_level(Ind, FDEBRIS, 290)).." rad "..(2 + get_level(Ind, FDEBRIS, 2))
	end,
	["desc"] = 	{
		"Picks up loose rock and scrap and hurls it at a group.",
	}
}

FTOSS = add_spell {
	["name"] = 	"Force Toss",
	["name2"] = 	"Toss",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	15,
	["mana"] = 	10,
	["mana_max"] = 	10,
	["fail"] = 	0,
	["spell"] = 	function()
			force_toss(Ind, 4 + get_level(Ind, FTOSS, 390, 0))
	end,
	["info"] = 	function()
			return "max wgt "..((4 + get_level(Ind, FTOSS, 390, 0)) / 10).." lb"
	end,
	["desc"] = 	{
		"Sends one of your items to another player, wherever they are.",
		"Aim at the player first. In a party of two it finds your friend by itself.",
	}
}

FREPULSE = add_spell {
	["name"] = 	"Repulse",
	["name2"] = 	"Repulse",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	26,
	["mana"] = 	18,
	["mana_max"] = 	18,
	["fail"] = 	-30,
	["ftk"] = 	2,
	["spell"] = 	function()
			fire_ball(Ind, GF_FORCE, 0, 80 + get_level(Ind, FREPULSE, 290), 2 + get_level(Ind, FREPULSE, 3), " repulses you with the Force for")
	end,
	["info"] = 	function()
			return "dam "..(80 + get_level(Ind, FREPULSE, 290)).." rad "..(2 + get_level(Ind, FREPULSE, 3))
	end,
	["desc"] = 	{
		"Throws back everything around you at once.",
	}
}

FSHATTER = add_spell {
	["name"] = 	"Ground Slam",
	["name2"] = 	"Slam",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	35,
	["mana"] = 	30,
	["mana_max"] = 	30,
	["fail"] = 	-40,
	["spell"] = 	function()
			earthquake(player.wpos, player.py, player.px, 2 + get_level(Ind, FSHATTER, 9))
	end,
	["info"] = 	function()
			return "rad "..(2 + get_level(Ind, FSHATTER, 9))
	end,
	["bonus"] = 	"At level 40, raw energy barely burns you.",
	["desc"] = 	{
		"Shakes the ground hard enough to bring walls down.",
	}
}
