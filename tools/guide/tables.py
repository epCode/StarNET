"""Tables for the guide, made from the game's own files, so that they are right
even after the game has changed. Each function gives back lines in the format that
build.py explains."""
import re
import sys
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "website"))
import skilldata  # noqa: E402

TOWNS = {"Anchorhead": "bree", "Tosche Station": "gondol", "Mos Eisley": "minas",
         "Jawa Trading Camp": "lorien", "Mos Espa": "khazad"}


def read(name):
    return (ROOT / name).read_text(encoding="latin-1")


def clean(name):
    """'& Pair~ of Boots' -> 'Pair of Boots'"""
    return re.sub(r"\s+", " ", re.sub(r"^& |[~#]", "", name)).strip()


@lru_cache(None)
def records(name):
    """A file of the game as a list of records: {letter: [values]}, 'N' first."""
    found = []
    for line in read("lib/game/%s.txt" % name).split("\n"):
        line = re.sub(r"^\$[^$!]+[$!]", "", line)  # lines that depend on a setting
        if re.match(r"^N:-?\d+:", line):
            number, title = line[2:].split(":", 1)
            found.append({"N": int(number), "name": title.strip()})
        elif found and re.match(r"^.:", line):
            found[-1].setdefault(line[0], []).append(line[2:].rstrip())
    return found


def joined(record):
    return re.sub(r"\s+", " ", " ".join(record.get("D", []))).strip()


# ------------------------------------------------------------------- items --

# What the game's own descriptions leave out, by name of the item.
MORE = {}


def items(*kinds):
    """Everything of these kinds that has a text, or that MORE knows about."""
    import more
    kinds = [int(k) for k in kinds]
    out, seen = [], set()
    for r in records("k_info"):
        info = r.get("I")
        if not info or int(info[0].split(":")[0]) not in kinds:
            continue
        name = clean(r["name"])
        rarity = r.get("A", ["0/0"])
        text = more.ITEMS.get((int(info[0].split(":")[0]), name)) or joined(r) or flag_text(r)
        if not text or name in seen or (all(re.match(r"^\d+/0", a.split(":")[0]) for a in rarity) and
                                        (int(info[0].split(":")[0]), name) not in more.ITEMS):
            continue
        seen.add(name)
        for old, new in more.WORDS:
            text = text.replace(old, new)
        level = r.get("W", ["0"])[0].split(":")[0]
        out.append((name, level, text))
    out.sort(key=lambda row: row[0].replace("*", "").lower())
    return ["|= Name | Level | What it does"] + ["| %s | %s | %s" % (n, l, t.replace("|", "/")) for n, l, t in out]


NUMBERS = {"strength", "intelligence", "wisdom", "dexterity", "constitution", "charisma", "stealth", "searching",
           "heat vision", "speed", "health", "energy", "luck", "extra attacks", "critical hits", "digging"}


WHERE = {30: "boots", 31: "gloves", 32: "helmet", 33: "visor", 34: "shield", 35: "cloak", 36: "armour", 37: "armour",
         38: "special suit"}


def grouped(words, sign="+"):
    """['strength', 'resists fire', 'resists cold'] -> '+strength, resists fire and cold'"""
    six = ["keeps " + a for a in ("strength", "intelligence", "wisdom", "dexterity", "constitution", "charisma")]
    if all(a in words for a in six):
        words = [w for w in words if w not in six] + ["keeps all attributes"]
    out, groups = [], {}
    for word in words:
        if word in NUMBERS:
            out.append(sign + word)
            continue
        for start in ("resists ", "immune to ", "senses ", "keeps "):
            if word.startswith(start):
                if start not in groups:
                    groups[start] = []
                    out.append(start)
                groups[start].append(word[len(start):])
                break
        else:
            out.append(word)
    return ", ".join(w + (", ".join(groups[w][:-1]) + " and " + groups[w][-1] if len(groups[w]) > 1 else groups[w][0])
                     if w in groups else w for w in out)


