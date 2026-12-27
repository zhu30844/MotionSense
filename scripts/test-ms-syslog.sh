#!/bin/bash
# Exercise the mirror with host libraries and a private syslog in the devcontainer.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
pid=
cleanup() {
    if [ -n "$pid" ]; then
        kill "$pid" 2>/dev/null || :
        wait "$pid" || :
    fi
    rm -rf "$tmp"
}
trap cleanup EXIT

cc -Wall -Wextra -Werror -Wno-unused-parameter -Iinclude \
    -DSOURCE="\"$tmp/messages\"" src/tools/ms-syslog.c src/board.c src/utils.c \
    -lcjson -o "$tmp/ms-syslog"
cd "$tmp"
export MS_BOARD_FILE="$tmp/board.json"
mkdir card
log=card/MotionSense/system.log
printf 'first\n' > messages.0
printf 'second\n' > messages
printf '{"storage":{"root":"%s/card","removable":true}}' "$tmp" > board.json
./ms-syslog &
pid=$!
sleep 1
kill -TERM "$pid"
wait "$pid"
pid=
test ! -e card/MotionSense

printf '{"storage":{"root":"%s/card","removable":false}}' "$tmp" > board.json
mkdir card/MotionSense
touch untouched
ln -s "$tmp/untouched" "$log"
./ms-syslog &
pid=$!
sleep 1
test ! -s untouched
rm "$log"
check() {
    for _ in {1..50}; do
        if cmp -s expected "$log"; then return; fi
        sleep 0.1
    done
    echo "unexpected contents of $log" >&2
    exit 1
}
cat messages.0 messages > expected
check
printf 'third\n' >> messages
mv messages messages.0
printf 'fourth\n' > messages
printf 'third\nfourth\n' >> expected
check
truncate -s 2097152 "$log"
printf 'fifth\n' > expected
cat expected >> messages
check
test "$(wc -c < "$log.1")" = 2097152
printf 'sixth\n' >> messages
printf 'sixth\n' >> expected
kill -TERM "$pid"
wait "$pid"
pid=
cmp expected "$log"
echo 'ms-syslog: ok'
