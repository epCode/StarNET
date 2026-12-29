#!/usr/bin/env python3
"""The StarNET guide website. Needs Python 3.8 or newer and git, nothing else.

  python3 server.py            show this folder at http://localhost:8420
  python3 server.py --check    only test whether everything can be read

On a server, install.sh sets it up as a service that follows GitHub. The service
has its own copy of the repository and these settings:

  STARNET_FOLLOW=main          follow this branch. ONLY for a copy that nobody
                               works in: local changes there are thrown away.
  STARNET_SECRET=...           the secret of the GitHub webhook
  STARNET_POLL=30              seconds between two looks at GitHub
  STARNET_HOST, STARNET_PORT   where to listen (127.0.0.1, 8420)
"""
import hashlib
import hmac
import os
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qsl, urlsplit

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))

import content  # noqa: E402
import pages  # noqa: E402

BRANCH = os.environ.get("STARNET_FOLLOW", "")
SECRET = os.environ.get("STARNET_SECRET", "").encode()
POLL = max(10, int(os.environ.get("STARNET_POLL", "30")))
HOST = os.environ.get("STARNET_HOST", "127.0.0.1")
PORT = int(os.environ.get("STARNET_PORT", "8420"))
STATIC = {"/static/style.css": "text/css; charset=utf-8", "/static/skills.js": "text/javascript; charset=utf-8",
          "/static/icon.png": "image/png"}
MAX_HOOK = 25 * 1024 * 1024  # GitHub never sends more


def log(*words):
    print(*words, flush=True)


class Website:
    """Holds what is shown right now, and keeps it up to date."""

    def __init__(self):
        self.site = content.Site(ROOT)
        self.report()
        self.static = {url: (HERE / url.lstrip("/")).read_bytes() for url in STATIC}
        self.running = self.code()
        self.stamp = self.stamps()
        self.look = threading.Event()
        self.lock = threading.Lock()

    def report(self):
        for part, error in self.site.errors.items():
            log("Cannot read the %s, the last good version stays: %s" % (part, error))

    @staticmethod
    def code():
        """Tells one version of the website's own files from another."""
        files = sorted(HERE.glob("*.py")) + [HERE / url.lstrip("/") for url in STATIC]
        return [(f.name, hashlib.sha256(f.read_bytes()).digest()) for f in files if f.exists()]

    # -- following GitHub

    def follow(self):
        """Runs all the time: looks at GitHub after every push that the webhook
        reports, and every POLL seconds in case there is no webhook."""
        broken = False
        while True:
            try:
                self.update()
                if broken:
                    log("GitHub answers again.")
                broken = False
            except Exception as error:
                if not broken:
                    log("Cannot update, will keep trying: %s" % error)
                broken = True
            self.look.wait(POLL)
            self.look.clear()

    def update(self):
        content.git(ROOT, "fetch", "--quiet", "--no-tags", "origin", "+refs/heads/%s" % BRANCH, timeout=900)
        old = content.git(ROOT, "rev-parse", "HEAD").strip()
        new = content.git(ROOT, "rev-parse", "FETCH_HEAD").strip()
        if old == new and self.site.version == new:
            return
        content.git(ROOT, "reset", "--quiet", "--hard", new, timeout=900)
        if self.code() != self.running:
            # The website itself has changed: start the new version, if it works
            check = subprocess.run([sys.executable, str(HERE / "server.py"), "--check"], timeout=120,
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True)
            if check.returncode == 0:
                log("Updated to %s with a new version of the website, starting it." % new[:7])
                os.execv(sys.executable, [sys.executable, str(HERE / "server.py")])
            log("The new version of the website does not work, the old one keeps running:\n" + check.stdout)
        self.site = content.Site(ROOT, self.site)
        self.report()
        log("Updated to %s: %s" % (new[:7], self.site.commits[0].title if self.site.commits else ""))

    # -- without GitHub: notice when a file in this folder changes

    @staticmethod
    def stamps():
        files = [ROOT / name for name in content.SOURCES] + [HERE / url.lstrip("/") for url in STATIC]
        return [f.stat().st_mtime_ns if f.exists() else 0 for f in files]

    def refresh(self):
        with self.lock:
            now = self.stamps()
            if now != self.stamp:
                self.stamp = now
                self.site = content.Site(ROOT, self.site)
                self.report()
                self.static = {url: (HERE / url.lstrip("/")).read_bytes() for url in STATIC}


