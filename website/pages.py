"""Turns the content into HTML, laid out like the TomeNET website."""
import html
import json
import re
from datetime import datetime
from urllib.parse import urlencode

from content import REPO_URL

NAME = "StarNET"
TABS = [
    ("/", "News"),
    ("/about", "About " + NAME),
    ("/getting-started", "Getting started"),
    ("/downloads", "Downloads"),
    ("/guide", "The Guide"),
    ("/skill-builder", "Skill builder"),
    ("/links", "Links"),
]
GUIDE_FILE = NAME + "-Guide.txt"
MISSING = "<p>This part of the repository could not be read. It comes back with the next update that fixes it.</p>"

esc = html.escape


def date(stamp, clock=False):
    when = datetime.fromisoformat(stamp)
    return "%d %s" % (when.day, when.strftime("%B %Y, %H:%M" if clock else "%B %Y"))


def layout(site, title, body):
    tabs = "".join('<li><a href="%s">%s</a></li>' % (url, esc(label)) for url, label in TABS)
    footer = ""
    if site.commits:
        last = site.commits[0]
        footer = 'Last update from GitHub: %s (<a href="%s">%s</a>)' % (
            date(last.date, clock=True), esc(last.url), last.hash[:7])
    return """<!DOCTYPE html>
<html lang="en"><head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>%s | %s</title>
<link rel="stylesheet" href="/static/style.css">
<link rel="icon" href="/static/icon.png">
</head>

<body>
<div id="header">
<div id="brand">
<img src="/static/icon.png" alt="" width="48" height="48">
<div><h1>%s</h1><h6>%s</h6></div>
</div>
<div id="nav"><ul>%s</ul></div>
</div>
<div id="content">
%s
<div id="footer">%s</div>
</div>
</body></html>
""" % (esc(title), NAME, NAME, esc(site.tagline or ""), tabs, body, footer)


# ---------------------------------------------------------------- the guide --

LINKS = re.compile(
    r"(?P<url>(?:https?://|www\.)[^\s<>\"')]*[^\s<>\"').,;:!?])"
    r"|(?:\bsee |\(|\bchapters? |\band |^\s+)(?P<part>\d+\.\d+[a-z]?)(?=[\s).,;:]|$)"
    r"|\b[Cc]hapter (?P<chapter>\d+)(?![\d.]*\d)")


def guide_url(sid, highlight=None, row=None):
    query = {"chapter": sid}
    if highlight:
        query["highlight"] = highlight
    return "/guide?" + urlencode(query) + ("#r%d" % row if row is not None else "")


def line_html(guide, text, parts=(), links=None):
    """One line of the guide, with its links and the marked search matches."""
    if links is None:
        links = []
        for match in LINKS.finditer(text):
            kind = match.lastgroup
            value = match.group(kind)
            if kind == "url":
                target = value if value.startswith("http") else "https://" + value
            elif value in guide.by_id:
                # a bare number at the start of a line counts only as "(see\n 9.12)"
                if match.group().isspace() or (match.group()[:1].isspace() and text[match.end():][:1] != ")"):
                    continue
                target = guide_url(value)
            else:
                continue
            links.append((match.start(kind), match.end(kind), target))
    marks = guide.matches(text, parts) if parts else []

    def marked(start, end):
        out, at = [], start
        for a, b in marks:
            a, b = max(a, start), min(b, end)
            if a < b:
                out += [esc(text[at:a], quote=False), '<span class="highlight">',
                        esc(text[a:b], quote=False), "</span>"]
                at = b
        return "".join(out) + esc(text[at:end], quote=False)

    out, at = [], 0
    for start, end, target in links:
        out += [marked(at, start), '<a href="%s">' % esc(target), marked(start, end), "</a>"]
        at = end
    return "".join(out) + marked(at, len(text))


def rows_html(guide, section, first, last, parts=(), anchors=True):
    return "\n".join(
        ('<a id="r%d"></a>' % row if anchors else "") + line_html(guide, section.lines[row], parts, None if row else [])
        for row in range(first, min(last + 1, len(section.lines))))


def search_form(query, size, legend, focus=False):
    return """<form action="/guide" method="GET">
<fieldset>
<legend>%s</legend>
<input type="text" name="search" size="%d" maxlength="100" value="%s"%s>
<input type="submit" value="Search">
</fieldset></form>""" % (legend, size, esc(query), " autofocus" if focus else "")


