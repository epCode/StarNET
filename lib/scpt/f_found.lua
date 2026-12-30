-- Techniques that can only be found (added on 2026-12-29). None of them is ever in a shop.
-- What they do is in src/server/powers.c: force_power(Ind, what, dir, a, b) returns FALSE if nothing happened.

FNLIFT = add_spell {
	["name"] = 	"Levitate Enemy",
	["name2"] = 	"Levitate",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	32,
	["mana"] = 	22,
	["mana_max"] = 	22,
	["fail"] = 	-30,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 1, args.dir, 5 + get_level(Ind, FNLIFT, 15), 2) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(5 + get_level(Ind, FNLIFT, 15)).." rad 2"
	end,
	["desc"] = 	{
		"Lifts a group of enemies off the ground. They can't move or hit,",
		"but they can still shoot. Strong ones come down sooner.",
	}
}

FNDISARM = add_spell {
	["name"] = 	"Disarm",
	["name2"] = 	"Disarm",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	36,
	["mana"] = 	14,
	["mana_max"] = 	14,
	["fail"] = 	-35,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 2, args.dir, 10 + get_level(Ind, FNDISARM, 40), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(10 + get_level(Ind, FNDISARM, 40))
	end,
	["desc"] = 	{
		"Tears the blaster out of an enemy's hands.",
		"He can't shoot for a while.",
	}
}

