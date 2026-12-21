#!/usr/bin/env bash
# PC port gate (docs/1080_PC_PORT_PLAN.md 18.18, run 839): the landing gate (gate-landing-tree.sh)
# checks the MATCHING build only; this checks that the port still regenerates, builds and runs.
#
#   LAND_WT=<worktree> scripts/port-gate.sh [--regen] [--update-baselines]
#
# Needs the matching build in $LAND_WT (make; port-gen-binds reads build/ and the ROM relocs).
# Steps (one summary line each; every step runs, the exit status is the number of failed steps):
#   gen-map    port-sourcemap.py + port-gen-build.py   -> committed port/gen, sourcemap*.tsv unchanged
#   build      fresh i386 build, -DPORT_LINK=ON: 0 compile errors, 0 undefined symbols, no warning
#              of the gated classes (implicit declarations, return type, int/pointer casts,
#              C++ -fpermissive conversions ...) beyond port/tools/port-gate-warnings.tsv
#              (that baseline never accepts a return-type hit: -Wreturn-type / -Wreturn-mismatch in a
#              shipped body must be on the reviewed port/tools/return-type-allow.tsv; the dropped copies
#              port/sourcemap.tsv does not ship are exempt)
#   gen-lib    port-gen-decls / binds / uso (from the built game library) + port-gen-blob-types.py
#              -> committed port/gen unchanged
#   test_ultra, test_fs, gfx (make -C port/gfx test: golden scenes, software GL),
#   audio      (make -C port/audio regress)
#   usf        INFO (plan 15.12): port/audio/tools/usf-compare --gate, the 18 tracks of the 1080 USF rip (the real
#              game on lazyusf2) against seqrender, sample for sample; SKIP when tools/usf is not set up
#   audio-cmds INFO (plan 15.14): every audio command the game queues (PORT_AUDIO_CMDLOG) through
#              port/host/race_crystal_lake.input from a fresh dir against the real game's (n64ref --watch of
#              AudioThread_QueueCmd's ring: port/audio/tools/race-cmds.golden.xz), aligned; prints the equal count
#              and the differing blocks not in a known class (port/audio/tools/cmdlog-compare.py); never fails
#   smoke      tenshoe headless for PORT_GATE_FRAMES (default 2000) frames from a clean dir:
#              rc 0, state.log has every frame, no NaN / Inf in the rider fields (r<N>= pos, quat,
#              speed; the camera's NaN / Inf count is printed, not gated: camTarget goes NaN at
#              frame 1619 on main, run 839).
#              2000: main crashed at ~2625 at the time of writing (agent-g run 835 is on it).
#              With >= 2000 frames the attract demo's CPU rider (SnowAI) must reach 60 % of the course
#              (trace e0 pct; ~75 % at 2000 when it steers, ~35 % against the rock wall when it cannot
#              find its course markers: plan 18.24, run 854).
#   race       port/tools/race-check.py (~10 s): port/host/race_crystal_lake.input from a fresh dir
#              reaches "Goal!" at its `# GOAL` step; View Replay and the saved ghost (reloaded in a
#              new process) give the race's rider positions bit for bit.  The script is tied to the
#              exact physics: on a legitimate physics change regenerate it (port/tools/steer-search.py,
#              the failure prints the command)
#   modes      port/tools/modes-check.py (~5 s, plan 20.5): the mode scripts from fresh dirs: Trick Attack
#              scores and passes its `# CHECKPOINTS n` checkpoints (countdown extensions), Contest scores
#              and extends, the Training lesson advances, 2P VS reaches a result and the next round,
#              Match Race reaches the goal (before the CPU when the script says `# WIN`), and an
#              options change survives a reload in a new process.  Physics-tied like the race step:
#              the failure prints the regenerate command for each script
#   progress   port/tools/progress-check.py --sram (~3 s, run 871): port/host/progress_level<n>.sram (Match Race
#              levels cleared by port/host/match_race_full.input) reload with seqStep n + 1, valid sums /
#              mirrors, Select Level reaching level n + 1 (MgrCourseList count, trace ml=) and no further
#   soak       port/tools/soak.py --gate (~8 s, plan 20.7): 12 fixed fuzz seeds x 5000 steps and every
#              port/host/repro/*.input (soak-found crash repros) run clean: no signal / sys_fatal / trap /
#              hang / NaN rider fields / stuck retrace / stuck screen (scr=, run 869) / audio badAddr; a failure prints its class and step
#   build64    (plan 21.7 / 21.8, M6) the x86-64 build: configure + build, test_*, then the smoke, the race and
#              the modes scripts 64-bit: every state.log equal to the i386 run's, the 64-bit race / modes
#              checks pass; the smoke's gfx at PORT_GATE_GFX_STEPS (default 300,1000,1500,1900) equal to the
#              i386 dump, address operands masked (port/tools/dlump-cmp.py, plan 21.9); the race run's gfx at
#              PORT_GATE_RACE_GFX_STEPS (the race HUD: default 1800,3000,4700,7000) and its audio (--audio-out
#              PCM) equal to the i386 race's (plan 21.10); soak64 with the screen / audio classes hard; abi-scan
#              --x64 count printed (PORT_GATE_BUILD64=0 skips it)
#   saves      test_backup + 4 short boots: the SRAM file is the N64 image (port/include/port_backup.h,
#              plan 20): blank-SRAM save = the ROM defaults' big-endian image, reloads unchanged,
#              a synthetic .sra loads, damaged primaries are restored from the mirrors
#   abi        port/tools/abi-scan.py (DWARF call sites vs definitions) against
#              port/tools/abi-baseline.tsv: no new float / int / double / struct-return mismatch
#   extras     (2026-12-16: the extras widescreen / MSAA 4 / 60 fps became the defaults) the native 64-bit game
#              (-DPORT_NATIVE=ON, a hidden X11 window) through port/host/time_attack.input and the first 2400 steps of
#              vs2p.input twice: PORT_ORIGINAL=1 and the new defaults (no settings file).  Both rc 0, the defaults run
#              presenting interpolated frames, and the state.logs equal (the extras never touch the game).  SKIP
#              without $DISPLAY or tools/lus (PORT_GATE_EXTRAS=0 skips it)
#   icall      (plan 21.12) what abi-scan cannot see: indirect calls (vtable slots, callback tables), cast calls,
#              by-value structs fed other classes (the reverb ring halves, 15.11), &param home-slot reads and scalar
#              type punning.  A GCC plugin (port/tools/icall/callscan.cc; headers via setup-plugin-dev.sh) gives
#              the caller's view of every call in build64 and in an i386 probe build, which records each indirect
#              call's targets on every port/host script + soak seeds (port/tools/icall-trace.py, ~1 min);
#              port/tools/icall-scan.py judges the edges / calls against the definitions' DWARF: no finding beyond
#              port/tools/icall-baseline.tsv (PORT_GATE_ICALL=0 skips it)
# --regen             keep the regenerated port/gen + sourcemap (default: restore, report stale)
#                     and rebuild from them before the checks
# --update-baselines  rewrite the warning and ABI baselines from this run (review the diff!)
# Every step runs in the Original N64 configuration (PORT_ORIGINAL=1, port/settings.h): the goldens, the
# state.log / gfx comparisons and the n64ref references are of the N64's picture, never of the extras.
# Env: LAND_WT (default: this repo), PORT_GATE_TMP (scratch, default $TMPDIR/port-gate-<wt>),
#      PORT_GATE_FRAMES, PORT_GATE_JOBS (8).  ~2 minutes; never commits, never touches the ROM.
set -uo pipefail
MONO=/home/danjs/code/decomp
SELF_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WT="$(cd "${LAND_WT:-$SELF_DIR/..}" && pwd)" || exit 99
LOG="${PORT_GATE_TMP:-${TMPDIR:-/tmp}/port-gate-$(basename "$WT")}"
FRAMES="${PORT_GATE_FRAMES:-2000}"; JOBS="${PORT_GATE_JOBS:-8}"
GFX_STEPS="${PORT_GATE_GFX_STEPS:-300,1000,1500,1900}" # the smoke steps whose gfx build64 compares (plan 21.9)
# the race script's steps whose gfx build64 compares (plan 21.10): Select Course, racing with the HUD (course
# gadget, time), the goal, the View Replay
RACE_GFX_STEPS="${PORT_GATE_RACE_GFX_STEPS:-1300,1800,3000,4700,7000}"
# the match script's steps whose gfx build64 compares (plan 21.11, run 872): Select Level (and 1300 above, Time
# Attack's Select Course): the item setAlphas took a float the caller passes as bits, so x86-64 drew the select
# screens with a garbage alpha (a wrong camera, no cards) while every state.log matched
MODES_GFX_STEPS="${PORT_GATE_MODES_GFX_STEPS:-850}"
REGEN=0; UPDATE=0
for a in "$@"; do case "$a" in
  --regen) REGEN=1 ;; --update-baselines) UPDATE=1 ;;
  *) echo "usage: LAND_WT=<wt> $0 [--regen] [--update-baselines]"; exit 99 ;; esac; done
