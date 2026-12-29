"""Reads everything the website shows straight out of the StarNET folder.

Nothing is written twice: the guide comes from StarNET-Guide.txt, the news from
the git history, the other pages from README.md, and the skill builder from the
same files that the game itself is built from.
"""
import html
import re
import subprocess
from pathlib import Path

import skilldata

REPO_URL = "https://github.com/epCode/StarNET"
SOURCES = (["StarNET-Guide.txt", "README.md", "lib/text/news.txt"] + skilldata.SOURCES)


def read(root, name):
    return (Path(root) / name).read_text(encoding="utf-8", errors="replace")


# ---------------------------------------------------------------- the guide --

class Section:
    def __init__(self, sid, title, lines):
        self.id, self.title, self.lines = sid, title, lines
        self.parent = sid.split(".")[0] if "." in sid else None
        self.children = []

    @property
    def label(self):
        return "(%s) %s" % (self.id, self.title)


class Guide:
    """The guide, cut into its chapters: '(6) Weapons' and '(6.1) Blasters'."""

    HEADING = re.compile(r"^\((\d+(?:\.\d+)*[a-z]?)\)\s+(\S.*)$")

    def __init__(self, text):
        self.text = text
        lines = [line.rstrip() for line in text.expandtabs(8).splitlines()]
        # A heading is a numbered line with a ruler (=== or ---) below it. The
        # list of contents has the same lines, but without rulers.
        starts = [i for i in range(len(lines) - 1)
                  if self.HEADING.match(lines[i]) and self.is_ruler(lines[i + 1])]
        if not starts:
            raise ValueError("no chapters found in the guide")
        self.sections, self.by_id = [], {}
        for n, start in enumerate(starts):
            end = starts[n + 1] if n + 1 < len(starts) else len(lines)
            sid, title = self.HEADING.match(lines[start]).groups()
            section = Section(sid, title, self.trim(lines[start:end]))
            if sid in self.by_id:
                continue
            self.sections.append(section)
            self.by_id[sid] = section
        for section in self.sections:
            if section.parent in self.by_id:
                self.by_id[section.parent].children.append(section)
        self.chapters = [s for s in self.sections if s.parent not in self.by_id]

        # In front of the first chapter: the title, a note about keys that only
        # work inside the game, and the list of contents.
        front = self.trim(lines[:starts[0]])
        at = next((i for i, line in enumerate(front) if line.strip() == "Contents"), None)
        title_end = next((i for i, line in enumerate(front) if i and not line), len(front))
        self.front = front[:title_end]
        self.contents = front[at:] if at is not None else (
            ["Contents"] + [("    " if s.parent in self.by_id else "") + s.label for s in self.sections])

    @staticmethod
    def is_ruler(line):
        return len(line) >= 3 and set(line) in ({"="}, {"-"})

    @classmethod
    def trim(cls, lines):
        """Drops empty lines at both ends, and the ruler above the next chapter."""
        lines = list(lines)
        while lines and (not lines[-1] or (cls.is_ruler(lines[-1]) and len(lines) > 2)):
            lines.pop()
        while lines and not lines[0]:
            lines.pop(0)
        return lines

    def page(self, sid):
        """The sections shown on one page. A chapter without a text of its own
        shows its first part too, so that nobody lands on an empty page."""
        section = self.by_id[sid]
        if len(section.lines) <= 2 and section.children:
            return [section, section.children[0]]
        return [section]

    def neighbours(self, sid):
        order = self.sections
        first = order.index(self.by_id[sid])
        last = order.index(self.page(sid)[-1])
        return (order[first - 1] if first else None,
                order[last + 1] if last + 1 < len(order) else None)

    def descriptions(self, sid):
        """'- Name' with an indented text below it, as in the chapters about
        species and classes."""
        found, name = {}, None
        for line in self.by_id[sid].lines if sid in self.by_id else []:
            if line.startswith("- "):
                name = line[2:].strip()
                found[name] = []
            elif name and line.startswith("    "):
                found[name].append(line.strip())
            elif line:
                name = None
        return {key: " ".join(value) for key, value in found.items()}

    def find_descriptions(self, title):
        for section in self.chapters:
            if section.title.lower() == title:
                return self.descriptions(section.id)
        return {}

    # -- search

    @staticmethod
    def matches(line, parts):
        """Places in a line where the search fits. A * stands for any text."""
        low, spans, pos = line.lower(), [], 0
        if len(low) != len(line):
            return []
        while True:
            start = low.find(parts[0], pos)
            if start < 0:
                return spans
            end = start + len(parts[0])
            for part in parts[1:]:
                at = low.find(part, end)
                if at < 0:
                    return spans
                end = at + len(part)
            spans.append((start, end))
            pos = end

    @staticmethod
    def parts(query):
        return [part for part in query.lower().split("*") if part.strip()]

    def search(self, query):
        """Yields (section, first row, last row, row of the first match)."""
        parts = self.parts(query)
        if not parts:
            return
        for section in self.sections:
            found = None
            for row, line in enumerate(section.lines):
                if not self.matches(line, parts):
                    continue
                if found and row - 2 <= found[1]:
                    found[1] = row + 1
                    continue
                if found:
                    yield (section, *found)
                found = [max(0, row - 2), row + 1, row]
            if found:
                yield (section, *found)


