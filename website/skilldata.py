"""Reads species, classes, skills and techniques of the Force out of the game's own files,
for the skill builder. The rules are the ones in src/server/skills.c."""
import ast
import operator
import re
from pathlib import Path

DEFINES = "src/common/defines.h"
TABLES = "src/server/tables.c"
SKILLS = "lib/game/s_info.txt"
RULES = "src/server/skills.c"
MASTERS = "src/server/xtra2.c"
SCHOOLS = "lib/scpt/spells.lua"
SOURCES = [DEFINES, TABLES, SKILLS, RULES, MASTERS, SCHOOLS]
STATS = ("STR", "INT", "WIS", "DEX", "CON", "CHR")
CAPS = {"MAX_1": 1000, "MAX_10": 10000, "MAX_20": 20000, "MAX_25": 25000}

OPERATORS = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul, ast.BitOr: operator.or_,
             ast.BitAnd: operator.and_, ast.USub: operator.neg, ast.Invert: operator.invert}


class Defines(dict):
    def __init__(self, text):
        for name, value in re.findall(r"^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+([^\n]*)", text, re.M):
            self.setdefault(name, re.sub(r"/\*.*|//.*", "", value).strip())

    def number(self, text, depth=0):
        """The value of a C expression like 'CF_ALL&~CFR' or '20+100'."""
        def value(node):
            if isinstance(node, ast.Constant) and isinstance(node.value, int):
                return int(node.value)
            if isinstance(node, ast.Name):
                if node.id in ("TRUE", "FALSE"):
                    return int(node.id == "TRUE")
                if depth > 8:
                    raise ValueError("circular define " + node.id)
                return self.number(self[node.id], depth + 1)
            if isinstance(node, ast.BinOp):
                return OPERATORS[type(node.op)](value(node.left), value(node.right))
            if isinstance(node, ast.UnaryOp):
                return OPERATORS[type(node.op)](value(node.operand))
            raise ValueError("cannot read " + text)

        plain = re.sub(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b", r"\1", text.strip())
        return value(ast.parse(plain, mode="eval").body)


def c_table(text, name):
    """The rows of a C array as nested lists of strings."""
    start = re.search(r"\b%s\s*\[[^\]]*\]\s*=\s*\{" % name, text)
    if not start:
        raise ValueError("no table " + name)
    token = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])\'|/\*.*?\*/|//[^\n]*|[{},]|[^\s{},"\'/]+|\s+|.', re.S)
    stack, word = [[]], []

    def finish():
        if word:
            stack[-1].append("".join(word))
            word.clear()

    for match in token.finditer(text, start.end()):
        t = match.group()
        if t.isspace() or t.startswith(("/*", "//")):
            continue
        if t == "{":
            stack.append([])
        elif t == "}":
            finish()
            done = stack.pop()
            if not stack:
                return done
            stack[-1].append(done)
        elif t == ",":
            finish()
        else:
            word.append(t)
    raise ValueError("table %s does not end" % name)


def skill_mods(rows, defines):
    """{ SKILL_X, '+', value, '+', ratio } -> {number: [vmod, value, mmod, ratio]}"""
    mods = {}
    for skill, vmod, value, mmod, ratio in rows:
        mods.setdefault(defines.number(skill), [vmod[1], defines.number(value), mmod[1], defines.number(ratio)])
    return mods


def species(row, defines):
    number = defines.number
    return {"name": row[0].strip('"'), "stats": [number(x) for x in row[1]], "hp": number(row[10]),
            "exp": number(row[11]), "infra": number(row[22]), "classes": number(row[23]),
            "skills": skill_mods(row[25], defines)}


def character_class(row, index, defines):
    number = defines.number
    if number(row[2]):
        return None  # hidden: one of TomeNET's retired classes
    return {"name": row[0].strip('"'), "bit": 1 << index, "stats": [number(x) for x in row[4]],
            "hp": number(row[22]), "exp": number(row[23]), "skills": skill_mods(row[24], defines), "caps": {}}


def skill_list(text):
    """s_info.txt -> the skills in the order and depth of the game's skill screen."""
    names, flags, tree, friends, enemies, number = {}, {}, [], [], [], None
    for line in text.splitlines():
        key, _, rest = line.partition(":")
        if key == "N":
            number, name = rest.split(":", 1)
            number = int(number)
            names[number], flags[number] = name.strip(), set()
        elif key == "F" and number is not None:
            flags[number] |= {f.strip() for f in rest.split("|")}
        elif key == "T":
            tree.append(rest.split(":"))
        elif key in "fO" and "%" in rest:
            skill, other = rest.split(":")
            other, percent = other.split("%")
            friends.append((skill, other, int(percent) if key == "f" else -int(percent)))
        elif key == "E":
            enemies.append(rest.split(":"))
    ids = {}
    for number, name in sorted(names.items()):
        ids.setdefault(name, number)

    skills = []

    def walk(father, depth):
        for parent, child in tree:
            if parent == father and "HIDDEN" not in flags[ids[child]]:
                n = ids[child]
                skills.append({
                    "id": n, "name": child, "depth": depth, "group": "DUMMY" in flags[n],
                    "cap": next((CAPS[f] for f in CAPS if f in flags[n]), 50000),
                    "raises": [[ids[s], p] for s, other, p in friends if other == child and s in ids],
                    "stops": [ids[s] for s, other in enemies if other == child and s in ids]})
                walk(child, depth + 1)

    walk("Main", 0)
    if not skills:
        raise ValueError("no skills in " + SKILLS)
    return skills


