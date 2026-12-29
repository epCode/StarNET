#!/bin/sh
# Puts the StarNET guide website on a Linux server, for example a Linode.
#
#   sudo sh install.sh guide.example.com     with your own domain and HTTPS
#   sudo sh install.sh 203.0.113.5           with only the address of the server
#
# It can be run again at any time, for example to change the domain.
set -eu

REPO=https://github.com/epCode/StarNET
NAME=starnet-web
HOME_DIR=/var/lib/$NAME
CLONE=$HOME_DIR/StarNET
SETTINGS=/etc/$NAME.env
PORT=8420

say() { printf '\n== %s\n' "$*"; }
die() { printf 'Error: %s\n' "$*" >&2; exit 1; }

SITE=${1:-}
case "$SITE" in
	""|-*) sed -n '2,7s/^# \{0,1\}//p' "$0"; exit 1 ;;
	*[!A-Za-z0-9.-]*) die "'$SITE' is not a domain or an IPv4 address. Leave out https:// and slashes." ;;
esac
case "$SITE" in *[!0-9.]*) DOMAIN=yes ;; *) DOMAIN=no ;; esac
[ "$(id -u)" = 0 ] || die "please run it with sudo"
command -v systemctl >/dev/null || die "this server has no systemd"
cd /

# Something else than nginx may already answer on port 80
OTHER=
if command -v ss >/dev/null; then
	OTHER=$(ss -Hltnp 'sport = :80' 2>/dev/null | sed -n 's/.*users:(("\([^"]*\)".*/\1/p' | grep -v '^nginx$' | head -n 1 || true)
fi

say "Installing what it needs"
WANT="git python3"
[ -n "$OTHER" ] || WANT="$WANT nginx"
[ -n "$OTHER" ] || [ $DOMAIN = no ] || WANT="$WANT certbot"
if command -v apt-get >/dev/null; then
	case "$WANT" in *certbot*) WANT="$WANT python3-certbot-nginx" ;; esac
	apt-get update -qq
	# shellcheck disable=SC2086
	DEBIAN_FRONTEND=noninteractive apt-get install -y -qq $WANT >/dev/null
elif command -v pacman >/dev/null; then
	case "$WANT" in *certbot*) WANT="$WANT certbot-nginx" ;; esac
	WANT=$(echo "$WANT" | sed 's/python3/python/')
	# shellcheck disable=SC2086
	pacman -S --needed --noconfirm $WANT >/dev/null
elif command -v dnf >/dev/null; then
	case "$WANT" in *certbot*) WANT="$WANT python3-certbot-nginx" ;; esac
	# shellcheck disable=SC2086
	dnf install -y -q $WANT >/dev/null
else
	echo "Unknown Linux. Please make sure that these are installed: $WANT"
fi
PYTHON=$(command -v python3) || die "python3 is missing"
"$PYTHON" -c 'import sys; sys.exit(sys.version_info < (3, 8))' || die "Python 3.8 or newer is needed"

say "Getting StarNET from GitHub"
id "$NAME" >/dev/null 2>&1 || useradd --system --home-dir "$HOME_DIR" --shell "$(command -v nologin || echo /bin/false)" "$NAME"
install -d -o "$NAME" -g "$NAME" -m 755 "$HOME_DIR"
if [ ! -d "$CLONE/.git" ]; then
	runuser -u "$NAME" -- env HOME="$HOME_DIR" git clone --quiet --filter=blob:none --branch main "$REPO" "$CLONE"
fi
[ -f "$CLONE/website/server.py" ] || die "there is no website folder in $CLONE"

say "Starting the website"
if [ ! -s "$SETTINGS" ]; then
	umask 077
	cat > "$SETTINGS" <<-END
		# Settings of the StarNET guide website, see website/server.py
		STARNET_FOLLOW=main
		STARNET_SECRET=$("$PYTHON" -c 'import secrets; print(secrets.token_hex(24))')
		STARNET_POLL=30
		STARNET_PORT=$PORT
	END
	umask 022
fi
PORT=$(sed -n 's/^STARNET_PORT=//p' "$SETTINGS")
SECRET=$(sed -n 's/^STARNET_SECRET=//p' "$SETTINGS")

cat > /etc/systemd/system/$NAME.service <<END
[Unit]
Description=StarNET guide website
After=network-online.target
Wants=network-online.target

