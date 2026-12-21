#!/usr/bin/env python3
"""Compare the game's audio command stream on the port with the real game's (plan 15.14).

The port: PORT_AUDIO_CMDLOG=FILE (port/audio/port_audio.c, i386): 12-byte records, u32 LE game step, then the 8-byte
command as in memory (op, arg0, arg1, arg2, then the value: a host-order word, or a byte at +4).
The real game: port/tools/n64ref ... --watch 0x80059918:4,0x80059990:0x800 (AudioThread_QueueCmd's write position
and its 0x100-entry ring, gAudioCtx = 0x80054560) -> watch.bin; the commands between successive write positions.

Every sound the game makes goes through this queue (sound effects, music changes, the sound objects' IO writes,
volumes, pans, pitches); the driver and the mixer under it are checked separately (usf-compare: bit-identical), so
equal streams mean equal sound up to the AI buffer sizes (the emulator's AI timing is not the hardware's).
The port's values are put in the N64's byte order: a word is big-endian on the N64 and little-endian on the port, a
u16 at +4 likewise, a byte at +4 is the same on both (the form the N64 stream has for that command is used). The values of an op that ever carries a KSEG0 address on
the N64 are masked.

  cmdlog-compare.py PORT_CMD.bin N64_WATCH.bin [--steps A-B] [--show N]
  cmdlog-compare.py --write-golden OUT.xz N64_WATCH.bin       the real game's stream as an xz text golden
  cmdlog-compare.py PORT_CMD.bin GOLDEN.xz --align [--known OPS] [--gate]
      the two streams aligned (difflib) instead of compared in order; the differing blocks that start within
      LOAD_WINDOW steps of a load on the N64 (a step that took over 100 VIs: n64ref's steps.txt beside watch.bin, or
      the golden's `L step` lines) or whose ops are all in OPS (comma-separated 8-hex-digit op words) are known, the
      others UNEXPLAINED; --gate prints one line and exits 1 when there is any.  The race golden
      (port/audio/tools/race-cmds.golden.xz, the port gate's audio-cmds step, plan 15.14) is the real game through
      port/host/race_crystal_lake.input from a fresh SRAM.  Known differences:
        - after a load the sound objects start ~9 steps later on the port (the spec-3 audio reset completes inside
          the N64's ~240-VI load; the port's loads are instant);
        - 06000305 (player 0 channel 3 IO5) alternates every step and that shift flips its parity;
        - 06020004 / 06020104 (player 2 channel 0 / 1 IO4) is a cue picked with audioRandom, which mixes
          osGetCount (the CPU's timing, not the game's state)
"""
import argparse, difflib, lzma, struct, sys
from collections import Counter

def port_stream(path):
    d = open(path, 'rb').read()
    return [(struct.unpack_from('<I', d, i)[0], d[i + 4:i + 12]) for i in range(0, len(d) - 11, 12)]

LOAD_WINDOW = 120
KNOWN = '06000305,06020004,06020104'

def n64_loads(path):
    """the steps that took over 100 VIs on the N64 (loads)"""
    if path.endswith('.xz'):
        return [int(l.split()[1]) for l in lzma.open(path, 'rt') if l.startswith('L ')]
    import os
    st = os.path.join(os.path.dirname(path) or '.', 'steps.txt')
    out, pv = [], None
    for l in open(st) if os.path.exists(st) else []:
        f = l.split()
        if len(f) >= 3 and f[0] == 'S':
            if pv is not None and int(f[2]) - pv > 100:
                out.append(int(f[1]))
            pv = int(f[2])
    return out

def n64_stream(path, ring=0x800):
    if path.endswith('.xz'):  # a golden: 'step hex16' lines
        return [(int(a), bytes.fromhex(b)) for a, b in (l.split() for l in lzma.open(path, 'rt') if not l.startswith('L '))]
    d = open(path, 'rb').read()
    rec = 8 + 4 + ring
    out, pos = [], None
    for i in range(0, len(d) - rec + 1, rec):
        vi, step = struct.unpack_from('<II', d, i)
        wp = d[i + 8]
        r = d[i + 12:i + 12 + ring]
        if pos is None:
            pos = wp
            continue
        while pos != wp:
            out.append((step, r[8 * pos:8 * pos + 8]))
            pos = (pos + 1) & 0xFF
    return out

ADDR_OPS = set()
N64_VALUES = set()

def key(c):
    if c[0] in ADDR_OPS:
        return (c[:4].hex(), 'ADDR')
    return (c[:4].hex(), c[4:].hex())

def port_canon(c):
    """the port's command as the N64 would hold it: the value as a word (host order reversed), else as a byte at +4
    (the same on both), else as a u16 at +4 (its two bytes swapped); the form the N64 stream has, else the word"""
    v = c[4:]
    forms = [v[::-1], v, v[1::-1] + v[2:]]
    for f in forms:
        if (c[:4], f) in N64_VALUES:
            return c[:4] + f
    return c[:4] + forms[0]

def fmt(c):
    return '%s %s' % key(c)

