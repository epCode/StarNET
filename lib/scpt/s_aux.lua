-- $Id: s_aux.lua,v 1.25 2007/12/28 16:44:42 cblue Exp $
-- Server side functions to help with spells, do not touch
--

__schools = {}
__schools_num = 0

__tmp_spells = {}
__tmp_spells_num = 0

-- define get_check2() for older clients
if rawget(globals(), "get_check2") == nil then
	function get_check2(prompt, defaultyes)
		return get_check(prompt)
	end
end


-- TomeNET additional
-- Get the amount of mana(or power) needed
function need_direction(s)
	return spell(s).direction
end

function need_item(s)
	return spell(s).item
end



function add_school(s)
	__schools[__schools_num] = s

	__schools_num = __schools_num + 1
	return (__schools_num - 1)
end

function finish_school(i)
	local s

	s = __schools[i]
	assert(s.name, "No school name!")
	assert(s.skill, "No school skill!")
	new_school(i, s.name, s.skill)
end

function add_spell(s)
	__tmp_spells[__tmp_spells_num] = s

	__tmp_spells_num = __tmp_spells_num + 1
	return (__tmp_spells_num - 1)
end

function finish_spell(must_i)
	local i, s

	s = __tmp_spells[must_i]

	assert(s.name, "No spell name!")
	assert(s.name2, "No short name!")
	assert(s.school, "No spell school!")
	assert(s.level, "No spell level!")
	assert(s.mana, "No spell mana!")
	if not s.mana_max then s.mana_max = s.mana end
	assert(s.fail, "No spell failure rate!")
	assert(s.spell, "No spell function!")
	assert(s.info, "No spell info!")
	assert(s.desc, "No spell desc!")
	if not s.direction then s.direction = FALSE end
	if not s.item then s.item = -1 end

	i = new_spell(must_i, s.name)
	assert(i == must_i, "ACK ! i != must_i ! please contact the maintainer")
	if type(s.school) == "number" then __spell_school[i] = {s.school}
	else __spell_school[i] = s.school end
	spell(i).mana = s.mana
	spell(i).mana_max = s.mana_max
	spell(i).fail = s.fail
	spell(i).skill_level = s.level
	if type(s.spell_power) == "number" then
		spell(i).spell_power = s.spell_power
	else
		spell(i).spell_power = 1
	end
	__spell_spell[i] = s.spell
	__spell_name2[i] = s.name2
	__spell_info[i] = s.info
	__spell_desc[i] = s.desc
	return i
end

-- Creates the school books array
__spell_spell = {}
__spell_name2 = {}
__spell_info = {}
__spell_desc = {}
__spell_school = {}

-- Find a spell by name
function find_spell(name)
	local i

	i = 0
	while (i < __tmp_spells_num) do
		if __tmp_spells[i].name == name then return i end
		i = i + 1
	end
	return -1
end
-- How strong is a technique? It grows with the character, quickly at first and then slower: force_curve() in common.c.
-- (see lua_get_level() in lua_bind.c, for the server and for the client)
function get_level(i, s, max, min)
	if not max then max = 50 end
	if not min then min = 1 end
	return lua_get_level(i, s, 0, max, min, 0)
end

-- ===================================================================
-- Learning techniques of the Force from holocrons. Both the server and the client use these rules.

-- 0 = everybody who can use the Force, 1 = Jedi, 2 = Sith
function learn_side(s)
	local t = __spell_school[s][1]

	if t == SCHOOL_HEALING or t == SCHOOL_PROTECTION or t == SCHOOL_JEDI_MASTERY then return 1 end
	if t == SCHOOL_LIGHTNING or t == SCHOOL_CHOKE or t == SCHOOL_RAGE or t == SCHOOL_SITH_MASTERY then return 2 end
	return 0
end

-- Passive powers are never switched on. They are just there, once you know them. (0 or 1)
function is_passive(s)
	if __tmp_spells[s].passive then return 1 end
	return 0
end
-- Techniques that no longer exist, but keep their number
function is_gone(s)
	if __tmp_spells[s].gone then return 1 end
	return 0
