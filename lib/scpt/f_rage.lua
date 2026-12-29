-- Rage: Sith only

FRFURY = add_spell {
	["name"] = 	"Fury",
	["name2"] = 	"Fury",
	["school"] = 	{SCHOOL_RAGE},
	["level"] = 	1,
	["mana"] = 	4,
	["mana_max"] = 	4,
	["fail"] = 	0,
	["spell"] = 	function()
			set_hero(Ind, randint(15) + 15 + get_level(Ind, FRFURY, 50))
	end,
	["info"] = 	function()
			return "dur "..(15 + get_level(Ind, FRFURY, 50)).."+d15"
	end,
	["desc"] = 	{
		"Anger drives out fear and steadies your hand.",
	}
}

FRSCARE = add_spell {
	["name"] = 	"Instill Fear",
	["name2"] = 	"Fear",
	["school"] = 	{SCHOOL_RAGE},
	["level"] = 	4,
	["mana"] = 	4,
	["mana_max"] = 	4,
	["fail"] = 	0,
	["spell"] = 	function()
			fire_ball(Ind, GF_TURN_ALL, 0, 8 + get_level(Ind, FRSCARE, 90), 2 + get_level(Ind, FRSCARE, 4), "glares at you")
	end,
	["info"] = 	function()
			return "power "..(8 + get_level(Ind, FRSCARE, 90)).." rad "..(2 + get_level(Ind, FRSCARE, 4))
	end,
	["bonus"] = 	"From level 10 on you feel no fear.",
	["desc"] = 	{
		"Sends enemies around you running.",
	}
}

function get_blood_cost()
	return 10 + player.mhp / 8
end
function get_blood_gain()
	return 8 + get_level(Ind, FRBLOOD, 70)
end

FRBLOOD = add_spell {
	["name"] = 	"Feed on Pain",
	["name2"] = 	"Pain",
	["school"] = 	{SCHOOL_RAGE},
	["level"] = 	10,
	["mana"] = 	0,
	["mana_max"] = 	0,
	["fail"] = 	-20,
	["spell"] = 	function()
			if player.chp <= get_blood_cost() + 10 then
				msg_print(Ind, "\255yYou are too badly hurt for that.")
				return 1
			end
			take_hit(Ind, get_blood_cost(), "hatred", 0)
			increase_mana(Ind, get_blood_gain())
	end,
	["info"] = 	function()
			return "health -"..get_blood_cost().." energy +"..get_blood_gain()
	end,
	["desc"] = 	{
		"Hurts you, and turns the pain into energy.",
	}
}

FRENDURE = add_spell {
	["name"] = 	"Hateful Endurance",
	["name2"] = 	"Endure",
	["school"] = 	{SCHOOL_RAGE},
	["level"] = 	16,
	["mana"] = 	16,
	["mana_max"] = 	16,
	["fail"] = 	-5,
	["spell"] = 	function()
			local dur = randint(10) + 15 + get_level(Ind, FRENDURE, 50)
			
			set_res_fear(Ind, dur)
			set_savingthrow(Ind, dur)
			set_tim_regen(Ind, dur, 10 + get_level(Ind, FRENDURE, 160), 0)
	end,
	["info"] = 	function()
			return "dur "..(15 + get_level(Ind, FRENDURE, 50)).."+d10"
	end,
	["desc"] = 	{
		"Too angry to die. You heal over time and resist mental attacks.",
	}
}

FRBERSERK = add_spell {
	["name"] = 	"Unleash Rage",
	["name2"] = 	"Rage",
	["school"] = 	{SCHOOL_RAGE},
	["level"] = 	26,
	["mana"] = 	28,
	["mana_max"] = 	28,
	["fail"] = 	-25,
	["spell"] = 	function()
			set_shero(Ind, 15 + randint(10) + get_level(Ind, FRBERSERK, 30))
			set_zeal(Ind, 10, 9 + randint(5) + get_level(Ind, FRBERSERK, 14))
	end,
	["info"] = 	function()
			return "dur "..(9 + get_level(Ind, FRBERSERK, 14)).."+d5, +1 attack"
	end,
	["bonus"] = 	"At level 40 your wounds close by themselves.",
	["desc"] = 	{
		"Wild, reckless attacks. You hit harder and more often,",
		"but leave yourself open.",
	}
}

FRTERROR = add_spell {
	["name"] = 	"Terrify the Room",
	["name2"] = 	"Terrify",
	["school"] = 	{SCHOOL_RAGE},
	["level"] = 	32,
	["mana"] = 	26,
	["mana_max"] = 	26,
	["fail"] = 	-30,
	["spell"] = 	function()
			project_los(Ind, GF_TERROR, 12 + get_level(Ind, FRTERROR, 130), "fills you with terror")
	end,
	["info"] = 	function()
			return "power "..(12 + get_level(Ind, FRTERROR, 130))
	end,
	["desc"] = 	{
		"Everyone you can see panics.",
	}
}
