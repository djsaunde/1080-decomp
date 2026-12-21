#!/usr/bin/env python3
"""Audit the port's file statics against the real game's addresses (plan: "donor statics").

    port/tools/static-audit.py [-b PORT_BUILD] [-v] [--fail]

The bug class (8bef4555d, plan 22.6 / 43): a donor (a C / C++ file whose bytes match the ROM) spells
state as a file-local `static` where the N64 code reads and writes a fixed address that OTHER code
also uses.  In the matching build the bytes are identical (the splice renames the donor's .bss reloc
to `<func>_bss` and the ROM's USO relocation table decides where it really points), but the port
compiles the static as a private object: writers and readers diverge (and GCC drops a static that is
only written in its TU, so those writes vanish altogether).

For every source file the port compiles (port/sourcemap.tsv minus port/gen/excluded.tsv):
  1. its matching object (build/<src>.o) is scanned for relocations against its OWN storage: the
     section symbols of .bss / .sbss / .data / .sdata (IDO keeps no local object symbols) -- the
     statics -- and for storage it DEFINES globally (donors only; the port defines those too);
  2. each LO16 site of a static is found in the ROM: the donor body is the ROM's bytes, so the site
     is the function's Text offset + the reloc's offset in the function; scripts/uso-data-sites.py's
     Census resolves it through the module's TextReloc table to (section, offset).  base = target -
     the donor's own addend, and the static spans [base, base + the donor section size);
  3. every other ROM site (Text relocs of the whole module) and every Data / RoData pointer that lands
     in that span is listed, by function; accessors outside the TU, a named (exported) Sym at the span,
     or another audited TU over the same span make it SHARED;
  4. with -b, the port build's object of the TU says what the port does: a private static (nm b/d
     symbol), references to a module block (port_<mod>_bss / _data, the fixed form), or nothing.

Verdicts: OK-private (only this TU uses the address), OK-bound (shared and the port object reaches
the module block instead of private storage: a port_<mod>_bss / _data relocation, or an aliases.ld
token, landing in the span), OK-allowed (port/tools/static-audit-allow.tsv: every N64 reader is code
the port never runs), BUG (shared, and the port keeps private storage or dropped it).  --fail exits 1
on any BUG.  Run from the project root after `make` (the matching objects and map), with -b an i386
port build (R_386_32 relocations carry their addend in place).

The fix for a BUG (8bef4555d's form): under #ifdef PORT, spell the static as the module block, e.g.
`#define sX (*(T *)(port_bootup_bss + 0xK))`, or as the aliases.ld name other port code already uses
(`extern "C" float sVrPrimColour[4]; #define sPrimColour sVrPrimColour`).  The matching ROM does not
change (PORT is never defined there).
"""
import argparse
import collections
import importlib.util
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.chdir(ROOT)
sys.path.insert(0, os.path.join(ROOT, 'scripts'))
_spec = importlib.util.spec_from_file_location('uds', os.path.join(ROOT, 'scripts/uso-data-sites.py'))
uds = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(uds)
from elftools.elf.elffile import ELFFile  # noqa: E402

# sourcemap segment -> uso-data-sites module key (bootup.uso Text = bootup_uso + game_libs)
SEG_MOD = {'game_libs': 'bootup', 'bootup_uso': 'bootup', 'game_uso': 'game',
           'timproc_uso_b1': 'timproc', 'timproc_uso_b3': 'trkproc', 'timproc_uso_b5': 'genproc'}
# module key -> the port's block symbol prefix (port_<x>_bss ...) where it is not the key itself
PORT_BLOCK = {}
STORAGE = ('.bss', '.sbss', '.data', '.sdata')
SECT_OF = {'.bss': 8, '.sbss': 8, '.data': 6, '.sdata': 6}
R_HI16, R_LO16 = 5, 6


def read_tsv(path):
    return [l.rstrip('\n').split('\t') for l in open(path)
            if l.strip() and not l.startswith(('#', 'function\t'))]


def port_tus():
    """src -> (segment, [functions]) of every source the port compiles."""
    ex = {r[0] for r in read_tsv('port/gen/excluded.tsv')}
    tus = {}
    for r in read_tsv('port/sourcemap.tsv'):
        if r[0] in ex:
            continue
        seg, fns = tus.setdefault(r[2], (r[1], []))
        fns.append(r[0])
    return tus


