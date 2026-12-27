-- Healing: Jedi only

function get_fheal_percents(limit_lev)
	local perc

	perc = get_level(Ind, FHEAL_I, 31)
	if limit_lev ~= 0 then
		if perc > (limit_lev * 3) / 5 then
			perc = (limit_lev * 3) / 5 + (perc - (limit_lev * 3) / 5) / 3
		end
	end
	return 25 + perc
end
function get_fheal_cap(limit_lev)
	local pow

	pow = ((10 + get_level(Ind, FHEAL_I, 417)) * (get_level(Ind, FHEAL_I, 417) + 209)) / 1562 + 1
	if limit_lev ~= 0 then
		if pow > limit_lev * 3 then
			pow = limit_lev * 3 + (pow - limit_lev * 3) / 3
		end
	end

	pow = (pow * 5) / 2
	if pow > 400 then pow = 400 end
	return pow
end
function get_fheal_power(limit_lev)
	local pow, cap

	pow = player.mhp * get_fheal_percents(limit_lev) / 100
	cap = get_fheal_cap(limit_lev)
	if pow > cap then pow = cap end
	return pow
end

FCURE = add_spell {
	["name"] = 	"Purge Toxins",
	["name2"] = 	"Purge",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	1,
	["mana"] = 	4,
	["mana_max"] = 	4,
	["fail"] = 	10,
	["spell"] = 	function()
			set_poisoned(Ind, 0, 0)
			set_cut(Ind, 0, 0)
			set_diseased(Ind, 0, 0)
			fire_ball(Ind, GF_CURE_PLAYER, 0, 1 + 2 + 8, 1, " concentrates on your wounds.")
	end,
	["info"] = 	function()
			return ""
	end,
	["desc"] = 	{
		"Cures poison, sickness and bleeding.",
		"***Also helps players next to you***",
	}
}

FHEAL_I = add_spell {
	["name"] = 	"Soothe Wounds",
	["name2"] = 	"Soothe",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	3,
	["mana"] = 	8,
	["mana_max"] = 	8,
	["fail"] = 	10,
	["spell"] = 	function()
			fire_ball(Ind, GF_HEAL_PLAYER, 0, 1024 + get_fheal_power(8), 1, " heals your wounds.")
	end,
	["info"] = 	function()
			return "heal "..get_fheal_percents(8).."% (max "..get_fheal_cap(8)..") = "..get_fheal_power(8)
	end,
	["desc"] = 	{
		"Heals part of your health, up to a limit that grows with skill.",
		"***Also heals players next to you for 3/4 of the amount***",
	}
}

__lua_HHEALING = FHEAL_I
__lua_HEALING_I = FHEAL_I

FHEAL_II = add_spell {
	["name"] = 	"Heal Wounds",
	["name2"] = 	"Heal",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	18,
	["mana"] = 	25,
	["mana_max"] = 	25,
	["fail"] = 	-10,
	["spell"] = 	function()
			fire_ball(Ind, GF_HEAL_PLAYER, 0, 1024 + get_fheal_power(25), 1, " heals your wounds.")
	end,
	["info"] = 	function()
			return "heal "..get_fheal_percents(25).."% (max "..get_fheal_cap(25)..") = "..get_fheal_power(25)
	end,
	["desc"] = 	{
		"Heals part of your health, up to a limit that grows with skill.",
		"***Also heals players next to you for 3/4 of the amount***",
	}
}

FHEAL_III = add_spell {
	["name"] = 	"Restore Health",
	["name2"] = 	"Restore",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	39,
	["mana"] = 	60,
	["mana_max"] = 	60,
	["fail"] = 	-60,
	["spell"] = 	function()
			fire_ball(Ind, GF_HEAL_PLAYER, 0, 1024 + get_fheal_power(0), 1, " heals your wounds.")
	end,
	["info"] = 	function()
			return "heal "..get_fheal_percents(0).."% (max "..get_fheal_cap(0)..") = "..get_fheal_power(0)
	end,
	["desc"] = 	{
		"Heals part of your health, up to a limit that grows with skill.",
		"***Also heals players next to you for 3/4 of the amount***",
	}
}

FCALM = add_spell {
	["name"] = 	"Clear the Mind",
	["name2"] = 	"ClearMind",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	10,
	["mana"] = 	12,
	["mana_max"] = 	12,
	["fail"] = 	0,
	["spell"] = 	function()
			set_confused(Ind, 0)
			set_afraid(Ind, 0)
			set_image(Ind, 0)
			set_blind(Ind, 0)
			set_stun(Ind, 0)
			heal_insanity(Ind, 15 + get_level(Ind, FCALM, 65))
	end,
	["info"] = 	function()
			return "sanity +"..(15 + get_level(Ind, FCALM, 65))
	end,
	["desc"] = 	{
		"Shakes off fear, confusion, blindness and stun.",
		"Also heals some of your sanity.",
	}
}

FTRANCE = add_spell {
	["name"] = 	"Healing Trance",
	["name2"] = 	"Trance",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	22,
	["mana"] = 	20,
	["mana_max"] = 	20,
	["fail"] = 	-10,
	["spell"] = 	function()
			set_tim_regen(Ind, randint(10) + 8 + get_level(Ind, FTRANCE, 50), 20 + get_level(Ind, FTRANCE, 220), 0)
	end,
	["info"] = 	function()
			return "dur "..(8 + get_level(Ind, FTRANCE, 50)).."+d10"
	end,
	["desc"] = 	{
		"Your wounds keep closing by themselves for a while.",
	}
}

FRESTORE = add_spell {
	["name"] = 	"Restore the Body",
	["name2"] = 	"Body",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	28,
	["mana"] = 	45,
	["mana_max"] = 	45,
	["fail"] = 	-20,
	["spell"] = 	function()
			do_res_stat(Ind, A_STR)
			do_res_stat(Ind, A_CON)
			do_res_stat(Ind, A_DEX)
			do_res_stat(Ind, A_WIS)
			do_res_stat(Ind, A_INT)
			do_res_stat(Ind, A_CHR)
			restore_level(Ind)
	end,
	["info"] = 	function()
			return ""
	end,
	["desc"] = 	{
		"Repairs lost attributes and lost experience.",
	}
}

function get_frevive_loss()
	return 41 - get_level(Ind, FREVIVE, 30)
end

FREVIVE = add_spell {
	["name"] = 	"Revive Ally",
	["name2"] = 	"Revive",
	["school"] = 	{SCHOOL_HEALING},
	["level"] = 	30,
	["mana"] = 	100,
	["mana_max"] = 	100,
	["fail"] = 	20,
	["spell"] = 	function()
			fire_ball(Ind, GF_RESURRECT_PLAYER, 0, get_frevive_loss(), 1, " revives you!")
	end,
	["info"] = 	function()
			return "exp -"..get_frevive_loss().."%"
	end,
	["desc"] = 	{
		"Revives a fallen player whose med drone is right next to you.",
		"The higher your skill, the less experience they lose.",
	}
}
