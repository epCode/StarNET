#!/bin/sh
# Starts StarNET. Usage:
#   ./play.sh            play on this computer (starts and stops the server for you)
#   ./play.sh text       the same, but inside the terminal
#   ./play.sh ADDRESS    join somebody else's server
#   ./play.sh server     only run a server, until you press Ctrl+C
#   ./play.sh build      build the game again
cd "$(dirname "$0")" || exit 1

build() {
	command -v make >/dev/null 2>&1 || { echo "'make' is missing. See README.md for what to install."; exit 1; }
	if command -v clang >/dev/null 2>&1; then CC=clang
	elif command -v gcc >/dev/null 2>&1; then CC=gcc
	else echo "There is no C compiler. See README.md for what to install."; exit 1; fi
	echo "Building StarNET. This takes a minute or two..."
	find src -name '*.o' -exec rm -f {} +
	J=$(nproc 2>/dev/null || echo 2)
	if (cd src && make -j"$J" CC=$CC starnet && make -j"$J" CC=$CC starnet.server) > build.log 2>&1; then
		cp src/starnet src/starnet.server . && echo "Done."
	else
		echo "The build failed. The last lines of build.log:"; echo
		tail -n 15 build.log; exit 1
	fi
}

running() { [ -n "$PID" ] && kill -0 "$PID" 2>/dev/null; }

start_server() {
	mkdir -p lib/save lib/data
	./starnet.server > server.log 2>&1 &
	PID=$!
	echo "Starting the server. The first time it makes a new world, that can take a while..."
	n=0
	while ! grep -aq "Set Non-Blocking" server.log 2>/dev/null; do
		running || { echo "The server stopped. The last lines of server.log:"; tail -n 10 server.log; exit 1; }
		n=$((n + 1)); [ $n -gt 180 ] && { echo "The server does not answer. Look into server.log."; exit 1; }
		sleep 1
	done
}

stop_server() {
	running || return
	echo "Saving..."
	kill -TERM "$PID" 2>/dev/null
	n=0
	while running && [ $n -lt 30 ]; do sleep 1; n=$((n + 1)); done
	running && kill -KILL "$PID" 2>/dev/null
}

# The first start: make the settings file, and take over the windows and fonts
# that you already use in TomeNET. Nothing else is read from there.
first_settings() {
	NEW=$HOME/.starnetrc; OLD=$HOME/.tomenetrc
	[ -e "$NEW" ] && return
	cp .starnetrc "$NEW" || return
	[ -r "$OLD" ] || return
	awk '
		function key(k) {
			sub(/^Mainwindow/, "Term-Main", k); sub(/^Mirrorwindow/, "Term-1", k)
			sub(/^Recallwindow/, "Term-2", k); sub(/^Choicewindow/, "Term-3", k)
			if (k ~ /^Term-[4-9]window/) sub(/window/, "", k)
			return k
		}
		$1 ~ /_(Visible|X|Y|Columns|Lines|Font)$/ && NF >= 2 {
			k = key($1)
			if (NR == FNR) { v = $0; sub(/^[^ \t]+[ \t]+/, "", v); sub(/[ \t\r]+$/, "", v); old[k] = v; next }
			# 8x13 is what TomeNET starts with, so then you never chose a font
			if (old["Term-Main_Font"] != "" && old["Term-Main_Font"] != "8x13" && (k in old)) { print k "\t\t" old[k]; next }
		}
		NR != FNR { print }
	' "$OLD" "$NEW" > "$NEW.tmp" && mv "$NEW.tmp" "$NEW"
	if cmp -s .starnetrc "$NEW"; then :; else echo "Using the windows and fonts from your TomeNET settings."; fi
}

case "$1" in
build) build; exit 0 ;;
esac

# Build the first time, and again when the source is newer than the game
if [ ! -x starnet ] || [ ! -x starnet.server ] || [ -n "$(find src -name '*.[ch]' ! -name 'w_*.c' -newer starnet.server 2>/dev/null | head -n 1)" ]; then build; fi

[ "$1" = server ] || first_settings

case "$1" in
server)
	start_server
	trap 'stop_server; exit 0' INT TERM HUP
	echo "The server is running on port 18348. Press Ctrl+C to stop it."
	wait "$PID"
	;;
""|text)
	OPT=
	[ "$1" = text ] && OPT=-c
	if pgrep -x starnet.server >/dev/null 2>&1; then PID=
	else start_server; trap 'stop_server; exit 0' INT TERM HUP; fi
	./starnet $OPT -p18348 localhost 2> client.log
	stop_server
	;;
*)
	exec ./starnet -p18348 "$1"
	;;
esac
