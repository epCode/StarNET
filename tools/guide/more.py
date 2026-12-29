"""Words for tables.py: what the abilities of items are called in the guide, and
texts for the items that have no description in the game's files."""

# type of item -> group
SLOTS = {14: "tool", 15: "disc", 16: "pack", 17: "pack", 18: "pack", 19: "blaster", 20: "digger", 21: "melee",
         22: "melee", 23: "melee", 24: "melee", 6: "melee", 30: "armour", 31: "armour", 32: "armour", 33: "armour",
         34: "armour", 35: "armour", 36: "armour", 37: "armour", 38: "armour", 39: "light", 40: "jewelry",
         45: "jewelry", 46: "kit", 55: "gadget", 65: "gadget", 66: "gadget", 80: "other", 70: "other",
         111: "other", 104: "other", 114: "other"}

FLAGS = {
    # attributes and other numbers
    "STR": "strength", "INT": "intelligence", "WIS": "wisdom", "DEX": "dexterity", "CON": "constitution",
    "CHR": "charisma", "STEALTH": "stealth", "SEARCH": "searching", "INFRA": "heat vision", "SPEED": "speed",
    "LIFE": "health", "MANA": "energy", "LUCK": "luck", "BLOWS": "extra attacks",
    "XTRA_SHOTS": "extra shots", "XTRA_MIGHT": "a higher multiplier", "CRIT": "critical hits",
    "TUNNEL": "digging",
    # sustain
    "SUST_STR": "keeps strength", "SUST_INT": "keeps intelligence", "SUST_WIS": "keeps wisdom",
    "SUST_DEX": "keeps dexterity", "SUST_CON": "keeps constitution", "SUST_CHR": "keeps charisma",
    # resistances
    "RES_FIRE": "resists fire", "RES_COLD": "resists cold", "RES_ACID": "resists acid",
    "RES_ELEC": "resists lightning", "RES_POIS": "resists poison", "RES_FEAR": "no fear",
    "RES_BLIND": "no blindness", "RES_CONF": "no confusion", "FREE_ACT": "free movement",
    "HOLD_LIFE": "holds your experience", "RES_LITE": "resists light", "RES_DARK": "resists darkness",
    "RES_SOUND": "resists noise", "RES_SHARDS": "resists shrapnel", "RES_NEXUS": "resists pulse",
    "RES_NETHER": "resists radiation", "RES_CHAOS": "resists plasma", "RES_DISEN": "resists disruptors",
    "RES_MANA": "resists raw energy", "RES_TELE": "resists being moved", "RES_WATER": "resists water",
    "IM_FIRE": "immune to fire", "IM_COLD": "immune to cold", "IM_ACID": "immune to acid",
    "IM_ELEC": "immune to lightning",
    # senses
    "SEE_INVIS": "shows the invisible", "ESP_ALL": "senses everybody", "ESP_EVIL": "senses villains",
    "ESP_GOOD": "senses good creatures", "ESP_ORC": "senses Tuskens", "ESP_TROLL": "senses Gamorreans",
    "ESP_GIANT": "senses giants", "ESP_DRAGON": "senses krayt dragons", "ESP_DEMON": "senses Imperials",
    "ESP_UNDEAD": "senses droids", "ESP_ANIMAL": "senses animals",
    # damage
    "BRAND_FIRE": "burns", "BRAND_COLD": "freezes", "BRAND_ACID": "acid", "BRAND_ELEC": "lightning",
    "BRAND_POIS": "poison", "SLAY_ANIMAL": "against animals", "SLAY_EVIL": "against villains",
    "SLAY_UNDEAD": "against droids", "SLAY_DEMON": "against Imperials", "SLAY_ORC": "against Tuskens",
    "SLAY_TROLL": "against Gamorreans", "SLAY_GIANT": "against giants", "SLAY_DRAGON": "against krayt dragons",
    "KILL_UNDEAD": "terrible against droids", "KILL_DEMON": "terrible against Imperials",
    "KILL_DRAGON": "terrible against krayt dragons", "VORPAL": "very sharp", "VAMPIRIC": "drains life",
    "CHAOTIC": "strange effects", "IMPACT": "shakes the ground", "SLAY_WEAP": "bigger damage dice",
    "KILL_GHOST": "hits phased creatures", "DAM_SIZE": "bigger dice",
    # other good things
    "FEATHER": "soft landing", "LEVITATE": "hovering", "REGEN": "quick healing",
    "REGEN_MANA": "quick energy", "SLOW_DIGEST": "less hunger", "REFLECT": "bounces shots back",
    "SH_FIRE": "burns attackers", "SH_COLD": "freezes attackers", "SH_ELEC": "shocks attackers",
    "INVIS": "invisible", "LITE1": "light", "LITE2": "more light", "LITE3": "much light",
    "WHITE_LIGHT": "clean light", "FUEL_LITE": "", "BLESSED": "well-tuned", "ACTIVATE": "can be activated",
    "IGNORE_WATER": "", "NO_MAGIC": "stops powers and gadgets, also your own", "NO_TELE": "nobody can move you, not even you",
    "EASY_USE": "easy to use", "CHARGING": "recharges twice as fast",
    "ONLY_ANIMAL": "only animals set it off", "ONLY_EVIL": "only villains set it off",
    "ONLY_UNDEAD": "only droids set it off", "ONLY_DEMON": "only Imperials set it off",
    "ONLY_DRAGON": "only krayt dragons set it off", "AUTOMATIC_5": "rearms itself sometimes",
    "AUTOMATIC_99": "nearly always rearms itself",
    # random extras
    "R_HIGH": "one rare resistance", "R_ANY": "one resistance", "R_LOW": "one basic resistance",
    "OLD_RESIST": "one or more resistances", "R_ELEM": "one basic resistance", "R_IMMUNITY": "one immunity",
    "R_HIGH_IMMUNITY": "one immunity", "R_ESP": "senses one kind of creature",
    "R_ESP_LOW": "senses one kind of creature", "R_ESP_HIGH": "senses one kind of creature",
    "R_ESP_ANY": "senses one kind of creature", "ABILITY": "one extra ability",
    "LOW_ABILITY": "one small ability", "SUSTAIN": "keeps one attribute", "R_STAT": "one attribute",
    "R_SLAY": "strong against one kind", "LIMIT_BLOWS": "",
    # bad things
    "CURSED": "sabotaged", "AGGRAVATE": "wakes everybody up", "TELEPORT": "moves you at random",
    "DRAIN_HP": "drains health", "DRAIN_MANA": "drains energy", "DRAIN_EXP": "drains experience",
    "BLACK_BREATH": "wasting sickness", "HEAVY_CURSE": "heavily sabotaged",
}

