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
	["level"] = 	20,
	["mana"] = 	0,
	["mana_max"] = 	0,
	["fail"] = 	0,
	["passive"] = 	1,
	["spell"] = 	function() end,
	["info"] = 	function() return "" end,
	["desc"] = 	{
		"You notice every trap before you step on it.",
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
	["level"] = 	32,
	["mana"] = 	0,
	["mana_max"] = 	0,
	["fail"] = 	0,
	["passive"] = 	1,
	["spell"] = 	function() end,
	["info"] = 	function() return "" end,
	["desc"] = 	{
		"You know what an item does as soon as you pick it up.",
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
	["desc"] = 	{
		"Builds a picture of the area in your mind.",
	}
}

FSHIDDEN = add_spell {
	["name"] = 	"See the Hidden",
	["name2"] = 	"Hidden",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	28,
	["mana"] = 	0,
	["mana_max"] = 	0,
	["fail"] = 	0,
	["passive"] = 	1,
	["spell"] = 	function() end,
	["info"] = 	function() return "" end,
	["desc"] = 	{
		"Cloaks and camouflage never fool you.",
	}
}

FSAWARE = add_spell {
	["name"] = 	"Battle Awareness",
	["name2"] = 	"Aware",
	["school"] = 	{SCHOOL_FORCE_SENSE},
	["level"] = 	76,
	["mana"] = 	0,
	["mana_max"] = 	0,
	["fail"] = 	0,
	["passive"] = 	1,
	["spell"] = 	function() end,
	["info"] = 	function() return "" end,
	["desc"] = 	{
		"You always feel every mind around you, through walls.",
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
	["desc"] = 	{
		"Reveals absolutely everything about one item.",
	}
}
