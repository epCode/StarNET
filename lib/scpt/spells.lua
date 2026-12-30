-- The Force.
-- This file sets up the twelve skill trees of the Force. Techniques are learned from holocrons,
-- one by one: see s_aux.lua for the rules and src/server/force.c for the rest.

SCHOOL_TELEKINESIS = add_school {
	["name"] = "Telekinesis",
	["skill"] = SKILL_TELEKINESIS,
}
SCHOOL_FORCE_SPEED = add_school {
	["name"] = "Force Speed",
	["skill"] = SKILL_FORCE_SPEED,
}
SCHOOL_MIND_TRICKS = add_school {
	["name"] = "Mind Tricks",
	["skill"] = SKILL_MIND_TRICKS,
}
SCHOOL_FORCE_SENSE = add_school {
	["name"] = "Force Sense",
	["skill"] = SKILL_FORCE_SENSE,
}
SCHOOL_SABER = add_school {
	["name"] = "Lightsaber",
	["skill"] = SKILL_SABER,
}
SCHOOL_HEALING = add_school {
	["name"] = "Healing",
	["skill"] = SKILL_HEALING,
}
SCHOOL_PROTECTION = add_school {
	["name"] = "Protection",
	["skill"] = SKILL_PROTECTION,
}
SCHOOL_LIGHTNING = add_school {
	["name"] = "Lightning",
	["skill"] = SKILL_LIGHTNING,
}
SCHOOL_CHOKE = add_school {
	["name"] = "Choke",
	["skill"] = SKILL_CHOKE,
}
SCHOOL_RAGE = add_school {
	["name"] = "Rage",
	["skill"] = SKILL_RAGE,
}
SCHOOL_JEDI_MASTERY = add_school {
	["name"] = "Jedi Mastery",
	["skill"] = SKILL_JEDI_MASTERY,
}
SCHOOL_SITH_MASTERY = add_school {
	["name"] = "Sith Mastery",
	["skill"] = SKILL_SITH_MASTERY,
}

pern_dofile(Ind, "f_telekinesis.lua")
pern_dofile(Ind, "f_speed.lua")
pern_dofile(Ind, "f_mind.lua")
pern_dofile(Ind, "f_sense.lua")
pern_dofile(Ind, "f_saber.lua")
__lua_P_FIRST = __tmp_spells_num
pern_dofile(Ind, "f_healing.lua")
pern_dofile(Ind, "f_protection.lua")
__lua_P_LAST = __tmp_spells_num - 1
pern_dofile(Ind, "f_lightning.lua")
pern_dofile(Ind, "f_choke.lua")
pern_dofile(Ind, "f_rage.lua")
pern_dofile(Ind, "f_jedimaster.lua")
pern_dofile(Ind, "f_sithmaster.lua")
pern_dofile(Ind, "f_found.lua")
pern_dofile(Ind, "f_passive.lua")
pern_dofile(Ind, "forms.lua")

-- Powers the engine asks for by name. Those that have no counterpart point at
-- a number no power will ever have.
__lua_HDELFEAR = 999
__lua_FOCUS = 999
__lua_HBLESSING = 999
__lua_MSCARE = 999
__lua_OFEAR = FRSCARE
__lua_POWERBOLT = 999
__lua_TERROR = FRTERROR
__lua_M_FIRST = 999
__lua_M_LAST = 999
-- Whoever controls minds can also release them
__lua_MTCHARM = MTCHARM
__lua_MTRELEASE = MTRELEASE

-- Techniques are saved by their number. New ones must come last: Give them a file of
-- their own and load it after the others.
