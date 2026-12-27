-- The Force.
-- This file sets up the twelve Force skill trees and the holocrons that teach them.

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

-- Powers the engine asks for by name. Those that have no counterpart point at
-- a number no power will ever have.
__lua_HDELFEAR = 999
__lua_FOCUS = 999
__lua_HBLESSING = SFSHIICHO
__lua_MSCARE = 999
__lua_OFEAR = FRSCARE
__lua_POWERBOLT = 999
__lua_TERROR = FRTERROR
__lua_M_FIRST = 999
__lua_M_LAST = 999

-- Holocrons, one for each skill tree

school_book[0] = { FPUSH_I, FPUSH_II, FPUSH_III, FUNLOCK, FPULL, FDEBRIS, FTOSS, FREPULSE, FSHATTER }
school_book[1] = { FLEAP, FDASH, FJUMP, FSPEED, FCHARGE, FSLOW }
school_book[2] = { MTCONFUSE, MTSLEEP, MTBLAST_I, MTBLAST_II, MTSILENCE, MTCROWD, MTCLOAK, MTCHARM, MTRELEASE }
school_book[3] = { FSPRESENCE, FSDANGER, FSPASSAGE, FSOBJECT, FSAREA, FSHIDDEN, FSAWARE, FSMASTER }
school_book[4] = { SFLIGHT, SFSHIICHO, SFTHROW, SFSORESU, SFATARU, SFDJEMSO }
school_book[5] = { FCURE, FHEAL_I, FHEAL_II, FHEAL_III, FCALM, FTRANCE, FRESTORE, FREVIVE }
school_book[6] = { FPBARRIER, FPELEMENTS, FPWARD, FPSHIELD, FPFIELD, FPABSORB }
school_book[7] = { FLSHOCK_I, FLSHOCK_II, FLSHOCK_III, FLCHAIN, FLBURST, FLSTORM }
school_book[8] = { FCCHOKE_I, FCCHOKE_II, FCHOLD, FCCRUSH, FCALL }
school_book[9] = { FRFURY, FRSCARE, FRBLOOD, FRENDURE, FRBERSERK, FRTERROR }
school_book[10] = { JMABSORB, JMWAVE, JMINSPIRE, JMSERENITY }
school_book[11] = { SMDRAIN, SMCRUSH, SMSTORM, SMDARK }

-- Small holocrons for beginners
-- Padawan
school_book[50] = { FPUSH_I, FLEAP, FSPRESENCE, FPBARRIER, FHEAL_I, SFLIGHT }
-- Acolyte
school_book[51] = { FLSHOCK_I, FCCHOKE_I, FRFURY, FLEAP, FSPRESENCE, SFLIGHT }
-- Temple Guard
school_book[52] = { SFLIGHT, SFSHIICHO, FPBARRIER, SFTHROW, FPUSH_I, FPELEMENTS }

-- Holocrons that mix several trees
-- Duelist
school_book[53] = { SFSHIICHO, SFTHROW, SFSORESU, SFATARU, FLEAP, FCHARGE, FSPEED }
-- Wayfinder
school_book[54] = { FSPRESENCE, FSDANGER, FSPASSAGE, FSOBJECT, FSAREA, SFLIGHT, FUNLOCK, FLEAP, FDASH }
-- Consular
school_book[55] = { FHEAL_II, FCURE, FCALM, FPELEMENTS, FPWARD, MTCONFUSE, MTSLEEP, FSPRESENCE }
-- Inquisitor
school_book[56] = { FLCHAIN, FCHOLD, FCCHOKE_II, FRSCARE, FRBLOOD, MTBLAST_II, FCHARGE }
-- Negotiator
school_book[57] = { MTCONFUSE, MTSLEEP, MTCROWD, MTCLOAK, MTCHARM, MTRELEASE, FLEAP }
-- War
school_book[58] = { FPUSH_III, FREPULSE, FDEBRIS, FSPEED, FSHATTER, FPULL }
