-- Force Speed: move faster than anyone should

FLEAP = add_spell {
	["name"] = 	"Force Leap",
	["name2"] = 	"Leap",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	2,
	["mana"] = 	3,
	["mana_max"] = 	3,
	["fail"] = 	10,
	["spell"] = 	function()
			local dist = 6 + get_level(Ind, FLEAP, 6)
			
			teleport_player(Ind, dist, TRUE)
	end,
	["info"] = 	function()
			return "distance "..(6 + get_level(Ind, FLEAP, 6))
	end,
	["desc"] = 	{
		"A quick jump out of harm's way.",
	}
}

__lua_BLINK = FLEAP

FDASH = add_spell {
	["name"] = 	"Force Dash",
	["name2"] = 	"Dash",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	10,
	["mana"] = 	12,
	["mana_max"] = 	12,
	["fail"] = 	30,
	["spell"] = 	function()
			local dist = 100 + get_level(Ind, FDASH, 100)
			
			teleport_player(Ind, dist, FALSE)
	end,
	["info"] = 	function()
			return "distance "..(100 + get_level(Ind, FDASH, 100))
	end,
	["desc"] = 	{
		"You blur, and are suddenly far away.",
	}
}

FJUMP = add_spell {
	["name"] = 	"Force Jump",
	["name2"] = 	"Jump",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	14,
	["mana"] = 	10,
	["mana_max"] = 	10,
	["fail"] = 	0,
	["spell"] = 	function()
			set_tim_lev(Ind, randint(10) + 8 + get_level(Ind, FJUMP, 30))
	end,
	["info"] = 	function()
			return "dur "..(8 + get_level(Ind, FJUMP, 30)).."+d10"
	end,
	["bonus"] = 	"From level 20 on you always land on your feet.",
	["desc"] = 	{
		"Long, floating jumps carry you over water, lava and rough ground.",
	}
}

FSPEED = add_spell {
	["name"] = 	"Burst of Speed",
	["name2"] = 	"Speed",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	16,
	["mana"] = 	30,
	["mana_max"] = 	30,
	["fail"] = 	-5,
	["spell"] = 	function()
			local s
			
			s = (get_level(Ind, FSPEED, 50) + 2) / 3
			if s > 12 then s = get_level(Ind, FSPEED, 14)
			elseif s > 10 then s = 10
			end
			
			set_fast(Ind, 10 + randint(10) + get_level(Ind, FSPEED, 50), s)
			fire_ball(Ind, GF_SPEED_PLAYER, 0, s, 2, "")
	end,
	["info"] = 	function()
			local s
			
			s = (get_level(Ind, FSPEED, 50) + 2) / 3
			if s > 12 then s = get_level(Ind, FSPEED, 14)
			elseif s > 10 then s = 10
			end
			
			return "dur "..(10 + get_level(Ind, FSPEED, 50)).."+d10 speed "..s
	end,
	["desc"] = 	{
		"You move much faster for a while.",
		"Also speeds up nearby party members.",
	}
}

FCHARGE = add_spell {
	["name"] = 	"Force Charge",
	["name2"] = 	"Charge",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	20,
	["mana"] = 	14,
	["mana_max"] = 	14,
	["fail"] = 	-15,
	["spell"] = 	function()
			do_autokinesis_to(Ind, 20 + get_level(Ind, FCHARGE, 150))
	end,
	["info"] = 	function()
			return "range "..(20 + get_level(Ind, FCHARGE, 150))
	end,
	["desc"] = 	{
		"Rushes you right up to your target.",
	}
}

FSLOW = add_spell {
	["name"] = 	"Slow Enemies",
	["name2"] = 	"SlowAll",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	28,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-25,
	["spell"] = 	function()
			project_los(Ind, GF_OLD_SLOW, 10 + get_level(Ind, FSLOW, 120), "slows you down with the Force")
	end,
	["info"] = 	function()
			return "power "..(10 + get_level(Ind, FSLOW, 120))
	end,
	["bonus"] = 	"At level 45 you glide over the ground. At 50 nobody throws you around.",
	["desc"] = 	{
		"Drags at everyone in sight until they can barely keep up.",
	}
}