def flag_text(record):
    """The abilities of an item in words; an attribute it keeps is named only once."""
    import more
    flags = [f for line in record.get("F", []) for f in re.split(r"[|\s]+", line) if f]
    words = []
    for flag in flags:
        word = more.FLAGS.get(flag)
        if word and flag != "ACTIVATE" and word not in words:
            words.append(word)
    kept = [w[6:] for w in words if w.startswith("keeps ")]
    words = [w for w in words if not w.startswith("keeps ")]
    if kept and all(k in words for k in kept):
        words.append("cannot be drained")
    elif len(kept) == 6:
        words.append("keeps all attributes")
    else:
        words += ["keeps " + k for k in kept]
    text = grouped(words, "-" if "CURSED" in flags else "+")
    return text[:1].upper() + text[1:] + "." if text else ""


# ------------------------------------------------------- enhanced items (egos) --

def egos(*slots):
    import more
    slots = set(slots)
    out = []
    for r in records("e_info"):
        kinds = {more.SLOTS.get(int(t.split(":")[0])) for t in r.get("T", [])}
        if not kinds & slots:
            continue
        sure, maybe, chance = [], [], 100
        for line in ego_lines(r["N"]):
            if line.startswith("R:"):
                chance = int(line[2:])
            elif line.startswith("F:"):
                for flag in re.split(r"[|\s]+", line[2:].strip()):
                    word = more.FLAGS.get(flag)
                    if word and word not in sure + maybe:
                        (sure if chance == 100 else maybe).append(word)
        sure = [w for w in sure if not (w.startswith("keeps ") and w[6:] in sure)]
        sign = "-" if r.get("C", ["0"])[0].split(":")[-1].startswith("-") else "+"
        text = grouped(sure, sign)
        if maybe:
            text += ("; " if text else "") + "perhaps " + grouped(maybe, sign)
        text = more.EGOS.get(r["name"], text)
        if text and clean(r["name"]) != "-":
            places = dict.fromkeys(WHERE[int(t.split(":")[0])] for t in r.get("T", []) if int(t.split(":")[0]) in WHERE)
            out.append((clean(r["name"]), ", ".join(places), text))
    out = sorted(sorted(set(out)), key=lambda row: row[0].replace("*", "").replace("of ", "").lower())
    if "armour" in slots:
        return ["|= Name | On | What it does"] + ["| %s | %s | %s" % row for row in out]
    return ["|= Name | What it does"] + ["| %s | %s" % (row[0], row[2]) for row in out]


@lru_cache(None)
def ego_blocks():
    blocks, number = {}, None
    for line in read("lib/game/e_info.txt").split("\n"):
        if line.startswith("N:"):
            number = int(line.split(":")[1])
            blocks[number] = []
        elif number is not None:
            blocks[number].append(line)
    return blocks


def ego_lines(number):
    return ego_blocks()[number]


# ------------------------------------------------------------------- traps --

def traps():
    out = []
    for r in records("tr_info"):
        text = joined(r)
        name = re.sub(r"\s*Trap$", "", clean(r["name"]))
        level = 0
        if r.get("I"):
            parts = r["I"][0].split(":")
            level = int(parts[2]) if len(parts) > 2 and parts[2].isdigit() else 0
        if text and r["N"]:
            out.append((name, level, text))
    return ["| %s | %s" % (n, t) for n, l, t in sorted(set(out))]


# ------------------------------------------------------------------ stores --

@lru_cache(None)
def store_records():
    return {r["N"]: r for r in records("st_info")}


@lru_cache(None)
def services():
    found = {}
    for r in records("ba_info"):
        cost = [int(c) for c in r.get("C", ["0:0:0"])[0].split(":")]
        found[r["N"]] = (r["name"].strip("* "), cost)
    return found


COMMON = {"Nothing", "Sell an item", "Purchase an item", "Examine an item", "Steal an item"}


def store_line(number):
    store = store_records()[number]
    offers = []
    for action in dict.fromkeys(int(a) for a in store.get("A", [""])[0].split(":") if a):
        name, cost = services()[action]
        if name not in COMMON:
            offers.append(name + (" (%s)" % "{:,}".format(cost[1]) if cost[1] else ""))
    wares = []
    for line in store.get("I", []):
        name = clean(line.split(":", 1)[1])
        if name not in wares:
            wares.append(name)
    text = "; ".join(offers)
    return store["name"], text, wares