export PATH="$MONO/tools/build-venv/bin:$MONO/.venv/bin:$MONO/tools/cmake-venv/bin:$PATH"
# the faithful configuration for every check (port/settings.h: the defaults turn the extras on since 2026-12-16);
# only the extras step's second run leaves it out
export PORT_ORIGINAL=1
RUN32="$MONO/tools/i386-sysroot/run32"; TC="$MONO/tools/i386-sysroot/toolchain-i386.cmake"
B="$LOG/build"; ROM="$WT/baserom.z64"
cd "$WT" || exit 99
mkdir -p "$LOG"
echo "== port gate: $WT  HEAD $(git log --oneline -1 | cut -c1-70)  (logs: $LOG)"
[ -f build/tenshoe.elf ] && [ -f undefined_syms_auto.txt ] || { echo "!! no matching build in $WT: run make first"; exit 99; }
[ "$(stat -Lc %s "$ROM" 2>/dev/null)" = 16777216 ] || { echo "!! $ROM is not the 16 MB ROM"; exit 99; }

FAILS=0; T0=0
start() { T0=$(date +%s); }
line() {  # line <step> <PASS|FAIL> <text>
  local dt=$(( $(date +%s) - T0 ))
  printf '%-10s %-4s %4ds  %s\n' "$1" "$2" "$dt" "$3"
  [ "$2" = FAIL ] && FAILS=$((FAILS + 1))
  return 0
}
# the generators write in place: snapshot the committed outputs, restore them unless --regen
GEN_FILES="port/gen port/sourcemap.tsv port/sourcemap-placeholders.tsv"
SNAP="$LOG/snap"; rm -rf "$SNAP"; mkdir -p "$SNAP/port"; cp -a $GEN_FILES "$SNAP/port/"
restore() { rm -rf port/gen && cp -a "$SNAP/port/gen" port/gen && cp -a "$SNAP/port/"sourcemap*.tsv port/; }
[ $REGEN = 0 ] && trap restore EXIT
gendiff() {  # files that differ from the snapshot
  { diff -rq "$SNAP/port/gen" port/gen; for f in sourcemap.tsv sourcemap-placeholders.tsv; do
      cmp -s "$SNAP/port/$f" "port/$f" || echo "port/$f"; done; } 2>&1 | sed -E "s|$SNAP/||; s/^Files ([^ ]*) and .*/\1/" | sort -u
}
gen() {  # gen <log> <cmd...>
  local l="$1"; shift; "$@" >"$LOG/$l.log" 2>&1 || { echo "$l failed (rc $?): $(tail -1 "$LOG/$l.log")"; return 1; }
}

# ---- gen-map: the source map and the build skeleton (no library needed)
start; err=""
gen sourcemap python3 scripts/port-sourcemap.py --quiet || err="$err sourcemap"
gen gen-build python3 scripts/port-gen-build.py || err="$err gen-build"
st=$(gendiff); n=$(printf '%s' "$st" | grep -c .)
if [ -n "$err" ]; then line gen-map FAIL "generator failed:$err (see $LOG)"
elif [ "$n" != 0 ]; then line gen-map FAIL "$n stale file(s): $(echo $st | cut -c1-200)$([ $REGEN = 1 ] && echo ' (regenerated)')"
else line gen-map PASS "port/sourcemap*.tsv, sources.cmake, tu/ up to date"; fi
[ $REGEN = 0 ] && restore

# ---- build: a fresh tree; extra warnings only (no codegen change)
WARN_C="-Wreturn-type -Wimplicit-function-declaration -Wimplicit-int"
build() {
  rm -rf "$B"
  cmake -S port -B "$B" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$TC" -DPORT_LINK=ON -DPORT_ROM="$ROM" \
        "-DCMAKE_C_FLAGS=$WARN_C" "-DCMAKE_CXX_FLAGS=-Wreturn-type" >"$LOG/configure.log" 2>&1 || return 2
  cmake --build "$B" -j"$JOBS" -- -k 0 >"$LOG/build.log" 2>&1
}
start; build; brc=$?; TB=$(( $(date +%s) - T0 ))
if [ $brc = 2 ]; then line build FAIL "cmake configure failed: $(tail -1 "$LOG/configure.log")"; fi

