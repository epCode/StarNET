-- Jedi Mastery: Jedi Masters only

JMABSORB = add_spell {
	["name"] = 	"Tutaminis",
	["name2"] = 	"Tutaminis",
	["school"] = 	{SCHOOL_JEDI_MASTERY},
	["level"] = 	20,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-67,
	["spell"] = 	function()
			local dur = randint(10) + 15 + get_level(Ind, JMABSORB, 60)
			
			do_divine_xtra_res(Ind, dur)
			set_oppose_fire(Ind, dur)
			set_oppose_cold(Ind, dur)
			set_oppose_elec(Ind, dur)
			set_oppose_acid(Ind, dur)
	end,
	["info"] = 	function()
			return "dur "..(15 + get_level(Ind, JMABSORB, 60)).."+d10"
	end,
	["desc"] = 	{
		"Catch energy with your bare hands.",
		"You resist all the elements and raw energy.",
	}
}

JMWAVE = add_spell {
	["name"] = 	"Force Wave",
	["name2"] = 	"FWave",
	["school"] = 	{SCHOOL_JEDI_MASTERY},
	["level"] = 	30,
	["mana"] = 	35,
	["mana_max"] = 	35,
	["fail"] = 	-90,
	["spell"] = 	function()
			fire_wave(Ind, GF_FORCE, 0, 90 + get_level(Ind, JMWAVE, 385), 1, 6 + get_level(Ind, JMWAVE, 5), 5, EFF_WAVE, " unleashes a wave of the Force for")
	end,
	["info"] = 	function()
			return "dam "..(90 + get_level(Ind, JMWAVE, 385)).." rad "..(6 + get_level(Ind, JMWAVE, 5))
	end,
	["desc"] = 	{
		"A huge wave of the Force rolls outward from you.",
	}
}

JMINSPIRE = add_spell {
	["name"] = 	"Inspire Allies",
	["name2"] = 	"Inspire",
	["school"] = 	{SCHOOL_JEDI_MASTERY},
	["level"] = 	36,
	["mana"] = 	40,
	["mana_max"] = 	40,
	["fail"] = 	-84,
	["spell"] = 	function()
			local dur = 20 + randint(10) + get_level(Ind, JMINSPIRE, 40)
			
			set_hero(Ind, dur)
			set_shield(Ind, dur, 20 + get_level(Ind, JMINSPIRE, 25), 0, 0, 0)
			fire_ball(Ind, GF_HERO_PLAYER, 0, dur, 4, "")
			fire_ball(Ind, GF_SHIELD_PLAYER, 0, dur, 4, "")
			fire_ball(Ind, GF_ZEAL_PLAYER, 0, 9 + get_level(Ind, JMINSPIRE, 8), 4, "")
	end,
	["info"] = 	function()
			return "dur "..(20 + get_level(Ind, JMINSPIRE, 40)).."+d10 rad 4"
	end,
	["desc"] = 	{
		"You and everyone near you fight harder and take less damage.",
	}
}

JMSERENITY = add_spell {
	["name"] = 	"Serenity",
	["name2"] = 	"Serenity",
	["school"] = 	{SCHOOL_JEDI_MASTERY},
	["level"] = 	46,
	["mana"] = 	90,
	["mana_max"] = 	90,
	["fail"] = 	-104,
	["spell"] = 	function()
			fire_ball(Ind, GF_HEAL_PLAYER, 0, 1024 + 300 + get_level(Ind, JMSERENITY, 500), 5, " fills you with calm.")
			set_confused(Ind, 0)
			set_poisoned(Ind, 0, 0)
			set_stun(Ind, 0)
			set_cut(Ind, 0, 0)
	end,
	["info"] = 	function()
			return "heal "..(300 + get_level(Ind, JMSERENITY, 500)).." rad 5"
	end,
	["bonus"] = 	"At level 40 sabotaged gear cannot harm you. At 50 you need no food.",
	["desc"] = 	{
		"A great wash of calm that heals you and everyone nearby.",
	}
}
