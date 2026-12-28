#!/bin/sh
# replay.sh LEVEL SEED SECONDS: plays on the Next with keys by chance and checks the compiled
# rules against the same rules on this computer. Variables as for stage.sh.
: "${NINJA_HARNESS:?the folder of pinesy-harness}"
root=$(cd "$(dirname "$0")/../.." && pwd); build=${NINJA_BUILD:-release}; name=replay-$1-$2; t=$root/build/test
mkdir -p "$t"; cd "$root" || exit 1
cc -O1 -w -fpack-struct -std=gnu99 -o "$t/$name.bin" test/next/replay.c src/rules/act.c src/rules/fight.c src/rules/ninja.c src/rules/room.c src/rules/place.c src/rules/places.c src/rules/state.c src/beasts/creature.c || exit 1
cat > "$t/$name.scn" <<EOF
put $root/build/$build/LastNinja2.nex /ninja/LastNinja2.nex
put $root/original/LNINJA2.TAP /ninja/LNINJA2.TAP
autostart .cd "/ninja"
autostart .nexload LastNinja2.nex
no-network
mame -nothrottle
seconds $3
timeout 60
EOF
NINJA_G=$("$t/$name.bin") NINJA_LEVEL=$1 NINJA_SEED=$2 NINJA_LOG="$t/$name.log" NINJA_MAP="$root/build/$build/tmp/LastNinja2.map" \
PINESY_HARNESS_PROBE="$root/test/next/record.lua" PINESY_HARNESS_RUNS="${PINESY_HARNESS_RUNS:-$t/runs}" \
    python3 "$NINJA_HARNESS/run.py" "$t/$name.scn" > "$t/$name.txt"
echo "level $1 seed $2: $("$t/$name.bin" "$t/$name.log")"