# ---- gen-lib: the generators that read the built game library
start; err=""
LIB="$LOG/libgame-objs.a"; rm -f "$LIB"
find "$B/CMakeFiles/game.dir" -name '*.o' 2>/dev/null | sort | xargs -r ar rcs "$LIB"
if [ -f "$LIB" ]; then
  gen gen-decls python3 scripts/port-gen-decls.py "$LIB" || err="$err decls"
  gen gen-binds python3 scripts/port-gen-binds.py --lib "$LIB" || err="$err binds"
  gen gen-uso python3 scripts/port-gen-uso.py --lib "$LIB" || err="$err uso"
else err=" (no game objects)"; fi
gen gen-blob-types python3 scripts/port-gen-blob-types.py || err="$err blob-types"
st=$(gendiff); n=$(printf '%s' "$st" | grep -c .)
if [ -n "$err" ]; then line gen-lib FAIL "generator failed:$err (see $LOG)"
elif [ "$n" != 0 ]; then line gen-lib FAIL "$n stale file(s) vs committed: $(echo $st | cut -c1-200)$([ $REGEN = 1 ] && echo ' (regenerated)')"
else line gen-lib PASS "decls_cpp.h, binds, aliases.ld, uso_modules.c, blob_types.tsv up to date"; fi
if [ $REGEN = 0 ]; then restore
elif [ "$n" != 0 ]; then echo "           (--regen: rebuilding from the regenerated port/gen)"; start; build; brc=$?; TB=$(( $(date +%s) - T0 )); fi

# ---- build checks (from the build log)
if [ $brc != 2 ]; then
  T0=$(( $(date +%s) - TB ))
  nerr=$(grep -E '(error|Error):' "$LOG/build.log" | grep -vcE 'ld returned|ninja: build stopped|^FAILED')
  grep -o "undefined reference to \`[^']*'" "$LOG/build.log" | sort -u > "$LOG/undefined.txt"; nund=$(wc -l < "$LOG/undefined.txt")
  WB=port/tools/port-gate-warnings.tsv
  wres=$(python3 - "$LOG/build.log" "$WB" "$UPDATE" "$WT/" port/tools/return-type-allow.tsv port/sourcemap.tsv <<'PY'
import collections, re, sys
log, base, update, root = sys.argv[1], sys.argv[2], sys.argv[3] == '1', sys.argv[4]
allowf, smapf = sys.argv[5], sys.argv[6]
# return-type hits (run 842): never baselined.  A function that falls off its end returns MIPS $v0 in
# the ROM but garbage eax on i386 (and g++ may emit no `ret` at all): each hit in a shipped body is
# fixed, or reviewed onto return-type-allow.tsv (file, function, message prefix, verdict, evidence).
RET = ('-Wreturn-type', '-Wreturn-mismatch')
ships = collections.defaultdict(set)
for ln in open(smapf):
    p = ln.rstrip('\n').split('\t')
    if len(p) > 2 and not ln.startswith('#') and p[0] != 'function': ships[p[0]].add(p[2])
allow = []
for ln in open(allowf):
    if ln.startswith('#') or not ln.strip(): continue
    p = ln.rstrip('\n').split('\t'); allow.append(p[:3])
rhits = []; pend = None
# gated classes: an ABI or a missing-declaration / return-value problem on i386
CLS = ('-Wreturn-type', '-Wimplicit-function-declaration', '-Wimplicit-int', '-Wint-to-pointer-cast',
       '-Wpointer-to-int-cast', '-Wincompatible-pointer-types', '-Wint-conversion',
       '-Wbuiltin-declaration-mismatch', '-Wreturn-mismatch', '-fpermissive')
ctx = {}; got = collections.Counter()
for ln in open(log, errors='replace'):
    if pend is not None:  # "return type defaults to int" comes before the "In function" line: name it from the source echo
        m = re.match(r'\s*\d+ \| (?:\w+\s+)*?\**(\w+)\s*\(', ln)
        pend[1] = m.group(1) if m else '-'; rhits.append(tuple(pend)); pend = None; continue
    m = re.match(r"(\S+?): In (?:member )?function [‘'](.*)[’']:", ln)
    if m: ctx[m.group(1)] = m.group(2); continue
    m = re.match(r'(\S+?):\d+:\d+: warning: (.*) \[(-[\w=-]+)\]$', ln.rstrip())
    if not m or m.group(3) not in CLS: continue
    f = m.group(1).replace(root, ''); f = re.sub(r'^.*?/(src|port|include)/', r'\1/', f)
    if m.group(3) in RET:
        if 'defaults to' in m.group(2): pend = [f, None, m.group(2)]
        else: rhits.append((f, ctx.get(m.group(1), '-'), m.group(2)))
        continue
    got['\t'.join((f, ctx.get(m.group(1), '-'), m.group(3), m.group(2)))] += 1
rhits = sorted(set(rhits))
def allowed(h):
    return any(h[0] == a[0] and h[1] == a[1] and h[2].startswith(a[2]) for a in allow)
rdrop = [h for h in rhits if ships.get(h[1]) and h[0] not in ships[h[1]]]
rnew = [h for h in rhits if h not in rdrop and not allowed(h)]
rok = len(rhits) - len(rdrop) - len(rnew)
stale = [a for a in allow if not any(h[0] == a[0] and h[1] == a[1] and h[2].startswith(a[2]) for h in rhits)]
rtxt = 'return-type: %d hits (%d reviewed, %d dropped copies, %d UNREVIEWED%s)' % (
    len(rhits), rok, len(rdrop), len(rnew), ', %d stale allow-list lines' % len(stale) if stale else '')
if update:
    with open(base, 'w') as fh:
        fh.write('# scripts/port-gate.sh --update-baselines: accepted port build warnings of the gated classes\n'
                 '# (file, function, class, message, count).  A new key, or a higher count, fails the gate.\n')
        for k in sorted(got): fh.write('%s\t%d\n' % (k, got[k]))
    with open(log + '.new-warnings', 'w') as fh:
        for h in rnew: fh.write('RETURN\t%s\n' % '\t'.join(h))
    print('%d baseline written (%d keys, %d warnings); %s' % (len(rnew), len(got), sum(got.values()), rtxt)); sys.exit()
acc = collections.Counter()
try:
    for ln in open(base):
        if ln.startswith('#') or not ln.strip(): continue
        k, c = ln.rstrip('\n').rsplit('\t', 1); acc[k] = int(c)
except FileNotFoundError: pass
new = [(k, c - acc[k]) for k, c in sorted(got.items()) if c > acc[k]]
with open(log + '.new-warnings', 'w') as fh:
    for h in rnew: fh.write('RETURN\t%s\n' % '\t'.join(h))
    for k, c in new: fh.write('%d\t%s\n' % (c, k))
    for a in stale: fh.write('STALE-ALLOW\t%s\n' % '\t'.join(a))
print('%d %d gated warnings, %d new; %s' % (len(new) + len(rnew), sum(got.values()), sum(c for _, c in new), rtxt))
PY
)
  nnew=${wres%% *}
  txt="compile errors $nerr, undefined symbols $nund, ${wres#* }"
  if [ "$brc" != 0 ] || [ "$nerr" != 0 ] || [ "$nund" != 0 ] || [ "$nnew" != 0 ]; then
    line build FAIL "$txt (ninja rc $brc; $LOG/build.log)"
    head -5 "$LOG/undefined.txt" | sed 's/^/             /'
    [ "$nnew" != 0 ] && head -8 "$LOG/build.log.new-warnings" | cut -c1-200 | sed 's/^/             NEW /'
    [ "$nerr" != 0 ] && grep -E 'error:' "$LOG/build.log" | grep -v 'ld returned' | head -5 | cut -c1-200 | sed 's/^/             /'
  else line build PASS "$txt"; fi
