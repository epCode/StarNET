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

case "$1" in
build) build; exit 0 ;;
esac

# Build the first time, and again when the source is newer than the game
if [ ! -x starnet ] || [ ! -x starnet.server ] || [ -n "$(find src -name '*.[ch]' ! -name 'w_*.c' -newer starnet.server 2>/dev/null | head -n 1)" ]; then build; fi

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