# ---------------------------------------------------------------- README.md --

class Markdown:
    """Turns the small part of Markdown that README files use into HTML."""

    ITEM = re.compile(r"^( {0,3})([-*+]|\d{1,3}[.)])( +)(?=\S)")

    @classmethod
    def inline(cls, text):
        codes = []

        def keep(match):
            codes.append("<code>%s</code>" % html.escape(match.group(2).strip().replace("\\|", "|")))
            return "\0%d\0" % (len(codes) - 1)

        text = re.sub(r"(`+)(.+?)\1", keep, text.replace("\0", ""))
        text = html.escape(text, quote=False)
        text = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", cls.link, text)
        text = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", text)
        text = re.sub(r"(?<![\w*])\*([^*\s][^*]*)\*(?![\w*])", r"<i>\1</i>", text)
        return re.sub("\0(\\d+)\0", lambda m: codes[int(m.group(1))], text)

    @staticmethod
    def link(match):
        label, url = match.group(1), html.unescape(match.group(2))
        if not re.match(r"(https?://|mailto:|#)", url):
            if re.match(r"[a-z][a-z0-9+.-]*:", url, re.I):
                return label
            url = "%s/blob/main/%s" % (REPO_URL, url.lstrip("./"))
        return '<a href="%s">%s</a>' % (html.escape(url), label)

    @classmethod
    def render(cls, lines, tight=False):
        out, i = [], 0
        while i < len(lines):
            line = lines[i]
            if not line.strip():
                i += 1
            elif line.startswith("```"):
                end = i + 1
                while end < len(lines) and not lines[end].startswith("```"):
                    end += 1
                out.append(cls.code(lines[i + 1:end]))
                i = end + 1
            elif line.startswith("    "):
                end = i
                while end < len(lines) and (lines[end].startswith("    ") or not lines[end].strip()):
                    end += 1
                out.append(cls.code([l[4:] for l in lines[i:end]]))
                i = end
            elif re.match(r"#{1,6} ", line):
                marks, text = line.split(" ", 1)
                out.append("<h%d>%s</h%d>" % (len(marks), cls.inline(text.strip(" #")), len(marks)))
                i += 1
            elif line.startswith("|") and i + 1 < len(lines) and re.match(r"^\|[\s:|-]+\|?\s*$", lines[i + 1]):
                end = i + 2
                while end < len(lines) and lines[end].startswith("|"):
                    end += 1
                out.append(cls.table([line] + lines[i + 2:end]))
                i = end
            elif cls.ITEM.match(line):
                text, i = cls.items(lines, i)
                out.append(text)
            else:
                end = i + 1
                while (end < len(lines) and lines[end].strip() and not cls.ITEM.match(lines[end])
                       and not re.match(r"#{1,6} |```", lines[end])):
                    end += 1
                text = cls.inline(" ".join(l.strip() for l in lines[i:end]))
                out.append(text if tight else "<p>%s</p>" % text)
                i = end
        return "\n".join(out)

    @staticmethod
    def code(lines):
        return "<pre>%s</pre>" % html.escape("\n".join(lines).strip("\n"))

    @classmethod
    def items(cls, lines, i):
        ordered = lines[i].lstrip()[0].isdigit()
        items, loose = [], False
        while i < len(lines):
            match = cls.ITEM.match(lines[i])
            if not match or match.group(2)[0].isdigit() != ordered:
                break
            indent = len(match.group(0))
            body, i = [lines[i][indent:]], i + 1
            while i < len(lines):
                line = lines[i]
                if line.strip() and len(line) - len(line.lstrip()) < min(indent, 2):
                    if cls.ITEM.match(line) or not body[-1].strip():
                        break
                body.append(line[indent:] if not line[:indent].strip() else line.lstrip())
                i += 1
            while body and not body[-1].strip():
                body.pop()
                loose = loose or (i < len(lines) and bool(cls.ITEM.match(lines[i])))
            loose = loose or any(not l.strip() for l in body)
            items.append(body)
        tag = "ol" if ordered else "ul"
        return "<%s>\n%s\n</%s>" % (
            tag, "\n".join("<li>%s</li>" % cls.render(b, tight=not loose) for b in items), tag), i

    @classmethod
    def table(cls, lines):
        rows = [[c.strip() for c in re.split(r"(?<!\\)\|", l.strip()[1:].rstrip()[:-1])] for l in lines]
        head = "".join("<th>%s</th>" % cls.inline(c) for c in rows[0])
        body = "\n".join("<tr>%s</tr>" % "".join("<td>%s</td>" % cls.inline(c) for c in r) for r in rows[1:])
        return '<table class="list">\n<tr>%s</tr>\n%s\n</table>' % (head, body)