def masters(text, defines):
    """What a Jedi or Sith Master gets on top, from shape_Maia_skills()."""
    found = {}
    for case in re.finditer(r"case TRAIT_(\w+)_MASTER:", text):
        name, block = case.group(1), text[case.end():text.index("break;", case.end())]
        master = {"set": {}, "better": {}}
        for skill, ratio in re.findall(r"s_info\[(SKILL_\w+)\]\.mod = (\d+);", block):
            base = re.search(r"s_info\[%s\]\.value = (\d+);" % skill, block)
            master["set"][defines.number(skill)] = [int(base.group(1)) if base else 0, int(ratio)]
        for skill, percent in re.findall(r"improve_skill_mod\(p_ptr, (SKILL_\w+), (\d+)\)", block):
            master["better"][defines.number(skill)] = int(percent)
        if master["set"] or master["better"]:
            found[name.capitalize()] = master
    return found


# Who can learn from which holocrons: learn_side() and learn_reason() in lib/scpt/s_aux.lua
FORCE = ("Jedi", "Jedi Temple Guard", "Sith", "Adventurer")
LEARNERS = {"MIND_TRICKS": ("Jedi", "Sith", "Adventurer"), "HEALING": ("Jedi", "Jedi Temple Guard", "Adventurer"),
            "PROTECTION": ("Jedi", "Jedi Temple Guard", "Adventurer"), "LIGHTNING": ("Sith", "Adventurer"),
            "CHOKE": ("Sith",), "RAGE": ("Sith",), "JEDI_MASTERY": ("Jedi",), "SITH_MASTERY": ("Sith",)}

# What they know from the start: force_birth() in src/server/force.c
BEGIN = {"Jedi": ("Force Push", "Force Barrier", "Ignite"), "Jedi Temple Guard": ("Force Barrier", "Ignite"),
         "Sith": ("Shock", "Fury", "Ignite")}


def techniques(root):
    """The techniques of the Force, from the scripts lib/scpt/f_*.lua."""
    trees = dict(re.findall(r'SCHOOL_(\w+)\s*=\s*add_school\s*\{.*?\["name"\]\s*=\s*"([^"]+)"', read(root, SCHOOLS), re.S))
    found = []
    for path in sorted((Path(root) / "lib/scpt").glob("f_*.lua")):
        for block in re.split(r"=\s*add_spell\b", path.read_text(encoding="utf-8", errors="replace"))[1:]:
            name = re.search(r'\["name"\]\s*=\s*"([^"]+)"', block)
            base = re.search(r'\["level"\]\s*=\s*(\d+)', block)
            tree = re.search(r'\["school"\]\s*=\s*\{?\s*SCHOOL_(\w+)', block)
            # Some don't exist any more, and passive powers cost a kyber crystal instead of skill points
            if '["gone"]' in block or '["passive"]' in block:
                continue
            # Release Minds comes with You Are Not Needed
            if name and base and tree and tree.group(1) in trees and name.group(1) != "Release Minds":
                found.append({"name": name.group(1), "base": int(base.group(1)), "tree": trees[tree.group(1)],
                              "classes": LEARNERS.get(tree.group(1), FORCE),
                              "free": [c for c in BEGIN if name.group(1) in BEGIN[c]], "master": tree.group(1).endswith("_MASTERY")})
    order = list(trees.values())
    return sorted(found, key=lambda t: (order.index(t["tree"]), t["base"]))


def read(root, name):
    return (Path(root) / name).read_text(encoding="utf-8", errors="replace")


def load(root):
    defines = Defines(read(root, DEFINES))
    tables = read(root, TABLES)
    classes = [character_class(row, i, defines) for i, row in enumerate(c_table(tables, "class_info"))]
    # Some classes can train a skill only up to 10
    for cls, skill, cap in re.findall(
            r"pclass == (CLASS_\w+) && i == (SKILL_\w+)\)\s*p_ptr->s_info\[i\]\.flags1 \|= SKF1_(MAX_\d+);",
            read(root, RULES)):
        n = defines.number(cls)
        if n < len(classes) and classes[n]:
            classes[n]["caps"][defines.number(skill)] = CAPS[cap]
    for name, master in masters(read(root, MASTERS), defines).items():
        for cls in classes:
            if cls and cls["name"] == name:
                cls["master"] = master
    return {
        "species": [species(row, defines) for row in c_table(tables, "race_info")],
        "classes": [cls for cls in classes if cls],
        "skills": skill_list(read(root, SKILLS)),
        "techniques": techniques(root),
        "statNames": STATS,
        "pointsPerLevel": 5 if not defines.get("SKILL_NB_BASE") else max(
            int(n) for n in re.findall(r"define\s+SKILL_NB_BASE\s+(\d+)", read(root, DEFINES))),
        "maxLevel": defines.number("PY_MAX_PLAYER_LEVEL"),
    }
