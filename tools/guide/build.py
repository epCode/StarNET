#!/usr/bin/env python3
"""Puts the handwritten sections of tools/guide/text into StarNET-Guide.txt.

    python3 tools/guide/build.py            build
    python3 tools/guide/build.py --check    only say what is wrong

The guide has two sources. The first sections of each chapter come from base.py.
This one adds the sections in text/0.txt to text/9.txt behind them, gives them
their numbers, and writes the list of contents. It can run as often as you
like: sections that it knows are taken out first and put back in fresh. So after
base.py has written a new guide, just run this one again.

How the text files work:

    ## Title                 a new section; the number comes by itself
    plain lines              a paragraph, wrapped to fit
    * text                   a point in a list (  * for a point below a point)
    - Name | text            an entry: the name, and the text indented below it
    + Name | text            the same for techniques: the search in the game finds these
    | a | b | c              a table row; the last column is wrapped
    |= a | b | c             the headline of a table
    > text                   shown exactly as it is
    # HEADLINE               a headline inside a section
    [[Title]]                becomes the number of that section, like 6.7
    {{name}} {{name:x}}      a table made from the game's files, see tables.py
    // text                  a note for whoever edits the file
"""
import re
import sys
import textwrap
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True

GUIDE = ROOT / "StarNET-Guide.txt"
WIDTH = 79
HEAD = re.compile(r"^\((\d)(?:\.(\d+))?\) (\S.*)$")


OLD_WORDS = [("nether", "radiation"), ("nexus", "pulse"), ("chaos", "plasma"), ("shards", "shrapnel"),
             ("for the undead", "for droids")]


def is_rule(line):
    return len(line) > 9 and set(line) in ({"="}, {"-"})


class Section:
    def __init__(self, chapter, title, body, ours):
        self.chapter, self.title, self.body, self.ours = chapter, title, body, ours
        self.number = None


def read_guide(text):
    """-> (front matter, {chapter: (title, own text)}, [sections])"""
    # Spaces at the end of a line stay: the game looks for them behind names
    lines = text.split("\n")
    marks = []
    for i in range(len(lines) - 1):
        found = HEAD.match(lines[i])
        if found and is_rule(lines[i + 1]):
            marks.append((i, found))
    if not marks:
        raise SystemExit("StarNET-Guide.txt has no chapters")

    def body(start, end):
        part = lines[start:end]
        while part and (not part[-1].strip() or is_rule(part[-1])):
            part.pop()
        while part and not part[0].strip():
            part.pop(0)
        return part

    front = lines[:marks[0][0]]
    while front and (not front[-1].strip() or is_rule(front[-1])):
        front.pop()
    chapters, sections = {}, []
    for n, (i, found) in enumerate(marks):
        end = marks[n + 1][0] if n + 1 < len(marks) else len(lines)
        chapter, number, title = int(found.group(1)), found.group(2), found.group(3)
        if number is None:
            chapters[chapter] = (title, body(i + 2, end))
        else:
            sections.append(Section(chapter, title, body(i + 2, end), False))
    return front, chapters, sections


def wrap(text, first="", rest=None, width=WIDTH):
    return textwrap.wrap(text, width, initial_indent=first, subsequent_indent=first if rest is None else rest,
                         break_long_words=False, break_on_hyphens=False) or [first.rstrip()]


def table(rows, width=WIDTH):
    """Rows of cells -> lines. All columns but the last are as wide as their
    longest cell; the last one is wrapped."""
    columns = max(len(cells) for _, cells in rows)
    sizes = [max((len(cells[c]) for _, cells in rows if c < len(cells) - 1), default=0) for c in range(columns - 1)]
    indent = "  "
    room = width - len(indent) - sum(sizes) - 2 * len(sizes)
    if room < 12:
        raise SystemExit("this table is too wide:\n" + "\n".join(" | ".join(c) for _, c in rows[:3]))
    out = []
    for head, cells in rows:
        left = indent + "".join(cell.ljust(size) + "  " for cell, size in zip(cells[:-1], sizes))
        start = left if len(cells) == columns else indent + "  ".join(cells[:-1]) + "  "
        for n, part in enumerate(wrap(cells[-1], width=max(24, width - len(start))) if cells[-1] else [""]):
            out.append(((start if n == 0 else " " * len(start)) + part).rstrip())
        if head:
            out.append(indent + "-" * (max(len(line) for line in out[-1:]) - 2 if out else 10))
    return out