# (type, name) -> text, where the game itself has none
ITEMS = {
    # stims
    (71, "Water"): "Nothing special. It fills your stomach a little.",
    (71, "Weakness"): "Lowers your strength. Throw it at an enemy to make his blows weaker.",
    (71, "Stupidity"): "Lowers your intelligence.",
    (71, "Naivety"): "Lowers your wisdom.",
    (71, "Ugliness"): "Lowers your charisma.",
    (71, "Clumsiness"): "Lowers your dexterity.",
    (71, "Sickliness"): "Lowers your constitution.",
    (71, "Restore Strength"): "Brings back drained strength.",
    (71, "Restore Intelligence"): "Brings back drained intelligence.",
    (71, "Restore Wisdom"): "Brings back drained wisdom.",
    (71, "Restore Dexterity"): "Brings back drained dexterity.",
    (71, "Restore Constitution"): "Brings back drained constitution.",
    (71, "Restore Charisma"): "Brings back drained charisma.",
    (71, "Sleep"): "You fall asleep, if nothing keeps you moving freely. Good to throw.",
    (71, "Blindness"): "You cannot see for a while.",
    (71, "Corellian Ale"): "Alcohol. Confuses you if you cannot take it.",
    (71, "Poison"): "Poisons you. Throw it.",
    (71, "Slowness"): "You are slower for a while. Good to throw.",
    (71, "Resist Heat"): "Protects you from fire for a while, on top of what you wear.",
    (71, "Resist Cold"): "Protects you from cold for a while, on top of what you wear.",
    (71, "Antitoxin"): "Cures poison.",
    (71, "Invisibility"): "Makes you invisible for a while.",
    (71, "Restore Energy"): "Gives you 500 energy.",
    (71, "*Restore Energy*"): "Gives you 1,000 energy.",
    (71, "Death"): "Never inject this. Thrown, or in a gas vent trap, it is one of the strongest things there are.",
    (71, "Detonations"): "Explodes. Never inject it, throw it. Keep it safe from cold, or it breaks in your pack.",
    (71, "Ruination"): "Hurts you badly and lowers all attributes.",
    (71, "Life"): "Heals 700 health and everything else: all sickness, all attributes, your experience and your stamina.",
    (71, "Experience"): "Gives you half of your experience again, plus 10, but never more than 100,000. So it is worth the most "
                        "when you have about 200,000. Species and class do not change it.",
    (71, "Learning"): "Gives you 1 to 3 more skill points.",
    (71, "the Hawk-Bat"): "Turns you into a hawk-bat. A second one turns you back.",
    # datachips
    (70, "Analysis"): "Tells you what an unknown item is.",
    (70, "Mass Analysis"): "Tells you what all of your items are.",
    (70, "Trap Scan"): "Shows the traps around you.",
    (70, "Exit Scan"): "Shows the doors and exits around you.",
    (70, "Monster Lure"): "Calls enemies to you. Do not read it unless you want that.",
    (70, "Pit Lottery"): "A ticket for the lottery. Read it. If you win, the credits lie around you. The first prize is more than a "
                         "million, but hardly anybody ever got it. A stolen ticket never wins.",
    (70, "Droid Assembly"): "Builds a custom droid, see [[Custom droids]].",
    (70, "Life"): "Brings a dead friend back who flies as a med drone right next to you. It does not work in vaults. "
                  "It also gives you drained experience back.",
    (70, "Legendary Modification"): "Turns a plain item into a legendary one with random powers, see "
                                    "[[Making legendary items]].",
    (70, "Blood Bond"): "Starts a duel. Put the note @Pname on it, with the name of the other player, then read it. "
                        "One of you is enough. Everybody hears about it and about who won. Nobody dies in it: the loser is "
                        "taken away.",
    (70, "Supply Drop"): "Drops a very good item in front of you. The deeper you read it, the better the item. In a town it may "
                         "be only a good one. Luck does not change anything.",
    (70, "*Supply Drop*"): "The same with two or three items.",
    (70, "Vermin Control"): "Stops everything on this floor that breeds, for good. One per floor is enough.",
    (70, "Cancellation"): "Do not read it. It ruins the items in your backpack. Legendary items survive, and so does what you "
                          "wear.",
    (70, "Desert Mapping"): "Maps the part of the desert around you. Some of these chips say on them where a hidden dungeon is. You "
                            "still have to go there and see the entrance.",
    (70, "Cheque"): "From your own store. Read it to get the credits.",
    (70, "Shield Barrier"): "A barrier on the ground. Enemies cannot walk over it, hit anybody who stands on it, or call help onto it. "
                            "Strong enemies break it sooner. From level 98 on they walk right through.",
    (70, "*Demolition*"): "Destroys everything around you: walls, enemies and items. You are blind and stunned afterwards. You "
                          "get no experience and no loot. It does not work in vaults, near towns, and where the walls "
                          "seem very solid.",
    (70, "Purge"): "Removes every enemy of one kind from the floor, the kind that stands closest to you. Each of them "
                   "costs you some health, and in the end your health is halved. Bosses, enemies in vaults and "
                   "strong ones stay. No experience.",
    (70, "Extermination"): "Removes everybody whom you could see from where you stand. Each of them costs you some "
                           "health, and in the end your health is halved. Bosses stay. No experience.",
    # emitters
    (65, "Confusion"): "Confuses an enemy.",
    (65, "Stunning"): "Puts an enemy to sleep.",
    (65, "Cloning"): "Makes a second one of your enemy. The copy gives nothing.",
    (65, "Fear"): "Makes an enemy run.",
    (65, "Wall Creation"): "Builds a wall.",
    (65, "Wonder"): "Does something else every time.",
    # field generators
    (55, "Trap Scanning"): "Shows the traps around you.",
    (55, "Earthquakes"): "Shakes the ground.",
    (55, "Monster Luring"): "Calls enemies to you.",
    (55, "Stun Enemies"): "Puts the enemies around you to sleep.",
    (55, "Exit Scanning"): "Shows the doors and exits around you.",
    (55, "Villain Scanning"): "Shows all villains nearby.",
    # modules
    (66, "Trap Scanning"): "Shows the traps around you.",
    (66, "Exit Scanning"): "Shows the doors and exits around you.",
    (66, "Stunning"): "Puts an enemy to sleep.",
    (66, "Repulsion"): "Moves an enemy far away.",
    # cuffs and pendants whose abilities do not say everything
    (45, "Damage"): "More damage with every hit in close combat.",
    (45, "Accuracy"): "You hit more often, with blasters too.",
    (45, "Plating"): "More armour.",
    (45, "Slaying"): "You hit more often, and harder in close combat.",
    (45, "Adornment"): "Looks nice. That is all.",
    (45, "Flames"): "Your hits burn. Resists fire. Activate it to resist fire twice for a while.",
    (45, "Acid"): "Your hits do acid damage. Resists acid. Activate it to resist acid twice for a while.",
    (45, "Ice"): "Your hits freeze. Resists cold. Activate it to resist cold twice for a while.",
    (45, "Lightning"): "Your hits shock. Resists lightning. Activate it to resist lightning twice for a while.",
    (45, "Power"): "One of the eight that Jabba's henchmen carry. Very strong and heavily sabotaged, see "
                   "[[Sabotaged items]].",
    (45, "Holo-Disguise"): "Holds one disguise, see [[Holo-disguise details]].",
    (45, "Invisibility"): "Makes you invisible, and quiet.",
    (40, "Adornment"): "Looks nice. That is all.",
    (40, "Mind Reading"): "You feel creatures around you. What kind of creatures differs from one to the next.",
    (40, "Anti-Transit"): "Nothing can move you while you wear it: no enemy, no pulse, but also no Short Hop, no Escape Route "
                          "and no speeder.",
    (40, "the Twin Suns"): "Shows the invisible, gives heat vision, and makes you hit better. Activate it to send enemies nearby to "
                           "sleep.",
    (40, "Talisman"): "Luck, see [[What the abilities of items mean]].",
    # food
    (80, "Ration Bar"): "Fills you well.",
    (80, "Black Melon"): "Fills you a bit.",
    (80, "Hubba Gourd"): "Fills you a little.",
    (80, "Strip of Bantha Jerky"): "Fills you a bit.",
    (80, "Mug of Jawa Juice"): "Alcohol. Fills you a little. Who knows what else it does.",
    (80, "Glass of Spotchka"): "Alcohol. Fills you a bit. Who knows what else it does.",
    (80, "Blindness"): "You cannot see for a while.",
    (80, "Confusion"): "You stumble around for a while.",
    (80, "Cure Poison"): "Cures poison.",
    (80, "Cure Blindness"): "Cures blindness.",
    (80, "Cure Confusion"): "Cures confusion.",
    (80, "Weakness"): "Lowers your strength.",
    (80, "Restore Constitution"): "Brings back drained constitution.",
    (80, "Restore Strength"): "Brings back drained strength.",
    (80, "Stupidity"): "Lowers your intelligence.",
    (80, "Naivety"): "Lowers your wisdom.",
    (80, "Poison"): "Poisons you.",
    (80, "Paralysis"): "You cannot move for a while, if nothing keeps you moving freely.",
    (80, "Force Dulling"): "Ends all temporary effects on you, good ones and bad ones.",
}