FNBOULDER = add_spell {
	["name"] = 	"Boulder Throw",
	["name2"] = 	"Boulder",
	["school"] = 	{SCHOOL_TELEKINESIS},
	["level"] = 	40,
	["mana"] = 	26,
	["mana_max"] = 	26,
	["fail"] = 	-45,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			if force_power(Ind, 3, args.dir, 200 + get_level(Ind, FNBOULDER, 700), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(200 + get_level(Ind, FNBOULDER, 700))
	end,
	["desc"] = 	{
		"Rips a rock out of the nearest wall and hurls it at one enemy.",
		"There has to be a wall close to you, and it gets a hole.",
	}
}

FNWALLRUN = add_spell {
	["name"] = 	"Wall Run",
	["name2"] = 	"WallRun",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	30,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-25,
	["spell"] = 	function(args)
			if force_power(Ind, 4, 0, 40 + get_level(Ind, FNWALLRUN, 80), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dur "..(40 + get_level(Ind, FNWALLRUN, 80))
	end,
	["desc"] = 	{
		"You can cross cliffs, mountains and chasms for a while.",
	}
}

FNRUSH = add_spell {
	["name"] = 	"Rush Through",
	["name2"] = 	"Rush",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	42,
	["mana"] = 	24,
	["mana_max"] = 	24,
	["fail"] = 	-45,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 5, args.dir, 4 + get_level(Ind, FNRUSH, 8), 120) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "range "..(4 + get_level(Ind, FNRUSH, 8))..", 1.2 strikes"
	end,
	["desc"] = 	{
		"Dash in a line through several enemies.",
		"You hit each one on the way with your weapon.",
	}
}

FNSLIPSTREAM = add_spell {
	["name"] = 	"Slipstream",
	["name2"] = 	"Slipstrm",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	46,
	["mana"] = 	45,
	["mana_max"] = 	45,
	["fail"] = 	-55,
	["spell"] = 	function(args)
			if force_power(Ind, 6, 0, 12 + get_level(Ind, FNSLIPSTREAM, 30), 10) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dur "..(12 + get_level(Ind, FNSLIPSTREAM, 30)).." speed+10"
	end,
	["desc"] = 	{
		"You and your party near you get much faster for a short time.",
	}
}

FNFLOW = add_spell {
	["name"] = 	"Evasive Flow",
	["name2"] = 	"Flow",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	50,
	["mana"] = 	30,
	["mana_max"] = 	30,
	["fail"] = 	-60,
	["spell"] = 	function(args)
			if force_power(Ind, 7, 0, 6 + get_level(Ind, FNFLOW, 16), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dur "..(6 + get_level(Ind, FNFLOW, 16))
	end,
	["desc"] = 	{
		"You dodge three of four attacks and shots,",
		"but you can't attack while it lasts.",
	}
}

FNMASSSLOW = add_spell {
	["name"] = 	"Force Mass Slow",
	["name2"] = 	"MassSlow",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	72,
	["mana"] = 	60,
	["mana_max"] = 	60,
	["fail"] = 	-85,
	["spell"] = 	function(args)
			if force_power(Ind, 8, 0, 10, 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "speed-10"
	end,
	["desc"] = 	{
		"Everybody in sight becomes much slower.",
		"Strong enemies shake a part of it off.",
	}
}

FNREFLEXES = add_spell {
	["name"] = 	"Perfect Reflexes",
	["name2"] = 	"Reflexes",
	["school"] = 	{SCHOOL_FORCE_SPEED},
	["level"] = 	88,
	["mana"] = 	80,
	["mana_max"] = 	80,
	["fail"] = 	-95,
	["spell"] = 	function(args)
			if force_power(Ind, 9, 0, 8 + get_level(Ind, FNREFLEXES, 20), 20) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dur "..(8 + get_level(Ind, FNREFLEXES, 20)).." speed+20"
	end,
	["desc"] = 	{
		"Extreme speed for a few turns.",
		"Afterwards you are slow and tired.",
	}
}

FNNOISE = add_spell {
	["name"] = 	"Distant Noise",
	["name2"] = 	"Noise",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	30,
	["mana"] = 	10,
	["mana_max"] = 	10,
	["fail"] = 	-20,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 10, args.dir, 8 + get_level(Ind, FNNOISE, 16), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(8 + get_level(Ind, FNNOISE, 16))
	end,
	["desc"] = 	{
		"Enemies leave their posts and walk to the spot you point at.",
		"Those who fight you already don't fall for it so easily.",
	}
}

FNSLEEP = add_spell {
	["name"] = 	"Deep Sleep",
	["name2"] = 	"DeepSlp",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	40,
	["mana"] = 	32,
	["mana_max"] = 	32,
	["fail"] = 	-40,
	["spell"] = 	function(args)
			if force_power(Ind, 11, 0, 30 + get_level(Ind, FNSLEEP, 120), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "power "..(30 + get_level(Ind, FNSLEEP, 120))
	end,
	["desc"] = 	{
		"Puts everybody in sight to sleep.",
		"Blaster noise doesn't wake them.",
	}
}

FNTURNCOAT = add_spell {
	["name"] = 	"Turncoat",
	["name2"] = 	"Turncoat",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	46,
	["mana"] = 	26,
	["mana_max"] = 	26,
	["fail"] = 	-50,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 12, args.dir, 15 + get_level(Ind, FNTURNCOAT, 50), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(15 + get_level(Ind, FNTURNCOAT, 50))
	end,
	["desc"] = 	{
		"One enemy attacks his own friends for a while.",
	}
}

FNDOUBLE = add_spell {
	["name"] = 	"Phantom Double",
	["name2"] = 	"Double",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	52,
	["mana"] = 	40,
	["mana_max"] = 	40,
	["fail"] = 	-60,
	["spell"] = 	function(args)
			if force_power(Ind, 13, 0, 10 + get_level(Ind, FNDOUBLE, 30), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(10 + get_level(Ind, FNDOUBLE, 30))
	end,
	["desc"] = 	{
		"A false copy of you appears where you stand.",
		"Most enemies attack it instead of you.",
	}
}

FNFORGET = add_spell {
	["name"] = 	"Erase Memory",
	["name2"] = 	"EraseMem",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	58,
	["mana"] = 	38,
	["mana_max"] = 	38,
	["fail"] = 	-65,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 14, args.dir, 40 + get_level(Ind, FNFORGET, 120), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "power "..(40 + get_level(Ind, FNFORGET, 120))
	end,
	["desc"] = 	{
		"An enemy forgets all of his special powers, for good.",
		"He still knows how to use a blaster.",
	}
}

FNPANIC = add_spell {
	["name"] = 	"Panic",
	["name2"] = 	"Panic",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	64,
	["mana"] = 	42,
	["mana_max"] = 	42,
	["fail"] = 	-75,
	["spell"] = 	function(args)
			if force_power(Ind, 15, 0, 10 + get_level(Ind, FNPANIC, 30), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(10 + get_level(Ind, FNPANIC, 30))
	end,
	["desc"] = 	{
		"Everybody in sight runs away.",
		"While they run they take 30% more damage.",
	}
}

FNWILLS = add_spell {
	["name"] = 	"Battle of Wills",
	["name2"] = 	"Wills",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	74,
	["mana"] = 	30,
	["mana_max"] = 	30,
	["fail"] = 	-85,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 16, args.dir, 0, 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "until you act"
	end,
	["desc"] = 	{
		"Freezes one enemy, even a named one, for as long as you",
		"do nothing else. It costs energy every turn.",
	}
}

FNCROWD = add_spell {
	["name"] = 	"Command the Crowd",
	["name2"] = 	"Command",
	["school"] = 	{SCHOOL_MIND_TRICKS},
	["level"] = 	90,
	["mana"] = 	110,
	["mana_max"] = 	110,
	["fail"] = 	-95,
	["spell"] = 	function(args)
			if force_power(Ind, 17, 0, 10 + get_level(Ind, FNCROWD, 40), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(10 + get_level(Ind, FNCROWD, 40))
	end,
	["desc"] = 	{
		"All weak-minded enemies in sight fight for you for a short time.",
	}
}

FNWEAKNESS = add_spell {
	["name"] = 	"Read Weakness",
	["name2"] = 	"ReadWeak",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	34,
	["mana"] = 	10,
	["mana_max"] = 	10,
	["fail"] = 	-20,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 18, args.dir, 0, 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam +15%"
	end,
	["desc"] = 	{
		"Shows what an enemy resists.",
		"From then on you do more damage to him.",
	}
}

FNMACHINES = add_spell {
	["name"] = 	"Sense Machines",
	["name2"] = 	"Machines",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	38,
	["mana"] = 	14,
	["mana_max"] = 	14,
	["fail"] = 	-30,
	["spell"] = 	function(args)
			if force_power(Ind, 19, 0, 10 + get_level(Ind, FNMACHINES, 20), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "rad "..(10 + get_level(Ind, FNMACHINES, 20))
	end,
	["desc"] = 	{
		"Feel every droid and every trap near you, through walls.",
	}
}

FNSHATTER = add_spell {
	["name"] = 	"Shatterpoint",
	["name2"] = 	"Shatter",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	44,
	["mana"] = 	22,
	["mana_max"] = 	22,
	["fail"] = 	-40,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 20, args.dir, 0, 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "next hit x2.5"
	end,
	["desc"] = 	{
		"Find the weak point. Your next hit on this enemy",
		"does two and a half times as much damage.",
	}
}

FNHOARD = add_spell {
	["name"] = 	"Study the Hoard",
	["name2"] = 	"Hoard",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	54,
	["mana"] = 	50,
	["mana_max"] = 	50,
	["fail"] = 	-50,
	["spell"] = 	function(args)
			if force_power(Ind, 21, 0, 0, 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return ""
	end,
	["desc"] = 	{
		"You learn everything about all that you carry",
		"and all that lies on the floor in sight.",
	}
}

FNSUNDJEM = add_spell {
	["name"] = 	"Sun Djem",
	["name2"] = 	"SunDjem",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	38,
	["mana"] = 	18,
	["mana_max"] = 	18,
	["fail"] = 	-35,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if not has_saber(Ind) then return 1 end
			if force_power(Ind, 22, args.dir, 0, 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "1 strike"
	end,
	["desc"] = 	{
		"One strike at an enemy next to you that cuts his blaster in half.",
		"He can never shoot it again.",
	}
}

FNWHIRL = add_spell {
	["name"] = 	"Whirlwind Cut",
	["name2"] = 	"Whirl",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	46,
	["mana"] = 	24,
	["mana_max"] = 	24,
	["fail"] = 	-50,
	["spell"] = 	function(args)
			if not has_saber(Ind) then return 1 end
			if force_power(Ind, 23, 0, 100 + get_level(Ind, FNWHIRL, 100), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return (100 + get_level(Ind, FNWHIRL, 100)).."% strike"
	end,
	["desc"] = 	{
		"One spin that hits everybody next to you.",
	}
}

FNCUT = add_spell {
	["name"] = 	"Cut Through",
	["name2"] = 	"CutThru",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	52,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-40,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if not has_saber(Ind) then return 1 end
			if force_power(Ind, 24, args.dir, 3, 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "depth 3"
	end,
	["desc"] = 	{
		"Melts a way through doors and walls with the blade.",
	}
}

FNTWIN = add_spell {
	["name"] = 	"Twin Throw",
	["name2"] = 	"TwinThr",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	60,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-55,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			if not has_saber(Ind) then return 1 end
			if force_power(Ind, 25, args.dir, get_sthrow_range(Ind), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "2x 1.5 strikes, range "..get_sthrow_range(Ind)
	end,
	["desc"] = 	{
		"Throws both of your lightsabers in two different arcs.",
		"Needs one in each hand.",
	}
}

FNORBIT = add_spell {
	["name"] = 	"Orbiting Blade",
	["name2"] = 	"Orbit",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	70,
	["mana"] = 	45,
	["mana_max"] = 	45,
	["fail"] = 	-70,
	["spell"] = 	function(args)
			if not has_saber(Ind) then return 1 end
			if force_power(Ind, 26, 0, 4 + get_level(Ind, FNORBIT, 10), 75) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "sec "..(4 + get_level(Ind, FNORBIT, 10))..", 0.75 strikes"
	end,
	["desc"] = 	{
		"Your spinning lightsaber circles around you and cuts everybody",
		"close, twice a second. Until it is back you can't fight or block.",
	}
}

FNCLEANSE = add_spell {
	["name"] = 	"Cleanse the Group",
	["name2"] = 	"Cleanse",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	30,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-20,
	["spell"] = 	function(args)
			if force_power(Ind, 27, 0, 0, 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "rad 5"
	end,
	["desc"] = 	{
		"Cures poison, cuts, stun and confusion for you",
		"and everybody near you.",
	}
}

FNPULSE = add_spell {
	["name"] = 	"Steady Pulse",
	["name2"] = 	"Pulse",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	34,
	["mana"] = 	30,
	["mana_max"] = 	30,
	["fail"] = 	-30,
	["spell"] = 	function(args)
			if force_power(Ind, 28, 0, 100 + get_level(Ind, FNPULSE, 200), 40 + get_level(Ind, FNPULSE, 160)) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "heal "..((40 + get_level(Ind, FNPULSE, 160)) / 10).." dur "..(100 + get_level(Ind, FNPULSE, 200))
	end,
	["desc"] = 	{
		"Slow healing that lasts very long.",
	}
}

FNWARD = add_spell {
	["name"] = 	"Barrier Wall",
	["name2"] = 	"BarrWall",
	["school"] = 	{SCHOOL_PROTECTION},
	["level"] = 	46,
	["mana"] = 	70,
	["mana_max"] = 	70,
	["fail"] = 	-55,
	["spell"] = 	function(args)
			if force_power(Ind, 29, 0, 10 + get_level(Ind, FNWARD, 26), 3) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(10 + get_level(Ind, FNWARD, 26)).." rad 3"
	end,
	["desc"] = 	{
		"A ring of pure Force around you. Who is inside stays inside.",
		"Nobody and nothing gets in from outside: no enemies, no shots,",
		"no powers. Nobody can teleport in, or take you out.",
	}
}

FNRETRI = add_spell {
	["name"] = 	"Retribution",
	["name2"] = 	"Retrib",
	["school"] = 	{SCHOOL_JEDI_MASTERY},
	["level"] = 	80,
	["mana"] = 	110,
	["mana_max"] = 	110,
	["fail"] = 	-94,
	["spell"] = 	function(args)
			if force_power(Ind, 30, 0, 5 + get_level(Ind, FNRETRI, 25), 5) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "turns "..(5 + get_level(Ind, FNRETRI, 25)).." rad 5"
	end,
	["desc"] = 	{
		"For a few turns, all damage aimed at you is stored and not taken.",
		"Then all of it is spread evenly over the enemies around you.",
	}
}

FNSTATIC = add_spell {
	["name"] = 	"Static Field",
	["name2"] = 	"Static",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	32,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-30,
	["spell"] = 	function(args)
			if force_power(Ind, 31, 0, 20 + get_level(Ind, FNSTATIC, 40), 30 + get_level(Ind, FNSTATIC, 140)) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(30 + get_level(Ind, FNSTATIC, 140)).." dur "..(20 + get_level(Ind, FNSTATIC, 40))
	end,
	["desc"] = 	{
		"Shocks everybody who stands next to you, every turn.",
	}
}

FNFORK = add_spell {
	["name"] = 	"Forked Lightning",
	["name2"] = 	"Forked",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	44,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-50,
	["direction"] = TRUE,
	["ftk"] = 	2,
	["spell"] = 	function(args)
			if force_power(Ind, 32, args.dir, 170 + get_level(Ind, FNFORK, 520), 3) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(170 + get_level(Ind, FNFORK, 520)).." x3"
	end,
	["desc"] = 	{
		"One bolt splits and hits three enemies.",
	}
}

FNORB = add_spell {
	["name"] = 	"Ball Lightning",
	["name2"] = 	"BallLtng",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	50,
	["mana"] = 	34,
	["mana_max"] = 	34,
	["fail"] = 	-60,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 33, args.dir, 110 + get_level(Ind, FNORB, 300), 14) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(110 + get_level(Ind, FNORB, 300)).." a step"
	end,
	["desc"] = 	{
		"A slow ball that drifts forward and shocks everything",
		"it passes.",
	}
}

FNCHARGE = add_spell {
	["name"] = 	"Charged Blade",
	["name2"] = 	"ChrgBlde",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	56,
	["mana"] = 	40,
	["mana_max"] = 	40,
	["fail"] = 	-60,
	["spell"] = 	function(args)
			if force_power(Ind, 34, 0, 30 + get_level(Ind, FNCHARGE, 60), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dur "..(30 + get_level(Ind, FNCHARGE, 60))
	end,
	["desc"] = 	{
		"Your weapon does lightning damage too.",
	}
}

FNFENCE = add_spell {
	["name"] = 	"Lightning Fence",
	["name2"] = 	"Fence",
	["school"] = 	{SCHOOL_LIGHTNING},
	["level"] = 	62,
	["mana"] = 	48,
	["mana_max"] = 	48,
	["fail"] = 	-70,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 35, args.dir, 130 + get_level(Ind, FNFENCE, 300), 10 + get_level(Ind, FNFENCE, 20)) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(130 + get_level(Ind, FNFENCE, 300)).." dur "..(10 + get_level(Ind, FNFENCE, 20))
	end,
	["desc"] = 	{
		"A line of lightning on the ground that burns",
		"whoever crosses it.",
	}
}

FNSUFFOCATE = add_spell {
	["name"] = 	"Slow Suffocation",
	["name2"] = 	"Suffocate",
	["school"] = 	{SCHOOL_CHOKE},
	["level"] = 	68,
	["mana"] = 	46,
	["mana_max"] = 	46,
	["fail"] = 	-80,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 36, args.dir, 60 + get_level(Ind, FNSUFFOCATE, 200), 12) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(60 + get_level(Ind, FNSUFFOCATE, 200)).." and rising"
	end,
	["desc"] = 	{
		"Chokes an enemy, and goes on when he hides behind a wall.",
		"Gets worse every turn. Does nothing to droids.",
	}
}

FNHEART = add_spell {
	["name"] = 	"Stop the Heart",
	["name2"] = 	"StopHrt",
	["school"] = 	{SCHOOL_CHOKE},
	["level"] = 	88,
	["mana"] = 	90,
	["mana_max"] = 	90,
	["fail"] = 	-95,
	["direction"] = TRUE,
	["spell"] = 	function(args)
			if force_power(Ind, 37, args.dir, 500 + get_level(Ind, FNHEART, 900), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(500 + get_level(Ind, FNHEART, 900)).." or death"
	end,
	["desc"] = 	{
		"Kills a weaker living enemy outright.",
		"Strong and named ones only get hurt.",
	}
}

FNRECKLESS = add_spell {
	["name"] = 	"Reckless Fury",
	["name2"] = 	"Reckless",
	["school"] = 	{SCHOOL_RAGE},
	["level"] = 	40,
	["mana"] = 	22,
	["mana_max"] = 	22,
	["fail"] = 	-40,
	["spell"] = 	function(args)
			if force_power(Ind, 38, 0, 8 + get_level(Ind, FNRECKLESS, 24), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dur "..(8 + get_level(Ind, FNRECKLESS, 24))
	end,
	["desc"] = 	{
		"Your blows do double damage, but so does",
		"everything that hits you.",
	}
}

FNHATE = add_spell {
	["name"] = 	"Consumed by Hate",
	["name2"] = 	"Consumed",
	["school"] = 	{SCHOOL_RAGE},
	["level"] = 	92,
	["mana"] = 	100,
	["mana_max"] = 	100,
	["fail"] = 	-95,
	["spell"] = 	function(args)
			if force_power(Ind, 39, 0, 8 + get_level(Ind, FNHATE, 40), 0) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dur "..(8 + get_level(Ind, FNHATE, 40))
	end,
	["desc"] = 	{
		"Three times as many blows, but nothing can heal you and you can't",
		"teleport until it ends. Then you are tired.",
	}
}

FNDRAINALL = add_spell {
	["name"] = 	"Drain the Room",
	["name2"] = 	"DrainRoom",
	["school"] = 	{SCHOOL_SITH_MASTERY},
	["level"] = 	66,
	["mana"] = 	60,
	["mana_max"] = 	60,
	["fail"] = 	-94,
	["spell"] = 	function(args)
			if force_power(Ind, 40, 0, 70 + get_level(Ind, FNDRAINALL, 350), 4) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(70 + get_level(Ind, FNDRAINALL, 350)).." each, heals 1/4"
	end,
	["desc"] = 	{
		"Takes life from every living enemy in sight and heals you.",
	}
}

FNDESTRUCT = add_spell {
	["name"] = 	"Force Destruction",
	["name2"] = 	"Destruct",
	["school"] = 	{SCHOOL_SITH_MASTERY},
	["level"] = 	80,
	["mana"] = 	95,
	["mana_max"] = 	95,
	["fail"] = 	-100,
	["direction"] = TRUE,
	["ftk"] = 	2,
	["spell"] = 	function(args)
			if force_power(Ind, 41, args.dir, 650 + get_level(Ind, FNDESTRUCT, 1400), 5) == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "dam "..(650 + get_level(Ind, FNDESTRUCT, 1400)).." rad 5"
	end,
	["desc"] = 	{
		"A ball of dark energy with an enormous blast.",
	}
}
