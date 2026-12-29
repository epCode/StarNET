-- Tables with descriptive text about the classes, to be displayed
-- during character creation process.

function get_class_diz(r_title, l)
    local i = 0

    while __classes_diz[(i * 2) + 1] ~= nil do
        if __classes_diz[(i * 2) + 1] == r_title then
            if __classes_diz[(i * 2) + 2][l + 1] == nil then
                return ""
            else
                return __classes_diz[(i * 2) + 2][l + 1]
            end
        end
        i = i + 1
    end
    return ""
end

function get_class_spellnt(c)
    return __classes_macrowiz[c + 1][1]
end
function get_class_spellt(c)
    return __classes_macrowiz[c + 1][2]
end
function get_class_mimicnt(c)
    return __classes_macrowiz[5][1]
end
function get_class_mimict(c)
    return __classes_macrowiz[5][2]
end

__classes_diz = {

"Soldier",
    {"\255uSoldiers\255U solve most problems by hitting them.",
    "They are the best in close combat, tough, and",
    "good enough with every kind of blaster. They can",
    "wield a vibroblade in each hand, or a big one in",
    "both, or no weapon at all if they learn martial",
    "arts. They have no Force powers, but they can",
    "train Force Resistance, which makes powers and",
    "gadgets fail around them. A very good first",
    "class.",
    "",
    "",
    "",},

"Jedi",
    {"\255uJedi\255U fight with a lightsaber and the Force. They",
    "learn its techniques from holocrons: to push, to",
    "heal, to protect and to trick a mind. Shops sell",
    "the simple ones, the best lie in old temples.",
    "Wisdom gives them energy. Whoever defeats a Sith",
    "acolyte before level 20 becomes a Jedi Master.",
    "Everyone else stays a Jedi for life. Look for the",
    "Sith on dungeon levels 12 to 20. Heavy armour and",
    "most blasters are not for them.",
    "",
    "",
    "",},

"Smuggler",
    {"\255uSmugglers\255U live by their wits. They are quick with",
    "pistols and light blades, find and open anything",
    "that is locked, set traps, steal from shops and",
    "can wear a cloaking field from level 15 on. A",
    "stab from the shadows does terrible damage. They",
    "also know how to make power packs out of rubble",
    "and bones. Dexterity is what they need most.",
    "",
    "",
    "",
    "",
    "",},

"Infiltrator",
    {"\255uInfiltrators\255U use holo-disguises. Once they have",
    "beaten enough enemies of a kind they can take",
    "their shape, with its strength, its health and",
    "even its powers and breath. They get the most",
    "health of all in a good disguise, and they can",
    "build disguise cuffs. They fight well with blades",
    "or bare hands and can use any common blaster.",
    "Disguised as an animal you cannot hold a weapon.",
    "",
    "",
    "",
    "",},

"Gunslinger",
    {"Nobody hits better with a blaster than a",
    "\255uGunslinger\255U. They start with pistols and can",
    "master rifles too, fire faster than anyone else",
    "and learn trick shots. They make their own power",
    "packs out of rubble and bones. They are poor",
    "fighters up close. Dexterity is what they need,",
    "and light armour keeps their hands free.",
    "",
    "",
    "",
    "",
    "",},

"Jedi Temple Guard",
    {"\255uJedi Temple Guards\255U wear armour, carry a saber",
    "pike and stand in front of others. They are",
    "nearly as tough as a Soldier, the best with",
    "shields, and hard to fool or frighten. They learn",
    "to protect and to heal with the Force from",
    "holocrons, but need more skill points for it than",
    "a Jedi, and tricking minds is not for them.",
    "Wisdom gives them energy. They cannot become",
    "Masters, but they do not have to pass a trial",
    "either.",
    "",
    "",},

"Bounty Hunter",
    {"\255uBounty Hunters\255U have a tool for everything. They",
    "are good with rifles, blades and traps, track",
    "their target, move quietly and use gadgets well.",
    "They can carry a weapon in each hand. They have",
    "no Force powers. They are good all-rounders with",
    "no big weakness, and a fine choice if you want to",
    "try a bit of everything without the Force.",
    "",
    "",
    "",
    "",
    "",},

"Adventurer",
    {"\255uAdventurers\255U can learn almost anything, blasters,",
    "blades, gadgets, traps, stealth and even some of",
    "the Force, but they are not the best at any of",
    "it. They let you build a strange mix that no",
    "other class can. Their energy comes from wisdom",
    "and intelligence. With so much to choose from,",
    "they are hard to play well for beginners.",
    "",
    "",
    "",
    "",
    "",},

"Specialist",
    {"The \255uSpecialist\255U is a sniper. One shot from far",
    "away, best at a target that has not noticed you,",
    "does more damage than anything else in the game,",
    "and nobody lines up the next one as fast. But",
    "they have little health, bad armour and weak",
    "hands, and a rifle with a scope is useless when",
    "somebody stands next to you. Use distance,",
    "stealth, mines and transit chips. They are very",
    "hard to level. Not for beginners.",
    "",
    "",
    "",},

"Sith",
    {"\255uSith\255U use anger. They learn the techniques of the",
    "Force from holocrons: lightning, choking and",
    "rage, and everything that is not only for Jedi.",
    "Shops sell the simple ones, the best lie in old",
    "temples. Intelligence gives them energy. They hit",
    "harder than Jedi but cannot heal or shield",
    "themselves. Whoever defeats a fugitive Jedi",
    "before level 20 becomes a Sith Master. Everyone",
    "else misses out for life. Look for the Jedi on",
    "dungeon levels 12 to 20.",
    "",
    "",},

"Demolitionist",
    {"\255uDemolitionists\255U build charges out of components:",
    "flash, smoke, pulse, radiation, plasma and",
    "thermal, thrown as bolts, balls, waves or set as",
    "mines. Stronger mixes need more skill and",
    "sometimes blow up in your face. They are fair",
    "with every kind of blaster and like to dig.",
    "Intelligence and dexterity help them. Powerful,",
    "but not simple. Not for beginners.",
    "",
    "",
    "",
    "",},

}

-- example powers for the macro wizard: one without and one with a target
__classes_macrowiz = {
{ "Focus", "Push", }, --soldier
{ "Focus", "Push", }, --jedi
{ "Focus", "Push", }, --unused
{ "Focus", "Push", }, --smuggler
{ "Blink", "Energy Bolt", }, --infiltrator
{ "Focus", "Push", }, --gunslinger
{ "Mend", "Push", }, --temple guard
{ "Focus", "Push", }, --bounty hunter
{ "Focus", "Push", }, --adventurer
{ "Focus", "Push", }, --specialist
{ "Focus", "Shock", }, --sith
{ "Focus", "Push", }, --demolitionist
{ "Focus", "Push", }, --unused
{ "Focus", "Push", }, --unused
{ "Focus", "Push", }, --unused
{ "Focus", "Push", }, --unused
}