def town(name):
    """The special stores of a town and what they do."""
    out = []
    for line in read("lib/game/t_%s.txt" % TOWNS[name]).split("\n"):
        found = re.match(r"^F:(.):74:.*:(\d+)$", line)
        if found and not found.group(1).isdigit():
            title, text, _ = store_line(int(found.group(2)))
            if text:
                out.append("| %s | %s" % (title, text))
    return list(dict.fromkeys(out))


# --------------------------------------------------------------- experience --

def experience():
    text = read("src/server/tables.c")
    start = text.index("player_exp[PY_MAX")
    body = text[text.index("{", start) + 1:text.index("}", start)]
    body = re.sub(r"/\*.*?\*/|//[^\n]*", "", body, flags=re.S)
    need = [int(n) for n in re.findall(r"(\d+)L?\s*,", body)][:98]
    values = [0] + need
    rows = 25
    out = []
    for i in range(rows):
        cells = []
        for column in range(4):
            level = i + rows * column + 1
            cells.append("%4d %12s" % (level, "{:,}".format(values[level - 1])) if level <= len(values) else "")
        out.append(">  " + " ".join(cells).rstrip())
    return [">  " + " ".join(["Lev.   Experience"] * 4)] + out


def depths():
    """Up to which floor is it too easy? The rule is det_req_level() in xtra2.c."""
    def need(level):
        if level < 20:
            return 0
        if level < 30:
            return 375 // (45 - level)
        if level < 50:
            return 650 // (56 - level)
        if level < 65:
            return level * 2
        if level < 75:
            return (level - 65) * 4 + 130
        return level - 75 + 170

    levels = [20, 25, 28, 30, 33, 35, 38, 40, 42, 44, 45, 46, 47, 48, 49, 50, 55, 60, 65, 70, 80, 99]
    rows = 8
    out = [">  " + "   ".join(["Your level  Floor"] * 3)]
    for i in range(rows):
        out.append((">  " + "   ".join("%10d  %5d" % (levels[k], need(levels[k]))
                                        for k in range(i, len(levels), rows))).rstrip())
    return out


# -------------------------------------------------------- species and classes --

@lru_cache(None)
def skills():
    return skilldata.load(ROOT)


def species_table():
    data = skills()
    out = [">  %-12s STR INT WIS DEX CON CHR    HP    Exp  Heat" % "Species"]
    for s in data["species"]:
        out.append(">  %-12s %s   %3d  %4d%%  %2d ft" % (
            s["name"], " ".join("%+3d" % n if n else "  0" for n in s["stats"]), s["hp"], s["exp"], s["infra"] * 10))
    return out


def class_table():
    data = skills()
    out = [">  %-18s STR INT WIS DEX CON CHR    HP    Exp" % "Class"]
    for c in data["classes"]:
        out.append(">  %-18s %s   %3d  +%3d%%" % (
            c["name"], " ".join("%+3d" % n if n else "  0" for n in c["stats"]), c["hp"], c["exp"]))
    return out


SHORT = {"Soldier": "Sol", "Jedi": "Jed", "Smuggler": "Smu", "Infiltrator": "Inf", "Gunslinger": "Gun",
         "Jedi Temple Guard": "Gua", "Bounty Hunter": "Bou", "Adventurer": "Adv", "Specialist": "Spe",
         "Sith": "Sit", "Demolitionist": "Dem"}


def skill_table():
    """How much one point is worth, per class."""
    data = skills()
    names = [SHORT.get(c["name"], c["name"][:3]) for c in data["classes"]]
    out = [">  %-20s %s" % ("Skill", " ".join("%4s" % n for n in names))]
    for skill in data["skills"]:
        if skill["group"]:
            continue
        cells = []
        for c in data["classes"]:
            mod = c["skills"].get(skill["id"])
            ratio = mod[3] if mod and mod[2] == "+" else 0
            cells.append("%4s" % (("%.2f" % (ratio / 1000)) if ratio else "-"))
        if any(cell.strip() != "-" for cell in cells):
            out.append(">  %-20s %s" % (skill["name"][:20], " ".join(cells)))
    return out