def scan_obj(path):
    """-> statics {section: (size, [(func, off_in_func, addend, rtype)])}, global storage defs [name]."""
    with open(path, 'rb') as fh:
        e = ELFFile(fh)
        secs = list(e.iter_sections())
        st = e.get_section_by_name('.symtab')
        funcs = collections.defaultdict(list)        # text section index -> [(value, size, name)]
        defs = []
        for s in st.iter_symbols():
            sh = s['st_shndx']
            if not isinstance(sh, int):
                if sh == 'SHN_COMMON' and s['st_info']['bind'] == 'STB_GLOBAL':
                    defs.append(s.name)
                continue
            t, b = s['st_info']['type'], s['st_info']['bind']
            if t == 'STT_FUNC' or (t == 'STT_NOTYPE' and b == 'STB_GLOBAL' and secs[sh].name.startswith('.text')):
                funcs[sh].append((s['st_value'], s['st_size'], s.name))
            elif t == 'STT_OBJECT' and b == 'STB_GLOBAL' and secs[sh].name in STORAGE:
                defs.append(s.name)
        for v in funcs.values():
            v.sort()
        out = {}
        for rs in secs:
            if not rs.name.startswith('.rel') or rs.name.startswith('.rela'):
                continue
            tsec = rs['sh_info']
            if not secs[tsec].name.startswith('.text'):
                continue
            text = secs[tsec].data()
            hi = {}
            for r in rs.iter_relocations():
                s = st.get_symbol(r['r_info_sym'])
                sh = s['st_shndx']
                if not isinstance(sh, int) or s['st_info']['bind'] != 'STB_LOCAL':
                    continue
                sname = secs[sh].name
                if sname not in STORAGE:
                    continue
                typ, off = r['r_info_type'], r['r_offset']
                w = struct.unpack_from('>I', text, off)[0]
                if typ == R_HI16:
                    hi[sname] = (w & 0xFFFF) << 16
                    continue
                if typ != R_LO16:
                    continue
                lo = w & 0xFFFF
                add = (hi.get(sname, 0) + (lo - 0x10000 if lo & 0x8000 else lo) + s['st_value']) & 0xFFFFFFFF
                fn = None
                for v, sz, n in funcs.get(tsec, []):
                    if v <= off < v + max(sz, 4) or (sz == 0 and v <= off):
                        fn = (n, off - v)
                if fn is None:
                    continue
                out.setdefault(sname, (secs[sh]['sh_size'], []))[1].append((fn[0], fn[1], add))
        return out, defs


_census = {}


def census(mod):
    if mod not in _census:
        import io
        import contextlib
        with contextlib.redirect_stdout(io.StringIO()):
            _census[mod] = uds.Census('.', True, mod)
        c = _census[mod]
        c.fstart = {}
        for a, n in zip(c.fstarts, c.fnames):
            c.fstart.setdefault(n, a)
        c.site_at = {s.off: s for s in c.sites}
        os.chdir(ROOT)
    return _census[mod]


def target(c, s):
    """absolute (section, offset) of a resolved LO16 site, or None for imports / absolutes."""
    if s.sym.kind == 2:
        return s.sym.sect, (s.sym.value + s.k) & 0xFFFFFFFF
    if s.sym.kind == 4:
        return s.sym.sect, s.k
    return None