def guide_nav(guide, current):
    """The list of chapters on the left. The open chapter shows its parts."""
    def entry(sid, label):
        if sid == current:
            return "&raquo; <b>%s</b>" % esc(label)
        return '&raquo; <a href="%s">%s</a>' % (esc(guide_url(sid)), esc(label))

    opened = guide.by_id.get(current)
    out = ["<div>%s</div>" % entry("Contents", "Contents")]
    for chapter in guide.chapters:
        out.append("<div>%s</div>" % entry(chapter.id, chapter.label))
        if opened and chapter.id in (opened.id, opened.parent):
            out += ['<div class="chapters">%s</div>' % entry(s.id, s.label) for s in chapter.children]
    return "\n".join(out) + "\n<br>\n" + search_form("", 30, '<a href="/guide?search=">Search</a>')


def guide_layout(site, title, current, body):
    return layout(site, title + " | The Guide", """<div class="guide">
<div class="guide_nav">
%s
</div>
<div class="guide_content">
%s
</div>
</div>""" % (guide_nav(site.guide, current), body))


def guide_contents(site):
    guide = site.guide
    lines = [esc(line) for line in guide.front] + ["", ""]
    for line in guide.contents:
        found = re.match(r"^\s*\((\d+(?:\.\d+)*[a-z]?)\)", line)
        links = []
        if found and found.group(1) in guide.by_id:
            links = [(len(line) - len(line.lstrip()), len(line), guide_url(found.group(1)))]
        lines.append(line_html(guide, line, links=links))
    return guide_layout(site, "Contents", "Contents", """<p>The latest guide is also available as a text file at <a href="/%s">%s</a></p>
<hr>
<pre class="chapter_text">%s</pre>""" % (GUIDE_FILE, GUIDE_FILE, "\n".join(lines)))


def guide_chapter(site, sid, highlight):
    guide = site.guide
    before, after = guide.neighbours(sid)

    def cell(word, section):
        if not section:
            return "<td>&nbsp;</td>"
        return '<td><a href="%s">%s<br>%s</a></td>' % (esc(guide_url(section.id)), word, esc(section.label))

    steps = '<table class="steps"><tr>%s%s</tr></table>' % (cell("Previous", before), cell("Next", after))
    parts = guide.parts(highlight or "")
    page = guide.page(sid)
    text = "\n\n\n".join(rows_html(guide, s, 0, len(s.lines), parts, anchors=n == 0) for n, s in enumerate(page))
    return guide_layout(site, page[0].label, sid,
                        '%s\n<pre class="chapter_text">%s</pre>\n%s' % (steps, text, steps))


def guide_missing(site):
    return guide_layout(site, "Not found", None, "<p>This chapter does not exist.</p>")


def guide_search(site, query):
    guide = site.guide
    out = [search_form(query, 50, "Search", focus=True),
           '<p class="hint">Wildcard character * is supported.</p>']
    if query.strip():
        out.append('<p>You searched for "%s".</p>' % esc(query))
        parts, count = guide.parts(query), 0
        for section, first, last, row in guide.search(query):
            count += 1
            out.append('<div class="result_header">&raquo; <a href="%s">%s</a></div>\n'
                       '<div class="result"><pre>%s</pre></div>' % (
                           esc(guide_url(section.id, query, row)), esc(section.label),
                           rows_html(guide, section, first, last, parts, anchors=False)))
        if not count:
            out.append("<p>No results.</p>")
    return guide_layout(site, "Search", None, "\n".join(out))


def guide(site, query):
    if not site.guide:
        return 503, layout(site, "The Guide", MISSING)
    if "search" in query:
        return 200, guide_search(site, query["search"][:100])
    sid = query.get("chapter", "Contents")
    if sid == "Contents":
        return 200, guide_contents(site)
    if sid not in site.guide.by_id:
        return 404, guide_missing(site)
    return 200, guide_chapter(site, sid, query.get("highlight", "")[:100])


# ---------------------------------------------------------- the other pages --

def news(site):
    items = []
    for commit in site.commits or []:
        text = esc(commit.title) + (". " + esc(commit.body) if commit.body else "")
        items.append('<li>%s: %s (<a href="%s">details</a>)</li>' % (
            commit.date[:10], text, esc(commit.url)))
    return layout(site, "News", "%s\n<h1>News</h1>\n<ul>\n%s\n</ul>" % (
        site.readme.intro if site.readme else "", "\n".join(items)))


def is_about(title):
    return "licence" in title or "license" in title or "thanks" in title


