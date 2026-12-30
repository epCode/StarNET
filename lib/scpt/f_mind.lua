-- Mind Tricks: these are not the droids you are looking for

-- Weak Minds makes all of them stronger
function mind_pow(Ind, x)
	if has_passive(Ind, WEAK_MINDS) == 1 then return (x * 14) / 10 end
	return x
end

function get_mindblast_dam(Ind, s)
	local lev = get_level(Ind, s, 50)

	if s == MTBLAST_I then return 3 + (lev * 2) / 5, 5 + lev / 4 end
	return 9 + (lev * 7) / 10, 8 + (lev * 2) / 5
end

MTCONFUSE = add_spell {
	["name"] = 	"Confuse",
	["name2"] = 	"Confuse",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	1,
	["mana"] = 	3,
	["mana_max"] = 	3,
	["fail"] = 	5,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_OLD_CONF, args.dir, mind_pow(Ind, 8 + get_level(Ind, MTCONFUSE, 110)), "clouds your mind")
	end,
	["info"] = 	function()
			return "power "..(8 + get_level(Ind, MTCONFUSE, 110))
	end,
	["desc"] = 	{
		"Clouds one enemy's mind so they stumble around.",
	}
}

MTSLEEP = add_spell {
	["name"] = 	"Go Home and Rest",
	["name2"] = 	"Rest",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	4,
	["mana"] = 	5,
	["mana_max"] = 	5,
	["fail"] = 	10,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_OLD_SLEEP, args.dir, mind_pow(Ind, 8 + get_level(Ind, MTSLEEP, 90)), "waves a hand at you")
	end,
	["info"] = 	function()
			return "power "..(8 + get_level(Ind, MTSLEEP, 90))
	end,
	["desc"] = 	{
		"Suggests to an enemy that they would like a nap.",
	}
}

MTBLAST_I = add_spell {
	["name"] = 	"Mind Probe",
	["name2"] = 	"Probe",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	7,
	["mana"] = 	5,
	["mana_max"] = 	5,
	["fail"] = 	0,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_PSI, args.dir, damroll(get_mindblast_dam(Ind, MTBLAST_I)), " assaults your mind for")
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_mindblast_dam(Ind, MTBLAST_I)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"Pushes painfully into an enemy's mind.",
		"Has no effect on droids and other mindless things.",
	}
}

MTBLAST_II = add_spell {
	["name"] = 	"Mind Spike",
	["name2"] = 	"Spike",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	25,
	["mana"] = 	14,
	["mana_max"] = 	14,
	["fail"] = 	-25,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_PSI, args.dir, damroll(get_mindblast_dam(Ind, MTBLAST_II)), " assaults your mind for")
	end,
	["info"] = 	function()
			local x, y
			
			x, y = get_mindblast_dam(Ind, MTBLAST_II)
			return "dam "..x.."d"..y
	end,
	["desc"] = 	{
		"Drives a spike of pain into an enemy's mind.",
		"Has no effect on droids and other mindless things.",
	}
}

MTSILENCE = add_spell {
	["name"] = 	"Break Concentration",
	["name2"] = 	"Break",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	12,
	["mana"] = 	18,
	["mana_max"] = 	18,
	["fail"] = 	0,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_SILENCE, args.dir, get_level(Ind, MTSILENCE, 63) + ((4 + get_level(Ind, MTSILENCE, 4)) * 100), "")
	end,
	["info"] = 	function()
			return "power "..(get_level(Ind, MTSILENCE, 63)).." dur "..(4 + get_level(Ind, MTSILENCE, 4))
	end,
	["desc"] = 	{
		"Stops an enemy from using their own powers for a while.",
	}
}

MTCROWD = add_spell {
	["name"] = 	"Confuse the Crowd",
	["name2"] = 	"Crowd",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	18,
	["mana"] = 	14,
	["mana_max"] = 	14,
	["fail"] = 	-15,
	["spell"] = 	function()
			project_los(Ind, GF_OLD_CONF, mind_pow(Ind, 8 + get_level(Ind, MTCROWD, 110)), "clouds your mind")
	end,
	["info"] = 	function()
			return "power "..(8 + get_level(Ind, MTCROWD, 110))
	end,
	["desc"] = 	{
		"Clouds the mind of everyone you can see.",
	}
}

MTCLOAK = add_spell {
	["name"] = 	"Force Cloak",
	["name2"] = 	"Cloak",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	22,
	["mana"] = 	24,
	["mana_max"] = 	24,
	["fail"] = 	-20,
	["spell"] = 	function()
			set_invis(Ind, randint(20) + 15 + get_level(Ind, MTCLOAK, 50), 20 + get_level(Ind, MTCLOAK, 50))
	end,
	["info"] = 	function()
			return "dur "..(15 + get_level(Ind, MTCLOAK, 50)).."+d20 power "..(20 + get_level(Ind, MTCLOAK, 50))
	end,
	["desc"] = 	{
		"Makes others look right past you.",
	}
}

MTCHARM = add_spell {
	["name"] = 	"You Are Not Needed",
	["name2"] = 	"NotNeeded",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	33,
	["mana"] = 	6,
	["mana_max"] = 	6,
	["fail"] = 	-50,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			fire_grid_bolt(Ind, GF_CHARMIGNORE, args.dir, mind_pow(Ind, 10 + get_level(Ind, MTCHARM, 150)), "waves a hand at you")
	end,
	["info"] = 	function()
			return "power "..(10 + get_level(Ind, MTCHARM, 150))
	end,
	["desc"] = 	{
		"Convinces an enemy to ignore you completely.",
		"Holding on to them slowly drains your energy.",
	}
}

MTRELEASE = add_spell {
	["name"] = 	"Release Minds",
	["name2"] = 	"Release",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	33,
	["mana"] = 	0,
	["mana_max"] = 	0,
	["fail"] = 	-99,
	["spell"] = 	function()
			do_mstopcharm(Ind)
	end,
	["info"] = 	function()
			return ""
	end,
	["desc"] = 	{
		"Lets go of every mind you are holding.",
	}
}