end
-- 2 = passive, 1 = gone, 0 = something that you use
function power_kind(s)
	return is_passive(s) * 2 + is_gone(s)
end
-- Does this passive work right now? (For the server and the client. 's' may be -1.)
function has_passive(i, s)
	if s >= 0 and lua_passive(i, s) >= 50 then return 1 end
	return 0
end
-- An Adventurer has only room for so many of them
ADVENTURER_PASSIVES = 5
function passives_known(i)
	local n, k

	n = 0
	k = 0
	while n < __tmp_spells_num do
		if __tmp_spells[n].passive and lua_force_knows(i, n) == 1 then k = k + 1 end
		n = n + 1
	end
	return k
end

-- From which level on? The base level may be up to twice your own.
function learn_level(s)
	return (spell(s).skill_level + 1) / 2
end

-- How many skill points does it take? (Only for holocrons from shops and loot. What you learn in a temple is free.)
function learn_cost(i, s)
	local ply, cost

	if i ~= 0 then ply = players(i) else ply = player end

	cost = 1 + spell(s).skill_level / 20
	-- Those who don't live for the Force have a harder time
	if ply.pclass == CLASS_TEMPLE_GUARD then cost = (cost * 3 + 1) / 2 end
	if ply.pclass == CLASS_ADVENTURER then cost = cost * 2 end
	return cost
end

-- Why can't you learn it? Returns nothing ("") if you can.
-- free: 1 = in a temple, it costs no skill points. 2 = the same, and the level doesn't matter
function learn_reason(i, s, free)
	local ply, c, t, side

	if i ~= 0 then ply = players(i) else ply = player end
	c = ply.pclass
	t = __spell_school[s][1]
	side = learn_side(s)

	if c ~= CLASS_JEDI and c ~= CLASS_SITH and c ~= CLASS_TEMPLE_GUARD and c ~= CLASS_ADVENTURER then
		return "You cannot use the Force."
	end
	if is_gone(s) == 1 then return "Nobody teaches this any more." end
	if lua_force_knows(i, s) == 1 then return "You know this already." end
	if side == 1 and c == CLASS_SITH then return "Only Jedi can learn this." end
	if side == 2 and (c == CLASS_JEDI or c == CLASS_TEMPLE_GUARD) then return "Only Sith can learn this." end
	if t == SCHOOL_JEDI_MASTERY and ply.ptrait ~= TRAIT_JEDI_MASTER then return "Only a Jedi Master can learn this." end
	if t == SCHOOL_SITH_MASTERY and ply.ptrait ~= TRAIT_SITH_MASTER then return "Only a Sith Master can learn this." end
	if c == CLASS_TEMPLE_GUARD and t == SCHOOL_MIND_TRICKS then return "Temple Guards do not learn mind tricks." end
	if c == CLASS_ADVENTURER and (t == SCHOOL_CHOKE or t == SCHOOL_RAGE) then return "Adventurers cannot learn this." end
	if c == CLASS_ADVENTURER and is_passive(s) == 1 then
		if side ~= 0 then return "Adventurers cannot learn this." end
		if passives_known(i) >= ADVENTURER_PASSIVES then return "An Adventurer cannot have more than "..ADVENTURER_PASSIVES.." passive powers." end
	end
	if free == 2 then return "" end
	if ply.lev < learn_level(s) then return "You must be level "..learn_level(s).."." end
	if free then return "" end
	if is_passive(s) == 1 then return "You need a kyber crystal and the right temple for this." end
	if ply.skill_points < learn_cost(i, s) then
		return "It takes "..learn_cost(i, s).." skill points. You have "..ply.skill_points.."."
	end
	return ""
end

-- Can we cast the spell ?
function is_ok_spell(i, s)
	if lua_force_knows(i, s) == 0 then return nil end
	if power_kind(s) ~= 0 then return nil end
	if get_level(i, s, 50, 0) == 0 then return nil end
	return 1