def render(source, name, links=lambda text: text):
    """The body of one section -> lines of the guide."""
    import tables
    out, para, rows = [], [], []

    def blank():
        if out and out[-1]:
            out.append("")

    def flush():
        if para:
            out.extend(wrap(" ".join(para)))
            para.clear()
        if rows:
            out.extend(table(rows))
            rows.clear()

    item = None  # an unfinished point or entry: [first indent, rest indent, words]

    def finish():
        nonlocal item
        if item:
            out.extend(wrap(" ".join(item[2]), item[0], item[1]))
            item = None

    def plain(text):
        """\\\\ is a backslash and \\| is a line that does not end a column."""
        return text.replace("\x01", "\\").replace("\x00", "|")

    for line in source:
        if not line.startswith("> "):
            line = line.replace("\\\\", "\x01").replace("\\|", "\x00")
        made = re.match(r"^\{\{(\w+)(?::(.*))?\}\}$", line.strip())
        if line.startswith("//"):
            continue
        if made:
            finish(), flush()
            text = getattr(tables, made.group(1))(*(made.group(2) or "").split(",") if made.group(2) else ())
            out.extend(render(links("\n".join(text)).split("\n"), name))
        elif not line.strip():
            finish(), flush(), blank()
        elif line.startswith("|"):
            finish()
            if para:
                flush(), blank()
            head = line.startswith("|=")
            rows.append((head, [plain(cell.strip()) for cell in line[2 if head else 1:].split("|")]))
        elif line.startswith("> ") or line == ">":
            finish(), flush()
            out.append(line[2:].rstrip())
        elif line.startswith("# "):
            finish(), flush(), blank()
            out.append(line[2:].strip().upper())
        elif re.match(r"^ *\* ", line):
            finish(), flush()
            depth = 2 + (len(line) - len(line.lstrip()))
            item = [" " * depth + "* ", " " * (depth + 2), [plain(line.lstrip()[2:].strip())]]
        elif line.startswith("- "):
            finish(), flush(), blank()
            head, _, text = line[2:].partition("|")
            out.append("- " + plain(head.strip()))
            item = ["    ", "    ", [plain(text.strip())]] if text.strip() else None
        elif line.startswith("+ "):
            finish(), flush()
            head, _, text = line[2:].partition("|")
            out.append("    " + plain(head.strip()))
            item = ["      ", "      ", [plain(text.strip())]]
        elif item:
            item[2].append(plain(line.strip()))
        else:
            if rows:
                flush(), blank()
            para.append(plain(line.strip()))
    finish(), flush()
    while out and not out[-1]:
        out.pop()
    return out


def say_it_like_the_game(body):
    """The generated chapters sometimes use the old names of the elements."""
    out, i = [], 0
    while i < len(body):
        line = body[i]
        i += 1
        if not line.startswith(" "):
            out.append(line)
            continue
        # everything with the same indentation is one paragraph
        indent = re.match(" *", line).group()
        part = [line]
        while i < len(body) and re.match(" *", body[i]).group() == indent and body[i].strip():
            part.append(body[i])
            i += 1
        text = "\n".join(part)
        for old, new in OLD_WORDS:
            text = re.sub(r"\b%s\b" % old.replace(" ", r"\s+"), new, text)
        new = text.split("\n")
        if text != "\n".join(part) and max(map(len, new)) > WIDTH:
            new = wrap(" ".join(text.split()), indent, width=WIDTH - 1)
        out += new
    return out