class Handler(BaseHTTPRequestHandler):
    server_version, sys_version = "StarNET", ""
    protocol_version = "HTTP/1.1"
    timeout = 30
    website = None

    def do_GET(self):
        url = urlsplit(self.path)
        if not BRANCH:
            self.website.refresh()
        site = self.website.site
        if url.path in STATIC:
            return self.send(200, STATIC[url.path], self.website.static[url.path])
        if url.path == "/" + pages.GUIDE_FILE and site.guide:
            return self.send(200, "text/plain; charset=utf-8", site.guide.text.encode())
        path = url.path.rstrip("/") or "/"
        try:
            query = dict(parse_qsl(url.query, keep_blank_values=True, max_num_fields=20))
            status, page = pages.respond(site, path, query)
        except ValueError:
            status, page = 400, pages.not_found(site)
        self.send(status, "text/html; charset=utf-8", page.encode("utf-8", "replace"))

    do_HEAD = do_GET

    def send(self, status, kind, body):
        # Browsers ask every time, so nobody sees an old page. If nothing has
        # changed the answer is empty and quick.
        tag = '"%s"' % hashlib.sha256(body).hexdigest()[:20]
        fresh = status == 200 and tag in self.headers.get("If-None-Match", "")
        self.send_response(304 if fresh else status)
        self.send_header("ETag", tag)
        self.send_header("Cache-Control", "no-cache")
        if not fresh:
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("Content-Security-Policy", "default-src 'self'; frame-ancestors 'none'; base-uri 'none'")
        self.end_headers()
        if not fresh and self.command != "HEAD":
            self.wfile.write(body)

    def do_POST(self):
        """GitHub calls /github-webhook after every push. The message is only
        believed if it is signed with the secret, and it only means: look now."""
        self.close_connection = True
        size = self.headers.get("Content-Length", "")
        if urlsplit(self.path).path != "/github-webhook" or not SECRET or not BRANCH:
            return self.answer(404, "Not found")
        if not size.isdigit() or int(size) > MAX_HOOK:
            return self.answer(413, "Too long")
        seal, left = hmac.new(SECRET, digestmod=hashlib.sha256), int(size)
        while left:
            piece = self.rfile.read(min(left, 65536))
            if not piece:
                return self.answer(400, "Incomplete")
            seal.update(piece)
            left -= len(piece)
        good = "sha256=" + seal.hexdigest()
        if not hmac.compare_digest(good.encode(), self.headers.get("X-Hub-Signature-256", "").encode()):
            return self.answer(403, "Wrong signature")
        if self.headers.get("X-GitHub-Event") == "push":
            self.website.look.set()
        self.answer(202, "Thanks")

    def answer(self, status, text):
        body = (text + "\n").encode()
        self.send_response(status)
        self.send_header("Content-Type", "text/plain; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *args):
        pass  # nginx already keeps a log of visitors


def check():
    """Reads everything and builds every page once. The running website starts a
    new version of itself only if this finds nothing wrong."""
    site = content.Site(ROOT)
    for part, error in site.errors.items():
        log("Cannot read the %s: %s" % (part, error))
    addresses = [(path, {}) for path in pages.PAGES] + [("/guide", {}), ("/guide", {"search": "jabba"})]
    if site.guide:
        addresses += [("/guide", {"chapter": s.id}) for s in site.guide.sections]
    for path, query in addresses:
        pages.respond(site, path, query)
    log("%d pages work, %d parts could not be read." % (len(addresses), len(site.errors)))
    return 1 if site.errors else 0


def main():
    if "--check" in sys.argv:
        return check()
    website = Handler.website = Website()
    server = ThreadingHTTPServer((HOST, PORT), Handler)
    server.daemon_threads = True
    log("The website runs at http://%s:%d" % (HOST, PORT))
    if BRANCH:
        threading.Thread(target=website.follow, daemon=True).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        return 0


if __name__ == "__main__":
    sys.exit(main())