fi

# ---- host tests
have() { [ -x "$B/$1" ] || { line "$1" FAIL "not built"; return 1; }; }
# test_ultra's argument is an SRAM image it WRITES (32 KB): never pass it the ROM
start; if have test_ultra; then
  rm -f "$LOG/test.sram"; "$RUN32" "$B/test_ultra" "$LOG/test.sram" >"$LOG/test_ultra.log" 2>&1; rc=$?
  [ $rc = 0 ] && line test_ultra PASS "$(tail -1 "$LOG/test_ultra.log")" || line test_ultra FAIL "rc $rc: $(tail -1 "$LOG/test_ultra.log")"; fi
start; if have test_fs; then
  "$RUN32" "$B/test_fs" "$ROM" >"$LOG/test_fs.log" 2>&1; rc=$?
  [ $rc = 0 ] && line test_fs PASS "$(tail -1 "$LOG/test_fs.log")" || line test_fs FAIL "rc $rc: $(grep -m1 FAIL "$LOG/test_fs.log")"; fi
start; rm -rf "$LOG/gfx"; mkdir -p "$LOG/gfx"
make -C port/gfx test OUT="$LOG/gfx" >"$LOG/gfx.log" 2>&1; rc=$?
g=$(grep -E '^golden: [0-9]+ scenes|golden: SKIP' "$LOG/gfx.log" | tail -1)
[ $rc = 0 ] && line gfx PASS "${g:-golden ?}; $(grep -m1 '^test_dlump' "$LOG/gfx.log")" || line gfx FAIL "rc $rc: $(grep -iE 'fail|differ|error' "$LOG/gfx.log" | head -1 | cut -c1-150)"
start; if have seqrender; then
  make -C port/audio regress SEQRENDER="$B/seqrender" RUN32="$RUN32" ROM="$ROM" >"$LOG/audio.log" 2>&1; rc=$?
  nc=$(grep -cE ' (PASS|FAIL)' "$LOG/audio.log")
  if [ $rc = 0 ]; then line audio PASS "$nc cases"
  else line audio FAIL "$(grep -m1 'case(s) failed' "$LOG/audio.log"): $(grep -E ' FAIL' "$LOG/audio.log" | awk '{print $1}' | tr '\n' ' ')"; fi
  # the real game as reference (plan 15.12): every track of the USF rip on lazyusf2 against seqrender, sample
  # for sample.  INFO only, never fails the gate; SKIP without tools/usf (port/audio/tools/usf/build-lazyusf2.sh
  # + fetch-usf.sh)
  start; u=$(timeout 300 python3 port/audio/tools/usf-compare --seqrender "$B/seqrender" --run32 "$RUN32" --rom "$ROM" \
      --seconds 20 --gate 2>"$LOG/usf.log" | tail -1)
  line usf INFO "${u:-usf-compare failed (see $LOG/usf.log)}"
fi
start; if have tenshoe; then
  # the game's audio command stream against the real game's (plan 15.14).  INFO only, never fails the gate
  AC="$LOG/audio-cmds"; rm -rf "$AC"; mkdir -p "$AC"
  ( cd "$AC" && PORT_AUDIO_CMDLOG="$AC/cmd.bin" timeout 300 "$RUN32" "$B/tenshoe" --rom "$ROM" --sram "$AC/1080.sram" \
      --input "$WT/port/host/race_crystal_lake.input" --frames 5179 >"$AC/out.log" 2>&1 )
  u=$(timeout 300 python3 port/audio/tools/cmdlog-compare.py "$AC/cmd.bin" port/audio/tools/race-cmds.golden.xz \
      --align --gate 2>"$AC/compare.log" | tail -1)
  line audio-cmds INFO "${u:-cmdlog-compare failed (see $AC/compare.log)}"
fi

# ---- smoke: the game itself, headless, from a clean directory
start; if have tenshoe; then
  S="$LOG/smoke"; rm -rf "$S"; mkdir -p "$S"
  # the gfx dump of a few steps: build64 compares it with the 64-bit build's (plan 21.9)
  ( cd "$S" && PORT_GFX_DUMP="$S/gfx" PORT_GFX_DUMP_STEPS="$GFX_STEPS" timeout 300 "$RUN32" "$B/tenshoe" --rom "$ROM" \
      --sram "$S/1080.sram" --frames "$FRAMES" --trace "$S/state.log" >"$S/out.log" 2>&1 ); rc=$?
  nf=$(grep -c '^F ' "$S/state.log" 2>/dev/null); nf=${nf:-0}
  # NaN / Inf: an f32 bit pattern with an all-ones exponent; r<N>= (pos, quat, speed) gated, cam= counted
  nan=$(python3 - "$S/state.log" <<'PY'
import re, sys
import struct
bad = {'r': [0, ''], 'cam': [0, '']}
pct = 0.0  # attract demo 1's CPU rider: max e0 pct (DataManager entries[0], course progress)
for ln in open(sys.argv[1], errors='replace'):
    m = re.search(r' e0=([0-9a-f]{8}),', ln)
    if m:
        v = struct.unpack('>f', bytes.fromhex(m.group(1)))[0]
        if v == v and v <= 100.0: pct = max(pct, v)
    for m in re.finditer(r' (cam|r\d+)=([0-9a-f,]+)', ln):
        k = 'cam' if m.group(1) == 'cam' else 'r'
        for w in m.group(2).split(','):
            if len(w) == 8 and (int(w, 16) >> 23) & 0xFF == 0xFF:
                bad[k][0] += 1; bad[k][1] = bad[k][1] or 'from frame ' + ln.split()[1]
print(bad['r'][0], int(pct), 'NaN/Inf rider fields %d%s, camera fields %d%s, CPU rider course %d%%' % (bad['r'][0],
      bad['r'][1] and ' ' + bad['r'][1], bad['cam'][0], bad['cam'][1] and ' ' + bad['cam'][1], pct))
PY
)
  why=$(grep -m1 -E 'sys_fatal|SIG|DEADLOCK|PORT TRAP' "$S/out.log" | cut -c1-100)
  read -r nanr pct rest <<<"$nan"
  txt="$FRAMES frames: rc $rc, state.log $nf frames, $rest"
  # The attract demo's rider is CPU-driven (SnowAI): at step 2000 it is ~75 % down Crystal Lake. Without
  # steering (no course marker found: run 854, the marker-type tags) it rams the rock wall at ~1400 and
  # stays near 35 %.  Gated only when the run reaches step 2000.
  pctok=1; if [ "$FRAMES" -ge 2000 ] && [ "${pct:-0}" -lt 60 ]; then pctok=0; fi
  if [ $rc = 0 ] && [ "$nf" -ge "$FRAMES" ] && [ "${nanr:-1}" = 0 ] && [ $pctok = 1 ]; then line smoke PASS "$txt"
  else line smoke FAIL "$txt${why:+; $why}"; fi
