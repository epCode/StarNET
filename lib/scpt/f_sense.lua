-- Force Sense: feel what is around you right now

FSPRESENCE = add_spell {
	["name"] = 	"Sense Presence",
	["name2"] = 	"Presence",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	1,
	["mana"] = 	3,
	["mana_max"] = 	3,
	["fail"] = 	0,
	["spell"] = 	function()
			detect_creatures(Ind)
	end,
	["info"] = 	function()
			return ""
	end,
	["desc"] = 	{
		"You feel every creature close to you, even through walls.",
	}
}

FSDANGER = add_spell {
	["name"] = 	"Sense Danger",
	["name2"] = 	"Danger",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	4,
	["mana"] = 	3,
	["mana_max"] = 	3,
	["fail"] = 	5,
	["spell"] = 	function()
			detect_trap(Ind, 10 + get_level(Ind, FSDANGER, 40, 0))
	end,
	["info"] = 	function()
			return "rad "..(10 + get_level(Ind, FSDANGER, 40))
	end,
	["desc"] = 	{
		"Feels out traps nearby.",
	}
}

FSPASSAGE = add_spell {
	["name"] = 	"Sense Passages",
	["name2"] = 	"Passages",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	7,
	["mana"] = 	5,
	["mana_max"] = 	5,
	["fail"] = 	5,
	["spell"] = 	function()
			detect_sdoor(Ind, 10 + get_level(Ind, FSPASSAGE, 40, 0))
	end,
	["info"] = 	function()
			return "rad "..(10 + get_level(Ind, FSPASSAGE, 40))
	end,
	["desc"] = 	{
		"Finds doors, stairs and hidden ways nearby.",
	}
}

FSOBJECT = add_spell {
	["name"] = 	"Study Object",
	["name2"] = 	"Study",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	10,
	["mana"] = 	10,
	["mana_max"] = 	10,
	["fail"] = 	5,
	["spell"] = 	function()
			if get_level(Ind, FSOBJECT, 50) < 17 then
				ident_spell(Ind)
			else
				identify_pack(Ind)
			end
	end,
	["info"] = 	function()
			if get_level(Ind, FSOBJECT, 50) >= 17 then
				return "whole pack"
			else
				return ""
			end
	end,
	["desc"] = 	{
		"Tells you what an item does.",
		"At power 17 it covers everything you carry.",
	}
}

FSAREA = add_spell {
	["name"] = 	"Sense Surroundings",
	["name2"] = 	"Area",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	14,
	["mana"] = 	14,
	["mana_max"] = 	14,
	["fail"] = 	0,
	["spell"] = 	function()
			map_area(Ind)
	end,
	["info"] = 	function()
			return ""
	end,
	["bonus"] = 	"From level 30 on, nothing can hide from you.",
	["desc"] = 	{
		"Builds a picture of the area in your mind.",
	}
}

FSHIDDEN = add_spell {
	["name"] = 	"See the Hidden",
	["name2"] = 	"Hidden",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	18,
	["mana"] = 	10,
	["mana_max"] = 	10,
	["fail"] = 	-5,
	["spell"] = 	function()
			set_tim_invis(Ind, 15 + randint(20) + get_level(Ind, FSHIDDEN, 60))
	end,
	["info"] = 	function()
			return "dur "..(15 + get_level(Ind, FSHIDDEN, 60)).."+d20"
	end,
	["desc"] = 	{
		"Cloaks and camouflage no longer fool you.",
	}
}

FSAWARE = add_spell {
	["name"] = 	"Battle Awareness",
	["name2"] = 	"Aware",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	28,
	["mana"] = 	30,
	["mana_max"] = 	30,
	["fail"] = 	-20,
	["spell"] = 	function()
			set_tim_esp(Ind, 22 + randint(10) + get_level(Ind, FSAWARE, 28))
	end,
	["info"] = 	function()
			return "dur "..(22 + get_level(Ind, FSAWARE, 28)).."+d10"
	end,
	["desc"] = 	{
		"For a while you constantly feel every mind around you.",
	}
}

FSMASTER = add_spell {
	["name"] = 	"Know Object",
	["name2"] = 	"Know",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	36,
	["mana"] = 	30,
	["mana_max"] = 	30,
	["fail"] = 	-30,
	["spell"] = 	function()
			identify_fully(Ind)
	end,
	["info"] = 	function()
			return ""
	end,
	["bonus"] = 	"At level 50 you know every trap at a glance.",
	["desc"] = 	{
		"Reveals absolutely everything about one item.",
	}
}
