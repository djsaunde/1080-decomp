#!/usr/bin/env python3
"""M4 audio regression sweep (docs/1080_PC_PORT_PLAN.md 15.8).

Renders every sequence-table entry with seqrender (--seq N on the music player), the race start of
every course (--course N: the game's own event script), and a set of sound effects (--sfx K), each
twice, and checks:
  - the render is not silent (peak > 0), unless the golden list marks the case "silent";
  - no mixer errors: badAddr, unknownOps, unk19 (op 25) and AI underruns all 0;
  - tempo: the player's tempo is the header's tempo command (x 48 tatums / beat, plus the driver's
    0.3 % rounding) and the tatums it advanced per second match it (within 1 %);
  - determinism: both runs give the same PCM hash;
  - the PCM hash equals the golden one (port/audio/tools/regress-golden.tsv), so any driver /
    mixer change that alters the output shows up.

  regress.py --seqrender <build>/seqrender [--run32 <sysroot>/run32] [--rom baserom.z64] [--update]

--update rewrites the golden list from this run (after checking a change is intended); it marks a
silent case "silent".  Silent today: seq 0 / 1 (the sound-effect sequences: their channels wait for
IO from snd_SetPlayer0Channel0IO) and the events that are controls, not sounds, on their own
(0x0E / 0x0F / 0x14 / 0x15 / 0x16: player-2 IO cue changes; 0x10 / 0x11: race-start state, 0x11
schedules the course music only after event 4).  0x18 / 0x1C are sounds that are silent in the ROM's
data (plan 15.9): seq 0 starts channel 14 on a drum of font 2; 0x1C's drum 0x2C is an empty entry, and
0x18's relative jump (+0x44, its siblings +0x3C..+0x24 land on 0xB40 / 0xB42) skips the store of its
note, so the layer plays the script's default 0x2A, also an empty drum.
The bad* cases are event ids no game code posts (plan 15.13): seq 0's channel 0 reads its IO through two
tables (IO0: a 56-entry dyncall table at 0xAC; IO1: a 65-entry layer table at 0x6B) with no bounds check,
so 0x69 dyncalls past the sequence's end and 0xCA / 0xE6 / 0xF8 run table bytes as commands into a
dyntable read with no dyntable (a TLB miss on the N64).  They crashed seqrender; the port now stops the
script (scriptfaults > 0, expected only there; every other case must have 0).
Exit status 0 when every case passes.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GOLDEN = os.path.join(HERE, "regress-golden.tsv")

SEQ_SECONDS = 40.0
COURSE_SECONDS = 30.0
SFX_SECONDS = 4.0
NUM_SEQS = 26  # 0..25: the table's sequences and its three aliases (11 = 8, 24 = 21, 25 = 22)
COURSES = range(0, 8)
# event ids snd_HandleSeqEvent / snd_HandleSeqEnd / the race code post (snd_PostEvent)
SFX = [0x0E, 0x0F, 0x10, 0x11, 0x12, 0x14, 0x15, 0x16, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
       0x33, 0xA3, 0xBC]
# event ids past seq 0's tables that used to crash the driver (plan 15.13): must not crash, must fault
# 0x63 / 0x6B / 0x6D (plan 15.14): IO0 values the real game hangs on (its audio thread stops: checked on the N64,
# port/audio/tools/usf); 0x63 plays a layer note with no sample (NULL tunedSample: crashed seqrender)
BAD_SFX = [0x63, 0x69, 0x6B, 0x6D, 0xCA, 0xE6, 0xF8]


# seqs 7 / 9 / 19 are bigger than the boot spec's temporary sequence cache (0x2E00 bytes; the cache
# has no bounds check, so the load runs into gAudioCtx: seq 9 then crashes the mixer on garbage reverb
# addresses, seq 7 / 19 render with a corrupted reverb).  The game plays them in race spec 3 (plan 15.8).
SEQ_ARGS = {7: ["--spec", "3", "--seq", "7"], 9: ["--spec", "3", "--seq", "9"], 19: ["--spec", "3", "--seq", "19"]}


def cases():
    for n in range(NUM_SEQS):
        yield "seq%02d" % n, SEQ_ARGS.get(n, ["--seq", str(n)]) + ["--seconds", str(SEQ_SECONDS)]
    for c in COURSES:
        yield "course%d" % c, ["--course", str(c), "--gametype", "0", "--seconds", str(COURSE_SECONDS)]
    # the boot's music (seqrender --title: n64proc's mode 1, titproc's mode 0 at 7.4 s -> seq 2), plan 15.9
    yield "title", ["--title", "--seconds", str(COURSE_SECONDS)]
    for k in SFX:
        yield "sfx%02X" % k, ["--sfx", str(k), "--sfx-at", "0.2", "--seconds", str(SFX_SECONDS)]
    for k in BAD_SFX:  # straight after boot, as the sfx cases: channel 0 has no dyntable yet
        yield "bad%02X" % k, ["--sfx", str(k), "--sfx-at", "0.2", "--seconds", str(SFX_SECONDS)]


def run(args, name, extra):
    cmd = ([args.run32] if args.run32 else []) + [args.seqrender, "--rom", args.rom, "--quiet", "--summary",
                                                   "--out", "-"] + extra
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=300)
    for line in p.stdout.decode(errors="replace").splitlines():
        if line.startswith("RESULT "):
            return dict(kv.split("=", 1) for kv in line[7:].split())
    raise SystemExit("%s: seqrender failed (exit %d):\n%s" % (name, p.returncode, p.stderr.decode()[-2000:]))


def load_golden():
    g = {}
    if os.path.exists(GOLDEN):
        for line in open(GOLDEN):
            if line.startswith("#") or not line.strip():
                continue
            f = line.rstrip("\n").split("\t")
            g[f[0]] = {"hash": f[1], "flags": f[2] if len(f) > 2 else ""}
    return g


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seqrender", required=True)
    ap.add_argument("--run32", default=os.environ.get("RUN32", ""))
    ap.add_argument("--rom", default="baserom.z64")
    ap.add_argument("--update", action="store_true")
    ap.add_argument("--only", help="comma-separated case names")
    args = ap.parse_args()
    golden = load_golden()
    only = set(args.only.split(",")) if args.only else None

    rows, fails, new = [], 0, {}
    print("%-9s %4s %6s %7s %6s %6s %5s %4s %7s %7s %8s %-4s %-4s  %s" % (
        "case", "seq", "start", "last", "peak", "rms", "clip", "hdr", "bpm", "tempo", "hash", "det", "gold", "verdict"))
    for name, extra in cases():
        if only and name not in only:
            continue
        a = run(args, name, extra)
        b = run(args, name, extra)
        flags = golden.get(name, {}).get("flags", "")
        problems = []
        peak = int(a["peak"])
        if peak == 0 and "silent" not in flags:
            problems.append("silent")
        if peak != 0 and "silent" in flags:
            problems.append("not silent (golden says silent)")
        for k in ("badaddr", "unknownops", "unk19", "underruns"):
            if int(a[k]) != 0:
                problems.append("%s %s" % (k, a[k]))
        faults = int(a.get("scriptfaults", "0"))
        if name.startswith("bad") and faults == 0:
            problems.append("no script fault (expected one)")
        if not name.startswith("bad") and faults != 0:
            problems.append("scriptfaults %d" % faults)
        hdr = int(a["hdr_bpm"])
        bpm = float(a["bpm"])
        tmin, tmax = int(a["tempo_min"]), int(a["tempo_max"])
        tempo_ok = "-"
        if hdr > 0 and int(a["starts"]) > 0 and name.startswith(("seq", "course")):
            if tmin != tmax:
                tempo_ok = "var"  # the sequence changes its own tempo: no single expectation
            elif tmax != min(hdr * 48, int(a["i2e"])) or abs(bpm - min(hdr, int(a["i2e"]) / 48.0)) > 0.01 * hdr:
                tempo_ok = "BAD"
                problems.append("tempo %d (%.2f bpm) vs header %d bpm" % (tmax, bpm, hdr))
            else:
                tempo_ok = "ok"
        det = "ok" if a["hash"] == b["hash"] else "BAD"
        if det != "ok":
            problems.append("non-deterministic %s / %s" % (a["hash"], b["hash"]))
        gold = golden.get(name, {}).get("hash")
        if gold is None:
            gstat = "new"
        elif gold == a["hash"]:
            gstat = "ok"
        else:
            gstat = "DIFF"
            if not args.update:
                problems.append("hash %s != golden %s" % (a["hash"], gold))
        new[name] = (a["hash"], "silent" if peak == 0 else "")
        verdict = "PASS" if not problems else "FAIL: " + "; ".join(problems)
        if problems:
            fails += 1
        print("%-9s %4s %6s %7s %6d %6.0f %5s %4s %7.2f %7s %8s %-4s %-4s  %s" % (
            name, a["seq"], a["start"], a["last"], peak, float(a["rms"]), a["clip"], hdr if hdr > 0 else "-",
            bpm, tempo_ok, a["hash"], det, gstat, verdict))
        sys.stdout.flush()
    if args.update:
        merged = dict((k, (v["hash"], v["flags"])) for k, v in golden.items())
        merged.update(new)
        with open(GOLDEN, "w") as f:
            f.write("# port/audio/tools/regress.py golden PCM hashes (FNV-1a 32 of the WAV data; seqrender --summary).\n"
                    "# case<TAB>hash<TAB>flags (silent = expected silent).  Regenerate with regress.py --update.\n")
            for name, _ in cases():
                if name in merged:
                    f.write("%s\t%s\t%s\n" % (name, merged[name][0], merged[name][1]))
        print("golden list written: %s" % GOLDEN)
    print("%d case(s) failed" % fails if fails else "all cases passed")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