def read_sources():
    sections = []
    for chapter in range(10):
        path = HERE / "text" / ("%d.txt" % chapter)
        if not path.exists():
            continue
        title, body = None, []
        for line in path.read_text(encoding="utf-8").split("\n") + ["## "]:
            if line.startswith("## "):
                if title:
                    sections.append(Section(chapter, title, body, True))
                title, body = line[3:].strip(), []
            else:
                body.append(line.rstrip())
    return sections


def build(text):
    front, chapters, sections = read_guide(text)
    ours = read_sources()
    known = {s.title for s in ours}
    old = Path(HERE / "retired.txt")
    if old.exists():  # titles that were renamed or dropped, so that old copies go away
        known |= {line.strip() for line in old.read_text(encoding="utf-8").split("\n") if line.strip()}
    theirs = [s for s in sections if s.title not in known]
    for section in theirs:
        section.body = say_it_like_the_game(section.body)
    merged, numbers, problems = {}, {}, []
    for chapter in sorted(chapters):
        merged[chapter] = [s for s in theirs if s.chapter == chapter] + [s for s in ours if s.chapter == chapter]
        numbers[chapters[chapter][0]] = str(chapter)
        for n, section in enumerate(merged[chapter], 1):
            section.number = "%d.%d" % (chapter, n)
            if section.title in numbers:
                problems.append("two sections are called '%s'" % section.title)
            numbers[section.title] = section.number

    # the in-game help jumps to titles, so they have to exist
    client = (GUIDE.parent / "src/client/c-cmd.c").read_text(encoding="latin-1")
    table_ = client[client.find("guide_topic[][2] = {"):]
    jumps = re.findall(r'\{ "[^"]*", "([^"]*)" \}', table_[:table_.find("};")])
    jumps += re.findall(r'find_guide_chapter\(chapter, "([^"]*)"\)', client)
    words = re.findall(r'\{ "([^"]*)", "', table_[:table_.find("};")])
    for word in sorted({w for w in words if words.count(w) > 1}):
        problems.append("src/client/c-cmd.c has the word '%s' twice" % word)
    for title in jumps:
        if title not in numbers:
            problems.append("src/client/c-cmd.c wants a section called '%s'" % title)

    def link(found):
        title = " ".join(found.group(1).split())
        if title not in numbers:
            problems.append("[[%s]] does not exist" % title)
        return numbers.get(title, "?")

    def links(text):
        return re.sub(r"\[\[([^\[\]]+)\]\]", link, text)

    for section in ours:
        section.body = render(links("\n".join(section.body)).split("\n"), section.title, links)
        for line in section.body:
            if len(line) > WIDTH:
                problems.append("too long in '%s': %s" % (section.title, line))
            if not line.isascii():
                problems.append("strange letter in '%s': %s" % (section.title, line))

    start = front.index("Contents") if "Contents" in front else len(front)
    out = front[:start] + ["Contents"]
    for chapter in sorted(chapters):
        out.append("(%d) %s" % (chapter, chapters[chapter][0]))
        out += ["    (%s) %s" % (s.number, s.title) for s in merged[chapter]]
    for chapter in sorted(chapters):
        title, body = chapters[chapter]
        out += ["", "", "=" * WIDTH, "(%d) %s" % (chapter, title), "=" * WIDTH, ""] + body
        for section in merged[chapter]:
            out += ["", "", "(%s) %s" % (section.number, section.title), "-" * WIDTH, ""] + section.body
    return "\n".join(out) + "\n", problems, len(ours)


def main():
    text = GUIDE.read_text(encoding="utf-8")
    new, problems, count = build(text)
    for problem in dict.fromkeys(problems):
        print("PROBLEM:", problem)
    again, _, _ = build(new)
    if again != new:
        print("PROBLEM: building twice gives something else")
        problems.append("unstable")
    if "--check" not in sys.argv and not problems:
        GUIDE.write_text(new, encoding="utf-8")
    print("%d own sections, %d lines" % (count, new.count("\n")))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