fi

# ---- race (plan 20.3): the scripted Crystal Lake run to the goal, its replay and its ghost
start; if have tenshoe; then
  RC="$(mktemp -d "$LOG/race.XXXXXX")"  # a fresh dir per run (no rm of a variable path)
  python3 port/tools/race-check.py -b "$B" -r "$ROM" -o "$RC" --gfx-steps "$RACE_GFX_STEPS" --audio >"$RC/check.log" 2>&1; rc=$?
  txt=$(grep -E '^  (goal|replay|ghost) ' "$RC/check.log" | awk '{$1=$1; print}' | paste -sd ';' | cut -c1-230)
  if [ $rc = 0 ]; then line race PASS "$txt"
  else line race FAIL "${txt:-$(tail -1 "$RC/check.log")}"; grep -vE '^  (goal|replay|ghost) ' "$RC/check.log" | sed 's/^/           /'; fi
fi

# ---- modes (plan 20.5): every game mode's script, its checks in port/tools/modes-check.py
start; if have tenshoe; then
  MC="$(mktemp -d "$LOG/modes.XXXXXX")"  # a fresh dir per run (no rm of a variable path)
  python3 port/tools/modes-check.py -b "$B" -r "$ROM" -o "$MC" --gfx-steps "$MODES_GFX_STEPS" >"$MC/check.log" 2>&1; rc=$?
  txt=$(grep -E '^  [a-z0-9]+ +(ok|FAIL)' "$MC/check.log" | awk '{printf "%s %s; ", $1, $2}' | sed 's/; $//')
  if [ $rc = 0 ]; then line modes PASS "$txt"
  else line modes FAIL "${txt:-$(tail -1 "$MC/check.log")}"; grep -E 'FAIL|regenerate' "$MC/check.log" | sed 's/^/           /'; fi
fi

# ---- progress (run 871): the Match Race progression's saves reload with their levels open
# (port/tools/progress-check.py --sram: seqStep, the chunk sums / mirrors, Select Level in a new process
# lands on the right level and a locked card stays locked, the save file unchanged).  ~3 s
start; if have tenshoe; then
  PC="$(mktemp -d "$LOG/progress.XXXXXX")"  # a fresh dir per run (no rm of a variable path)
  txt=""; prc=0
  for lv in 1 2; do
    sv="port/host/progress_level$lv.sram"; [ -f "$sv" ] || continue
    python3 port/tools/progress-check.py -b "$B" -r "$ROM" -o "$PC/level$lv" --sram "$sv" --expect-levels $lv \
      >"$PC/level$lv.log" 2>&1 || prc=1
    txt="$txt level $lv: $(grep -c PASS "$PC/level$lv.log") pass $(grep -c FAIL "$PC/level$lv.log") fail;"
  done
  if [ $prc = 0 ]; then line progress PASS "${txt% ;}"
  else line progress FAIL "$txt"; grep -h FAIL "$PC"/level*.log | sed 's/^/           /'; fi
fi

# ---- soak (plan 20.7, run 864): port/tools/soak.py --gate: fixed fuzz seeds (random menus, rides, pauses,
# 2 / 4 pads; blank, saved and all-unlocked SRAM) and every port/host/repro/*.input (minimised crash
# repros) must run clean: no signal, sys_fatal, trap, hang, NaN / Inf rider fields, stuck retrace or
# audio badAddr / unknown op.  ~8 s
start; if have tenshoe; then
  SK="$(mktemp -d "$LOG/soak.XXXXXX")"  # a fresh dir per run (no rm of a variable path)
  python3 port/tools/soak.py -b "$B" -r "$ROM" -o "$SK" -j "$JOBS" --gate >"$SK/soak.log" 2>&1; rc=$?
  txt="$(head -1 "$SK/soak.log" | sed 's/^soak: //')"
  if [ $rc = 0 ]; then line soak PASS "$txt"
  else line soak FAIL "${txt:-$(tail -1 "$SK/soak.log")}"; grep -E '^  (FAIL|min)|first:' "$SK/soak.log" | cut -c1-200 | sed 's/^/           /'; fi
fi

# ---- build64 (plan 21.7 / 21.8, M6): the x86-64 build (-DPORT_64=ON, the game in the x32 data model) from a
# fresh dir, its unit tests, then the smoke, the race and the modes scripts run 64-bit: each run's state.log must
# equal the i386 run's line for line (M6's exit check; the `/N` after each r<i>'s fields, the RiderAnim state
# method's host address, is dropped), and the 64-bit race / modes checks must pass.  The abi-scan --x64 count is
# printed (INFO: its X64KR / X64P / X64REG list is the remaining float-class work, plan 21.8).
# PORT_GATE_BUILD64=0 skips it (a full build: ~15 s with a warm compiler cache, a few minutes cold).
# the icall step's GCC plugin (plan 21.12): built here so build64 can carry it (it only writes the
# <unit>.calls / .pun files into $IC64; no code change)
ICSO=""; IC64=""
if [ "${PORT_GATE_ICALL:-1}" = 1 ]; then
  mkdir -p "$LOG/icall-plugin"  # the file name is the plugin's name: callscan.so (-fplugin-arg-callscan-*)
  ICSO=$(port/tools/icall/setup-plugin-dev.sh "$LOG/icall-plugin/callscan.so" 2>"$LOG/icall-plugin.log") || ICSO=""
