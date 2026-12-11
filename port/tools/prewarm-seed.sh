#!/usr/bin/env bash
# Regenerate port/gfx/fast3d/prewarm_seed.h (plan 36): the shader programs and texture-pool sizes the scripted
# sessions use, built into the game so that a first session (no 1080-gfx.cache yet) pre-warms them too.
# Runs the native game (a PORT_NATIVE build) headless, in a window, through each port/host script from a fresh
# directory, with PORT_PREWARM_RECORD gathering into one file; then writes the header. Needs DISPLAY.
#
#   port/tools/prewarm-seed.sh -b BUILD [-r ROM] [-o OUT.h]
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
GAME="$(cd "$HERE/../.." && pwd)"
BUILD= ROM="$GAME/baserom.z64" OUT="$GAME/port/gfx/fast3d/prewarm_seed.h"
while getopts "b:r:o:" o; do
    case $o in b) BUILD=$OPTARG ;; r) ROM=$OPTARG ;; o) OUT=$OPTARG ;; *) sed -n '2,8p' "$0"; exit 2 ;; esac
done
[ -x "$BUILD/tenshoe" ] || { echo "prewarm-seed: no tenshoe in '$BUILD' (-b)"; exit 2; }
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
REC="$WORK/seed.cache"
# script:frames (the title, every mode, all of Match Race's courses, the options)
for sf in title_idle:2400 match_race_full:38700 race_crystal_lake:9900 time_attack:2100 trick_attack:4900 \
          contest:3800 training:3200 vs2p:7900 options_tour:1500 records_reload:1700; do
    s=${sf%%:*} n=${sf#*:}
    d="$WORK/run-$s"
    mkdir -p "$d"
    echo "prewarm-seed: $s ($n steps)"
    (cd "$d" && PORT_NATIVE=1 PORT_NATIVE_MUTE=1 PORT_SETTINGS="$d/1080.ini" PORT_PREWARM_RECORD="$REC" \
        "$BUILD/tenshoe" --rom "$ROM" --sram "$d/1080.sram" --input "$GAME/port/host/$s.input" --frames "$n" \
        >"$d/out.log" 2>&1) || { tail -5 "$d/out.log"; echo "prewarm-seed: $s failed"; exit 1; }
done
[ -s "$REC" ] || { echo "prewarm-seed: nothing recorded"; exit 1; }
{
    echo "/* plan 36: the built-in pre-warm list (LUS Interpreter::GfxCacheLoadText): the shader programs, draw states and"
    echo " * texture-pool sizes of the scripted sessions, so a first session (no 1080-gfx.cache yet) pre-warms too. Written by"
    echo " * port/tools/prewarm-seed.sh; regenerate it when the shader ids change (a LUS combiner change). */"
    echo "#pragma once"
    echo "static const char kPrewarmSeed[] ="
    sed 's/^\(.*\)$/    "\1\\n"/' "$REC"
    echo "    ;"
} >"$OUT"
echo "prewarm-seed: $(grep -c '^shader' "$REC") shader programs, $(grep -c '^draw' "$REC") draw states, $(grep -c '^texture' "$REC") texture sizes -> $OUT"