def titles():
    """The titles that a character gets, from player_title in tables.c."""
    text = read("src/server/tables.c")
    start = text.index("{", text.index("player_title[MAX_CLASS]"))
    rows = skilldata.c_table("titles[] = " + text[start:], "titles")
    data, out = skills(), []
    for c in data["classes"]:
        index = c["bit"].bit_length() - 1
        if index >= len(rows):
            continue
        names = []
        for entry in rows[index]:
            name = (entry[0] if isinstance(entry, list) else entry).strip('"')
            if name and name not in names:
                names.append(name)
        out.append("| %s | %s" % (c["name"], ", ".join(names)))
    return out


# ---------------------------------------------------------------- dungeons --

def dungeon_table():
    """Floors, length and special rules of the dungeons on Tatooine."""
    rules = {"NO_DESTROY": "walls cannot be blown up", "CAVE": "caves", "MAZE": "a maze", "DARK": "dark",
             "BIG": "large floors", "SMALL": "small floors", "SMALLEST": "tiny floors", "WATER_RIVER": "rivers",
             "RANDOM_TOWNS": "small towns on the way", "MANY_MONSTERS": "crowded", "NO_DOORS": "no doors",
             "EMPTY": "open floors", "CAVERN": "caverns", "NO_RECALL_INTO": "no way in by speeder",
             "NO_MAGIC_MAP": "cannot be scanned", "CIRCULAR_ROOMS": "round rooms"}
    rows = []
    for r in records("d_info"):
        flags = {f for line in r.get("F", []) for f in re.split(r"[|\s]+", line) if f}
        low, high = [int(x) for x in r.get("W", ["0:0"])[0].split(":")[:2]]
        if not low or low > 85 or "UNLISTED" in flags or r["name"] in ("The Dark Hole",):
            continue
        rows.append((low, high, r["name"], ", ".join(text for flag, text in rules.items() if flag in flags)))
    return ["|= Dungeon | Levels | Floors | Special"] + [
        "| %s | %d - %d | %d | %s" % (n, a, b, b - a + 1, s or "-") for a, b, n, s in sorted(rows)]


# -------------------------------------------------------------- techniques --

def techniques():
    text = read("src/server/tables.c")
    body = text[text.index("mtech_lev[MAX_CLASS]"):]
    names = [("Sprint", 0), ("Taunt", 1), ("Dirt", 2), ("Bash", 3), ("Distr", 4), ("Poison", 5), ("Track", 6),
             ("Noise", 7), ("Flash", 8), ("Spin", 10), ("Assass", 11), ("Bersrk", 12), ("ShRun", 15)]
    rows = [[int(n) for n in re.findall(r"\d+", row)] for row in re.findall(r"^\s*\{([\d,\s]+)\},", body, re.M)[:16]]
    parts = []
    for part in (names[:7], names[7:]):
        lines = [">  %-18s%s" % ("", "".join("%8s" % n for n, _ in part))]
        for c in skills()["classes"]:
            row = rows[c["bit"].bit_length() - 1]
            if any(row[i] for _, i in part):
                lines.append(">  %-18s%s" % (c["name"], "".join("%8s" % (row[i] or "-") for _, i in part)))
        parts.append(lines)
    return parts[0] + [""] + parts[1]