fi
if [ "${PORT_GATE_BUILD64:-1}" = 1 ]; then
  start; B64="$LOG/build64"; S64="$LOG/smoke64"; rm -rf "$B64" "$S64"; mkdir -p "$S64"; why=""; ok=1
  P64=""; if [ -n "$ICSO" ]; then IC64="$(mktemp -d "$LOG/icall64.XXXXXX")"; P64="-fplugin=$ICSO -fplugin-arg-callscan-out=$IC64"; fi
  if ! cmake -S port -B "$B64" -G Ninja -DPORT_64=ON -DPORT_LINK=ON -DPORT_ROM="$ROM" "-DCMAKE_C_FLAGS=$P64" "-DCMAKE_CXX_FLAGS=$P64" \
      >"$LOG/configure64.log" 2>&1; then why="configure failed"
  elif ! cmake --build "$B64" -j"$JOBS" -- -k 0 >"$LOG/build64.log" 2>&1; then
    why="build: $(grep -c 'error:' "$LOG/build64.log") errors ($(grep -m1 'error:' "$LOG/build64.log" | cut -c1-80))"; fi
  if [ -z "$why" ]; then
    t=""; for u in test_ultra test_fs test_backup; do
      case $u in test_ultra) a="$S64/test.sram";; test_fs) a="$ROM";; *) a="";; esac
      "$B64/$u" $a >"$S64/$u.log" 2>&1 && t="$t $u ok" || { t="$t $u FAIL"; ok=0; }; done
    ( cd "$S64" && PORT_GFX_DUMP="$S64/gfx" PORT_GFX_DUMP_STEPS="$GFX_STEPS" timeout 300 "$B64/tenshoe" --rom "$ROM" \
        --sram "$S64/1080.sram" --frames "$FRAMES" --trace "$S64/state.log" >"$S64/out.log" 2>&1 ); rc=$?
    # the gfx tasks of those steps, i386 against x86-64, address operands masked (port/tools/dlump-cmp.py): a
    # float passed the wrong way to a render call changes a matrix / light / vertex, not state.log
    gfx=$(python3 port/tools/dlump-cmp.py "$LOG/smoke/gfx" "$S64/gfx" 2>&1) || ok=0; gfx=$(printf '%s' "$gfx" | tail -1 | cut -c1-160)
    nf=$(grep -c '^F ' "$S64/state.log" 2>/dev/null); nf=${nf:-0}
    stop=$(grep -a -m1 -E 'sys_fatal|PORT: signal' "$S64/out.log" | cut -c1-70)
    { [ $rc = 0 ] && [ "$nf" -ge "$FRAMES" ]; } || ok=0
    # the race and the modes scripts, 64-bit (RUN32=env: no i386 loader), next to the i386 runs' dirs
    R64=""; M64=""
    if [ -n "${RC:-}" ]; then R64="$(mktemp -d "$LOG/race64.XXXXXX")"
      RUN32=env python3 port/tools/race-check.py -b "$B64" -r "$ROM" -o "$R64" --gfx-steps "$RACE_GFX_STEPS" --audio \
        >"$R64/check.log" 2>&1 || ok=0; fi
    # the race's HUD gfx and its audio PCM, i386 against x86-64 (plan 21.10: the float-ABI findings drew / played
    # differently while every state.log matched)
    rgfx="race gfx: not run"; raud="race audio: not run"
    if [ -n "$R64" ] && { [ ! -d "$RC/race/gfx" ] || [ ! -f "$R64/race/audio.wav" ]; }; then
      ok=0; rgfx="race gfx: missing"; raud="race audio: missing"
    elif [ -n "$R64" ]; then
      rgfx=$(python3 port/tools/dlump-cmp.py "$RC/race/gfx" "$R64/race/gfx" 2>&1) || ok=0
      rgfx="race gfx: $(printf '%s' "$rgfx" | tail -1 | cut -c1-120)"
      # identical through the goal (+60 steps) is required; a later difference (View Replay, run 870: from about
      # step 6340, not in the audio command stream) is printed as INFO (plan 21.10 Left)
      raud=$(python3 - "$RC/race/audio.wav" "$R64/race/audio.wav" port/host/race_crystal_lake.input <<'PY'
import hashlib, re, sys
a, b = open(sys.argv[1], 'rb').read(), open(sys.argv[2], 'rb').read()
t = open(sys.argv[3]).read()
goal, end = (int(re.search(r'^# %s (\d+)' % k, t, re.M).group(1)) for k in ('GOAL', 'END'))
if a == b:
    print('race audio: identical (%s, %d s)' % (hashlib.md5(a).hexdigest()[:8], (len(a) - 44) // 128000)); sys.exit(0)
d = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), min(len(a), len(b)))
step = int((d - 44) / max(1, len(a) - 44) * end)
print('race audio: %s to about step %d (goal %d), then differ%s' % ('identical' if step > goal + 60 else 'DIFFER',
      step, goal, ' (INFO: after the goal)' if step > goal + 60 else ''))
sys.exit(0 if step > goal + 60 else 1)
PY
) || ok=0
    fi
    if [ -n "${MC:-}" ]; then M64="$(mktemp -d "$LOG/modes64.XXXXXX")"
      RUN32=env python3 port/tools/modes-check.py -b "$B64" -r "$ROM" -o "$M64" --gfx-steps "$MODES_GFX_STEPS" \
        >"$M64/check.log" 2>&1 || ok=0
      if [ -d "$MC/match/gfx" ] && [ -d "$M64/match/gfx" ]; then
        mgfx=$(python3 port/tools/dlump-cmp.py "$MC/match/gfx" "$M64/match/gfx" 2>&1) || ok=0
        mgfx="select gfx: $(printf '%s' "$mgfx" | tail -1 | cut -c1-120)"
      else ok=0; mgfx="select gfx: missing"; fi
    fi
    # two soak seeds (port/tools/soak.py GATE64_SEEDS, run 869) on both builds: no failure, and the state.logs,
    # saves and audio (--audio64, hard since run 870) equal (scr=, the screen hash, stays soft: plan 21.10)
    SK64="$(mktemp -d "$LOG/soak64.XXXXXX")"
    python3 port/tools/soak.py -b "$B" --build64 "$B64" -r "$ROM" -o "$SK64" -j "$JOBS" --gate64 --audio64 >"$SK64/soak.log" 2>&1 || ok=0
    sk64="soak64 $(head -1 "$SK64/soak.log" | sed -E 's/^soak: //; s/ x [0-9\/]+ steps.*; /: /')"
    sk64="$sk64$(grep -m1 -E '^  FAIL' "$SK64/soak.log" | awk '{print " (" $2 ")"}')"
    cmpr=$(python3 - "$LOG/smoke/state.log" "$S64/state.log" "${RC:-}" "$R64" "${MC:-}" "$M64" <<'PY'
import os, re, sys
def rows(p):
    try: return [re.sub(r'/-?\d+(?= |$)', '', l.rstrip('\n')) for l in open(p, errors='replace')]
    except OSError: return None
def cmp(a, b):
    x, y = rows(a), rows(b)
    if x is None or y is None: return 'missing'
    for i, (u, v) in enumerate(zip(x, y)):
        if u != v: return 'frame %s' % (u.split()[1] if u.startswith('F ') else 'header')
    return None if len(x) == len(y) else 'lengths %d / %d' % (len(x), len(y))
pairs = [('smoke', sys.argv[1], sys.argv[2])]
for d32, d64 in ((sys.argv[3], sys.argv[4]), (sys.argv[5], sys.argv[6])):
    if not d32 or not d64: continue
    for root, _, fs in sorted(os.walk(d32)):
        if 'state.log' in fs:
            rel = os.path.relpath(root, d32)
            pairs.append((rel, os.path.join(root, 'state.log'), os.path.join(d64, rel, 'state.log')))
bad = [(n, r) for n, a, b in pairs for r in [cmp(a, b)] if r]
print('%d/%d state.logs identical to i386%s' % (len(pairs) - len(bad), len(pairs),
      '' if not bad else '; differ: ' + ', '.join('%s (%s)' % nb for nb in bad[:6])))
sys.exit(1 if bad else 0)
PY
) || ok=0
    abi=$(python3 port/tools/abi-scan.py --x64 "$B64/tenshoe" 2>/dev/null | cut -f1 | sed 's/X64P[0-9]*/X64P/' | sort | uniq -c | awk '{printf "%s %s ", $2, $1}')
    rr=$( [ -n "$R64" ] && { grep -qE ' FAIL ' "$R64/check.log" && echo "race64 FAIL" || echo "race64 ok"; } )
    mm=$( [ -n "$M64" ] && { grep -qE ' FAIL ' "$M64/check.log" && echo "modes64 FAIL" || echo "modes64 ok"; } )
    why="tests:$t; smoke rc $rc, $nf frames${stop:+ ($stop)}; $rr; $mm; $cmpr; gfx: $gfx; $rgfx; ${mgfx:-select gfx: not run}; $raud; $sk64; abi-scan --x64 (INFO): ${abi:-0}"
  else ok=0; fi
  [ $ok = 1 ] && line build64 PASS "$why" || line build64 FAIL "$why"