class Readme:
    """README.md, cut at its '## ' headings."""

    def __init__(self, text):
        self.sections, fenced = [("", [])], False
        for line in text.expandtabs(4).splitlines():
            fenced ^= line.startswith("```")
            if line.startswith("## ") and not fenced:
                self.sections.append((line[3:].strip(), []))
            elif not (line.startswith("# ") and not fenced):
                self.sections[-1][1].append(line)
        self.intro = Markdown.render(self.sections.pop(0)[1])

    def render(self, wanted):
        return "\n".join("<h2>%s</h2>\n%s" % (Markdown.inline(title), Markdown.render(lines))
                         for title, lines in self.sections if wanted(title.lower()))


# ------------------------------------------------------------------ the rest --

def git(root, *args, timeout=120):
    done = subprocess.run(["git", "-C", str(root), *args], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          timeout=timeout, universal_newlines=True, encoding="utf-8", errors="replace")
    if done.returncode:
        raise RuntimeError("git %s: %s" % (args[0], done.stderr.strip() or done.returncode))
    return done.stdout


class Commit:
    def __init__(self, record):
        self.hash, self.date, self.title, self.body = (record.split("\x1f") + [""] * 4)[:4]
        self.body = " ".join(self.body.split())
        self.url = "%s/commit/%s" % (REPO_URL, self.hash)


def commits(root, limit=200):
    log = git(root, "log", "-n", str(limit), "--format=%H%x1f%cI%x1f%s%x1f%b%x1e")
    return [Commit(record.strip("\n")) for record in log.split("\x1e") if record.strip()]


def tagline(root):
    """The line under the name on the title screen of the game."""
    for line in read(root, "lib/text/news.txt").splitlines():
        found = re.match(r'^\s*(?:\{.)?\s*"(.+)"\s*$', line)
        if found:
            return found.group(1)
    raise ValueError("no line in quotes in lib/text/news.txt")


class Site:
    """One consistent state of everything. Built after every update; when a part
    cannot be read, the last good version of that part stays on the website."""

    PARTS = {
        "guide": lambda root: Guide(read(root, "StarNET-Guide.txt")),
        "readme": lambda root: Readme(read(root, "README.md")),
        "commits": commits,
        "tagline": tagline,
        "skills": skilldata.load,
    }

    def __init__(self, root, previous=None):
        self.errors = {}
        for name, build in self.PARTS.items():
            try:
                value = build(root)
            except Exception as error:  # whatever is wrong with it, the website stays up
                self.errors[name] = "%s: %s" % (type(error).__name__, error)
                value = getattr(previous, name, None)
            setattr(self, name, value)
        self.version = self.commits[0].hash if self.commits else "local"