def stances():
    text = read("src/server/skills.c")
    body = text[text.index("case SKILL_STANCE:"):text.index("case SKILL_ARCHERY:", text.index("case SKILL_STANCE:"))]
    out = ["|= Class | Defensive | Offensive"]
    for title, tag in (("Soldier", "WARRIOR"), ("Jedi Temple Guard", "PALADIN"), ("Sith", "SITH"),
                       ("Infiltrator", "MIMIC"),
                       ("Bounty Hunter", "RANGER")):
        part = body[body.index("CLASS_" + tag):]
        part = part[:part.index("break;")]
        levels = [int(n) // 10 for n in re.findall(r"new_value >= (\d+)", part)]
        out.append("| %s | %s | %s" % (title, ", ".join(map(str, levels[:3])), ", ".join(map(str, levels[3:6]))))
    return out


# ------------------------------------------------------------------ fighting --

def blows():
    """The most blows per class, from calc_blows_obj() in xtra1.c."""
    text = read("src/server/xtra1.c")
    body = text[text.index("case CLASS_JEDI: num ="):]
    body = text[text.rindex("switch", 0, text.index("case CLASS_JEDI: num =")):]
    names = {"WARRIOR": "Soldier", "JEDI": "Jedi", "SITH": "Sith", "SPECIALIST": "Specialist", "ROGUE": "Smuggler",
             "RUNEMASTER": "Demolitionist", "MIMIC": "Infiltrator", "ARCHER": "Gunslinger",
             "PALADIN": "Jedi Temple Guard", "RANGER": "Bounty Hunter", "ADVENTURER": "Adventurer"}
    found = {}
    for tag, num in re.findall(r"^\s*case CLASS_(\w+):\s*num = (\d+);", body, re.M):
        if tag in names and tag not in found:
            found[tag] = int(num)
    groups = {}
    for tag, num in found.items():
        groups.setdefault(num, []).append(names[tag])
    return ["| %d | %s" % (n, ", ".join(sorted(groups[n]))) for n in sorted(groups, reverse=True)]


def unarmed():
    """Blows of Unarmed Combat."""
    return ["|= Skill | Blows"] + ["| %d | %d" % row for row in
                                   ((2, 2), (10, 3), (20, 4), (30, 5), (40, 6), (45, 7), (50, 8))]


def hold():
    """adj_str_hold[]: what a character can wield."""
    text = read("src/server/tables.c")
    start = text.index("adj_str_hold[")
    body = text[text.index("{", start):text.index("};", start)]
    pairs = re.findall(r"(\d+)\s*/\*\s*([\d/+\-*]+)\s*\*/", body)
    rows, last = [], None
    for value, name in pairs:
        if value == last:
            continue
        last = value
        rows.append((name.split("-")[0].rstrip("+"), value))
    third = (len(rows) + 2) // 3
    out = [">  " + "   ".join(["Strength   Weight"] * 3)]
    for i in range(third):
        out.append((">  " + "   ".join("%-8s %5s lb" % rows[k] for k in range(i, len(rows), third))).rstrip())
    return out


# ------------------------------------------------------------- special gear --

def special_gear():
    """Plain weapons and armour that can do something, without what only the other worlds have."""
    skip = {"Lightsabers"}
    rows, sabers = [], []
    for r in records("k_info"):
        info = r.get("I")
        kind = int(info[0].split(":")[0]) if info else 0
        flags = " ".join(r.get("F", []))
        if kind not in (6, 15, 21, 22, 23, 24, 30, 31, 32, 33, 34, 35, 36, 37, 38):
            continue
        if "WINNERS_ONLY" in flags or "INSTA_ART" in flags:
            continue
        text = flag_text(r)
        if text == "Burns.":
            sabers.append(clean(r["name"]))
        elif text:
            rows.append((clean(r["name"]), r["W"][0].split(":")[0], text))
    rows = sorted(sorted(set(rows)), key=lambda row: row[0].lower())
    return (["|= Name | Level | What it does", "| All real lightsabers | 10+ | Burns."] +
            ["| %s | %s | %s" % row for row in rows])


def recipes():
    """The blast charges, from mix_chemicals() in spells2.c."""
    names = {"cc": "charcoal", "su": "sulfur", "sp": "saltpetre", "as": "ammonia salt", "mp": "metal powder",
             "mh": "metal hydroxide", "me": "caustic ash", "mc": "caustic salt", "vi": "vitriol", "ru": "rust",
             "lo": "fuel", "wa": "water", "sw": "brine", "ac": "acid"}
    effects = {"BLAST": ("Blast", "Explodes"), "XBLAST": ("Large blast", "Explodes, bigger"),
               "SBLAST": ("Surgical", "Several explosions in a line"), "QUAKE": ("Ground-shaking", "An earthquake"),
               "DESTRUCTION": ("Destructor", "Destroys everything around it"), "FIRE": ("Fire", "A ball of fire"),
               "FIRESTORM": ("Firestorm", "Burning ground"), "FIREWALL": ("Firewall", "A wall of fire"),
               "WRECKING": ("Wrecking", "Rubble that blocks the way"), "CASCADING": ("Cascading", "Walls"),
               "TACTICAL": ("Tactical", "Walls around it"), "FLASHBOMB": ("Flash bomb", "Blinds"),
               "CONCUSSION": ("Concussive", "Stuns"), "XCONCUSSION": ("Large concussive", "Stuns more"),
               "UNDERGROUND": ("Underground", "Water or lava comes up")}
    fuses = {r["I"][0].split(":")[1]: r["I"][0].split(":")[2] for r in records("k_info")
             if r.get("I") and r["I"][0].startswith("47:")}
    numbers = dict(re.findall(r"#define SV_CHARGE_(\w+)\s+(\d+)", read("src/common/defines.h")))
    text = read("src/server/spells2.c")
    body = text[text.index("Check for valid crafting results!"):]
    body = body[body.index("#else"):body.index("#endif", body.index("#else"))]
    out = ["|= Charge | Seconds | What it does, and what you need"]
    for test, kind in re.findall(r"if \((.*?)\)\s*q_ptr->sval = SV_CHARGE_(\w+);", body, re.S):
        mixes = []
        for part in test.split("||"):
            need = [(n, names[w]) for w, n in re.findall(r"\b(\w\w) == (\d)", part) if n != "0"]
            mixes.append(" + ".join(("%s " % n if n != "1" else "") + name for n, name in need))
        title, effect = effects[kind]
        out.append("| %s | %s | %s: %s" % (title, fuses[numbers[kind]], effect, " - or - ".join(mixes)))
    return out


def blow_limit():
    """how many blows fit into one turn: one per frame, and how many frames a turn has"""
    source = read("src/server/tables.c")

    def numbers(name):
        part = source[source.index(name + "[256] = {"):]
        part = re.sub(r"/\*.*?\*/", "", part[part.index("{") + 1:part.index("};")], flags=re.S)
        return [int(n) for n in re.findall(r"\d+", part)]
    energy, floors = numbers("extract_energy"), numbers("level_speeds")
    out = ["|= Speed | Outside | Floor 1 | Floor 30 | Floor 60 | Floor 85 and deeper"]
    for speed in (10, 20, 30, 40, 50, 70, 90):
        out.append("| +%d | " % speed + " | ".join(
            str(min(20, -(-floors[f] * 5 // energy[110 + speed]))) for f in (0, 1, 30, 60, 85)))
    return out


@lru_cache(None)
def blasters():
    """gun_info[] of the game: {sval: {voltage, drain, rate, range, handling, spread}}"""
    source = read("src/server/tables.c")
    part = source[source.index("gun_type gun_info[] = {"):]
    words = ("voltage", "drain", "rate", "range", "handling", "spread")
    rows = re.findall(r"^\t\{(\d+), (\d+), (\d+), (\d+), (\d+), (\d+), (\d+)(?:, \d+)?\}", part[:part.index("\n};")], re.M)
    return {int(row[0]): dict(zip(words, map(int, row[1:]))) for row in rows if row[0] != "0"}


def accuracy():
    """how often a human Gunslinger with 18/20 dexterity hits from different distances,
    worked out like blaster_hit_chance() in cmd2.c does it"""
    source = read("src/common/defines.h")

    def number(name):
        return int(re.search(r"#define %s\s+(\d+)" % name, source).group(1))
    plus, skill, marks = number("BLASTER_AIM_PLUS"), number("BLASTER_AIM_GUN_SKILL"), number("BLASTER_AIM_MARKSMAN")
    low, high = number("BLASTER_MIN_HIT"), number("BLASTER_MAX_HIT")
    calm_gun, calm_marks = number("BLASTER_STEADY_GUN"), number("BLASTER_STEADY_MARKSMAN")
    full = number("BLASTER_GEAR_FULL")
    guns = (("DL-44 (pistol)", 17), ("E-11 (rifle)", 22), ("DLT-19 (heavy)", 42), ("DLT-20A (sniper)", 62))
    people = (("Level 1, no training", 1, 0, 0, 0),
              ("Level 25, both skills at 25", 25, 25, 25, 0),
              ("Level 25, both skills at 25, equipment +20", 25, 25, 25, 20),
              ("Level 50, both skills at 50", 50, 50, 50, 0),
              ("Level 50, both skills at 50, equipment +30", 50, 50, 50, 30),
              ("Level 50, both skills at 50, equipment +%d" % full, 50, 50, 50, full))
    squares = (1, 3, 6, 10, 15)
    out = []
    for who, level, gun_skill, marksmanship, hits in people:
        aim = 84 + plus * 7 + skill * gun_skill // 50 + marks * marksmanship // 50 + plus * hits
        left = 100 - calm_gun * gun_skill // 50 - calm_marks * marksmanship // 50
        armour = 12 + level * 17 // 10
        out += ["# " + who, "", "|= Squares away | " + " | ".join(map(str, squares))]
        for name, sval in guns:
            gun = blasters()[sval]
            chances = []
            for far in squares:
                chance = aim * 1000 // (aim + (gun["handling"] + gun["spread"] * far) * left // 100 + armour // 2)
                chance += (1000 - chance) * min(hits, full) * (100 - left) // (full * (calm_gun + calm_marks))
                chances.append((chance + 5) // 10)
            out.append("| %s | " % name + " | ".join("%d%%" % min(high, max(low, c)) for c in chances))
        out.append("")
    return out


def activated(what):
    """what happens when you press A, taken from the descriptions in object1.c"""
    import more
    source, defines = read("src/server/object1.c"), read("src/common/defines.h")
    source = source[source.rindex("item_activation(object_type"):]
    out = []

    def number(name):
        return int(re.search(r"#define %s\s+(\d+)" % name, defines).group(1))

    def add(name, text):
        effect, pause = re.match(r"(.*?)(?: every ([\d.+d]+) turns)?$", text).groups()
        for old, new in more.ACTIVATE:
            effect = re.sub(old, new, effect)
        effect = re.sub(r"\((\d+)\.\.(\d+)\)", r"(\1 to \2 damage)", effect)
        if pause:
            low, high = re.match(r"(\d+)(?:\.\.(\d+))?", pause).groups()
            extra = re.search(r"\+d(\d+)", pause)
            pause = "%s-%d" % (low, int(high or low) + (int(extra.group(1)) if extra else 0))
        out.append((name, pause or "once", effect[0].upper() + effect[1:] + "."))
    if what == "armour":
        names = {int(r["I"][0].split(":")[1]): clean(r["name"]) for r in records("k_info")
                 if r.get("I", [""])[0].startswith("38:")}
        for sv, text in re.findall(r'case (SV_DRAGON_\w+):\s*(?://[^\n]*\s*)*return\("([^"]*)"\)', source):
            if number(sv) in names:
                add(names[number(sv)], text)
    else:
        kinds = {tuple(r["I"][0].split(":")[:2]): clean(r["name"]) for r in records("k_info") if "I" in r}
        for tval, letters, word in ((45, "RING", "Cuff of "), (40, "AMULET", "Pendant of ")):
            for sv, text in re.findall(r'case (SV_%s_\w+):\s*(?://[^\n]*\s*)*return\("([^"]*)"\)' % letters, source):
                name = kinds.get((str(tval), str(number(sv))))
                if name:
                    add(word + name, text)
        egos_ = {r["N"]: r for r in records("e_info")}
        for ego, text in re.findall(r'is_ego_p\(o_ptr, (EGO_\w+)\)\)\s*return\("([^"]*)"\)', source):
            r = egos_.get(number(ego))
            if r:
                add(clean(r["name"]), text)
    return ["|= Thing | Turns | What it does"] + ["| %s | %s | %s" % row for row in sorted(out)]


def good_loot(deepest="40"):
    """bosses who are not too strong and always leave something very good"""
    out = []
    for r in records("r_info"):
        level = int(r.get("W", ["0"])[0].split(":")[0])
        if "DROP_GREAT" in " ".join(r.get("F", [])) and 0 < level <= int(deepest) and len(r["name"]) > 3:
            out.append((level, r["name"]))
    return ["| %s | level %d" % (name, level) for level, name in sorted(out)]
