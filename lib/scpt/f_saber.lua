-- Lightsaber: needs a lightsaber in your hand. The Forms are not part of the Force any more.

-- Lightsabers use item type 24
function has_saber(Ind)
	if player.inventory[1 + INVEN_WIELD].tval == 24 or player.inventory[2 + INVEN_WIELD].tval == 24 then return 1 end
	msg_print(Ind, "\255yYou need to be holding a lightsaber.")
	return nil
end

-- Powers that have to wait while your lightsaber is still flying (Saber Throw)
function needs_saber(s)
	if s == SFTHROW or s == FNSUNDJEM or s == FNWHIRL or s == FNCUT or s == FNTWIN or s == FNORBIT or s == FNRUSH then return 1 end
	return 0
end

SFLIGHT = add_spell {
	["name"] = 	"Ignite",
	["name2"] = 	"Ignite",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	1,
	["mana"] = 	2,
	["mana_max"] = 	2,
	["fail"] = 	0,
	["spell"] = 	function()
			lite_area(Ind, 5 + get_level(Ind, SFLIGHT, 50), 2 + get_level(Ind, SFLIGHT, 6))
			if get_level(Ind, SFLIGHT, 50) > 3 then
				lite_room(Ind, player.wpos, player.py, player.px)
			end
	end,
	["info"] = 	function()
			return "rad "..(2 + get_level(Ind, SFLIGHT, 6))
	end,
	["desc"] = 	{
		"Lights up the area with the glow of your blade.",
	}
}

SFSHIICHO = add_spell {
	["name"] = 	"Form I: Shii-Cho",
	["name2"] = 	"Shii-Cho",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	3,
	["mana"] = 	5,
	["mana_max"] = 	5,
	["fail"] = 	0,
	["gone"] = 	1, -- a lightsaber form now, see forms.c
	["spell"] = 	function()
			if not has_saber(Ind) then return 1 end
			player.blessed_power = 6 + get_level(Ind, SFSHIICHO, 12)
			set_blessed(Ind, 12 + randint(12) + get_level(Ind, SFSHIICHO, 40), TRUE)
	end,
	["info"] = 	function()
			return "AC+"..(6 + get_level(Ind, SFSHIICHO, 12)).." dur "..(12 + get_level(Ind, SFSHIICHO, 40)).."+d12"
	end,
	["desc"] = 	{
		"The basic form. You defend better and hit more often.",
	}
}

-- In grids: 6 as soon as you can learn it, 18 at level 50. Potency helps too. 18 is the limit for everything that flies.
function get_sthrow_range(Ind)
	local r = 6 + get_level(Ind, SFTHROW, 14, 0)

	if r > 18 then r = 18 end
	return r
end

SFTHROW = add_spell {
	["name"] = 	"Saber Throw",
	["name2"] = 	"SThrow",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	8,
	["mana"] = 	7,
	["mana_max"] = 	7,
	["fail"] = 	-5,
	["direction"] = TRUE,
	["ftk"] = 	1,
	["spell"] = 	function(args)
			if not has_saber(Ind) then return 1 end
			-- The flight and the damage are in saber.c
			if throw_saber(Ind, args.dir, get_sthrow_range(Ind), " throws a lightsaber for") == FALSE then return 1 end
	end,
	["info"] = 	function()
			return "1.5 strikes, range "..get_sthrow_range(Ind)
	end,
	["desc"] = 	{
		"Throws your spinning lightsaber past your target, through everyone",
		"in its way. At a wall or the end of its range it curves back to you",
		"and can hit everyone once more. Each time your target takes 1.5",
		"normal strikes, everyone else half of that. The range grows with",
		"your level. Until it is back you can't fight, block or deflect.",
	}
}

SFSORESU = add_spell {
	["name"] = 	"Form III: Soresu",
	["name2"] = 	"Soresu",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	18,
	["mana"] = 	16,
	["mana_max"] = 	16,
	["fail"] = 	-15,
	["gone"] = 	1, -- a lightsaber form now, see forms.c
	["spell"] = 	function()
			if not has_saber(Ind) then return 1 end
			set_tim_reflect(Ind, randint(8) + 16 + get_level(Ind, SFSORESU, 40))
	end,
	["info"] = 	function()
			return "dur "..(16 + get_level(Ind, SFSORESU, 40)).."+d8"
	end,
	["desc"] = 	{
		"Pure defense. Blaster bolts bounce off your blade.",
	}
}

SFATARU = add_spell {
	["name"] = 	"Form IV: Ataru",
	["name2"] = 	"Ataru",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	28,
	["mana"] = 	28,
	["mana_max"] = 	28,
	["fail"] = 	-30,
	["gone"] = 	1, -- a lightsaber form now, see forms.c
	["spell"] = 	function()
			if not has_saber(Ind) then return 1 end
			set_zeal(Ind, 10, 9 + randint(5) + get_level(Ind, SFATARU, 12))
	end,
	["info"] = 	function()
			return "dur "..(9 + get_level(Ind, SFATARU, 12)).."+d5, +1 attack"
	end,
	["desc"] = 	{
		"Fast and acrobatic. You get one more attack each turn.",
	}
}

SFDJEMSO = add_spell {
	["name"] = 	"Form V: Djem So",
	["name2"] = 	"Djem So",
	["school"] = 	{SCHOOL_SABER},
	["level"] = 	38,
	["mana"] = 	40,
	["mana_max"] = 	40,
	["fail"] = 	-45,
	["gone"] = 	1, -- a lightsaber form now, see forms.c
	["priority"] = 	5,
	["spell"] = 	function()
			if not has_saber(Ind) then return 1 end
			set_saber_guard(Ind, 10 + 2 * get_level(Ind, SFDJEMSO, 30) + randint(10))
			set_zeal(Ind, 20, 9 + randint(5) + get_level(Ind, SFDJEMSO, 12))
	end,
	["info"] = 	function()
			return "dur "..(10 + 2 * get_level(Ind, SFDJEMSO, 30)).."+d10, +2 attacks"
	end,
	["desc"] = 	{
		"Turns every block into an attack.",
		"Stops about half of all blows and gives you two more attacks.",
	}
}