fi

# ---- extras (2026-12-16): the new defaults (widescreen, MSAA 4, 60 fps) next to the Original N64 configuration in
# the native game: no crash, interpolated frames presented, the same state.log (the renderer never feeds the game)
if [ "${PORT_GATE_EXTRAS:-1}" = 1 ]; then
  start; NB="$LOG/native"; NX="$LOG/extras"; rm -rf "$NB" "$NX"; mkdir -p "$NX"; why=""; ok=1
  LUSDIR="${LUS_TOOLS:-$MONO/tools/lus}"
  if [ -z "${DISPLAY:-}" ] || [ ! -f "$LUSDIR/.complete" ]; then
    line extras SKIP "no \$DISPLAY or no $LUSDIR (port/gfx/fast3d/setup-lus.sh)"
  else
    if ! cmake -S port -B "$NB" -G Ninja -DPORT_64=ON -DPORT_NATIVE=ON -DPORT_LINK=ON -DPORT_ROM="$ROM" -DPORT_LUS="$LUSDIR" \
        >"$NX/configure.log" 2>&1; then why="configure failed: $(tail -1 "$NX/configure.log")"; ok=0
    elif ! cmake --build "$NB" --target tenshoe -j"$JOBS" >"$NX/build.log" 2>&1; then
      why="build: $(grep -m1 'error' "$NX/build.log" | cut -c1-100)"; ok=0; fi
    if [ $ok = 1 ]; then
      xrun() {  # xrun <name> <script> <frames> <original 1|0>
        local d="$NX/$1"; mkdir -p "$d"
        ( cd "$d" && if [ "$4" = 0 ]; then unset PORT_ORIGINAL; fi
          PORT_NATIVE=1 PORT_NATIVE_HIDDEN=1 PORT_NATIVE_MUTE=1 PORT_SETTINGS="$d/1080.ini" timeout 600 "$NB/tenshoe" \
            --rom "$ROM" --sram "$d/1080.sram" --input "$WT/port/host/$2" --frames "$3" --trace "$d/state.log" \
            >"$d/out.log" 2>&1 ) || { why="$why $1 rc $?"; ok=0; }
      }
      for sc in time_attack:2100 vs2p:2400; do
        xrun "${sc%%:*}-orig" "${sc%%:*}.input" "${sc#*:}" 1
        xrun "${sc%%:*}-def" "${sc%%:*}.input" "${sc#*:}" 0
        grep -q 'graphics Original N64' "$NX/${sc%%:*}-orig/out.log" || { why="$why ${sc%%:*}: original not in effect"; ok=0; }
        grep -q 'graphics extras: widescreen 1, msaa 4, fps 60' "$NX/${sc%%:*}-def/out.log" || { why="$why ${sc%%:*}: defaults not the extras"; ok=0; }
      done
      cmpx=$(python3 - "$NX" <<'PY'
import re, sys
out = []; bad = 0
for s in ('time_attack', 'vs2p'):
    def rows(p):
        try: return [re.sub(r'/-?\d+(?= |$)', '', re.sub(r' vi=\d+', '', l.rstrip('\n'))) for l in open(p, errors='replace')]
        except OSError: return None
    a, b = rows('%s/%s-orig/state.log' % (sys.argv[1], s)), rows('%s/%s-def/state.log' % (sys.argv[1], s))
    m = re.search(r'(\d+) frames presented, (\d+) interpolated', open('%s/%s-def/out.log' % (sys.argv[1], s), errors='replace').read())
    if a is None or b is None: out.append('%s: no state.log' % s); bad += 1; continue
    d = next((i for i, (u, v) in enumerate(zip(a, b)) if u != v), None)
    same = d is None and len(a) == len(b)
    bad += (not same) + (m is None or int(m.group(2)) == 0)
    out.append('%s %d steps %s, %s interpolated' % (s, len(a) - 1, 'state.log equal' if same else
               'state.log DIFFERS at line %s' % d, m.group(2) if m else 'NO'))
print('; '.join(out)); sys.exit(1 if bad else 0)
PY
) || ok=0
      why="$cmpx$why"
    fi
    [ $ok = 1 ] && line extras PASS "Original N64 vs defaults (widescreen, MSAA 4, 60 fps): $why" || line extras FAIL "$why"
  fi
fi

