# The StarNET guide website

A website like TomeNET's, for StarNET. It has no content of its own. Everything on
it is read out of this repository, so a push changes the website too:

| Page | Comes from |
|---|---|
| The Guide, with search | `StarNET-Guide.txt` |
| News | the commits: title, and text if there is one |
| About, Getting started | `README.md` |
| Skill builder | the tables that the game is built from (`tables.c`, `s_info.txt`, `lib/scpt`) |
| Line under the name | the title screen, `lib/text/news.txt` |

New chapters in the guide and new parts of the README show up by themselves. A
chapter starts with a line like `(6.1) Blasters` and a line of `=` or `-` below it.

## Look at it on your own computer

    python3 website/server.py

Then open http://localhost:8420. It shows the files in your folder, also the ones
that you have not committed yet.

## Put it on a server

You need a Linux server (Debian, Ubuntu, Arch or Fedora). For a domain, first make an
`A` record that points to the server. Then run this on the server:

    curl -fsSLO https://raw.githubusercontent.com/epCode/StarNET/main/website/install.sh
    sudo sh install.sh guide.example.com

Without a domain, use the IP address of the server. Then there is no HTTPS.

If nginx on that server already shows another website, this one can live in a folder of it:

    sudo sh install.sh example.com/starnet

That adds one line to the settings of the other website, and keeps a copy of how they
were before in `/etc/nginx`. If nginx does not like the result, everything is put back.

The script installs git, Python and nginx, gets a certificate, and starts the website
as a service that starts again by itself. At the end it shows what to enter at
[Settings, Webhooks](https://github.com/epCode/StarNET/settings/hooks/new) on GitHub.

## Updates

- With the webhook, GitHub tells the website about every push. It takes a second or two.
- Without it, the website looks at GitHub every 30 seconds.
- The website updates itself too. A new version of its own files is tested first, and if
  it does not work, the old one keeps running.
- If a file cannot be read after a push, its last good version stays on the website.

Whoever can push to this repository can run code on the server, but only as the user
`starnet-web`, who can write nowhere except in `/var/lib/starnet-web`.

## If something is wrong

    journalctl -u starnet-web -n 30         what it has been doing
    sudo systemctl restart starnet-web      start it again
    sudo cat /etc/starnet-web.env           settings and the webhook secret

To remove it:

    sudo systemctl disable --now starnet-web
    sudo rm -r /etc/systemd/system/starnet-web.service /etc/starnet-web.env /var/lib/starnet-web
    sudo rm /etc/nginx/*/starnet-web.conf && sudo systemctl reload nginx
    sudo userdel starnet-web

If it was in a folder of another website, the line `include /etc/nginx/snippets/starnet-web*.conf;`
in the settings of that one does nothing any more, and you can delete it.

## Look

`static/style.css` is the look and `static/icon.png` the logo (48x48). The tabs are at
the top of `pages.py`.
