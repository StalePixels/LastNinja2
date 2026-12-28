#!/bin/sh
# stage.sh NAME "STEPS" SECONDS TIME ...: runs the NEX with the steps of stage.lua, and
# saves a picture at each TIME to build/test/NAME.png.
# NINJA_HARNESS is the folder of pinesy-harness, NINJA_BUILD the build: release (the default) or debug.
: "${NINJA_HARNESS:?the folder of pinesy-harness}"
root=$(cd "$(dirname "$0")/../.." && pwd); build=${NINJA_BUILD:-release}; name=$1; steps=$2; seconds=$3; shift 3
mkdir -p "$root/build/test"; scn="$root/build/test/$name.scn"
cat > "$scn" <<EOF
put $root/build/$build/LastNinja2.nex /ninja/LastNinja2.nex
put $root/original/LNINJA2.TAP /ninja/LNINJA2.TAP
autostart .cd "/ninja"
autostart .nexload LastNinja2.nex
no-network
mame -nothrottle
snap $*
seconds $seconds
timeout 60
EOF
NINJA_MAP="$root/build/$build/tmp/LastNinja2.map" NINJA_STAGE="$steps" PINESY_HARNESS_PROBE="$root/test/next/stage.lua" \
PINESY_HARNESS_RUNS="${PINESY_HARNESS_RUNS:-$root/build/test/runs}" \
    python3 "$NINJA_HARNESS/run.py" "$scn" > "$root/build/test/$name.log"
grep '^exit\|FAIL' "$root/build/test/$name.log"
run="${PINESY_HARNESS_RUNS:-$root/build/test/runs}/$name/latest"
grep 'harness: stage\|harness: log' "$run/mame.log" | sed 's/harness: //' > "$root/build/test/$name.txt"
cp "$run/montage.png" "$root/build/test/$name.png" 2>/dev/null