def accessors(c, sect, lo, hi):
    """functions with a LO16 site in [lo, hi) of sect -> sorted offsets; data pointers into it."""
    by = collections.defaultdict(set)
    for s in c.sites:
        if s.rtype != 2:
            continue
        t = target(c, s)
        if t and t[0] == sect and lo <= t[1] < hi:
            by[s.func].add(t[1] - lo)
    ptrs = []
    for secname, dsect in (('DataReloc', 6), ('RoDataReloc', 7)):
        dr = c.secs.get(secname, b'')
        for i in range(len(dr) // 12):
            info, off, _ = struct.unpack_from('>III', dr, i * 12)
            if info & 7 != 4:
                continue
            sym = c.syms[info >> 4]
            sec = c.sec_rom  # noqa: F841 (section bytes are in c.secs)
            data = c.secs['Data' if dsect == 6 else 'RoData']
            w = struct.unpack_from('>I', data, off)[0]
            if sym.kind == 2:
                ts, to = sym.sect, (sym.value + w) & 0xFFFFFFFF
            elif sym.kind == 4:
                ts, to = sym.sect, w
            else:
                continue
            if ts == sect and lo <= to < hi:
                ptrs.append(f'{uds.SECT_NAME.get(dsect)}+0x{off:X}')
    return by, ptrs


def named_syms(c, sect, lo, hi):
    return [s for s in c.syms if s.kind == 2 and s.sect == sect and lo <= s.value < hi]


def load_aliases():
    """aliases.ld: token -> (port block, offset)."""
    out = {}
    for line in open('port/gen/aliases.ld', errors='replace'):
        m = re.match(r'^(\w+) = (port_\w+?)(?:\+0x([0-9A-Fa-f]+))?;', line)
        if m:
            out[m.group(1)] = (m.group(2), int(m.group(3) or '0', 16))
    return out


def port_obj(build, src):
    """The port build's object of a source (the TU wrapper's when the source is a host file)."""
    for cand in (os.path.join(build, 'CMakeFiles/game.dir' + ROOT, src + '.o'),):
        if os.path.exists(cand):
            return cand
    tu = os.path.join(build, 'CMakeFiles/game.dir' + ROOT, 'port/gen/tu', src.replace('/', '__') + '.h.o')
    return tu if os.path.exists(tu) else None


def port_status(build, src, aliases):
    """(object, private storage symbols, {(block, offset)} the object reaches through R_386_32 relocs)."""
    if not build:
        return None
    path = port_obj(build, src)
    if path is None:
        return '-', [], set()
    priv, reach = [], set()
    with open(path, 'rb') as fh:
        e = ELFFile(fh)
        secs = list(e.iter_sections())
        st = e.get_section_by_name('.symtab')
        for s in st.iter_symbols():
            sh = s['st_shndx']
            if s['st_info']['type'] == 'STT_OBJECT' and (sh == 'SHN_COMMON' or (
                    isinstance(sh, int) and re.match(r'\.(s?bss|s?data)\b', secs[sh].name))) \
                    and not s.name.startswith('__port_dead_') and not re.search(r'[Pp]ort', s.name):
                priv.append(s.name)
        for rs in secs:
            if not rs.name.startswith('.rel.') or rs['sh_type'] != 'SHT_REL':
                continue
            data = secs[rs['sh_info']].data()
            for r in rs.iter_relocations():
                if r['r_info_type'] != 1:            # R_386_32 (absolute; the addend is in place)
                    continue
                n = st.get_symbol(r['r_info_sym']).name
                add = struct.unpack_from('<i', data, r['r_offset'])[0]
                if re.match(r'port_\w+_(bss|data|rodata)$', n):
                    reach.add((n, add))
                elif n in aliases:
                    blk, k = aliases[n]
                    reach.add((blk, k + add))
    return os.path.relpath(path, build), priv, reach


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-b', '--port-build', help='a port build dir (libgame.a): report what the port does')
    ap.add_argument('-v', '--verbose', action='store_true', help='list every accessor offset')
    ap.add_argument('--fail', action='store_true', help='exit 1 on a BUG verdict')
    a = ap.parse_args()

    tus = port_tus()
    aliases = load_aliases()
    allow = {r[0]: r[1] for r in read_tsv('port/tools/static-audit-allow.tsv') if len(r) > 1}
    rows, nchecked, ndefs, nbug = [], 0, 0, 0
    spans = []                                   # (mod, sect, lo, hi, src)
    globdefs = []
    for src in sorted(tus):
        seg, fns = tus[src]
        obj = os.path.join('build', src + '.o')
        if not os.path.exists(obj):
            print(f'?? {src}: no matching object {obj} (run make)')
            continue
        statics, defs = scan_obj(obj)
        donorish = src.endswith('.cpp') or re.search(r'_(ncc|mp72|ido53|o2|o1|g3)_', src)
        if defs and donorish:
            globdefs.append((src, seg, defs))
            ndefs += len(defs)
        mod = SEG_MOD.get(seg, seg.replace('_uso', ''))
        for sname, (size, sites) in sorted(statics.items()):
            nchecked += 1
            if mod not in uds.MODULES and mod != 'bootup':
                rows.append((src, sname, 'SKIP', f'module {seg} has no census', []))
                continue
            c = census(mod)
            bases, own = set(), set()
            for fn, off, add in sites:
                if fn not in c.fstart:
                    continue
                s = c.site_at.get(c.fstart[fn] + off)
                if s is None or s.rtype != 2:
                    continue
                t = target(c, s)
                if t is None:
                    continue
                bases.add((t[0], (t[1] - add) & 0xFFFFFFFF))
                own.add(fn)
            if len(bases) != 1:
                rows.append((src, sname, 'UNRESOLVED', f'{len(bases)} bases {sorted(bases)}', []))
                continue
            (sect, lo), = bases
            hi = lo + max(size, 4)
            by, ptrs = accessors(c, sect, lo, hi)
            others = {f: v for f, v in by.items() if f not in fns}
            named = named_syms(c, sect, lo, hi)
            spans.append((mod, sect, lo, hi, src))
            where = f'{mod} {uds.SECT_NAME[sect]}+0x{lo:X}..0x{hi:X}'
            detail = []
            for f in sorted(others):
                detail.append(f'other  {f}: +' + ',+'.join(f'0x{o:X}' for o in sorted(others[f])))
            if a.verbose:
                for f in sorted(set(by) - set(others)):
                    detail.append(f'own    {f}: +' + ',+'.join(f'0x{o:X}' for o in sorted(by[f])))
            for s in named:
                detail.append(f'named  sym{s.idx} at +0x{s.value - lo:X} (exported: other modules may import it)')
            if ptrs:
                detail.append('ptrs   ' + ' '.join(ptrs[:8]) + (' ...' if len(ptrs) > 8 else ''))
            rows.append([src, sname, None, where, detail, bool(others or named or ptrs), (mod, sect, lo, hi)])
    # two audited TUs over the same span share it too (307A8 / 308AC)
    for i, (m, s, lo, hi, src) in enumerate(spans):
        for m2, s2, lo2, hi2, src2 in spans:
            if src2 != src and m2 == m and s2 == s and lo < hi2 and lo2 < hi:
                for r in rows:
                    if r[0] == src and r[2] is None:
                        r[4].append(f'tu     {src2} has a static over 0x{lo2:X}..0x{hi2:X}')
                        r[5] = True
    out = []
    for r in rows:
        if r[2] is not None:
            out.append(f'{r[2]:10} {r[0]} {r[1]}: {r[3]}')
            continue
        src, sname, _, where, detail, shared, _span = r
        ps = port_status(a.port_build, src, aliases)
        pdesc = ''
        mod, sect, lo, hi = r[6]
        blk = f'port_{PORT_BLOCK.get(mod, mod)}_{"bss" if sect == 8 else "data"}'
        if ps is not None:
            pobj, priv, reach = ps
            hit = sorted(o for b, o in reach if b == blk and lo <= o < hi)
            pdesc = (f'\n             port: {pobj}: private storage [{", ".join(priv) or "-"}], reaches {blk} at ['
                     + ', '.join(f'+0x{o - lo:X}' for o in hit) + ']')
        if not shared:
            v = 'OK-private'
        elif ps is None:
            v = 'SHARED'
        else:
            v = 'OK-bound' if hit and not priv else 'BUG'
            if v == 'BUG' and src in allow:
                v = 'OK-allowed'
                pdesc += f'\n             allowed: {allow[src]}'
            nbug += v == 'BUG'
        out.append(f'{v:10} {src} {sname}: {where}{pdesc}')
        out += ['             ' + d for d in detail]
    print('\n'.join(out))
    print(f'\n{nchecked} static storage sections in {len(tus)} port sources checked; '
          f'{sum(1 for r in rows if r[2] is None and r[5])} shared with other code; {nbug} BUG')
    if globdefs:
        print(f'{ndefs} global storage definitions in donor files (the port defines them; check their names '
              f'reach every N64 user, port-gen-binds / aliases.ld):')
        for src, seg, defs in globdefs:
            ps = port_status(a.port_build, src, aliases)
            live = set(ps[1]) if ps else set()
            print(f'  {src}: ' + ' '.join(d + ('' if not ps else ' (port: defined)' if d in live
                                               else ' (port: renamed __port_dead_ / bound)') for d in defs))
    return 1 if a.fail and nbug else 0


if __name__ == '__main__':
    sys.exit(main())