end
-- Get the amount of energy needed
function get_mana(i, s, inven_slot)
	local m = spell(s).mana + get_level(i, s, spell(s).mana_max - spell(s).mana, 0)

	if has_passive(i, EFFORTLESS) == 1 then m = (m * 4 + 4) / 5 end
	-- Form VI: Niman
	if lua_form_saves(i) > 0 then m = (m * (100 - lua_form_saves(i)) + 50) / 100 end
	return m
end

-- Return the amount of power(mana, piety, whatever) for the spell
function get_power(i, s)
	local ply

	-- client-side (0) or server-side (>=1) ?
	if i ~= 0 then
		ply = players(i)
	else
		ply = player
	end

	if check_affect(s, "piety", FALSE) then
		return ply.grace
	else
	    if ply.cmp == nil then
		return ply.csp
	    else
		return ply.cmp
	    end
	end
end

-- Return the amount of power(mana, piety, whatever) for the spell
function get_power_name(s)
	if check_affect(s, "piety", FALSE) then
		return "piety"
	else
		return "energy"
	end
end

-- Changes the amount of power(mana, piety, whatever) for the spell
function adjust_power(i, s, x)
	if check_affect(s, "piety", FALSE) then
		inc_piety(i, GOD_ALL, x)
	else
		increase_mana(i, x)
	end
end

-- The techniques that the character knows, sorted by skill tree. XXX client only
__force_order = {}
__force_order_num = 0
function sort_powers()
	local n, t, b

	t = 0
	while t < __schools_num do
		b = 0
		while b <= 100 do
			n = 0
			while n < __tmp_spells_num do
				if __spell_school[n][1] == t and spell(n).skill_level == b and is_gone(n) == 0 then
					__force_order[__force_order_num] = n
					__force_order_num = __force_order_num + 1
				end
				n = n + 1
			end
			b = b + 1
		end
		t = t + 1
	end
end
function known_power(num, passive)
	local n, k

	if not passive then passive = 0 end

	if __force_order_num == 0 then sort_powers() end
	n = 0
	k = 0
	while n < __force_order_num do
		if lua_force_knows(0, __force_order[n]) == 1 and is_passive(__force_order[n]) == passive then
			if k == num then return __force_order[n] end
			k = k + 1
		end
		n = n + 1
	end
	return -1
end
function known_powers(passive)
	local n, k

	if not passive then passive = 0 end

	n = 0
	k = 0
	while n < __tmp_spells_num do
		if lua_force_knows(0, n) == 1 and is_gone(n) == 0 and is_passive(n) == passive then k = k + 1 end
		n = n + 1
	end
	return k
end

-- The passive powers that you know, with what they do. Returns how many fit on this page.
function print_passives(first, y, bottom)
	local n, s, i, index, desc, pow, color, note

	n = 0
	while 1 == 1 do
		s = known_power(first + n, 1)
		if s == -1 then break end
		i = 1
		for index, desc in __spell_desc[s] do i = i + 1 end
		if y + i > bottom then break end
		pow = lua_passive(0, s)
		color = side_color(learn_side(s))
		note = ""
		if pow == 0 then
			color = TERM_L_DARK
			note = "  (your armor is much too heavy)"
			if spell(s).skill_level > player.lev * 2 then note = "  (you have to be level "..learn_level(s).." for it)" end
		elseif pow < 50 then
			color = TERM_L_DARK
			note = "  ("..pow.."%, your armor is too heavy)"
		elseif pow < 100 then
			note = "  ("..pow.."%, your armor is too heavy)"
		end
		prt("", y, 0)
		c_prt(color, spell(s).name..note, y, 1)
		c_prt(TERM_SLATE, school(__spell_school[s][1]).name, y, 60)
		y = y + 1
		for index, desc in __spell_desc[s] do
			prt("", y, 0)
			c_prt(TERM_L_WHITE, desc, y, 4)
			y = y + 1
		end
		n = n + 1
	end
	return n
end

-- What it does, in one line (or the first words of it)
function power_line(s)
	local index, desc, l

	l = ""
	for index, desc in __spell_desc[s] do
		if l ~= "" then l = l.." " end
		if strlen(l) + strlen(desc) < 180 then l = l..desc end
	end
	return l
end