def align(p, n, a):
    known = set(bytes.fromhex(x) for x in a.known.split(',') if x)
    sm = difflib.SequenceMatcher(None, [key(c) for _, c in p], [key(c) for _, c in n], autojunk=False)
    eq, kn, bad = 0, Counter(), []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            eq += i2 - i1
            continue
        blk = [('port', s, c) for s, c in p[i1:i2]] + [('n64', s, c) for s, c in n[j1:j2]]
        s0 = min(s for _, s, _ in blk)
        if any(0 <= s0 - ld < LOAD_WINDOW for ld in a.loads):
            kn['load'] += 1
        elif min(s for _, s, _ in blk) >= a.last:  # the cut: a step's commands can straddle the N64's step count
            kn['end'] += 1
        elif all(c[:4] in known for _, _, c in blk):
            kn[blk[0][2][:4].hex()] += 1
        else:
            bad.append(blk)
    summ = '%d of %d real-game commands equal in order (port %d); known blocks %s; %d unexplained' % (
        eq, len(n), len(p), dict(kn), len(bad))
    if a.gate:
        first = bad[0][0] if bad else None
        print(summ + ('' if not bad else ', first: %s step %d %s' % (first[0], first[1], fmt(first[2]))))
        return 1 if bad else 0
    print(summ)
    for blk in bad[:a.show]:
        print('  ' + ', '.join('%s %d %s' % (w, s, fmt(c)) for w, s, c in blk[:6]))
    return 1 if bad else 0

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('port'); ap.add_argument('n64', nargs='?')
    ap.add_argument('--steps', default=None, help='A-B: only commands queued in these steps')
    ap.add_argument('--show', type=int, default=12)
    ap.add_argument('--write-golden', action='store_true', help='port is the output .xz, n64 the watch.bin')
    ap.add_argument('--align', action='store_true')
    ap.add_argument('--known', default=KNOWN)
    ap.add_argument('--gate', action='store_true')
    a = ap.parse_args()
    if a.write_golden:
        with lzma.open(a.port, 'wt', preset=9) as f:
            for ld in n64_loads(a.n64):
                f.write('L %d\n' % ld)
            for st, c in n64_stream(a.n64):
                f.write('%d %s\n' % (st, c.hex()))
        return 0
    p, n = port_stream(a.port), n64_stream(a.n64)
    N64_VALUES.update((c[:4], c[4:]) for _, c in n)
    p = [(st, port_canon(c)) for st, c in p]
    ADDR_OPS.update(c[0] for _, c in n if 0x80000000 < struct.unpack('>I', c[4:])[0] < 0x80800000 and c[5:] != b'\0\0\0')
    if a.steps:
        lo, hi = (int(x) for x in a.steps.split('-'))
        p = [x for x in p if lo <= x[0] <= hi]
        n = [x for x in n if lo <= x[0] <= hi]
    last = min(p[-1][0], n[-1][0]) if p and n else 0
    p = [x for x in p if x[0] <= last]; n = [x for x in n if x[0] <= last]
    if a.align:
        a.last = last
        a.loads = n64_loads(a.n64) + [0]  # step 0: the boot
        return align([x for x in p if x[0] <= last], [x for x in n if x[0] <= last], a)
    print('commands: port %d, n64 %d (steps %d..%d)' % (len(p), len(n), max(p[0][0], n[0][0]) if p and n else 0, last))
    k = next((i for i in range(min(len(p), len(n))) if key(p[i][1]) != key(n[i][1])), None)
    if k is None and len(p) == len(n):
        lag = Counter(pp[0] - nn[0] for pp, nn in zip(p, n))
        print('IDENTICAL: %d commands in the same order; step offset port - n64: %s' % (len(p), dict(lag.most_common(4))))
        return 0
    k = k if k is not None else min(len(p), len(n))
    print('first difference at command %d: port step %s, n64 step %s' % (k, p[k][0] if k < len(p) else '-', n[k][0] if k < len(n) else '-'))
    for i in range(max(0, k - 3), min(max(len(p), len(n)), k + a.show)):
        print('  %5d  port %6s %-22s  n64 %6s %-22s %s' % (i, p[i][0] if i < len(p) else '', fmt(p[i][1]) if i < len(p) else '',
              n[i][0] if i < len(n) else '', fmt(n[i][1]) if i < len(n) else '',
              '' if i < len(p) and i < len(n) and key(p[i][1]) == key(n[i][1]) else '<-'))
    cp, cn = Counter(key(x[1]) for x in p), Counter(key(x[1]) for x in n)
    only_p, only_n = cp - cn, cn - cp
    print('multiset: %d only on the port, %d only on the n64' % (sum(only_p.values()), sum(only_n.values())))
    for c, m in only_p.most_common(a.show): print('  port +%d  %s %s' % (m, *c))
    for c, m in only_n.most_common(a.show): print('  n64  +%d  %s %s' % (m, *c))
    return 1

if __name__ == '__main__':
    sys.exit(main())
