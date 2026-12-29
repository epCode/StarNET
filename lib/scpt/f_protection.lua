-- Protection: Jedi only

FPBARRIER = add_spell {
	["name"] = 	"Force Barrier",
	["name2"] = 	"Barrier",
	["school"] = 	{SCHOOL_PROTECTION},
	["level"] = 	1,
	["mana"] = 	2,
	["mana_max"] = 	30,
	["fail"] = 	5,
	["spell"] = 	function()
			set_shield(Ind, randint(10) + 12 + get_level(Ind, FPBARRIER, 100), 6 + get_level(Ind, FPBARRIER, 34), 0, 0, 0)
	end,
	["info"] = 	function()
			return "dur "..(12 + get_level(Ind, FPBARRIER, 100)).."+d10 AC "..(6 + get_level(Ind, FPBARRIER, 34))
	end,
	["desc"] = 	{
		"Wraps you in a barrier that softens blows.",
	}
}

FPELEMENTS = add_spell {
	["name"] = 	"Endure Elements",
	["name2"] = 	"Endure",
	["school"] = 	{SCHOOL_PROTECTION},
	["level"] = 	7,
	["mana"] = 	6,
	["mana_max"] = 	6,
	["fail"] = 	0,
	["spell"] = 	function()
			local dur = randint(10) + 18 + get_level(Ind, FPELEMENTS, 50)
			
			set_oppose_fire(Ind, dur)
			set_oppose_cold(Ind, dur)
			fire_ball(Ind, GF_RESFIRE_PLAYER, 0, dur, 1, "")
			fire_ball(Ind, GF_RESCOLD_PLAYER, 0, dur, 1, "")
			if get_level(Ind, FPELEMENTS, 50) >= 10 then
				set_oppose_elec(Ind, dur)
				set_oppose_acid(Ind, dur)
				fire_ball(Ind, GF_RESELEC_PLAYER, 0, dur, 1, "")
				fire_ball(Ind, GF_RESACID_PLAYER, 0, dur, 1, "")
			end
			if get_level(Ind, FPELEMENTS, 50) >= 20 then
				set_oppose_pois(Ind, dur)
				fire_ball(Ind, GF_RESPOIS_PLAYER, 0, dur, 1, "")
			end
	end,
	["info"] = 	function()
			return "dur "..(18 + get_level(Ind, FPELEMENTS, 50)).."+d10"
	end,
	["desc"] = 	{
		"Fire and cold hurt you much less.",
		"At power 10 also lightning and acid, at power 20 also poison.",
		"Also protects players next to you.",
	}
}

FPWARD = add_spell {
	["name"] = 	"Repel Aggression",
	["name2"] = 	"Repel",
	["school"] = 	{SCHOOL_PROTECTION},
	["level"] = 	14,
	["mana"] = 	16,
	["mana_max"] = 	16,
	["fail"] = 	0,
	["spell"] = 	function()
			local dur = randint(15) + 10 + get_level(Ind, FPWARD, 50)
			
			set_protevil(Ind, dur, TRUE)
			set_savingthrow(Ind, dur)
	end,
	["info"] = 	function()
			return "dur "..(10 + get_level(Ind, FPWARD, 50)).."+d15"
	end,
	["desc"] = 	{
		"Villains struggle to get close enough to hit you,",
		"and you shrug off their tricks.",
	}
}

FPSHIELD = add_spell {
	["name"] = 	"Kinetic Shield",
	["name2"] = 	"KShield",
	["school"] = 	{SCHOOL_PROTECTION},
	["level"] = 	24,
	["mana"] = 	24,
	["mana_max"] = 	24,
	["fail"] = 	-20,
	["spell"] = 	function()
			set_kinetic_shield(Ind, 12 + 2 * get_level(Ind, FPSHIELD, 50) + randint(10))
	end,
	["info"] = 	function()
			return "dur "..(12 + 2 * get_level(Ind, FPSHIELD, 50)).."+d10"
	end,
	["bonus"] = 	"From level 30 on, droids often fail to touch you.",
	["desc"] = 	{
		"Stops about half of all blows and shots.",
	}
}

FPFIELD = add_spell {
	["name"] = 	"Force Field",
	["name2"] = 	"Field",
	["school"] = 	{SCHOOL_PROTECTION},
	["level"] = 	30,
	["mana"] = 	40,
	["mana_max"] = 	40,
	["fail"] = 	-25,
	["spell"] = 	function()
			warding_glyph(Ind)
	end,
	["info"] = 	function()
			return ""
	end,
	["bonus"] = 	"At level 40, Imperials often fail to touch you.",
	["desc"] = 	{
		"Leaves a standing field where you are.",
		"Enemies have to break it before they can step inside.",
	}
}

FPABSORB = add_spell {
	["name"] = 	"Energy Shield",
	["name2"] = 	"EShield",
	["school"] = 	{SCHOOL_PROTECTION},
	["level"] = 	36,
	["mana"] = 	50,
	["mana_max"] = 	50,
	["fail"] = 	-35,
	["spell"] = 	function()
			set_tim_manashield(Ind, randint(10) + 20 + get_level(Ind, FPABSORB, 75))
	end,
	["info"] = 	function()
			return "dur "..(20 + get_level(Ind, FPABSORB, 75)).."+d10"
	end,
	["bonus"] = 	"At level 50, all villains often fail to touch you.",
	["desc"] = 	{
		"Damage drains your energy instead of your health.",
	}
}