-- What the F2 key does: the simplest attack that you know
function basic_attack()
	if lua_force_knows(0, FLSHOCK_I) == 1 then return FLSHOCK_I end
	if lua_force_knows(0, FPUSH_I) == 1 then return FPUSH_I end
	if lua_force_knows(0, FCCHOKE_I) == 1 then return FCCHOKE_I end
	if lua_force_knows(0, SFTHROW) == 1 then return SFTHROW end
	return known_power(0)
end

-- Color of a side
function side_color(side)
	if side == 1 then return TERM_L_BLUE end
	if side == 2 then return TERM_L_RED end
	return TERM_YELLOW
end

-- One page of them
function print_known_powers(first, num)
	local n, s, y, color

	prt(format("   %-22s%-13s Power Energy Fail  Info", "Technique", "Skill tree"), 1, 0)
	y = 2
	n = 0
	while n < num do
		s = known_power(first + n)
		if s == -1 then break end
		color = TERM_L_GREEN
		if not is_ok_spell(0, s) then color = TERM_L_DARK
		elseif get_mana(0, s, -1) > get_power(0, s) then color = TERM_ORANGE end
		prt("", y, 0)
		c_prt(color, format("%c) %-22s", n + strbyte("a"), spell(s).name), y, 0)
		c_prt(side_color(learn_side(s)), format("%-13s", school(__spell_school[s][1]).name), y, 25)
		c_prt(color, format("%4d %6d %4d%s  %s", get_level(0, s, 50, 0), get_mana(0, s, -1), spell_chance(0, s, -1), "%", __spell_info[s]()), y, 39)
		y = y + 1
		n = n + 1
	end
	prt("", y, 0)
	return y
end

-- Everything about one technique
function print_power_page(s, y, teach)
	local side, who, why, index, desc

	side = learn_side(s)
	who = "Jedi and Sith"
	if side == 1 then who = "Jedi" end
	if side == 2 then who = "Sith" end
	if __spell_school[s][1] == SCHOOL_JEDI_MASTERY then who = "Jedi Masters" end
	if __spell_school[s][1] == SCHOOL_SITH_MASTERY then who = "Sith Masters" end

	prt("", y, 0)
	c_prt(side_color(side), spell(s).name, y, 1)
	c_prt(TERM_WHITE, school(__spell_school[s][1]).name..", for "..who..". Base level "..spell(s).skill_level..".", y, 26)
	y = y + 1
	if type(__spell_desc[s]) == "string" then
		prt("", y, 0)
		c_prt(TERM_L_WHITE, __spell_desc[s], y, 3)
		y = y + 1
	else
		for index, desc in __spell_desc[s] do
			prt("", y, 0)
			c_prt(TERM_L_WHITE, desc, y, 3)
			y = y + 1
		end
	end
	if __tmp_spells[s].bonus then
		prt("", y, 0)
		c_prt(TERM_L_GREEN, "Side benefit: "..__tmp_spells[s].bonus, y, 3)
		y = y + 1
	end
	if not check_affect(s, "blind") then
		prt("", y, 0)
		c_prt(TERM_L_WHITE, "You can use it while you are blind.", y, 3)
		y = y + 1
	end
	if is_passive(s) == 1 then
		prt("", y, 0)
		c_prt(TERM_L_GREEN, "Passive: always there, costs no energy. Found only in temples.", y, 3)
		return y + 2
	end
	prt("", y, 0)
	if get_level(0, s, 50, 0) > 0 then
		c_prt(TERM_WHITE, format("For you: power %d, %d energy, %d%s fail. %s", get_level(0, s, 50, 0), get_mana(0, s, -1), spell_chance(0, s, -1), "%", __spell_info[s]()), y, 3)
		y = y + 1
	end
	if teach == 1 then
		prt("", y, 0)
		why = learn_reason(0, s)
		if why == "" then
			c_prt(TERM_L_GREEN, "Learn it for "..learn_cost(0, s).." skill points. You have "..player.skill_points..".", y, 3)
		else
			c_prt(TERM_ORANGE, why, y, 3)
			if strsub(why, 1, 14) == "You must be le" then
				c_prt(TERM_L_WHITE, "Then it takes "..learn_cost(0, s).." skill points.", y, 27)
			end
		end
		y = y + 1
	end
	prt("", y, 0)
	return y + 1