EGOS = {}

# plainer words for what the game's own descriptions say
WORDS = [("Casts dragonfire", "Sprays flames"), ("Casts dragonfrost", "Sprays freezing gas"),
         ("Casts a stinking cloud", "Throws a cloud of poison"), ("Casts a frost", "Fires a cryo"),
         ("Casts a ", "Fires a "), ("Casts an ", "Fires an "), ("Casts havoc", "Fires havoc"),
         (" ball for", " burst for"), ("Plasma damage to your sanity, causing hallucinations",
                                      "Hurts your sanity and makes you see things"),
         ("all stats", "all attributes"), ("drained stats", "drained attributes"), ("hit points", "health"),
         ("Damages a monster", "Damages an enemy"), ("of a monster", "of an enemy"), ("a creature", "an enemy"),
         ("life force to you, replenishing your health", "health to you"), ("Class/race ratios", "species and class"),
         ("Fires a line of light", "Shines a line of light")]


# plainer words for what the game says about things that you activate
ACTIVATE = [("breathing", "sprays"), ("shards", "shrapnel"), (r"light/dark", "light and darkness"),
            (r"(\w+)/(\w+)/(\w+)", r"\1, \2 and \3"), (r"(\w+)/(\w+)", r"\1 and \2"),
            ("sound", "noise"), (r" \(lev \+20..100\)", ""), ("sleeping monsters", "puts enemies to sleep"),
            ("growing a fury", "makes you furious, see [[Heroism, fury and rage]]"), ("lighting", "lightning"),
            ("transit and destruction of the cuff", "takes you far away and explodes"), ("^transit", "takes you far away"),
            ("phase jump", "takes you a few steps away"), ("spinning around", "hits everybody around you"),
            ("detecting treasure", "shows treasure"), ("^phasing", "you are phased for a while, see [[Phasing]]"),
            ("^temporary resistance", "protects you for a while from fire, cold, lightning, acid and poison"),
            (r"^temporary (\w+) resistance", r"protects you for a while from \1"),
            (r"a ball of (\w+)", r"an explosion of \1"), (r"and resist (\w+)", r"and you resist \1 for a while")]