def about(site):
    body = site.readme.intro + "\n" + site.readme.render(is_about) if site.readme else MISSING
    return layout(site, "About " + NAME, "<h1>About %s</h1>\n%s" % (NAME, body))


def getting_started(site):
    if not site.readme:
        return layout(site, "Getting started", MISSING)
    quick = site.guide.by_id.get("0") if site.guide else None
    hint = '<p>You do not have the game yet? See <a href="/downloads">Downloads</a>.'
    if quick:
        hint += ' For your first hour in the game, read <a href="%s">%s</a> in the guide.' % (
            esc(guide_url("0")), esc(quick.label))
    return layout(site, "Getting started", "<h1>Getting started</h1>\n%s</p>\n%s" % (
        hint, site.readme.render(lambda title: not is_about(title))))


def downloads(site):
    return layout(site, "Downloads", """<h1>Downloads</h1>
<h2>Latest version</h2>
<ul>
<li><a href="%(repo)s/archive/refs/heads/main.zip">%(name)s source code - ZIP archive</a></li>
<li>With git, which makes updates easy (<code>git pull</code>):
<pre>git clone %(repo)s</pre></li>
</ul>
<p>How to start it: see <a href="/getting-started">Getting started</a>.</p>
<h2>The guide</h2>
<ul>
<li><a href="/%(guide)s">%(guide)s</a></li>
</ul>""" % {"repo": REPO_URL, "name": NAME, "guide": GUIDE_FILE})


def links(site):
    entries = [
        (REPO_URL, NAME + " GitHub repository"),
        (REPO_URL + "/commits/main", "All changes to " + NAME),
        ("https://www.tomenet.eu/", "TomeNET, the game that %s is made out of" % NAME),
        ("https://www.tomenet.eu/guide.php", "The TomeNET guide"),
        ("https://github.com/TomenetGame/tomenet", "TomeNET GitHub repository"),
    ]
    return layout(site, "Links", "<h1>Links</h1>\n<ul>\n%s\n</ul>" % "\n".join(
        '<li><a href="%s">%s</a></li>' % (esc(url), esc(label)) for url, label in entries))


def skill_builder(site):
    if not site.skills:
        return layout(site, "Skill Builder", "<h1>%s Skill Builder</h1>\n%s" % (NAME, MISSING))
    data = dict(site.skills)
    for kind in ("species", "classes"):
        texts = site.guide.find_descriptions(kind) if site.guide else {}
        data[kind] = [dict(entry, text=texts.get(entry["name"], "")) for entry in data[kind]]
    return layout(site, "Skill Builder", """<h1>%s Skill Builder</h1>
<noscript><p>The skill builder needs JavaScript.</p></noscript>
<div class="summary" id="summary"></div>
<div id="options">
<select id="species" aria-label="Species"></select>
<select id="class" aria-label="Class"></select>
<input type="button" value="RESET" id="reset">
<label id="master_label" hidden><input type="checkbox" id="master"> <span></span></label>
<label><input type="checkbox" id="hide_info"> Do not show extra information</label>
</div>
<p class="banner" id="points"></p>
<div id="info"></div>
<table class="skills" id="skills"></table>
<div id="force" hidden>
<h2>Techniques of the Force</h2>
<p>They are learned from holocrons, for skill points, or in temples, for free. Each one grows with your level by itself.</p>
<table class="skills" id="techniques"></table>
</div>
<script type="application/json" id="data">%s</script>
<script src="/static/skills.js"></script>""" % (
        NAME, json.dumps(data, separators=(",", ":")).replace("<", "\\u003c")))


def not_found(site):
    return layout(site, "Not found", "<h1>Not found</h1>\n<p>This page does not exist.</p>")


PAGES = {"/": news, "/about": about, "/getting-started": getting_started, "/downloads": downloads,
         "/links": links, "/skill-builder": skill_builder}


def near(page, path):
    """Makes the links to our own pages start from this page instead of from the top
    of the address. So the website also works in a folder like example.com/starnet/."""
    top = "../" * (path.count("/") - 1) or "./"
    return re.sub(r'\b(href|src|action)="/', lambda match: match.group(1) + '="' + top, page)


def respond(site, address, query):
    """(status, HTML) for an address."""
    path = address.rstrip("/") or "/"
    if path == "/guide":
        status, page = guide(site, query)
    elif path in PAGES:
        status, page = 200, PAGES[path](site)
    else:
        status, page = 404, not_found(site)
    return status, near(page, address)
