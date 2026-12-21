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
"""
import argparse, struct, sys
from collections import Counter

def port_stream(path):
    d = open(path, 'rb').read()
    return [(struct.unpack_from('<I', d, i)[0], d[i + 4:i + 12]) for i in range(0, len(d) - 11, 12)]

def n64_stream(path, ring=0x800):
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

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('port'); ap.add_argument('n64')
    ap.add_argument('--steps', default=None, help='A-B: only commands queued in these steps')
    ap.add_argument('--show', type=int, default=12)
    a = ap.parse_args()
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
