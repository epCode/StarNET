-- Lightning: Sith only

function get_shock_dam(Ind, s)
	local lev = get_level(Ind, s, 50)

	if s == FLSHOCK_I then return 4 + lev / 3, 5 + lev / 5 end
	if s == FLSHOCK_II then return 9 + lev / 2, 9 + (lev * 3) / 10 end
	return 18 + (lev * 11) / 10, 14 + (lev * 2) / 3
end

FLSHOCK_I = add_spell {
	["name"] = 	"Shock",
	["name2"] = 	"Shock",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	1,
	["mana"] = 	3,
	["mana_max"] = 	3,
	["fail"] = 	5,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_bolt_or_beam(Ind, get_level(Ind, FLSHOCK_I, 50), GF_ELEC, args.dir, damroll(get_shock_dam(Ind, FLSHOCK_I)), " blasts you with lightning for")
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_shock_dam(Ind, FLSHOCK_I)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"A crackling jolt from your fingertips.",
		"It sometimes arcs through everyone in line.",
	}
}

FLSHOCK_II = add_spell {
	["name"] = 	"Force Lightning",
	["name2"] = 	"Lightning",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	18,
	["mana"] = 	9,
	["mana_max"] = 	9,
	["fail"] = 	-15,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_bolt_or_beam(Ind, get_level(Ind, FLSHOCK_II, 50), GF_ELEC, args.dir, damroll(get_shock_dam(Ind, FLSHOCK_II)), " blasts you with lightning for")
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_shock_dam(Ind, FLSHOCK_II)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"A steady stream of lightning.",
		"It sometimes arcs through everyone in line.",
	}
}

FLSHOCK_III = add_spell {
	["name"] = 	"Lightning Strike",
	["name2"] = 	"LStrike",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	38,
	["mana"] = 	24,
	["mana_max"] = 	24,
	["fail"] = 	-65,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_bolt_or_beam(Ind, get_level(Ind, FLSHOCK_III, 50), GF_ELEC, args.dir, damroll(get_shock_dam(Ind, FLSHOCK_III)), " blasts you with lightning for")
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_shock_dam(Ind, FLSHOCK_III)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"All your hate in a single, blinding bolt.",
		"It sometimes arcs through everyone in line.",
	}
}

FLCHAIN = add_spell {
	["name"] = 	"Chain Lightning",
	["name2"] = 	"Chain",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	12,
	["mana"] = 	8,
	["mana_max"] = 	8,
	["fail"] = 	-5,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_beam(Ind, GF_ELEC, args.dir, 25 + get_level(Ind, FLCHAIN, 285), " arcs lightning through you for")
	end,
	["info"] = 	function()
			return "dam "..(25 + get_level(Ind, FLCHAIN, 285))
	end,
	["desc"] = 	{
		"Jumps from one enemy to the next.",
	}
}

FLBURST = add_spell {
	["name"] = 	"Lightning Burst",
	["name2"] = 	"LBurst",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	24,
	["mana"] = 	16,
	["mana_max"] = 	16,
	["fail"] = 	-25,
	["direction"] = TRUE,
	["ftk"] = 	2,
	["spell"] = 	function(args)
			fire_ball(Ind, GF_ELEC, args.dir, 110 + get_level(Ind, FLBURST, 340), 2 + get_level(Ind, FLBURST, 3), " bursts lightning over you for")
	end,
	["info"] = 	function()
			return "dam "..(110 + get_level(Ind, FLBURST, 340)).." rad "..(2 + get_level(Ind, FLBURST, 3))
	end,
	["bonus"] = 	"From level 30 on, electricity barely bothers you.",
	["desc"] = 	{
		"Lightning explodes over a whole group.",
	}
}

FLSTORM = add_spell {
	["name"] = 	"Living Storm",
	["name2"] = 	"LStorm",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	30,
	["mana"] = 	22,
	["mana_max"] = 	22,
	["fail"] = 	-25,
	["spell"] = 	function()
			set_tim_thunder(Ind, randint(10) + 15 + get_level(Ind, FLSTORM, 25), 5 + get_level(Ind, FLSTORM, 14), 14 + get_level(Ind, FLSTORM, 90))
	end,
	["info"] = 	function()
			return "dam "..(5 + get_level(Ind, FLSTORM, 14)).."d"..(14 + get_level(Ind, FLSTORM, 90)).." dur "..(15 + get_level(Ind, FLSTORM, 25)).."+d10"
	end,
	["desc"] = 	{
		"Lightning crackles around you and strikes enemies by itself.",
	}
}
