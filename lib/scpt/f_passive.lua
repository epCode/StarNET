-- Passive powers: never switched on, no energy, and part of you for good. Found only in temples and
-- stasis chambers, and each one costs a kyber crystal. What they do is in src/server/powers.c, which
-- finds them by their names.

function add_passive(name, school, level, desc)
	return add_spell {
		["name"] = 	name,
		["name2"] = 	strsub(name, 1, 9),
		["school"] = 	{school},
		["level"] = 	level,
		["mana"] = 	0,
		["mana_max"] = 	0,
		["fail"] = 	0,
		["passive"] = 	1,
		["spell"] = 	function() end,
		["info"] = 	function() return "" end,
		["desc"] = 	desc,
	}
end

add_passive("Breath Control", SCHOOL_PROTECTION, 34, { "Gas and drowning can't hurt you." })
add_passive("Stand Firm", SCHOOL_PROTECTION, 42, { "Nobody can push, pull or teleport you away." })
add_passive("Drain Energy", SCHOOL_SITH_MASTERY, 44, { "When you kill an enemy, you take all the energy he had left." })
add_passive("Blind Fighting", SCHOOL_FORCE_SENSE, 48, { "Darkness, blindness and invisible enemies don't bother you." })
add_passive("Killstreak", SCHOOL_RAGE, 54, { "Each kill makes you faster for a while, up to +5. The enemy must", "be at least half your level." })
add_passive("Party Resistance", SCHOOL_JEDI_MASTERY, 56, { "Everybody in your party on the same floor shares all resistances.", "The same one from several people adds up." })
add_passive("Crucitorn", SCHOOL_HEALING, 58, { "Damage arrives spread out over the next turns, not at once." })
add_passive("Shared Senses", SCHOOL_FORCE_SENSE, 66, { "Party members near you see every creature that you can see or", "feel." })
add_passive("Ward Against the Dark", SCHOOL_PROTECTION, 74, { "Lightning, choking and draining do half damage to you and your", "party." })
add_passive("Unbroken Focus", SCHOOL_FORCE_SENSE, 80, { "You can't be confused, stunned, blinded, scared or held." })
add_passive("Retaliation", SCHOOL_SABER, 84, { "The harder an enemy hits you, the harder you hit back." })
add_passive("Fortress", SCHOOL_PROTECTION, 90, { "Huge armor and all resistances, but -5 speed forever." })
add_passive("Fearless", SCHOOL_RAGE, 24, { "Nothing scares you." })
add_passive("Safe Landing", SCHOOL_FORCE_SPEED, 30, { "Falls and pits never hurt you." })
add_passive("Quick Recovery", SCHOOL_HEALING, 50, { "Poison, cuts and stun wear off much sooner." })
add_passive("Clear Head", SCHOOL_MIND_TRICKS, 54, { "Confusion hardly touches you, and it is hard to drive you mad." })
add_passive("Lightning in the Bones", SCHOOL_LIGHTNING, 60, { "You resist lightning. From level 45 on it can't hurt you at all." })
add_passive("Unbending", SCHOOL_CHOKE, 70, { "None of your attributes can be drained." })
add_passive("Body of Energy", SCHOOL_TELEKINESIS, 80, { "Raw energy barely burns you." })
add_passive("Floating Step", SCHOOL_FORCE_SPEED, 86, { "You glide over water, lava and rough ground." })
add_passive("Free of Need", SCHOOL_JEDI_MASTERY, 90, { "You need no food, and sabotaged gear can't harm you." })
add_passive("Gentle Return", SCHOOL_HEALING, 94, { "You lose much less experience when you die." })
add_passive("Untouchable", SCHOOL_PROTECTION, 98, { "Droids, Imperials and other villains often fail to touch you." })
add_passive("Outside of Time", SCHOOL_SITH_MASTERY, 98, { "Attacks that twist time barely hurt you." })
add_passive("Inner Light", SCHOOL_FORCE_SENSE, 26, { "You light up everything around you. You need no lamp." })
add_passive("Weightless Load", SCHOOL_TELEKINESIS, 38, { "You can carry twice as much." })
add_passive("Strength of the Force", SCHOOL_TELEKINESIS, 40, { "+1 strength for every 10 levels." })
add_passive("Guided Strikes", SCHOOL_SABER, 42, { "You hit more easily and land more critical hits." })
add_passive("Living Grace", SCHOOL_FORCE_SPEED, 44, { "+1 dexterity for every 10 levels." })
add_passive("Unseen", SCHOOL_MIND_TRICKS, 46, { "Much better stealth. Enemies take longer to notice you." })
add_passive("Deep Reserves", SCHOOL_FORCE_SENSE, 50, { "A quarter more Force energy." })
add_passive("Deep Connection", SCHOOL_MIND_TRICKS, 52, { "+1 intelligence and wisdom for every 10 levels." })
add_passive("Unbound", SCHOOL_FORCE_SPEED, 56, { "You can't be paralyzed or slowed." })
add_passive("Blade and Arm", SCHOOL_SABER, 58, { "More damage with a lightsaber, growing with your level." })
add_passive("Battle Reflexes", SCHOOL_FORCE_SENSE, 62, { "You dodge more attacks, growing with your level. Not in heavy", "armor." })
add_passive("Natural Speed", SCHOOL_FORCE_SPEED, 64, { "+1 speed for every 5 levels, up to +10 at level 50." })
add_passive("Phantom Shove", SCHOOL_TELEKINESIS, 66, { "Some of the enemies who hit you in close combat are thrown back." })
add_passive("Natural Deflection", SCHOOL_SABER, 68, { "You deflect some blaster bolts even without a stance." })
add_passive("Weak Minds", SCHOOL_MIND_TRICKS, 70, { "Your mind tricks are harder to resist, and simple enemies", "sometimes ignore you." })
add_passive("Flow of Battle", SCHOOL_SABER, 76, { "One more blow every turn with a lightsaber." })
add_passive("Mind Fortress", SCHOOL_MIND_TRICKS, 78, { "Attacks on your mind usually fail." })
add_passive("Effortless", SCHOOL_FORCE_SENSE, 88, { "All techniques cost a fifth less energy." })
add_passive("Blur", SCHOOL_FORCE_SPEED, 96, { "+5 speed, on top of Natural Speed." })
add_passive("Skin of the Force", SCHOOL_PROTECTION, 36, { "+1 armor per level, as long as you wear no heavy armor." })
add_passive("Quiet Breathing", SCHOOL_HEALING, 48, { "Your energy comes back twice as fast." })
add_passive("Enduring Body", SCHOOL_PROTECTION, 52, { "+1 constitution for every 10 levels." })
add_passive("Closing Wounds", SCHOOL_HEALING, 60, { "Your wounds always close by themselves." })
add_passive("Elemental Endurance", SCHOOL_PROTECTION, 62, { "You resist fire, cold, lightning and acid." })
add_passive("Calm Center", SCHOOL_JEDI_MASTERY, 64, { "Your techniques fail half as often." })
add_passive("Clean Blood", SCHOOL_HEALING, 68, { "Poison can't hurt you at all." })
add_passive("Whole", SCHOOL_PROTECTION, 72, { "Your experience can't be drained." })
add_passive("Guardian's Presence", SCHOOL_JEDI_MASTERY, 74, { "Party members near you take a tenth less damage." })
add_passive("Hardened Senses", SCHOOL_PROTECTION, 82, { "You resist sound, light, darkness and shards." })
add_passive("Second Heartbeat", SCHOOL_HEALING, 84, { "A fifth more health." })
add_passive("One Against Many", SCHOOL_JEDI_MASTERY, 86, { "The more enemies stand next to you, the less each of them hurts", "you." })
add_passive("Fire and Ice", SCHOOL_PROTECTION, 96, { "Fire and cold can't hurt you at all." })
add_passive("Hate Makes Strong", SCHOOL_RAGE, 46, { "The more hurt you are, the harder you hit." })
add_passive("Crackling Skin", SCHOOL_LIGHTNING, 52, { "Whoever hits you in close combat gets shocked." })
add_passive("Scarred", SCHOOL_RAGE, 56, { "+1 armor for every 2 levels and a tenth more health." })
add_passive("Hunger", SCHOOL_SITH_MASTERY, 60, { "Your lightsaber heals you a little with every hit." })
add_passive("Tightening Grip", SCHOOL_CHOKE, 64, { "Everyone you choke is slowed as well." })
add_passive("Hardened by Hate", SCHOOL_RAGE, 66, { "You resist fire, cold, acid and poison." })
add_passive("Dread", SCHOOL_SITH_MASTERY, 78, { "Weak enemies flee when they see you. The others hit you less", "often." })
add_passive("Storm in the Blood", SCHOOL_LIGHTNING, 82, { "All your lightning does a quarter more damage." })
add_passive("Forged in Fire", SCHOOL_RAGE, 88, { "Fire can't hurt you at all." })
add_passive("Dark Vitality", SCHOOL_SITH_MASTERY, 94, { "A quarter more health, and your experience can't be drained." })

EFFORTLESS = find_spell("Effortless")
CALM_CENTER = find_spell("Calm Center")
WEAK_MINDS = find_spell("Weak Minds")
TIGHT_GRIP = find_spell("Tightening Grip")