[Service]
User=$NAME
EnvironmentFile=$SETTINGS
Environment=HOME=$HOME_DIR GIT_TERMINAL_PROMPT=0
ExecStart=$PYTHON $CLONE/website/server.py
Restart=always
RestartSec=5
# It may write to its own folder and nowhere else
ProtectSystem=strict
ReadWritePaths=$HOME_DIR
ProtectHome=yes
PrivateTmp=yes
PrivateDevices=yes
NoNewPrivileges=yes
ProtectKernelTunables=yes
ProtectControlGroups=yes
RestrictAddressFamilies=AF_UNIX AF_INET AF_INET6
MemoryMax=300M

[Install]
WantedBy=multi-user.target
END
systemctl daemon-reload
systemctl enable --quiet $NAME
systemctl restart $NAME
n=0
until "$PYTHON" -c "import urllib.request as u; u.build_opener(u.ProxyHandler({})).open('http://127.0.0.1:$PORT/', timeout=5)" 2>/dev/null; do
	n=$((n + 1))
	[ $n -lt 20 ] || die "the website does not answer. Look at: journalctl -u $NAME -n 30"
	sleep 1
done
echo "It runs."

SCHEME=http
if [ -n "$OTHER" ]; then
	say "Port 80 already belongs to '$OTHER'"
	echo "nginx was not installed. Tell $OTHER to pass $SITE on to http://127.0.0.1:$PORT"
	echo "For Caddy, add this to the Caddyfile:  $SITE { reverse_proxy 127.0.0.1:$PORT }"
	echo "For Apache:  ProxyPass / http://127.0.0.1:$PORT/  (with mod_proxy_http)"
else
	say "Setting up nginx"
	if [ -d /etc/nginx/sites-enabled ]; then CONF=/etc/nginx/sites-enabled/$NAME.conf
	else
		mkdir -p /etc/nginx/conf.d
		CONF=/etc/nginx/conf.d/$NAME.conf
		# Arch does not read that folder by itself
		if ! grep -Eq '^[[:space:]]*include[[:space:]]+(/etc/nginx/)?conf\.d/' /etc/nginx/nginx.conf; then
			cp /etc/nginx/nginx.conf /etc/nginx/nginx.conf.before-$NAME
			sed -i 's|^http[[:space:]]*{|&\n    include /etc/nginx/conf.d/*.conf;|' /etc/nginx/nginx.conf
		fi
	fi
	IPV6=
	[ ! -s /proc/net/if_inet6 ] || IPV6=" listen [::]:80;"
	if [ -f "$CONF" ] && grep -q "server_name $SITE;" "$CONF"; then
		echo "Already there: $CONF"
	else
		cat > "$CONF" <<-END
			server {
			    listen 80;$IPV6
			    server_name $SITE;
			    location / {
			        proxy_pass http://127.0.0.1:$PORT;
			        proxy_set_header Host \$host;
			    }
			    location = /github-webhook {
			        client_max_body_size 25m;
			        proxy_pass http://127.0.0.1:$PORT;
			    }
			}
		END
	fi
	if ! nginx -t -q; then
		mv "$CONF" "/etc/nginx/$NAME.conf.broken"
		die "nginx does not accept its settings, see above. Nothing was changed for your other websites."
	fi
	systemctl enable --quiet nginx
	systemctl reload-or-restart nginx
	if [ $DOMAIN = yes ]; then
		say "Getting an HTTPS certificate for $SITE"
		if certbot --nginx --redirect -d "$SITE"; then SCHEME=https
		else
			echo
			echo "No certificate yet. That is normal if $SITE does not point to this server."
			echo "Fix that at the company where you have the domain, wait a few minutes, and run:"
			echo "    sudo certbot --nginx --redirect -d $SITE"
		fi
	fi
fi

if command -v ufw >/dev/null && ufw status 2>/dev/null | grep -q '^Status: active'; then
	say "The firewall is on"
	echo "If the website cannot be reached:  sudo ufw allow 80/tcp && sudo ufw allow 443/tcp"
fi

say "Done: $SCHEME://$SITE"
cat <<END
It already looks at GitHub every 30 seconds. For updates within a second or two,
add a webhook at $REPO/settings/hooks/new

    Payload URL    $SCHEME://$SITE/github-webhook
    Content type   application/json
    Secret         $SECRET
    Events         Just the push event

What it is doing:  journalctl -u $NAME -f
END