# ---- saves (plan 20): the SRAM file is the N64 image (port/include/port_backup.h).  test_backup's unit
# checks; a blank-SRAM boot whose save must equal the ROM defaults' big-endian image (test_backup builds
# it from the extracted bootup Data, hardware checksums); reloading that save and a synthetic .sra
# (non-default records + a ghost) must leave each file unchanged with one SRAM write (the header: no
# chunk reset); damaged primaries must be restored from the mirrors.  Files: $LOG/saves.XXXXXX.
start; if have test_backup && have tenshoe; then
  V=$(mktemp -d "$LOG/saves.XXXXXX"); err=""  # a fresh dir per run (no rm of a variable path)
  boot() {  # boot <sram> <tag>: 30 frames; echoes the SRAM write count
    ( cd "$V" && timeout 120 "$RUN32" "$B/tenshoe" --rom "$ROM" --sram "$1" --frames 30 >"$V/$2.log" 2>&1 )
    grep -oE '[0-9]+ SRAM writes' "$V/$2.log" | cut -d' ' -f1; }
  "$RUN32" "$B/test_backup" >"$V/unit.log" 2>&1 || err="$err unit($(grep -m1 FAIL "$V/unit.log"))"
  w=$(boot "$V/fresh.sram" fresh)
  "$RUN32" "$B/test_backup" "$V/fresh.sram" "$B/extracted/uso/bootup.uso/02_Data.bin" "$V/synth.sra" \
    >"$V/defaults.log" 2>&1 || err="$err defaults($(grep -m1 FAIL "$V/defaults.log" | cut -c1-90))"
  for f in fresh.sram synth.sra; do
    [ -f "$V/$f" ] || continue
    cp "$V/$f" "$V/reload-$f"; w=$(boot "$V/reload-$f" "reload-$f")
    { [ "$w" = 1 ] && cmp -s "$V/$f" "$V/reload-$f"; } || err="$err reload-$f(${w:-?} writes)"
  done
  if [ -f "$V/synth.sra" ]; then  # one byte of the course and the options primaries
    cp "$V/synth.sra" "$V/damaged.sram"
    printf '\167' | dd of="$V/damaged.sram" bs=1 seek=$((0x20)) conv=notrunc 2>/dev/null
    printf '\167' | dd of="$V/damaged.sram" bs=1 seek=$((0x1FB)) conv=notrunc 2>/dev/null
    w=$(boot "$V/damaged.sram" damaged)
    cmp -s "$V/synth.sra" "$V/damaged.sram" || err="$err mirror-restore(${w:-?} writes)"
  fi
  if [ -z "$err" ]; then line saves PASS "$(tail -1 "$V/defaults.log" | cut -d' ' -f2-4); fresh = ROM defaults' N64 image; reload / .sra / mirror restore OK"
  else line saves FAIL "$err"; fi
fi

# ---- abi: DWARF call sites vs definitions in the linked tenshoe
start; if have tenshoe; then
  if [ $UPDATE = 1 ]; then python3 port/tools/abi-scan.py "$B/tenshoe" --baseline port/tools/abi-baseline.tsv --update >"$LOG/abi.log" 2>&1
  else python3 port/tools/abi-scan.py "$B/tenshoe" --baseline port/tools/abi-baseline.tsv >"$LOG/abi.log" 2>&1; fi; rc=$?
  [ $rc = 0 ] && line abi PASS "$(tail -1 "$LOG/abi.log")" || { line abi FAIL "$(tail -1 "$LOG/abi.log")"; grep '^NEW' "$LOG/abi.log" | head -5 | cut -c1-200 | sed 's/^/             /'; }
fi

[ $REGEN = 1 ] && [ -n "$(git status --short -- port/gen port/sourcemap.tsv port/sourcemap-placeholders.tsv)" ] && echo "   --regen: port/gen / sourcemap changed in $WT (commit as tool output)"
# ---- icall (plan 21.12): indirect / cast calls, by-value structs, home-slot reads, punning (port/tools/icall-scan.py)
if [ "${PORT_GATE_ICALL:-1}" = 1 ]; then
  start; IC="$(mktemp -d "$LOG/icall.XXXXXX")"; why=""
  if [ -z "$ICSO" ]; then why="no GCC plugin: $(tail -1 "$LOG/icall-plugin.log") (port/tools/icall/setup-plugin-dev.sh)"
  else
    mkdir -p "$IC/calls32"
    P32="-fplugin=$ICSO -fplugin-arg-callscan-out=$IC/calls32 -fplugin-arg-callscan-probe"
    "$MONO/tools/i386-sysroot/gcc32" -O2 -c port/tools/icall/probe.c -o "$IC/probe32.o" 2>"$IC/probe.log" || why="probe.c: $(tail -1 "$IC/probe.log")"
    if [ -z "$why" ] && ! cmake -S port -B "$IC/build" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$TC" -DPORT_LINK=ON -DPORT_ROM="$ROM" \
        "-DCMAKE_C_FLAGS=$P32" "-DCMAKE_CXX_FLAGS=$P32" "-DCMAKE_EXE_LINKER_FLAGS=$IC/probe32.o" >"$IC/configure.log" 2>&1; then
      why="probe build: configure failed"
    elif [ -z "$why" ] && ! cmake --build "$IC/build" -j"$JOBS" >"$IC/build.log" 2>&1; then
      why="probe build: $(grep -m1 'error' "$IC/build.log" | cut -c1-100)"
    elif [ -z "$why" ] && ! python3 port/tools/icall-trace.py -b "$IC/build" -r "$ROM" -o "$IC/trace" -j "$JOBS" >"$IC/trace.log" 2>&1; then
      why="trace: $(tail -1 "$IC/trace.log")"
    fi
  fi
  if [ -z "$why" ]; then
    X64=(); [ -n "$IC64" ] && [ -x "${B64:-}/tenshoe" ] && X64=(--calls64 "$IC64" --elf64 "$B64/tenshoe")
    BL=(--baseline port/tools/icall-baseline.tsv); [ $UPDATE = 1 ] && BL+=(--update)
    python3 port/tools/icall-scan.py --calls32 "$IC/calls32" --elf32 "$IC/build/tenshoe" --edges "$IC/trace/edges.txt" \
      "${X64[@]}" "${BL[@]}" >"$IC/scan.log" 2>&1; rc=$?
    txt="$(tail -1 "$IC/scan.log" | sed 's/^icall-scan: //'); trace: $(tail -1 "$IC/trace.log" | sed 's/^icall-trace: //')"
    [ ${#X64[@]} = 0 ] && txt="$txt; x86-64 not judged (no build64)"
    if [ $rc = 0 ]; then line icall PASS "$txt"
    else line icall FAIL "$txt"; grep -E '^NEW' "$IC/scan.log" | head -5 | cut -c1-200 | sed 's/^/             /'; fi
  else line icall FAIL "$why"; fi
fi

[ $UPDATE = 1 ] && echo "   --update-baselines: review git diff port/tools/port-gate-warnings.tsv port/tools/abi-baseline.tsv port/tools/icall-baseline.tsv"
if [ $FAILS = 0 ]; then echo "== port gate: PASS"; else echo "== port gate: FAIL ($FAILS step(s))"; fi
exit $FAILS