end

-- Returns spell chance of failure for spell
function spell_chance(i, s, inven_slot)
	local chance, s_ptr
	local ply, ls

	s_ptr = spell(s)

	if i ~= 0 then ply = players(i) else ply = player end

	--hack: LIMIT_SPELLS uses top-level failrate here instead of worse one we had at lower level!
	-- client-side (0) or server-side (>=1) ?
	if i ~= 0 then
		ply = players(i)
		ls = ply.limit_spells
		ply.limit_spells = 0
	--client version recent enough to even know 'hack_force_spell_level'? (otherwise we'd get a lua error)
	elseif (def_hack("hack_force_spell_level", nil)) then
		ls = hack_force_spell_level
		hack_force_spell_level = 0
	end

	local lev = get_level(i, s, 50)

	-- Hack: "101" means 100% chance to succeed ('fail' is unsigned byte, so it'll be 157) - C. Blue
	if (s_ptr.fail == 101) then
		chance = 0
	-- A new hack: "102" means greatly reduced fail chance (from 0 base fail chance) - C. Blue
	elseif (s_ptr.fail == 102) then
		chance = (lua_spell_chance(i, 0, lev, s_ptr.skill_level, get_mana(i, s, inven_slot), get_power(i, s), get_spell_stat(s, ply)) + 5) / 6
	else
		-- Extract the base spell failure rate
		chance = lua_spell_chance(i, s_ptr.fail, lev, s_ptr.skill_level, get_mana(i, s, inven_slot), get_power(i, s), get_spell_stat(s, ply))
	end

	if has_passive(i, CALM_CENTER) == 1 then chance = chance / 2 end

	--unhack: LIMIT_SPELLS
	-- client-side (0) or server-side (>=1) ?
	if i ~= 0 then
		ply = players(i)
		ply.limit_spells = ls
	--client version recent enough to even know 'hack_force_spell_level'? (otherwise we'd get a lua error)
	elseif (def_hack("hack_force_spell_level", nil)) then
		hack_force_spell_level = ls
	end

	-- Return the chance
	return chance
end

function check_affect(s, name, default)
	local s_ptr = __tmp_spells[s]
	local a

	if type(s_ptr[name]) == "number" then
		a = s_ptr[name]
	else
		a = default
	end

	if a == FALSE then
		return nil
	else
		return TRUE
	end
end

-- Returns the stat to use for the spell, INT by default
-- Jedi rely on their Wisdom, Sith on their cunning (Intelligence)
function get_spell_stat(s, ply)
	if ply then
		if ply.pclass == CLASS_JEDI or ply.pclass == CLASS_TEMPLE_GUARD then return A_WIS end
	end
	if not __tmp_spells[s].stat then return A_INT
	else return __tmp_spells[s].stat end
end

-- XXX server only
-- one question.. why this should be LUA anyway?
-- because accessing lua table is so badly easier in lua
-- The sound of a Force power: Each skill has one, and some powers have their own.
-- (The events are listed in audio.lua, the sound files in lib/xtra/starnet-sounds/sound.cfg.)
function get_force_sound(s)
	local own = {
		["Ignite"] = "saber_on",
		["Saber Throw"] = "saber_throw",
		["Force Crush"] = "force_crush",
		["Mass Crush"] = "force_crush",
		["Feed on Pain"] = "force_drain",
		["Drain Life"] = "force_drain",
		["Tutaminis"] = "force_protect",
		["Force Wave"] = "force_push",
		["Force Storm"] = "force_lightning",
		["Unlimited Power"] = "force_rage",
	}
	local skill = {
		[SCHOOL_TELEKINESIS] = "force_push",
		[SCHOOL_FORCE_SPEED] = "force_speed",
		[SCHOOL_MIND_TRICKS] = "force_mind",
		[SCHOOL_FORCE_SENSE] = "force_sense",
		[SCHOOL_SABER] = "saber_form",
		[SCHOOL_HEALING] = "force_heal",
		[SCHOOL_PROTECTION] = "force_protect",
		[SCHOOL_LIGHTNING] = "force_lightning",
		[SCHOOL_CHOKE] = "force_choke",
		[SCHOOL_RAGE] = "force_rage",
		[SCHOOL_JEDI_MASTERY] = "force_heal",
		[SCHOOL_SITH_MASTERY] = "force_rage",
	}

	return own[spell(s).name] or skill[__spell_school[s][1]] or "cast_bolt"
end

function cast_school_spell(i, s, s_ptr, no_cost, other)
	local ply

	-- client-side (0) or server-side (>=1) ?
	if i ~= 0 then
		ply = players(i)
	else
		ply = player
	end

	local use = FALSE

	-- No magic
	if check_antimagic(i, get_spell_am(s)) == TRUE then
--Next line is already in the server sources.
--		msg_print(i, "Your own resistance smothers the Force.")
		local energy = level_speed(ply.wpos);
		ply.energy = ply.energy - energy
		return 1 --continue ftk
	end

	-- TODO: check the ownership
	-- uh?

	-- if it costs something then some condition must be met
	if not no_cost then
		-- Require lite
		if (check_affect(s, "blind")) and ((ply.blind > 0) or (no_lite(i) == TRUE)) then
			local energy = level_speed(ply.wpos);
			ply.energy = ply.energy - energy
			msg_print(i, "\255oYou cannot see!")
			return 0
		end

		-- Not when confused
		if (check_affect(s, "confusion")) and (ply.confused > 0) then
			local energy = level_speed(ply.wpos);
			ply.energy = ply.energy - energy
			msg_print(i, "\255oYou are too confused to concentrate!")
			return 0
		end

		-- Level requirements met?
		if (get_level(i, s, 50, 0) < 1) then
			msg_print(i, "\255sYou are too weak for "..spell(s).name.." now. You must be level "..learn_level(s).." again.")
			return 0
		end

		-- Enough mana
		if (get_mana(i, s, other.book) > get_power(i, s)) then
			local energy = level_speed(ply.wpos);
			--withdraw a little bit of energy just to prevent command-spam
			ply.energy = ply.energy - energy / 3
			--if (get_check2("You do not have enough "..get_power_name(s)..", do you want to try anyway?", FALSE) == FALSE) then return end
			msg_print(i, "\255oYou do not have enough energy for "..spell(s).name..".")
			return 0
		end

--[[		-- Sanity check for direction
		if (need_direction(s) && other.dir == -1) then
			msg_print(i, "Spell needs a direction.")
			return
		end
]]

		-- Invoke the spell effect
		if (magik(spell_chance(i, s, other.book)) == FALSE) then
			local mp_cost = get_mana(i, s, -1)

			msg_print(i, "You use "..spell(s).name..".")

			-- Reduce mana BEFORE casting the spell, for Necromancy to work effectively:
			-- If the monster dies, MP should not get refunded before the spell cost was actually deducted.
			adjust_power(i, s, -mp_cost)
			use = TRUE

			force_sound_begin(i, get_force_sound(s))
			if (__spell_spell[s](other) ~= nil) then
				--correct the situation - we have to do it this way round,
				--so we were able to deduct MP before actually casting the spell above
				use = FALSE
				--and refund the mana
				adjust_power(i, s, mp_cost)
				--it didn't happen, so it isn't heard either
				force_sound_begin(0, "")
			end
			force_sound_end(i)
		else
			local index, sch

--[[
			-- added because this is *extremely* important --pelpel
			if (flush_failure) then flush() end
]]

			msg_print(i, "\255yYou lose your focus. "..spell(s).name.." fizzles out!")

			-- Reduce mana
			adjust_power(i, s, -get_mana(i, s, other.book))

			for index, sch in __spell_school[s] do
				if __schools[sch].fail then
					__schools[sch].fail(spell_chance(i, s, other.book))
				end
			end
			use  = TRUE
		end
	else
		__spell_spell[s](other)
	end

	if use == TRUE then
		-- Take a turn
		local energy = level_speed(ply.wpos);
		ply.energy = ply.energy - energy
	end

	ply.redraw = bor(ply.redraw, PR_MANA)
	--ply.window = bor(ply.window, PW_PLAYER)
	--ply.window = bor(ply.window, PW_SPELL)

	return 1
end


function test_school_spell(i, s, inven_slot)
	local ply

	-- client-side (0) or server-side (>=1) ?
	if i ~= 0 then
		ply = players(i)
	else
		ply = player
	end

	local use = FALSE

	-- Require lite
	if (check_affect(s, "blind")) and ((ply.blind > 0) or (no_lite(i) == TRUE)) then
		return 1
	end

	-- Not when confused
	if (check_affect(s, "confusion")) and (ply.confused > 0) then
		return 2
	end

	-- Enough mana
	if (get_mana(i, s, inven_slot) > get_power(i, s)) then
		return 3
	end

	-- Level requirements met?
	if (get_level(i, s, 50, 0) < 1) then
		return 4
	end

	return 0
end

-- Helper functions
HAVE_ARTIFACT = 0
HAVE_OBJECT = 1
HAVE_EGO = 2
function have_object(mode, type, find, find2)
	local o, i, min, max

	max = 0
	min = 0
	if band(mode, USE_EQUIP) == USE_EQUIP then
		min = INVEN_WIELD
		max = INVEN_TOTAL
	end
	if band(mode, USE_INVEN) == USE_INVEN then
		min = 0
		if max == 0 then max = INVEN_WIELD end
	end

	i = min
	while i < max do
		o = get_object(i)
		if o.k_idx ~= 0 then
			if type == HAVE_ARTIFACT then
				if find == o.name1 then return i end
			end
			if type == HAVE_OBJECT then
				if find2 == nil then
					if find == o.k_idx then return i end
				else
					if (find == o.tval) and (find2 == o.sval) then return i end
				end
			end
			if type == HAVE_EGO then
				if (find == o.name2) or (find == o.name2b) then return i end
			end
		end
		i = i + 1
	end
	return -1
end

function pre_exec_spell_dir(s)
	if __tmp_spells[s].direction then
		if type(__tmp_spells[s].direction) == "function" then
			return __tmp_spells[s].direction()
		else
			return __tmp_spells[s].direction
		end
	end
end

function pre_exec_spell_extra(s)
	if __tmp_spells[s].extra then
		__pre_exec_extra = __tmp_spells[s].extra()
		return TRUE
	end
end

function pre_exec_spell_item(s)
	if __tmp_spells[s].get_item then
		if type(__tmp_spells[s].get_item.get) == "function" then
			__get_item_hook_default = __tmp_spells[s].get_item.get
			lua_set_item_tester(0, "__get_item_hook_default")
		else
			lua_set_item_tester(lua__tmp_spells[s].get_item.get, "")
		end
		if not __tmp_spells[s].get_item.inven then __tmp_spells[s].get_item.inven = FALSE end
		if not __tmp_spells[s].get_item.equip then __tmp_spells[s].get_item.equip = FALSE end
		if not __tmp_spells[s].get_item.floor then __tmp_spells[s].get_item.floor = FALSE end

		local ret

		ret, __pre_exec_item = get_item_aux(0, __tmp_spells[s].get_item.prompt, __tmp_spells[s].get_item.equip, __tmp_spells[s].get_item.inven, __tmp_spells[s].get_item.floor)
		return ret
	end
end

-- Returns the percentage of AM (Antimagic field) efficiency vs this spell
function get_spell_am(s)
	if not __tmp_spells[s].am then return 100
	else return __tmp_spells[s].am end
end

-- Returns if a spell is an attack spell and therefore to be repeated in FTK mode - C. Blue
-- note: 0 means no FTK, 1 means 'do FTK', 2 means 'do FTK && no need for monster-free LOS'
function get_spell_ftk(s)
	if not __tmp_spells[s].ftk then return 0
	else return __tmp_spells[s].ftk end
end

-- Returns if a spell is used on players instead of monsters (friendly spell)
function get_spell_friendly(s)
	if not __tmp_spells[s].friendly then return 0
	else return __tmp_spells[s].friendly end
end
