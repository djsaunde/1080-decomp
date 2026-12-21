#include "common.h"
#include "gdl/gl_data.h"
#include "gdl/dma.h"
#include "gdl/node.h"   /* Node (MCamera_ctor) */
#include "gdl/nodelist.h" /* NodeListState (cam_createDefault_00033228) */
#include "game/camera.h" /* MCamera (MCamera_ctor) */
#include "gdl/console.h" /* ConsoleMgr (sys_fatalHaltLoop) */
#include "gdl/pad.h"     /* PadCtl (sys_fatalHaltLoop) */
#include "gdl/gfxlib.h"  /* GfxLib (sys_timeInFrames_00033444) */
#include "audio.h" /* AudioContext / SequencePlayer / Note layouts (docs/1080_AUDIO.md) */
#include "uso_call.h"

extern int D_00000000;
typedef struct { int w; } SC4_; /* run 131 struct-copy lever: 4-byte word copy type */

#ifdef NON_MATCHING
/* Macro definitions for NM-wrap bodies. Auto-managed by /struct-name-tick.
 * Default build never sees these — wrap bodies aren't compiled.
 * GL_COUNT_2070: element count — read into `count`/`n`/`m` locals and used
 * as a multiplier in indexing. game_libs D+0x2070.
 */
#define GL_COUNT_2070 (*(int*)((char*)&D_00000000 + 0x2070))
#endif

typedef struct { int a, b, c, d; } Quad4;
typedef struct { int a, b, c; } Tri3i;
typedef struct { int a, b; } Pair2;
typedef struct { float x, y, z; } Vec3;

/* AudioSynth_InitNextRingBuf -- EXACT (run 136). Was gl_func_0001CA10 (648 B, no C):
 * a mid-function split. The real entry's first 11 words (the `k * 344` record
 * index chain + the hoisted `lbu f4`) sat at the end of the game_libs_text2_tail
 * bin (ROM 0xE01ABC); tenshoe.yaml's game_libs_post start moved 0xE01AE8 ->
 * 0xE01ABC (ROM bytes unchanged; assets/game_libs_text2_tail.bin shrinks by
 * 0x2C -- re-run `make setup` in other checkouts). bootup.uso exports neither
 * 0x1CA10 nor 0x1C9E4 (its Sym 1229 is the pad start 0x1C9D4).
 * Per (record k, slot j): unless the record is short (f4 < 3) or busy (f2),
 * clear the slot's 0x340-byte buffer, copy its two s16 streams (stride f4) into
 * the record's ring at offC then at 0; then requeue: q = n / f4 entries, split
 * at the ring end f1C (n10 / n12 are byte counts). The 0x340 callee is a blank
 * import (jal 0). Levers: s assigned before both early tests, e recomputed
 * BEFORE q in the tail, e declared first, one unused 2-word pad (frame 0x48). */
typedef struct { s16 f0; s16 f2; s16 *p4; s16 *p8; s32 offC; s16 n10; s16 n12; } VbElem;
typedef struct {
    u8 pad0[2]; u8 f2; u8 f3; u8 f4; u8 pad5[0xF];
    s32 f14; s32 f18; s32 f1C; s16 *p20; s16 *p24; u8 pad28[0x10];
    VbElem e[2][5]; u8 rest[64];
} VbSub;
typedef struct { u8 pad[0x18]; VbSub sub; } VbRec;
extern int gl_func_00000000();
void AudioSynth_InitNextRingBuf(int n, int j, int k) {
    VbElem *e;
    VbRec *r = &((VbRec *)&gAudioContext)[k];
    VbSub *s;
    int pad[2];
    int i, idx, q, rem;
    s = &r->sub;
    if (s->f4 >= 3 && s->f2 == 0) {
        e = &s->e[s->f3][j];
        CALL(Audio_InvalDCache)(e->p4, 0x340);
        idx = 0;
        for (i = 0; i < e->n10 / 2; i++) {
            s->p20[e->offC + i] = e->p4[idx];
            s->p24[e->offC + i] = e->p8[idx];
            idx += s->f4;
        }
        for (i = 0; i < e->n12 / 2; i++) {
            s->p20[i] = e->p4[idx];
            s->p24[i] = e->p8[idx];
            idx += s->f4;
        }
    }
    e = &s->e[s->f3][j];
    q = n / s->f4;
    rem = s->f14 + q - s->f1C;
    if (rem < 0) {
        e->n10 = q * 2;
        e->n12 = 0;
        e->offC = s->f14;
        s->f14 += q;
    } else {
        e->n10 = (q - rem) * 2;
        e->n12 = rem * 2;
        e->offC = s->f14;
        s->f14 = rem;
    }
    e->f0 = q;
    e->f2 = n;
}

/* AudioSynth_SyncSampleStates: publish the flagged 0x20-byte element of every record
 * (TU-local, baked jal callee; section 0x31304 not exported). Base = bootup.uso
 * Data sym1255 @0x345C0 (lui/addiu t0 held), spelled as a TYPED struct through the
 * per-site alias gAudioContext_345c0_1CC98 (pinned 0 in undefined_syms_auto.txt; the file's
 * plain `extern int gAudioContext_345c0` can't be retyped in this TU). For each of
 * count (+0x2070) records (stride 0xD0, element at +0xB0) in recs (+0x2CFC): if the
 * element's top flag bit is set, struct-copy it into elems (+0x14)[count*arg0 + i]
 * and clear its bit 30, else clear the destination's top bit; then zero byte +6.
 * BYTE-EXACT 51/51. The old NM (78.5) hand-wrote the off += 0xD0 cursor, the 8 word
 * copies and the byte masks; every char-arithmetic / int-cast / compound spelling of
 * &recs[i].e put the loaded base first (`addu a0,t6,a1`), only member access through
 * the typed global (`&G.recs[i].e`) gives the target's SR-cursor-first `addu a0,a1,t6`. */
typedef struct { unsigned flag:1, live:1, rest:30; char p4[2]; unsigned char b6; char p7; int w[6]; } gl_1CC98_Elem;
typedef struct {
    char p0[0x1C];
    int w1C;
    char p20[0x30 - 0x20];
    unsigned char b30;
    unsigned char b31;
    char p32[1];
    unsigned char b33;
    unsigned char b34;
    unsigned char b35;
    short h36;
    char p38[0x40 - 0x38];
    int w40;
    gl_1CC98_Elem *elem;
    int w48;
    char p4C[0x58 - 0x4C];
    float f58;
    char p5C[0x60 - 0x5C];
    unsigned char b60;
    char p61[0x82 - 0x61];
    short h82;
    short h84;
    char p86[0xA0 - 0x86];
    unsigned char bA0;
    char pA1[0xB0 - 0xA1];
    gl_1CC98_Elem e;
} gl_1CC98_Rec;
typedef struct { short active; short key; char p4[8]; } gl_260B4_Ent;
typedef struct { char p0[2]; unsigned char sel0; unsigned char sel1; char p4[0x10]; } gl_260B4_Reg;
typedef struct { char p0; unsigned char b1; unsigned char b2; unsigned char b3; char p4[0x158 - 4]; } gl_1CD64_Slot;
typedef struct {
    char p0[1];
    signed char nslots;
    char p2_[0x10 - 2];
    int w10;
    gl_1CC98_Elem *elems;
    gl_1CD64_Slot slots[23];
    char p1[0x2030 - 0x18 - 23 * 0x158];
    gl_260B4_Reg *regs;
    char p1b[0x2040 - 0x2034];
    short n2040;
    short h2042;
    short h2044;
    short h2046;
    char p1c[0x2070 - 0x2048];
    int count;
    char p2[0x2198 - 0x2074];
    char tbl2198[4];
    char p2c[0x2534 - 0x219C];
    int nents;
    char p2b[0x2540 - 0x2538];
    gl_260B4_Ent ents[(0x2CFC - 0x2540) / 0xC];
    gl_1CC98_Rec *recs;
    char p3[0x5378 - 0x2D00];
    char tbl5378[4];
} gl_1CC98_GS;
extern gl_1CC98_GS gAudioContext_345c0_1CC98;
void AudioSynth_SyncSampleStates(int arg0) {
    int i;
    gl_1CC98_Elem *s;
    gl_1CC98_Elem *d;
    for (i = 0; i < gAudioContext_345c0_1CC98.count; i++) {
        s = &gAudioContext_345c0_1CC98.recs[i].e;
        d = &gAudioContext_345c0_1CC98.elems[gAudioContext_345c0_1CC98.count * arg0 + i];
        if (s->flag) {
            *d = *s;
            s->live = 0;
        } else {
            d->flag = 0;
        }
        s->b6 = 0;
    }
}

/* AudioSynth_Update: per-frame batch builder over bootup.uso sym1255 (shared typed alias
 * gAudioContext_345c0_1CC98; all three lui/addiu pairs are sym1255 addend 0). Exported (section
 * 0x313D0 = sym1259, TextReloc ref @0x3ACA4). Points G.elems (+0x14) at a 4 KB stack
 * buffer; drains n = G.n2040 (+0x2040) calling blank sym1260(n-1) and the TU-local
 * 1CC98(G.n2040 - n) (baked jal gl_ref_00031304); then for each remaining batch portions
 * the budget (clamped by +0x2042/+0x2044/+0x2046), calls the baked jal gl_ref_00031050 for
 * every slot (G.slots +0x18, stride 0x158, count signed byte +1) whose b1 is set, and builds
 * the batch with gl_ref_00032320 (= 1DCB4) advancing the 8-byte display-list cursor; finally
 * a b2 countdown / b3 toggle sweep over the slots. *outLen = cursor - gfx (8-byte units).
 * BYTE-EXACT 129/129. The old NM (61.1) cached `char *g`, a `short` count (sll/sra
 * re-narrowing) and hand cursors. Levers: plain loops over the typed alias (fresh s0 slot
 * IVs, count/nslots re-reads), scalars declared BEFORE the 4 KB buf (decl-order frame map:
 * 7 homes above buf at sp+0x4C), a separate `cur = src` copy after the drain loop (s1 -> s7),
 * the clamp written `if (v >= lo) lo; else if (v <= hi) hi; else h2042` (branch-likely
 * layout), and `G.elems = buf;` before `p = gfx;` (or s8,a0 in the blez delay slot). */
typedef struct { int w0; int w1; } gl_1CD64_Gfx;
extern int gl_func_00000000();
extern void gl_ref_00031304();
extern void gl_ref_00031050();
extern gl_1CD64_Gfx *gl_ref_00032320();
gl_1CD64_Gfx *AudioSynth_Update(gl_1CD64_Gfx *gfx, int *outLen, int *src, int budget) {
    gl_1CD64_Gfx *p;
    int *cur;
    int n;
    int i;
    int total;
    int portion;
    int v;
    gl_1CC98_Elem buf[128];

    gAudioContext_345c0_1CC98.elems = buf;
    p = gfx;
    for (n = gAudioContext_345c0_1CC98.n2040; n > 0; n--) {
        CALL(AudioSeq_ProcessSequences)(n - 1);
        gl_ref_00031304(gAudioContext_345c0_1CC98.n2040 - n);
    }
    cur = src;
    gAudioContext_345c0_1CC98.w10 = 0;
    for (n = gAudioContext_345c0_1CC98.n2040; n > 0; n--) {
        total = gAudioContext_345c0_1CC98.n2040;
        if (n == 1) {
            portion = budget;
        } else {
            v = budget / n;
            if (v >= gAudioContext_345c0_1CC98.h2044) {
                portion = gAudioContext_345c0_1CC98.h2044;
            } else if (v <= gAudioContext_345c0_1CC98.h2046) {
                portion = gAudioContext_345c0_1CC98.h2046;
            } else {
                portion = gAudioContext_345c0_1CC98.h2042;
            }
        }
        for (i = 0; i < gAudioContext_345c0_1CC98.nslots; i++) {
            if (gAudioContext_345c0_1CC98.slots[i].b1) {
                gl_ref_00031050(portion, total - n, i);
                total = gAudioContext_345c0_1CC98.n2040;
            }
        }
        p = gl_ref_00032320(cur, portion, p, total - n);
        budget -= portion;
        cur += portion;
    }
    for (i = 0; i < gAudioContext_345c0_1CC98.nslots; i++) {
        if (gAudioContext_345c0_1CC98.slots[i].b2) {
            gAudioContext_345c0_1CC98.slots[i].b2--;
        }
        gAudioContext_345c0_1CC98.slots[i].b3 ^= 1;
    }
    *outLen = p - gfx;
    return p;
}

/* Clears bit 7 of the byte field of consecutive elements in the 2D global
 * table at &D_00000000 (D+0x14 = base ptr, D+0x2070 = row stride, D+0x2040 =
 * s16 element count), column a1, starting at row a0+1, until an element whose
 * bit 30 is set. BYTE-EXACT 29/29 2026-09-11 (agent-c): the old "14 $t-register
 * fields differ, loop $t-renumber, permuter-resistant" residual was two
 * spellings -- (1) the row address must be PRODUCT FIRST, `stride * v0 * 32 +
 * base + v1` (base-first, `(base | 0)`, `<< 5`, pointer-typed base and (int)
 * casts all number the base AFTER the product: `addu t1,t9,t0`); (2) the
 * `lw; sll t4,t2,1; bltz t4` bit-30 test with the skipped $t3 is a 1-bit
 * BITFIELD read (ugen numbers the extraction's srl temp, uopt folds it into
 * bltz); `(x << 1) < 0`, `x & 0x40000000`, `(x >> 30) & 1` keep consecutive
 * temps. Plain rotated `while (v0 < count)` (the bottom-test copy is uopt's,
 * renumbered `lh t8`); the do/while + guard form numbers both tests t6.
 * docs/IDO_CODEGEN.md#same-stride-cursor-sweep-iv-init-order-33b6c (tail).
 * Reloc-blind (&D_00000000). */
typedef struct { unsigned b0:1, b1:1, rest:30; } ElemFlags1CF68;
void AudioSynth_DisableSampleStates(int a0, int a1) {
    int v0 = a0 + 1;
    int v1 = a1 << 5;

    while (v0 < *(short *)((char *)&D_00000000 + 0x2040)) {
        char *elem = (char *)((*(unsigned int *)((char *)&D_00000000 + 0x2070) * v0) * 32
            + *(int *)((char *)&D_00000000 + 0x14) + v1);
        if (((ElemFlags1CF68 *)elem)->b1) {
            break;
        }
#ifdef PORT
        *(unsigned char *)elem &= ~AUDIO_FLAGBIT(0); /* NoteSampleState.enabled */
#else
        *(unsigned char *)elem = *(unsigned char *)elem & 0xFF7F;
#endif
        v0++;
    }
}


// AudioSynth_LoadRingBuffer1AtTemp — STRUCTURAL PASS (0xD0 / 52 words, no episode).
// Raw-.word USO form (game_libs RSP/graphics-library segment).
// Hand-decoded.
//
// game_libs glyph / sprite draw helper (returns advance width).
//
//   int AudioSynth_LoadRingBuffer1AtTemp(int code, Spec spec) {           // spec by value
//     int hi = spec.0x2;
//     E *e = &D_0 + idx(code) ;  e += 0x50;                // glyph entry
//     int w = e->0x10;  int h = e->0x0E;                   // metrics
//     v0 = jal 0x31FB0(0x3E0, …, w, h, hi);                // blit pass 1
//     if (e->0x12 != 0) {                                  // outline/shadow
//       v0 = jal 0x31FB0(0x3E0, e->0x10, 0, …, spec.0x2);  // blit pass 2
//       v0 &= 0xFFFF;
//     }
//     return v0;                                            // advance
//   }
//
// Struct-typing reference:
//   code = glyph/char code; &D_0 = global glyph-table base, entry
//     reached by index then +0x50; e->0x10 = width / advance,
//     e->0x0E = height, e->0x12 = secondary-pass flag (shadow /
//     outline), e->0x1B a u8 attribute. spec = a small by-value
//     struct (halfword fields at +0x2 / +0x32). 0x31FB0 = a fixed
//     intra-USO blit routine (real target, NOT a runtime placeholder);
//     0x3E0 = a blit mode/format constant. Text/sprite rendering.
// Caps (DEFERRED): single jr $ra. Real-C structural body below per
//   the analysis; byte-match deferred — the fixed-target call
//   (jal 0x31FB0) needs its real intra-USO symbol, and the
//   idx*0x158 / attr*0x64 / sub*0x14 index-multiply chains plus the
//   beql (e->0x12==0) skip are IDO-schedule-sensitive. Name
//   pre-checked: no extern reuse (occ all in this comment), so a
//   typed def is collision-safe. gl_func_00000000 = canonical
//   never-defined USO placeholder for the 0x31FB0 blit routine.
//   Next pass: resolve the 0x31FB0 symbol, then grind the
//   multiply-sequence + beql codegen.
/* EXACT 2026-10-17 agent-c run 106 (87.3 -> 100): the spec is an 8-byte
 * struct passed BY VALUE (lh 46/50(sp) read its halves from the a1/a2
 * homes), the glyph entry is addressed through a typed record view
 * (&rec->grp[rec->attr].ent[sub]; flat byte arithmetic commutes one addu),
 * and the blit is the baked in-unit jal 0x31FB0 (gl_ref_00031FB0 pin). */
extern int gl_ref_00031FB0(); /* baked in-unit jal 0x31FB0 (blit) */
typedef struct { short h0, h1, h2, h3; } Spec8_1CFDC;
#ifdef PORT /* w = the low half of ReverbRingBufferItem.startPos (s32 at +0xC): +0xE big-endian, +0xC on the host */
typedef struct { char p[0xC]; unsigned short w; short wHi; short h; short n; } Ent_1CFDC;
#else
typedef struct { char p[0xE]; unsigned short w; short h; short n; } Ent_1CFDC;
#endif
typedef struct { Ent_1CFDC ent[5]; } Grp_1CFDC;
typedef struct { char p[0x1B]; unsigned char attr; char p2[0x50 - 0x1C]; Grp_1CFDC grp[2]; char p3[0x40]; } Rec_1CFDC;
#ifdef PORT
/* The callers pass ints in a1..a3 (K&R calls) and these three helpers read them as one struct of
 * s16 by value: on the big-endian MIPS the struct's halves at +2 / +6 / +10 are the LOW halves of
 * a1 / a2 / a3. On the host the struct is laid out differently (i386: the low half comes first;
 * x86-64: a 12-byte struct is not three int registers), so the fields read 0: every reverb ring
 * load used reverb 0's ring at item 0 (plan 15.11, the "harsh" music). Under PORT the helpers take
 * the ints and rebuild the struct the MIPS callee saw. */
#define PORT_SPEC2(sp, a, b) ((sp).h0 = (short)((a) >> 16), (sp).h1 = (short)(a), (sp).h2 = (short)((b) >> 16), (sp).h3 = (short)(b))
#define PORT_SPEC_PARAMS8 int port_a1, int port_a2
#define PORT_SPEC_INIT8 Spec8_1CFDC spec; PORT_SPEC2(spec, port_a1, port_a2);
#else
#define PORT_SPEC_PARAMS8 Spec8_1CFDC spec
#define PORT_SPEC_INIT8
#endif
int AudioSynth_LoadRingBuffer1AtTemp(int code, PORT_SPEC_PARAMS8) {
    PORT_SPEC_INIT8
    Ent_1CFDC *e;
    Rec_1CFDC *rec;
    int r;
    rec = &((Rec_1CFDC *)&gAudioContext)[spec.h1];
    e = &rec->grp[rec->attr].ent[spec.h3];
    r = gl_ref_00031FB0(code, 0x3E0, e->w, e->h, spec.h1);
    if (e->n != 0) {
        r = gl_ref_00031FB0(r, (e->h + 0x3E0) & 0xFFFF, 0, e->n, spec.h1);
    }
    return r;
}

// AudioSynth_SaveRingBuffer1AtTemp — STRUCTURAL PASS (0x154 / 85 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 2-jr USO bundle
// (named fn + 1 tiny trailing setter `sw t9,4(t8)`) — deferred USO
// re-split. Near-identical SIBLING of AudioSynth_LoadRingBuffer1AtTemp (same glyph/
// sprite draw helper; differs only in the fixed blit target).
//
//   int AudioSynth_SaveRingBuffer1AtTemp(int code, Spec spec) {           // spec by value
//     E *e = (&D_0 + idx(code)) + 0x50;                    // glyph entry
//     int w = e->0x10;  int h = e->0x0E;
//     v0 = jal 0x31F4C(0x3E0, …, w, h, spec.0x2);          // blit pass 1
//     if (e->0x12 != 0) {                                  // shadow pass
//       v0 = jal 0x31F4C(0x3E0, e->0x10, 0, …, spec.0x2);
//       v0 &= 0xFFFF;
//     }
//     return v0;                                            // advance
//   }
//
// Struct-typing reference: identical to AudioSynth_LoadRingBuffer1AtTemp (see its
//   comment) — &D_0 glyph table, entry+0x50, e->0x10 width/advance,
//   e->0x0E height, e->0x12 secondary-pass flag, spec by-value
//   halfword struct, 0x3E0 blit mode. The ONLY difference: this
//   variant calls the fixed blit routine at 0x0C00C813 (≈0x31F4C)
//   instead of AudioSynth_LoadRingBuffer1AtTemp's 0x0C00C7EC (≈0x31FB0) — likely a
//   different render target / layer.
// Caps (DEFERRED): single jr $ra (older "unsplit bundle" note is
//   STALE; .s is 0xD0/52 words, one function). Exact structural TWIN
//   of AudioSynth_LoadRingBuffer1AtTemp — identical glyph-draw logic, only the blit
//   jal target differs (0xC813 -> 0x3204C here vs 0xC7EC -> 0x31FB0).
//   Real-C structural body below; byte-match deferred (resolve the
//   0x3204C blit symbol + the idx*0x158 / attr*0x64 / sub*0x14
//   index-multiply chains + beql codegen). Name pre-checked: no
//   extern reuse (collision-safe). gl_func_00000000 = canonical
//   never-defined USO placeholder for the 0x3204C blit routine.
/* EXACT 2026-10-17 agent-c run 106 (87.3 -> 100): AudioSynth_LoadRingBuffer1AtTemp twin
 * (same typed view and by-value spec); blit = baked jal 0x3204C. */
extern int gl_ref_0003204C(); /* baked in-unit jal 0x3204C (blit) */
int AudioSynth_SaveRingBuffer1AtTemp(int code, PORT_SPEC_PARAMS8) {
    PORT_SPEC_INIT8
    Ent_1CFDC *e;
    Rec_1CFDC *rec;
    int r;
    rec = &((Rec_1CFDC *)&gAudioContext)[spec.h1];
    e = &rec->grp[rec->attr].ent[spec.h3];
    r = gl_ref_0003204C(code, 0x3E0, e->w, e->h, spec.h1);
    if (e->n != 0) {
        r = gl_ref_0003204C(r, (e->h + 0x3E0) & 0xFFFF, 0, e->n, spec.h1);
    }
    return r;
}

/* AudioSynth_LeakReverb EXACT 2026-10-23 (agent-c run 140, 96.21 -> 100): OoT's
 * AudioSynth_LeakReverb in the older (SM64-era) index form: `(cmd, s32 reverbIndex)`
 * with every field read written as gSynthesisReverbs[reverbIndex].leakRtl / .leakLtr
 * (a named `reverb` pointer local colours the base v1 instead of a3). One DMEM move +
 * two aMix packets (DMEM_WET_TEMP 0x3E0 is the scratch). Retires the NCC NM donor. */
typedef struct { u32 w0; u32 w1; } gl_1D17C_Awords;
typedef union { gl_1D17C_Awords words; long long force_structure_alignment; } gl_1D17C_Acmd;
#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((0x01 << (w)) - 1)) << (s)))
#define A_DMEMMOVE 10
#define DMEM_1CH_SIZE 0x1A0
#define aDMEMMove(pkt, i, o, c) { gl_1D17C_Acmd *_a = (gl_1D17C_Acmd *)pkt; _a->words.w0 = _SHIFTL(A_DMEMMOVE, 24, 8) | _SHIFTL(i, 0, 24); _a->words.w1 = _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16); }
#define A_MIXER 12
#define DMEM_WET_TEMP 0x3E0
#define DMEM_WET_LEFT_CH 0xC80
#define DMEM_WET_RIGHT_CH 0xE20
#define aMix(pkt, f, g, i, o) { gl_1D17C_Acmd *_a = (gl_1D17C_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_MIXER, 24, 8) | _SHIFTL(f, 16, 8) | _SHIFTL(g, 0, 16)); _a->words.w1 = _SHIFTL(i, 16, 16) | _SHIFTL(o, 0, 16); }
#define gl_1D17C_gSynthesisReverbs (((AudioContext *)&D_00000000)->synthesisReverbs)

gl_1D17C_Acmd *AudioSynth_LeakReverb(gl_1D17C_Acmd *cmd, s32 reverbIndex) {
    aDMEMMove(cmd++, DMEM_WET_LEFT_CH, DMEM_WET_TEMP, DMEM_1CH_SIZE);
    aMix(cmd++, DMEM_1CH_SIZE >> 4, gl_1D17C_gSynthesisReverbs[reverbIndex].leakRtl, DMEM_WET_RIGHT_CH, DMEM_WET_LEFT_CH);
    aMix(cmd++, DMEM_1CH_SIZE >> 4, gl_1D17C_gSynthesisReverbs[reverbIndex].leakLtr, DMEM_WET_TEMP, DMEM_WET_RIGHT_CH);
    return cmd;
}
#undef _SHIFTL
#undef A_DMEMMOVE
#undef DMEM_1CH_SIZE
#undef aDMEMMove
#undef A_MIXER
#undef DMEM_WET_TEMP
#undef DMEM_WET_LEFT_CH
#undef DMEM_WET_RIGHT_CH
#undef aMix
#undef gl_1D17C_gSynthesisReverbs

// AudioSynth_LoadAuxBufferC — STRUCTURAL PASS (0x2C0 / 176 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 2-jr USO bundle
// (named fn + 1 trailing helper) — deferred USO re-split. Same glyph-
// table FAMILY as AudioSynth_LoadRingBuffer1AtTemp / AudioSynth_SaveRingBuffer1AtTemp, but the larger
// STRING-draw variant: it loops over a packed glyph spec, accumulating
// an advance, rather than drawing a single glyph.
//
//   int AudioSynth_LoadAuxBufferC(args…, Spec spec) {            // spec by value
//     E *base = &D_0 + idx(...);                         // glyph table
//     E *e = base + 0x50;
//     int packed = e->0x5C;                              // word at +0x5C
//     short flags = e->0x60;                             // halfword +0x60
//     int lo = packed & 7;                               // 3-bit field
//     int hi = (packed >> 4) & 0xFFF;                     // 12-bit field
//     ... pack glyph metrics into sp+0x38/0x3A/0x3C ...
//     v0 = jal 0x31FB0(0x3E0, …, 0x1A0, w, h, spec.0x2); // blit row
//     if (cond) { ... second pass ... }
//     // tail: lui/addiu builds a &D_xxxx table pointer for caller
//     return v0;                                          // advance px
//   }
//
// Struct-typing reference: shares AudioSynth_LoadRingBuffer1AtTemp's glyph layout —
//   &D_0 table, entry+0x50, fixed blit 0x0C00C7EC (≈0x31FB0), 0x3E0
//   blit mode, spec by-value halfword struct. NEW here vs the single-
//   glyph helpers: packed metric word at e->0x5C decoded via
//   mask-0x7 / shift-4 mask-0xFFF (sub-fields), halfword e->0x60, and
//   stack-built metric block at sp+0x38..0x3C passed by ref to the
//   blit. This is the multi-glyph / string-row entry of the family.
// Caps (DEFERRED): single jr $ra (older "2-jr bundle" note is STALE;
//   .s is 0x1E0/120 words, one function). Multi-glyph/string-row
//   variant of the AudioSynth_LoadRingBuffer1AtTemp family. Real-C structural body
//   below per the analysis; byte-match deferred — fixed blit target
//   0x31FB0 needs its symbol, the e->0x5C packed-bitfield decode
//   (&7 / >>4 &0xFFF) and the trailing F3D command-pair emission
//   (0x08000000/0x0C800000/0x05000000/0x0E200000/0x80000000 opcode
//   highs) are IDO-schedule-sensitive. Name pre-checked: no extern
//   reuse (collision-safe). gl_func_00000000 = canonical
//   never-defined USO placeholder for the 0x31FB0 blit routine.
//   Next pass: resolve 0x31FB0, pin the exact attr/idx entry math,
//   then grind the bitfield + DL-emit schedule.
/* EXACT (agent-c run 122): rec as an unnamed expression (its spill becomes a temp at sp+36), & ~0xF (the target's dead li at,-16), SHL-style 0x05 packet words, and the two addu operand orders come from typed one-level member reads (kit #99 cfe operand rank) on rec->0x1B and e->0x10. */
extern int gl_func_00000000();
extern int D_00000000;
extern int gl_func_00031FB0();
/* 2026-06-04 RECONSTRUCT via Ghidra 20.8% -> 52.5%: was a wrong-signature stub
 * (2-arg, wrong packing). Real fn is (a0 dl-ptr, a1 spec, a2 idx, a3 sub):
 * locate record &D[a2*0x158]+attr*100+a3*0x14, call gl_func_00031FB0 to reserve
 * DL space (twice if rec->0x62), then emit 8 packed GBI words (2 quads at
 * sV2+0x3E0 / +0x580) and return p+8. Residual is $t-reg renumber +
 * save-spill scheduling (same 139 insns, same frame).
 * 2026-06-27 logic fixes: p[0]/p[4] mask (s2+offs)&0xFFFF; u4=(a1<<1)&0xFFFF
 * (shift-then-mask, not &0x7FFF first); matches asm GBI word packing. */
/* 2026-10-20 (agent-c run 114): packets rewritten in the gbi-macro shape of
 * the exact sibling AudioSynth_FilterReverb (`{ G *_g = gfx++; w0; w1; }`),
 * with the half-width terms as s16 locals. */
typedef struct { unsigned int w0, w1; } G1D200;
/* run 518: `rec` (= &gAudioCtx + idx * 0x158) + 0x18 is gAudioCtx.synthesisReverbs[idx].
 * The reverb functions keep that base spelling (the indexed &synthesisReverbs[idx]
 * form changes the bytes, see docs/1080_AUDIO.md) and name the fields through this
 * cast; IDO folds the 0x18 into the field offset. Exception: LoadAuxBufferC's
 * 0x05 packet keeps the raw rec + 0x18 (resampleFlags) and rec + 0x26 (unk_0E)
 * reads -- as member reads they re-rank the `|` operands and the bytes change. */
#define REVERB_AT(rec) ((SynthesisReverb *)((char *)(rec) + 0x18))
unsigned int *AudioSynth_LoadAuxBufferC(G1D200 *gfx, unsigned int a1, short a2, short a3) {
    ReverbRingBufferItem *e; /* &reverb->items[reverb->curFrame][a3] */
    short w2;
    short wr;
#define rec ((char *)&gAudioContext + a2 * 0x158)
    e = (ReverbRingBufferItem *)(rec + REVERB_AT(rec)->curFrame * 100 + a3 * 0x14 + 0x50);
    w2 = ((unsigned int)e->startPos & 7) * 2;
    wr = (w2 + e->lengthA + 0xF) & ~0xF;
    gfx = (G1D200 *)gl_ref_00031FB0(gfx, 0x3E0, ((unsigned int)e->startPos - w2 / 2) & 0xFFFF, 0x1A0, a2);
    if (e->lengthB != 0) {
        gfx = (G1D200 *)gl_ref_00031FB0(gfx, (wr + 0x3E0) & 0xFFFF, 0, 0x1A0 - wr, a2);
    }
    { G1D200 *_g = gfx++; _g->w0 = ((w2 + 0x3E0) & 0xFFFF) | 0x08000000; _g->w1 = ((a1 << 1) & 0xFFFF) | 0x0C800000; }
    { G1D200 *_g = gfx++; _g->w0 = 0x05000000 | ((*(unsigned char *)&REVERB_AT(rec)->resampleFlags & 0xFF) << 16) | (*(unsigned short *)&REVERB_AT(rec)->unk_0E & 0xFFFF); _g->w1 = (int)REVERB_AT(rec)->unk_28 + 0x80000000; }
    { G1D200 *_g = gfx++; _g->w0 = ((w2 + 0x580) & 0xFFFF) | 0x08000000; _g->w1 = ((a1 << 1) & 0xFFFF) | 0x0E200000; }
    { G1D200 *_g = gfx++; _g->w0 = 0x05000000 | ((*(unsigned char *)&REVERB_AT(rec)->resampleFlags & 0xFF) << 16) | (*(unsigned short *)&REVERB_AT(rec)->unk_0E & 0xFFFF); _g->w1 = (int)REVERB_AT(rec)->unk_2C + 0x80000000; }
    return (unsigned int *)gfx;
#undef rec
}

/* AudioSynth_FilterReverb: display-list emitter for registry record a2 (bootup.uso
 * Data sym1255 @0x345C0 = gAudioContext_345c0, stride 0x158). For each nonzero
 * pointer at rec+0x118 / rec+0x11C emit two 0x07 packets: {0x0702 | (a1 & 0xFFFF),
 * ptr} then {0x07 | rec[0x18] << 16 | 0x0C80 / 0x0E20, rec+0x120 / rec+0x124};
 * return the advanced cursor. BYTE-EXACT 52/52 with the gbi-macro packet shape:
 * `{ G *_g = gfx++; _g->w0 = ...; _g->w1 = ...; }` (the `or v1/a2,a0` copy + the
 * early `addiu a0,8` are the post-increment) and _SHIFTL-style masked fields (the
 * zero-emission `& 0xFF` on the lbu byte is the phantom that skips t2). The old NM
 * wrap (75.3) used `a0[0..1]` + `a0 += 2`, which folds both packets onto one +16
 * cursor bump. */
extern int gAudioContext_345c0;
typedef struct { unsigned int w0, w1; } gl_1D3E0_Gfx;
#define SHL_1D3E0(v, s, w) ((((unsigned int)(v)) & ((1 << (w)) - 1)) << (s))
gl_1D3E0_Gfx *AudioSynth_FilterReverb(gl_1D3E0_Gfx *gfx, int a1, int a2) {
    char *rec = (char *)&gAudioContext_345c0 + a2 * 0x158; /* REVERB_AT(rec) = synthesisReverbs[a2] */
    if (REVERB_AT(rec)->filterLeft != 0) {
        { gl_1D3E0_Gfx *_g = gfx++; _g->w0 = SHL_1D3E0(0x07, 24, 8) | SHL_1D3E0(2, 16, 8) | SHL_1D3E0(a1, 0, 16); _g->w1 = (int)REVERB_AT(rec)->filterLeft; }
        { gl_1D3E0_Gfx *_g = gfx++; _g->w0 = SHL_1D3E0(0x07, 24, 8) | SHL_1D3E0(REVERB_AT(rec)->resampleFlags, 16, 8) | SHL_1D3E0(0xC80, 0, 16); _g->w1 = (int)REVERB_AT(rec)->filterLeftState; }
    }
    if (REVERB_AT(rec)->filterRight != 0) {
        { gl_1D3E0_Gfx *_g = gfx++; _g->w0 = SHL_1D3E0(0x07, 24, 8) | SHL_1D3E0(2, 16, 8) | SHL_1D3E0(a1, 0, 16); _g->w1 = (int)REVERB_AT(rec)->filterRight; }
        { gl_1D3E0_Gfx *_g = gfx++; _g->w0 = SHL_1D3E0(0x07, 24, 8) | SHL_1D3E0(REVERB_AT(rec)->resampleFlags, 16, 8) | SHL_1D3E0(0xE20, 0, 16); _g->w1 = (int)REVERB_AT(rec)->filterRightState; }
    }
    return gfx;
}
#undef SHL_1D3E0

// AudioSynth_MaybeMixRingBuffer1 -- MERGED 2026-09-09 (agent-c): the 4-word orphan
// `li t0,0x158; multu a1,t0; lui v0; addiu v0` was the hoisted record-index head of
// gl_func_0001D4C0 (splat mis-split; 0x1D4C0 is a mid-function word, neither address
// is in bootup.uso's Sym export table -- the fn is TU-local, reached by the BAKED
// `jal 0x0C00C6C7` from AudioSynth_DoOneAudioUpdate @0x1DFF0). One symbol, 0xA4 / 41 words;
// the 1D4C0 wrap (10.5) + .s retired.
//
// Glyph DL emit: rec = &registry[a1] (sym1255 @ Data 0x345C0, addend 0, stride 0x158);
// if registry[rec->k].flag == 1: p = reserve(dl, (short)rec->k, (short)a2) [baked
// jal 0x31648 = AudioSynth_LoadRingBuffer1AtTemp]; p[0] = rec->w20 | 0x0C340000; p[1] = 0x0C8003E0;
// dl = submit(p + 2, rec->k, (short)a2) [baked jal 0x31718 = AudioSynth_SaveRingBuffer1AtTemp];
// return dl. The baked jals are the absolute `gl_ref_<section>` symbols (0x0C00C592 /
// 0x0C00C5C6), same class as AudioLoad_PreloadSamplesForFont's gl_ref_0003A268.
//
// NM 4 words short of exact -- the 41-word BODY is byte-identical to the target
// (colouring, spill slots 0x18/0x20, temp ring, store order all exact); the residual
// is the FRAME: 0x30 vs 0x28 (prologue/epilogue addiu + the a2 home 0x38 vs 0x30).
// Levers that were required (docs/IDO_CODEGEN.md#hoisted-record-index-head-int-param-short-cast-spill-1d4b0):
//   (1) `int a2` + `(short)a2` at BOTH call sites -> IDO narrows a homed int param
//       through memory (`sw a2,home; lh a2,home+2`) and the CSE'd conversion is a
//       temp SPILLED across the first call (`sw a2,0x18` in the jal delay, `lw` after);
//       a `short a2` param re-narrows from the home instead (`lh a2,0x32(sp)`) and
//       never spills;
//   (2) `(rec->w20 & 0xFFFF)` on the already-u16 field = zero-emission phantom alloc
//       that re-phases the post-call ugen ring to t2/t3/t4 (t1 otherwise);
//   (3) `Rec *e = &TAB[a1]` named at function scope and `int k = e->k` named in the
//       if-block (bitpos AFTER base and e) -> base=v0, e=v1, k=a3 with the sll/sra
//       conversion; every temp/int-typed spelling of k colours it v0 first.
// The frame residual: the target has ONE named-local home (0x24) above the a2 temp
// (0x18), a phantom slot (0x1C) and e's spill (0x20); this shape needs three named
// locals (e, p, k) = two extra 4-byte homes (0x28/0x2C). Every 1- or 2-name spelling
// tried (k as a CSE temp with `+0`/`(int)`/`|0`, `a1 = e->k` param web in head or
// body, k+p sharing one `int`, `register`, nested-scope overlay, while(0) boosts,
// a0-as-cursor) either flips k back to v0 or spawns phantom templocs (frame 0x30 with
// the spills at 0x1C/0x24). Genuine remaining gap = one named-local home.
/* EXACT (agent-c run 122): the record pointer is an expression, not a named local, so its cross-call spill is a temp (sp+32) and the frame is 0x28; int k in the if-block keeps the (short) narrowing; dl carries the reserve() result. */
typedef struct {
    char pad0[0x1C];
    unsigned char flag;   /* +0x1C: emit gate, must be 1 */
    signed char k;        /* +0x1D: target record index */
    char pad1[2];
    unsigned short w20;   /* +0x20: DL word0 low half */
    char pad2[0x158 - 0x22];
} GlyphRec1D4B0;
#define GLYPHTAB_1D4B0 ((GlyphRec1D4B0 *)&D_00000000)
extern int *gl_ref_00031648(); /* baked USO jal 0x0C00C592 -> 0x31648 (= AudioSynth_LoadRingBuffer1AtTemp, TU-local) */
extern int gl_ref_00031718();  /* baked USO jal 0x0C00C5C6 -> 0x31718 (= AudioSynth_SaveRingBuffer1AtTemp, TU-local) */
int AudioSynth_MaybeMixRingBuffer1(int dl, int a1, int a2) {
#define e (&GLYPHTAB_1D4B0[a1]) /* unnamed: its cross-call spill is a temp, not a declared-local word */
    if (GLYPHTAB_1D4B0[e->k].flag == 1) {
        int k = e->k;
        dl = (int)gl_ref_00031648(dl, (short)k, (short)a2);
        ((int *)dl)[0] = (e->w20 & 0xFFFF) | 0x0C340000;
        ((int *)dl)[1] = 0x0C8003E0;
        dl = gl_ref_00031718((int *)dl + 2, e->k, (short)a2);
    }
    return dl;
#undef e
}

void AudioSynth_Stub_800DBB94(void) {}

void AudioSynth_ClearBuffer(int *a0, int a1, int a2) { a0[0] = (a1 & 0x00FFFFFF) | 0x02000000; a0[1] = a2; }

void AudioSynth_Stub_800DBBBC(void) {}

void AudioSynth_Stub_800DBBC4(void) {}

void AudioSynth_Stub_800DBBCC(void) {}

/* gbi 2-word command builder (5 args). NATURAL CEILING: word-1 register-
 * exact; word-2's temps are uniformly +1 vs target (allocno-numbering,
 * build uses $t1-$t4 where target uses $t2-$t5). Was previously closed
 * via 5-insn INSN_PATCH register-renumber — INSN_PATCH REMOVED 2026-05-23
 * as match-faking (per feedback_no_instruction_forcing_matches_policy). */
// GBI 2-word command packer (cmd 0x0C000000), sibling of 0001D770/D7A4.
// (a3<<15)<<1 renumbers the second-word temps to match (t2/t3/t4/t5).
void AudioSynth_Mix(int *a0, int a1, int a2, int a3, int a4) {
    a0[0] = (((a1 & 0xFF) << 16) | 0x0C000000) | (a2 & 0xFFFF);
    a0[1] = ((a3 << 15) << 1) | (a4 & 0xFFFF);
}

void AudioSynth_Stub_800DBC08(void) {}

void AudioSynth_Stub_800DBC10(void) {}

void AudioSynth_Stub_800DBC18(void) {}

/* gbi 2-word command builder (5 args), cmd 0x08. Same word-2 INSN_PATCH
 * register-renumber as 0001D594. */
// GBI 2-word command packer (cmd 0x08000000), sibling of 0001D770/D7A4.
// (a3<<15)<<1 renumbers the second-word temps to match (t2/t3/t4/t5).
void AudioSynth_SetBuffer(int *a0, int a1, int a2, int a3, int a4) {
    a0[0] = (((a1 & 0xFF) << 16) | 0x08000000) | (a2 & 0xFFFF);
    a0[1] = ((a3 << 15) << 1) | (a4 & 0xFFFF);
}

void AudioSynth_Stub_800DBC54(void) {}

void AudioSynth_Stub_800DBC5C(void) {}

void AudioSynth_DMemMove(int *a0, int a1, int a2, int a3)
{
 if (0) { }
  a0[0] = (a1 & 0xFFFFFF) | 0x0A000000;
  a0[1] = (a2 << 15) << 1;
  a0[1] = a0[1] | (a3 & 0xFFFF);
}


void AudioSynth_Stub_800DBC90(void) {}

void AudioSynth_Stub_800DBC98(void) {}

void AudioSynth_Stub_800DBCA0(void) {}

void AudioSynth_Stub_800DBCA8(void) {}

void AudioSynth_InterL(int *a0, int a1, int a2, int a3) {
    a0[0] = (a3 & 0xFFFF) | 0x11000000;
    a0[1] = ((a1 << 15) << 1) | (a2 & 0xFFFF);
}


/* gbi 2-word command builder (5 args), cmd 0x12. Same word-2 INSN_PATCH
 * register-renumber as 0001D594. */
// GBI 2-word command packer (cmd 0x12000000), sibling of 0001D770/D7A4.
// (a3<<15)<<1 renumbers the second-word temps to match (t2/t3/t4/t5).
void AudioSynth_EnvSetup1(int *a0, int a1, int a2, int a3, int a4) {
    a0[0] = (((a1 & 0xFF) << 16) | 0x12000000) | (a2 & 0xFFFF);
    a0[1] = ((a3 << 15) << 1) | (a4 & 0xFFFF);
}

void AudioSynth_Stub_800DBD08(void) {}

void AudioSynth_LoadBuffer(int *a0, int a1, int a2, int a3) { a0[0] = ((((a2 >> 4) & 0xFF) << 16) | 0x14000000) | (a1 & 0xFFFF); a0[1] = a3; }

void AudioSynth_SaveBuffer(int *a0, int a1, int a2, int a3) { a0[0] = ((((a2 >> 4) & 0xFF) << 16) | 0x15000000) | (a1 & 0xFFFF); a0[1] = a3; }

void AudioSynth_EnvSetup2(int *a0, int a1, int a2) {
    a0[0] = 0x16000000;
    a0[1] = ((a1 << 15) << 1) | (a2 & 0xFFFF);
}


void AudioSynth_Stub_800DBD7C(void) {}

void AudioSynth_Stub_800DBD84(void) {}

void AudioSynth_Stub_800DBD8C(void) {}

void AudioSynth_S8Dec(int *a0, int a1, int a2) {
    a0[0] = ((a1 & 0xFF) << 16) | 0x17000000;
    a0[1] = a2;
}

// Pack a GBI-style 2-word command: word0 = (a1&0xFF)<<16 | 0x0E000000 |
// (arg4&0xFFFF); word1 = a2<<16 | (a3&0xFFFF). The (a2<<15)<<1 form makes IDO
// renumber the second-word temps to match (t3/t4/t5). Permuter match, byte-exact.
void AudioSynth_HiLoGain(int *a0, int a1, int a2, int a3, int arg4)
{
  a0[0] = (((a1 & 0xFF) << 16) | 0x0E000000) | (arg4 & 0xFFFF);
  a0[1] = ((a2 << 15) << 1) | (a3 & 0xFFFF);
}

// GBI 2-word command packer (cmd 0x19000000), sibling of 0001D770:
// word0 = (arg4&0xFF)<<16 | 0x19000000 | (a3&0xFFFF); word1 = a1<<16 |
// (a2&0xFFFF). Matches byte-exact via `long long new_var = 16` trick that
// forces IDO to renumber the second-word temps to t3/t4/t5 (no INSN_PATCH
// needed; the old "INSN_PATCH 4/13" plan was superseded by the C lever).
void AudioSynth_UnkCmd19(int *a0, int a1, int a2, int a3, int arg4)
{
  long long new_var;
  new_var = 16;
  a0[0] = (((arg4 & 0xFF) << new_var) | 0x19000000) | (a3 & 0xFFFF);
  ;
  a0[1] = ((a1 & 0xFFFF) << 16) | (a2 & 0xFFFF);
}


void AudioSynth_Stub_800DBE18(void) {}

void AudioSynth_Stub_800DBE20(void) {}

void AudioSynth_Stub_800DBE28(void) {}

void AudioSynth_Stub_800DBE30(void) {}

void AudioSynth_UnkCmd3(int *a0, int a1, int a2, int a3) {
    a0[0] = (a3 & 0xFFFF) | 0x03000000;
    a0[1] = ((a1 << 15) << 1) | (a2 & 0xFFFF);
}


void AudioSynth_Stub_800DBE5C(void) {}

void AudioSynth_Stub_800DBE64(void) {}

void AudioSynth_Stub_800DBE6C(void) {}

void AudioSynth_LoadFilterBuffer(int *a0, int a1, int a2, int a3) {
    a0[0] = (((a1 & 0xFF) << 16) | 0x07000000) | (a2 & 0xFFFF);
    a0[1] = a3;
}

void AudioSynth_LoadFilterSize(int *a0, int a1, int a2) {
    a0[0] = (a1 & 0xFFFF) | 0x07020000;
    a0[1] = a2;
}

// AudioSynth_LoadRingBuffer1 — STRUCTURAL PASS (0x20C / 131 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 3-jr USO bundle
// (named fn + trailing helpers) — deferred USO re-split. Near-
// identical SIBLING of AudioSynth_SaveRingBuffer1AtTemp / AudioSynth_LoadRingBuffer1AtTemp (glyph/
// sprite draw helper); differs only in the blit-mode constant.
//
//   int AudioSynth_LoadRingBuffer1(int code, Spec spec) {           // spec by val
//     E *e = (&D_0 + idx(code)) + 0x50;                    // glyph entry
//     int w = e->0x10;  int h = e->0x0E;
//     v0 = jal 0x31FB0(0x0C80, …, w, h, spec.0x2);          // blit pass1
//     if (e->0x12 != 0) {                                   // shadow
//       v0 = jal 0x31FB0(0x0C80, e->0x10, 0, …, spec.0x2);
//       v0 &= 0xFFFF;
//     }
//     return v0;                                             // advance
//   }
//
// Struct-typing reference: identical to AudioSynth_LoadRingBuffer1AtTemp / 0001D0AC
//   (&D_0 glyph table, entry+0x50, e->0x10 width/advance, e->0x0E
//   height, e->0x12 secondary-pass flag, spec by-value halfword
//   struct, fixed blit 0x0C00C7EC ≈0x31FB0). The ONLY difference vs
//   those siblings: the blit-mode constant is 0x0C80 here instead of
//   0x3E0 — a different blit format / layer selector for the same
//   draw helper.
// [older sketch above superseded by the 2026-07 re-decode below; the
//  "jal 0x31FB0 placeholder" claim was wrong — real callee is
//  game_libs_func_0003443C.]
// 2026-07 re-decode from expected/ .o (prior body was decoded against a stale
// BUILD object — build-vs-build trap; the real target differs materially):
//   * real callee is game_libs_func_0003443C (proper reloc in expected .o),
//     NOT a baked placeholder;
//   * idx/sub do NOT come from a0/a1: a1..a3 are a 12-byte struct-by-value
//     (homed at 44/48/52(sp)); idx = s16 field at +6 (lh 50(sp)),
//     sub = s16 field at +10 (lh 54(sp)); a0 (code) passes straight
//     through as call-1 arg0;
//   * call-2 arg3 is the e+0x12 flag itself, arg4 = idx re-read from home.
// Residual (coloring-preference class): 8/53 insns off — the middle
//   destructive-web of e (post-attr-add) colors v1 here but t1 in the target
//   (cascading t1/t2/t3/t4 renumber + one 2-insn schedule transposition).
//   Probed 12 source shapes (plain/+=/self-assign/IXA-struct/named-rec/
//   register-copy/route-through-r/decl-order): only `+=` gives the target's
//   var-first addu operand order; no shape splits the middle web to t1
//   without growing the frame. jal display diff vs expected is the baked-USO
//   reloc artifact (extern reloc target 0 = symbol at .text 0), not a real diff.
typedef struct { short h0, h1, h2, h3, h4, h5; } Spec12_1D870;
/* EXACT 2026-10-17 agent-c run 106 (95.1 -> 100): the "coloring-preference"
 * residual was the flat byte arithmetic. The AudioSynth_LoadRingBuffer1AtTemp typed record
 * view (&rec->grp[rec->attr].ent[sub]) colours the entry web like the
 * target. The callee is the baked jal 0x31FB0 (word 0x0C00C7EC, same as
 * 1CFDC), not game_libs_func_0003443C: gl_ref_00031FB0 pin. */
extern int gl_ref_00031FB0();
#ifdef PORT /* see AudioSynth_LoadRingBuffer1AtTemp: the struct the MIPS callee saw in a1..a3 */
int AudioSynth_LoadRingBuffer1(int code, int port_a1, int port_a2, int port_a3) {
    Spec12_1D870 spec;
    spec.h0 = (short)(port_a1 >> 16); spec.h1 = (short)port_a1;
    spec.h2 = (short)(port_a2 >> 16); spec.h3 = (short)port_a2;
    spec.h4 = (short)(port_a3 >> 16); spec.h5 = (short)port_a3;
    {
#else
int AudioSynth_LoadRingBuffer1(int code, Spec12_1D870 spec) {
#endif
    Ent_1CFDC *e;
    Rec_1CFDC *rec;
    int r;
    rec = &((Rec_1CFDC *)&gAudioContext)[spec.h3];
    e = &rec->grp[rec->attr].ent[spec.h5];
    r = gl_ref_00031FB0(code, 0xC80, e->w, e->h, spec.h3);
    if (e->n != 0) {
        r = gl_ref_00031FB0(r, (e->h + 0xC80) & 0xFFFF, 0, e->n, spec.h3);
    }
    return r;
#ifdef PORT
    }
#endif
}

/* Double F3D/GBI command builder (sibling of the AudioSynth_LoadRingBuffer1 family).
 * Writes two 8-byte commands (4 words) to the $a0 DList buffer, indexing the
 * 0x158-stride record table at &D_00000000 by the 5th (stack) arg, reading the
 * segment-offset fields +0x38/+0x3C and KSEG0-biasing them. Returns buf+16.
 *
 * 2026-05-28: declaring the (a1,a2) arg pair as a Pair2 struct-by-value param
 * (the RECEIVING-side analog of the struct-by-value arg-home lever) forces the
 * `sw a1,4(sp); sw a2,8(sp)` dead home-stores the target has, fixing the
 * instruction count (39==39). Remaining 25 diffs are pure register allocation:
 * cmd lands in $v1 vs target $t0 (cascades), and p.b is reloaded from its home
 * slot vs the target keeping a2 in $6. The struct-by-value frontend treats
 * members as memory so it reloads; the target uses the incoming register AND
 * has a dead home store — a combo neither pure struct-by-value nor (void)&aN
 * reproduces. Permuter candidate (logic + count correct, regalloc only).
 * See docs/IDO_CODEGEN.md#feedback-ido-struct-by-value-homes-arg-pair.
 * 2026-10-22 (agent-c run 120) EXACT: a1 is an `unsigned short` K&R param too
 * (the promoted-param home store is the `sw a1,4(sp)`), and `a1++; a1--;` on one
 * line before the second command burns the ring slot the target spends there
 * (permuter find; separate lines, `a1 += 0` or `a1 = a1` do not). */
extern int D_00000000;
typedef struct { unsigned int w0, w1; } G1D944;
int AudioSynth_LoadRingBufferPart(gfx, a1, a2, a3, idx)
G1D944 *gfx;
unsigned short a1;
unsigned short a2;
int a3;
int idx;
{
#define cmd ((((a3 >> 4) & 0xFF) << 16) | 0x14000000)
    char *rec;
    { G1D944 *_g = gfx++; _g->w0 = cmd | (a1 & 0xFFFF); rec = (char *)&D_00000000 + idx * 0x158; _g->w1 = (int)REVERB_AT(rec)->leftRingBuf + (a2 << 1) + 0x80000000; }
    {
        G1D944 *_g = gfx++;
        a1++; a1--;
        _g->w0 = cmd | ((a1 + 0x1A0) & 0xFFFF);
        _g->w1 = (int)REVERB_AT(rec)->rightRingBuf + (a2 << 1) + 0x80000000;
    }
    return (int)gfx;
#undef cmd
}

/* Double F3D/GBI command builder -- byte-identical sibling of
 * AudioSynth_LoadRingBufferPart (same body; command opcode 0x15 vs 0x14). Writes two
 * 8-byte commands (4 words) to the $a0 buffer, indexing the 0x158-stride record
 * table at &D_00000000 by the 5th (stack) arg, reading segment-offset fields
 * +0x38/+0x3C and KSEG0-biasing, returns buf+16. Same cap as 0001D944: D_ ref
 * -> objdiff reloc-depressed + IDO dead arg-home-stores (sw a1/a2 to home).
 * 2026-10-22 EXACT with 0001D944's u16 a1 + `a1++; a1--;`. */
typedef struct { unsigned int w0, w1; } G1D9E0;
int AudioSynth_SaveRingBufferPart(gfx, a1, a2, a3, idx)
G1D9E0 *gfx;
unsigned short a1;
unsigned short a2;
int a3;
int idx;
{
#define cmd ((((a3 >> 4) & 0xFF) << 16) | 0x15000000)
    char *rec;
    { G1D9E0 *_g = gfx++; _g->w0 = cmd | (a1 & 0xFFFF); rec = (char *)&D_00000000 + idx * 0x158; _g->w1 = (int)REVERB_AT(rec)->leftRingBuf + (a2 << 1) + 0x80000000; }
    {
        G1D9E0 *_g = gfx++;
        a1++; a1--;
        _g->w0 = cmd | ((a1 + 0x1A0) & 0xFFFF);
        _g->w1 = (int)REVERB_AT(rec)->rightRingBuf + (a2 << 1) + 0x80000000;
    }
    return (int)gfx;
#undef cmd
}

// AudioSynth_LoadReverbSamples — STRUCTURAL PASS (0x10C / 67 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). An F3D/GBI glyph-command builder in the gl_func_0001D4C0
// display-list family.
//
//   int AudioSynth_LoadReverbSamples(int a0, int a1, short idx) {
//     E *e = &D_0 + idx_scaled(idx);            // signed-halfword idx
//     byte flag = e->0x1C;
//     int r;
//     if (flag != 1) {
//       r = jal 0x31EDC(packed_at_sp42);        // 0x0C00C7B7 measure
//     } else {
//       r = jal 0x3186C(a0, packed_at_sp42);    // 0x0C00C61B measure
//     }
//     int dl = *(short*)(&D_0C34xxxx + ...);    // global DL cursor
//     *(int*)dl     = 0x0C800940 | a1;          // GBI word0
//     *(int*)(dl+4) = ...;                       // GBI word1
//     dl_cursor = r + 8;                         // advance by 8 bytes
//     ...
//   }
//
// Struct-typing reference: object/glyph entry e from &D_0 via a
//   sign-extended-halfword index (sll16/sra16 then *4 scaling); byte
//   e->0x1C selects which fixed measure/prep routine runs (0x0C00C7B7
//   ≈0x31EDC vs 0x0C00C61B ≈0x3186C, the flag==1 path also passes a0).
//   Emits one 8-byte F3D/GBI command (word0 = const 0x0C800940 ORed
//   with arg a1) to the global DL write cursor rooted at &D_0C34xxxx,
//   then advances the cursor by 8. Same builder family as the
//   gl_func_0001D4C0 leading fn but standalone.
// Caps (DEFERRED): single jr $ra. Glyph/sprite DL-emitter of the
//   family: record = &D_00000000 + (short)a2 * 0x158; visibility
//   gate rec->0x1C==1 selects helper1 vs helper2; then two F3D
//   command pairs ((rec->0x22 | 0x0C340000)/0x0C800940 and
//   ((rec->0x24+0x8000)&0xFFFF | 0x0C340000)/0x0C800C80) written to
//   the returned DL ptr; a final helper3 call gated on
//   rec->0x28==0 && rec->0x2A!=0. Real-C structural body below;
//   byte-match deferred — three placeholder jals (0xC7B7/0xC61B/
//   0xC5FA) are runtime-patched USO relocs (need USO reloc infra,
//   not resolvable from .s), plus beql/bne schedule. Name
//   pre-checked: no extern reuse (collision-safe). gl_func_00000000
//   = canonical never-defined USO placeholder for the three helpers.
/* EXACT (agent-c run 122): pins for the three baked in-unit jals + the redundant & 0xFFFF on the first lhu burns the one t-ring slot the target spends there. */
extern void *gl_ref_00031EDC(); /* baked in-unit jals */
extern void *gl_ref_0003186C();
extern void *gl_ref_000317E8();
typedef struct { unsigned int w0, w1; } Gfx1DA7C;
#define G1DA7C(pkt, a, b) { Gfx1DA7C *_g = (Gfx1DA7C *)(pkt); _g->w0 = (a); _g->w1 = (b); }
Gfx1DA7C *AudioSynth_LoadReverbSamples(Gfx1DA7C *dl, int a1, short a2, short a3) {
    int pad[1];
    char *rec = (char *)&gAudioContext + a2 * 0x158;
    if (REVERB_AT(rec)->downsampleRate == 1) {
        dl = gl_ref_00031EDC(dl, a1, a2, a3);
    } else {
        dl = gl_ref_0003186C(dl, a1, a2, a3);
    }
    G1DA7C(dl++, (*(u16 *)&REVERB_AT(rec)->volume & 0xFFFF) | 0x0C340000, 0x0C800940);
    G1DA7C(dl++, ((REVERB_AT(rec)->decayRatio + 0x8000) & 0xFFFF) | 0x0C340000, 0x0C800C80);
    if (REVERB_AT(rec)->leakRtl != 0 || REVERB_AT(rec)->leakLtr != 0) {
        dl = gl_ref_000317E8(dl, a2);
    }
    return dl;
}

// AudioSynth_SaveReverbSamples — STRUCTURAL PASS (0x12C / 75 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). Glyph/sprite draw helper in the AudioSynth_LoadRingBuffer1AtTemp family,
// the two-flag conditional variant.
//
//   int AudioSynth_SaveReverbSamples(int a0, short idx) {
//     E *base = &D_0 + idx_scaled(idx);          // signed-hw index
//     byte f1 = base->0x1B;
//     byte f2 = (base + ...)->0x1C;              // second flag
//     E *e = base + 0x50;
//     if (f1 != 1) {                              // bne f1,1 path
//       int h = e->0x0E;  int w = e->0x10;
//       jal 0x31F4C(0x0C80, …, w, h, …);          // 0x0C00C813 blit
//       ...
//     }
//     ...
//   }
//
// Struct-typing reference: same glyph layout as AudioSynth_LoadRingBuffer1AtTemp /
//   0001D0AC (&D_0 table, +0x50 entry, e->0x0E height, e->0x10
//   width/advance) plus TWO gating flag bytes read off the pre-+0x50
//   base: byte base->0x1B (primary path selector, compared != 1) and
//   byte base->0x1C (secondary). Uses the 0x0C80 blit-mode constant
//   and the fixed blit routine 0x0C00C813 (≈0x31F4C) — same
//   mode/target combination as the AudioSynth_SaveRingBuffer1AtTemp sibling but with
//   the extra two-flag conditional structure.
// Caps: single jr $ra. CORRECTED DECODE EXECUTED 2026-07-30 agent-h:
//   48.6 -> 78.6 fuzzy. Body below IS the correct structure; two levers
//   cracked the banked "forward-substitution" cap:
//   (1) MULTI-DEF ANTI-FOLD: v0b = rec+attr*0x64; v0b += a2*0x14;
//       (two defs) pins the chain PRE-BRANCH exactly like the target
//       (single-expression or macro-CSE spellings duplicate it into
//       both arms / recompute per use across calls).
//   (2) PARAM-AS-CURSOR (docs W65-70 1EE78 lever): reassigning a0
//       itself (a0 = blit(...); ... a0 += 8; return a0;) tips uopt
//       into the s0 promotion (or s0,a0 pre-branch, or s0,v0 per
//       call, addiu s0,s0,8, or v0,s0) — a separate named r
//       copy-props into $a0 + call-home spill (74 words, no s0);
//       `register` hint is inert.
//   VARIANT A/B fuzzy data (official objdiff, gate per docs):
//     A: sole named local e (rec macro'd per-use, e multi-def x3 with
//        e+=0x50 in-arm) -> frame 48 EXACT, spills t0@40/v1@44 EXACT,
//        but then-arm loads fold to 94/96(v1) + late addiu = 77.59;
//     B: named v0b + e (=v0b+0x50 pre-branch, rec macro'd) -> then/else
//        shape EXACT (addiu v1,v0,80 + 14/16(v1) reads, else lw
//        a3,84(v0)) but frame 56 (+1 named-local slot pair) = 78.6.
//        KEPT B (higher fuzzy). A one-named-local spelling that ALSO
//        splits the v0b/e webs into v0/v1 would merge both = ~95+.
//   RESIDUALS (all scheduling/coloring, correct logic): a2-narrowing
//     chain interleave + flag-lbu placement (target lbu 28(t0) LATE,
//     join adds addu t2,t0,t1/addu v0,t2,t3, delay slot = addiu
//     v1,v0,80; build joins swapped + join-add-in-delay); 5th-arg idx
//     per-use lh 54(sp) reload (build CSEs prologue t6 into call1;
//     *((short*)&a1+1) address-probe REGRESSES to 60 — address-taken
//     kills the homing shape); else-arm addiu s0,s0,8 pre-jal hoist +
//     lui at/sw t0 order (tie). jals 0x3204C/0x31D64 are baked
//     USO-LOCAL (mid-fragment targets, no in-tree symbol);
//     gl_func_00000000 placeholder convention.
/* AudioSynth_SaveReverbSamples EXACT 2026-10-23 (agent-c run 140, 91.59 -> 100): OoT's
 * AudioSynth_SaveReverbSamples in the older (SM64-era) form: `(cmd, s16 reverbIndex,
 * s16 updateIndex)`, every reverb field read as gSynthesisReverbs[reverbIndex].x (no
 * pointer local -- that kept the first reverbIndex load in t6 and added an 8-byte
 * frame slot), the downsample test a `switch` with `case 1` / `default` (an if/else
 * keeps the t6 reuse), resampleFlags cleared after the switch. The ring-buffer part
 * saver takes u16 dmem / startPos (andi / lhu): prototyped aliases of the baked jals
 * 0x3204C / 0x31D64. */
typedef struct { u32 w0; u32 w1; } gl_1DB88_Awords;
typedef union { gl_1DB88_Awords words; long long force_structure_alignment; } gl_1DB88_Acmd;
#define gl_1DB88_gSynthesisReverbs (((AudioContext *)&D_00000000)->synthesisReverbs)
extern gl_1DB88_Acmd *gl_1db88_saveRingBufferPart(gl_1DB88_Acmd *cmd, u16 dmem, u16 startPos, s32 size, s16 reverbIndex);
extern void gl_1db88_saveBuffer(gl_1DB88_Acmd *cmd, s32 dmemSrc, s32 size, u32 addrDest);
gl_1DB88_Acmd *AudioSynth_SaveReverbSamples(gl_1DB88_Acmd *cmd, s16 reverbIndex, s16 updateIndex) {
    ReverbRingBufferItem *bufItem = &gl_1DB88_gSynthesisReverbs[reverbIndex].items[gl_1DB88_gSynthesisReverbs[reverbIndex].curFrame][updateIndex];

    switch (gl_1DB88_gSynthesisReverbs[reverbIndex].downsampleRate) {
    case 1:
        cmd = gl_1db88_saveRingBufferPart(cmd, 0xC80, bufItem->startPos, bufItem->lengthA, reverbIndex);
        if (bufItem->lengthB != 0) {
            cmd = gl_1db88_saveRingBufferPart(cmd, 0xC80 + bufItem->lengthA, 0, bufItem->lengthB, reverbIndex);
        }
        break;
    default:
        gl_1db88_saveBuffer(cmd++, 0xC80, 0x340, (u32)((char *)gl_1DB88_gSynthesisReverbs[reverbIndex].items[gl_1DB88_gSynthesisReverbs[reverbIndex].curFrame][updateIndex].toDownsampleLeft - 0x80000000));
        break;
    }
    gl_1DB88_gSynthesisReverbs[reverbIndex].resampleFlags = 0;
    return cmd;
}
#undef gl_1DB88_gSynthesisReverbs

// AudioSynth_DoOneAudioUpdate — STRUCTURAL PASS (0x480 / 288 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle) — a LARGE text-run layout/measure orchestrator above the
// AudioSynth_LoadRingBuffer1AtTemp glyph-draw family. -0xC0 frame, full s0-s8/ra save.
//
//   ret AudioSynth_DoOneAudioUpdate(a0, a1, a2, a3) {
//     S *g = &D_0;                                // global state base
//     if (g->byte_1 == 0) {                        // config gate
//       int n   = g->w_0x2070;                     // item count
//       int i   = 0, k = 0;
//       if (n > 0) {                                // classify loop
//         char *buf = sp + 0x84;                    // scratch byte arr
//         do {
//           T *it = g->w_0x14 + idx;                // item table
//           int v = it->w_0;
//           if (v >> 31) ...                        // sign-bit class
//           buf[k] = (char)i;                       // record index
//           ...
//         } while (i < n);
//       }
//     }
//     ... second phase: walk the classified buf, emit per-run glyph
//         draws via the AudioSynth_LoadRingBuffer1AtTemp family ...
//   }
//
// Struct-typing reference: global state struct at &D_0 — signed byte
//   g->1 (a one-shot/config gate, skips the build when nonzero),
//   word g->0x2070 (count of layout items), word g->0x14 (base of the
//   item table indexed in the loop). Items carry a word whose sign
//   bit (srl 31) classifies the entry (run-break vs glyph). A scratch
//   byte array is built at sp+0x84 holding the per-item indices, then
//   consumed by a second phase that issues the actual glyph draws.
//   This is the run-layout/measure front-end of the game_libs text
//   subsystem; the leaf draws delegate to the AudioSynth_LoadRingBuffer1AtTemp family.
// Caps (DEFERRED): CLEAN single jr $ra. Large text-run layout/measure
//   orchestrator over the AudioSynth_LoadRingBuffer1AtTemp glyph-draw family.
//   Real-C STRUCTURAL body below per the analysis (two-phase: classify
//   g->0x2070 items by item-word sign bit into a sp+0x84 byte buffer,
//   then emit per-run glyph draws); byte-match deferred — ~288-insn
//   multi-phase with many runtime-patched placeholder jals (need USO
//   reloc infra) and -0xC0 frame s0-s8 schedule. Name pre-checked: no
//   extern reuse (collision-safe). gl_func_00000000 = canonical
//   never-defined USO placeholder for the leaf glyph draws.
// AudioSynth_DoOneAudioUpdate — FULL m2c DECODE (57.35% NM, no episode). game_libs non-jumptable via scripts/decomp-uso-cf.py.
// PASS-2 2026-07-23 (agent-h) 62.8->63.2: s32 arg3 (target uses a3 raw, no sll/sra 0x10 narrowing);
// real s8 buf[56] array (target buf at sp+0x84, top-of-locals); (u32) cast on *(u8*)(e+1)>>5 -> srl
// (was sra); merged var_s1/var_s1_2 + temp_a0_2/3 into single locals (target reuses s1/a0).
// CAP FOUND: counter var CANNOT be s32 — the x4 unroller fires on inner loops B/C (andi 0x3
// mod-preamble, 294->365 insns, fuzzy craters to 34%); target has NEITHER unroll NOR the s8
// sll/sra 0x18 narrowing pairs (9 in build, 0 in target). Unknown suppressor in original for an
// int counter; s8 counter kept as the lesser divergence. Loops B/C target has a per-iteration
// `move v0,v1` entry-copy (e=p cursor) that copy-props away in our build. 294 vs 288 insns.
// RUN 109 (agent-c) probe, not kept: the unroll suppressor IS the dead bound reload (the
// target keeps `slt at,s1,a0; bnez` = no i<n -> i!=n conversion). With s32 var_s1 and
// `for (var_s1 = 0; var_s1 < n; var_s1++, p += 0x20) { n = *(int *)(D + 0x2070); ... }`
// all three classify loops come out rolled with the target's bodies, no s8 narrowing.
// It scored lower overall (33-39) because the rewrite drops enough &D references that
// uopt stops holding &D in an s-register (target s4), so every later access re-luis;
// the pointer init also lands before the blez guard (target: after it). Next step:
// keep that loop form and find what keeps &D held.
// Run 143 (agent-c) 94.53 -> 98.5: rewritten as the SM64-era
// synthesis_do_one_audio_update (OoT layout, index-form reverbs): per-iteration
// updateIndex * numNotes in the note loops (no temp local), (s32) casts on the
// reverbIndex bitfield compares (signed slt like the target), SAMPLE_SIZE =
// sizeof(s16); sampleState declared FIRST and i above useReverb give the target
// frame / homes (noteIndices 132, useReverb 120). LEFT (2 words): the target
// loads enabled through the sampleState copy (or v0,v1; lw 0(v0)), ours
// through the induction pointer before the copy.
/* EXACT (run 144, agent-c): the enabled bitfield is VOLATILE (OoT / SM64-EU
 * declare the note-sub flags vu8): the target then loads it through the per-iteration
 * sampleState copy (or v0,v1; lw 0(v0)) instead of the induction pointer. */
typedef struct { u32 w0; u32 w1; } gl_dcb4_Awords;
typedef union { gl_dcb4_Awords words; long long force_structure_alignment; } gl_dcb4_Acmd;
#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((0x01 << (w)) - 1)) << (s)))
#define OS_K0_TO_PHYSICAL(x) (u32)(((char *)(x)-0x80000000))
#define aClearBuffer(pkt, dmem, size) { gl_dcb4_Acmd *_a = (gl_dcb4_Acmd *)pkt; _a->words.w0 = _SHIFTL(2, 24, 8) | _SHIFTL(dmem, 0, 24); _a->words.w1 = (u32)(size); }
#define aInterleave(pkt, o, l, r, c) { gl_dcb4_Acmd *_a = (gl_dcb4_Acmd *)pkt; _a->words.w0 = (_SHIFTL(13, 24, 8) | _SHIFTL((c) >> 4, 16, 8) | _SHIFTL(o, 0, 16)); _a->words.w1 = _SHIFTL(l, 16, 16) | _SHIFTL(r, 0, 16); }
#define aSaveBuffer(pkt, dmemSrc, addrDest, size) { gl_dcb4_Acmd *_a = (gl_dcb4_Acmd *)pkt; _a->words.w0 = (_SHIFTL(21, 24, 8) | _SHIFTL((size) >> 4, 16, 8) | _SHIFTL(dmemSrc, 0, 16)); _a->words.w1 = OS_K0_TO_PHYSICAL(addrDest); }
#define DMEM_TEMP 0x3C0
#define DMEM_LEFT_CH 0x940
#define DMEM_RIGHT_CH 0xAE0
#define DMEM_2CH_SIZE 0x340
#define SAMPLE_SIZE sizeof(s16)
typedef struct {
    volatile u32 enabled : 1; u32 needsInit : 1; u32 finished : 1; u32 unused : 1;
    u32 stereoStrongRight : 1; u32 stereoStrongLeft : 1; u32 stereoHeadsetEffects : 1; u32 usesHeadsetPanEffects : 1;
    u32 reverbIndex : 3; u32 bookOffset : 2; u32 isSyntheticWave : 1; u32 hasTwoParts : 1; u32 useHaasEffect : 1;
    char pad[0x1C];
} gl_dcb4_SampleState;
typedef struct { char pad[0x20]; } gl_dcb4_SynthState;
typedef struct { char pad0[0x10]; gl_dcb4_SynthState synthesisState; char pad30[0xD0 - 0x30]; } gl_dcb4_Note;
typedef struct {
    char unk_0; s8 numSynthesisReverbs; char pad2[0x12]; gl_dcb4_SampleState *sampleStates;
    SynthesisReverb synthesisReverbs[4]; char pad578[0x2070 - 0x578]; s32 numNotes; char pad2074[0x2CFC - 0x2074]; gl_dcb4_Note *notes;
} gl_dcb4_Ctx;
extern gl_dcb4_Ctx gAudioContext_dcb4;
#define gAudioCtx gAudioContext_dcb4
extern gl_dcb4_Acmd *gl_1dcb4_f1(gl_dcb4_Acmd *, s32, s16, s16);
extern gl_dcb4_Acmd *gl_1dcb4_f2(s32, gl_dcb4_SampleState *, gl_dcb4_SynthState *, s16 *, s32, gl_dcb4_Acmd *, s32);
extern gl_dcb4_Acmd *gl_1dcb4_f3(gl_dcb4_Acmd *, s32, s32);
extern gl_dcb4_Acmd *gl_1dcb4_f4(gl_dcb4_Acmd *, s16, s16);
extern gl_dcb4_Acmd *gl_1dcb4_f5(gl_dcb4_Acmd *, s32, s32);
#define AudioSynth_LoadReverbSamples gl_1dcb4_f1
#define AudioSynth_ProcessNote gl_1dcb4_f2
#define AudioSynth_FilterReverb gl_1dcb4_f3
#define AudioSynth_SaveReverbSamples gl_1dcb4_f4
#define AudioSynth_MaybeMixRingBuffer1 gl_1dcb4_f5

gl_dcb4_Acmd *AudioSynth_DoOneAudioUpdate(s16 *aiBuf, s32 aiBufLen, gl_dcb4_Acmd *cmd, s32 updateIndex) {
    gl_dcb4_SampleState *sampleState;
    u8 noteIndices[56];
    s16 count;
    s16 reverbIndex;
    s32 i;
    s32 useReverb;

    count = 0;
    if (gAudioCtx.numSynthesisReverbs == 0) {
        for (i = 0; i < gAudioCtx.numNotes; i++) {
            if (gAudioCtx.sampleStates[gAudioCtx.numNotes * updateIndex + i].enabled) {
                noteIndices[count++] = i;
            }
        }
    } else {
        for (reverbIndex = 0; reverbIndex < gAudioCtx.numSynthesisReverbs; reverbIndex++) {
            for (i = 0; i < gAudioCtx.numNotes; i++) {
                sampleState = &gAudioCtx.sampleStates[gAudioCtx.numNotes * updateIndex + i];
                if (sampleState->enabled && (s32)sampleState->reverbIndex == reverbIndex) {
                    noteIndices[count++] = i;
                }
            }
        }

        for (i = 0; i < gAudioCtx.numNotes; i++) {
            sampleState = &gAudioCtx.sampleStates[gAudioCtx.numNotes * updateIndex + i];
            if (sampleState->enabled && (s32)sampleState->reverbIndex >= gAudioCtx.numSynthesisReverbs) {
                noteIndices[count++] = i;
            }
        }
    }

    aClearBuffer(cmd++, DMEM_LEFT_CH, DMEM_2CH_SIZE);

    i = 0;
    for (reverbIndex = 0; reverbIndex < gAudioCtx.numSynthesisReverbs; reverbIndex++) {
        useReverb = gAudioCtx.synthesisReverbs[reverbIndex].useReverb;
        if (useReverb) {
            cmd = AudioSynth_LoadReverbSamples(cmd, aiBufLen, reverbIndex, updateIndex);
        }

        for (; i < count; i++) {
            if (reverbIndex == (s32)gAudioCtx.sampleStates[updateIndex * gAudioCtx.numNotes + noteIndices[i]].reverbIndex) {
                cmd = AudioSynth_ProcessNote(noteIndices[i], &gAudioCtx.sampleStates[updateIndex * gAudioCtx.numNotes + noteIndices[i]],
                                             &gAudioCtx.notes[noteIndices[i]].synthesisState, aiBuf, aiBufLen, cmd,
                                             updateIndex);
                continue;
            } else {
                break;
            }
        }

        if (useReverb) {
            if (gAudioCtx.synthesisReverbs[reverbIndex].filterLeft != NULL || gAudioCtx.synthesisReverbs[reverbIndex].filterRight != NULL) {
                cmd = AudioSynth_FilterReverb(cmd, aiBufLen * SAMPLE_SIZE, reverbIndex);
            }
            cmd = AudioSynth_SaveReverbSamples(cmd, reverbIndex, updateIndex);
            if (gAudioCtx.synthesisReverbs[reverbIndex].unk_05 != -1) {
                cmd = AudioSynth_MaybeMixRingBuffer1(cmd, reverbIndex, updateIndex);
            }
        }
    }

    for (; i < count; i++) {
        cmd = AudioSynth_ProcessNote(noteIndices[i], &gAudioCtx.sampleStates[updateIndex * gAudioCtx.numNotes + noteIndices[i]],
                                     &gAudioCtx.notes[noteIndices[i]].synthesisState, aiBuf, aiBufLen, cmd, updateIndex);
    }

    aInterleave(cmd++, DMEM_TEMP, DMEM_LEFT_CH, DMEM_RIGHT_CH, 2 * aiBufLen);
    aSaveBuffer(cmd++, DMEM_TEMP, aiBuf, 2 * (aiBufLen * (s32)SAMPLE_SIZE));

    return cmd;
}
#undef _SHIFTL
#undef OS_K0_TO_PHYSICAL
#undef aClearBuffer
#undef aInterleave
#undef aSaveBuffer
#undef DMEM_TEMP
#undef DMEM_LEFT_CH
#undef DMEM_RIGHT_CH
#undef DMEM_2CH_SIZE
#undef SAMPLE_SIZE
#undef gAudioCtx
#undef AudioSynth_LoadReverbSamples
#undef AudioSynth_ProcessNote
#undef AudioSynth_FilterReverb
#undef AudioSynth_SaveReverbSamples
#undef AudioSynth_MaybeMixRingBuffer1
#undef _SHIFTL
#undef OS_K0_TO_PHYSICAL
#undef aClearBuffer
#undef aInterleave
#undef aSaveBuffer
#undef DMEM_TEMP
#undef DMEM_LEFT_CH
#undef DMEM_RIGHT_CH
#undef DMEM_2CH_SIZE
#undef SAMPLE_SIZE

/* AudioSynth_ProcessNote = AudioSynth_ProcessNote (OoT synthesis.c), EXACT (run 143,
 * agent-c; was a 65.94 m2c NM). OoT's body verbatim with the 1080 deltas:
 * - needsInit compared as `(s32)sampleState->needsInit == 1` (both tests): the
 *   target holds one SIGNED constant 1 for those tests, flags = A_INIT and the
 *   numParts == 1 test; the unsigned bitfield compare gives it its own register.
 * - SAMPLE_SIZE = sizeof(s16) as in OoT (unsigned): with a plain 2 the
 *   aiBufLen * SAMPLE_SIZE and aiBufLen * (s32)SAMPLE_SIZE products merge and
 *   add a register copy in the comb-filter tail.
 * - nTrailingSamplesToIgnore is declared inside OoT's pad2[7] block (home sp+228).
 * - older driver: samplePosInt = 0 on init (no note->startSamplePos), no
 *   MEDIUM_UNK / NULL sampleData returns, CODEC_S16_INMEMORY = goto skip (no
 *   S16 cases), S8Dec and the comb-filter state take OS_K0_TO_PHYSICAL pointers.
 * Callees are prototyped aliases of the baked jals (gl_e134_*, pinned). */
typedef struct { u32 w0; u32 w1; } gl_e134_Awords;
typedef union { gl_e134_Awords words; long long force_structure_alignment; } gl_e134_Acmd;
#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((0x01 << (w)) - 1)) << (s)))
#define A_ADPCM 1
#define A_LOADADPCM 11
#define A_SETLOOP 15
#define A_SETBUFF 8
#define A_DMEMMOVE 10
#define A_LOADBUFF 20
#define A_INIT 1
#define A_CONTINUE 0
#define A_LOOP 2
#define OS_K0_TO_PHYSICAL(x) (u32)(((char *)(x)-0x80000000))
#define ALIGN16(val) (((val) + 0xF) & ~0xF)
#define ALIGN8(val) (((val) + 7) & ~7)
#define aLoadBuffer(pkt, addrSrc, dmemDest, size) { gl_e134_Acmd *_a = (gl_e134_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_LOADBUFF, 24, 8) | _SHIFTL((size) >> 4, 16, 8) | _SHIFTL(dmemDest, 0, 16)); _a->words.w1 = OS_K0_TO_PHYSICAL(addrSrc); }
#define aSetBuffer(pkt, f, i, o, c) { gl_e134_Acmd *_a = (gl_e134_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_SETBUFF, 24, 8) | _SHIFTL(f, 16, 8) | _SHIFTL(i, 0, 16)); _a->words.w1 = _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16); }
#define aDMEMMove(pkt, i, o, c) { gl_e134_Acmd *_a = (gl_e134_Acmd *)pkt; _a->words.w0 = _SHIFTL(A_DMEMMOVE, 24, 8) | _SHIFTL(i, 0, 24); _a->words.w1 = _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16); }
#define aLoadADPCM(pkt, c, d) { gl_e134_Acmd *_a = (gl_e134_Acmd *)pkt; _a->words.w0 = _SHIFTL(A_LOADADPCM, 24, 8) | _SHIFTL(c, 0, 24); _a->words.w1 = OS_K0_TO_PHYSICAL(d); }
#define aSetLoop(pkt, a) { gl_e134_Acmd *_a = (gl_e134_Acmd *)pkt; _a->words.w0 = _SHIFTL(A_SETLOOP, 24, 8); _a->words.w1 = OS_K0_TO_PHYSICAL(a); }
#define aADPCMdec(pkt, f, s) { gl_e134_Acmd *_a = (gl_e134_Acmd *)pkt; _a->words.w0 = _SHIFTL(A_ADPCM, 24, 8) | _SHIFTL(f, 16, 8); _a->words.w1 = OS_K0_TO_PHYSICAL(s); }
#define DMEM_TEMP 0x3C0
#define DMEM_UNCOMPRESSED_NOTE 0x580
#define DMEM_COMB_TEMP 0x760
#define DMEM_COMPRESSED_ADPCM_DATA 0x940
#define SAMPLES_PER_FRAME 16
#define SAMPLE_SIZE sizeof(s16)
#define CODEC_ADPCM 0
#define CODEC_S8 1
#define CODEC_S16_INMEMORY 2
#define CODEC_SMALL_ADPCM 3
#define MEDIUM_RAM 0

/* Sample / TunedSample / AdpcmLoop / AdpcmBook / NoteSampleState / Note: audio.h. */
typedef struct { s16 adpcmdecState[0x20]; s16 mixEnvelopeState[0x40]; s16 combFilterState[1]; } gl_e134_SynthBufs;
typedef struct {
    u8 restart; u8 sampleDmaIndex; u8 prevHaasEffectLeftDelaySize; u8 prevHaasEffectRightDelaySize; u8 reverbVol; u8 numParts;
    u16 samplePosFrac; s32 samplePosInt; gl_e134_SynthBufs *synthesisBuffers; s16 curVolLeft; s16 curVolRight;
    char pad14[6]; u8 combFilterNeedsInit;
} gl_e134_SynthState;
extern AudioContext gAudioContext_e134;
#define gAudioCtx gAudioContext_e134
extern s16 gl_e134_D_8012FBA8[];

extern gl_e134_Acmd *gl_e134_LoadWaveSamples(gl_e134_Acmd *, NoteSampleState *, gl_e134_SynthState *, s32);
extern void *gl_e134_DmaSampleData(u32, u32, s32, u8 *, s32);
extern void gl_e134_ClearBuffer(gl_e134_Acmd *, s32, s32);
extern void gl_e134_func_800DB2C0(s32, s32);
extern void gl_e134_SetBuffer(gl_e134_Acmd *, s32, s32, s32, u32);
extern void gl_e134_S8Dec(gl_e134_Acmd *, s32, s16 *);
extern void gl_e134_InterL(gl_e134_Acmd *, s32, s32, s32);
extern gl_e134_Acmd *gl_e134_FinalResample(gl_e134_Acmd *, gl_e134_SynthState *, s32, u16, u16, s32);
extern void gl_e134_UnkCmd19(gl_e134_Acmd *, s32, s32, s32, s32);
extern void gl_e134_UnkCmd3(gl_e134_Acmd *, s32, s32, s32);
extern void gl_e134_HiLoGain(gl_e134_Acmd *, s32, s32, s32, s32);
extern void gl_e134_LoadFilterSize(gl_e134_Acmd *, s32, void *);
extern void gl_e134_LoadFilterBuffer(gl_e134_Acmd *, s32, s32, void *);
extern void gl_e134_DMemMove(gl_e134_Acmd *, s32, s32, u32);
extern void gl_e134_LoadBuffer(gl_e134_Acmd *, s32, s32, void *);
extern void gl_e134_SaveBuffer(gl_e134_Acmd *, s32, s32, void *);
extern void gl_e134_Mix(gl_e134_Acmd *, s32, s32, s32, s32);
extern gl_e134_Acmd *gl_e134_ProcessEnvelope(gl_e134_Acmd *, NoteSampleState *, gl_e134_SynthState *, s32, u16, s32, s32);
extern gl_e134_Acmd *gl_e134_ApplyHaasEffect(gl_e134_Acmd *, NoteSampleState *, gl_e134_SynthState *, s32, s32, s32);
#define AudioSynth_LoadWaveSamples gl_e134_LoadWaveSamples
#define AudioLoad_DmaSampleData gl_e134_DmaSampleData
#define AudioSynth_ClearBuffer gl_e134_ClearBuffer
#define func_800DB2C0 gl_e134_func_800DB2C0
#define AudioSynth_SetBuffer gl_e134_SetBuffer
#define AudioSynth_S8Dec gl_e134_S8Dec
#define AudioSynth_InterL gl_e134_InterL
#define AudioSynth_FinalResample gl_e134_FinalResample
#define AudioSynth_UnkCmd19 gl_e134_UnkCmd19
#define AudioSynth_UnkCmd3 gl_e134_UnkCmd3
#define AudioSynth_HiLoGain gl_e134_HiLoGain
#define AudioSynth_LoadFilterSize gl_e134_LoadFilterSize
#define AudioSynth_LoadFilterBuffer gl_e134_LoadFilterBuffer
#define AudioSynth_DMemMove gl_e134_DMemMove
#define AudioSynth_LoadBuffer gl_e134_LoadBuffer
#define AudioSynth_SaveBuffer gl_e134_SaveBuffer
#define AudioSynth_Mix gl_e134_Mix
#define AudioSynth_ProcessEnvelope gl_e134_ProcessEnvelope
#define AudioSynth_ApplyHaasEffect gl_e134_ApplyHaasEffect
#define NoteSynthesisState gl_e134_SynthState
#define gInvalidAdpcmCodeBook gl_e134_D_8012FBA8 /* OoT D_8012FBA8 (MM gInvalidAdpcmCodeBook): the codebook loaded for bookOffset 1 */

gl_e134_Acmd *AudioSynth_ProcessNote(s32 noteIndex, NoteSampleState *sampleState, NoteSynthesisState *synthState, s16 *aiBuf,
                       s32 aiBufLen, gl_e134_Acmd *cmd, s32 updateIndex) {
    s32 pad1[3];
    Sample *sample;
    AdpcmLoop *loopInfo;
    s32 nSamplesUntilLoopEnd;
    s32 nSamplesInThisIteration;
    s32 noteFinished;
    s32 restart;
    s32 flags;
    u16 resamplingRateFixedPoint;
    s32 nSamplesInFirstFrame;
    s32 temp_t1;
    s32 gain;
    s32 frameIndex;
    s32 skipBytes;
    s32 temp_v1_6;
    s16 *combFilterState;
    s32 nSamplesToDecode;
    u32 sampleAddr;
    u32 samplesLenFixedPoint;
    s32 samplesLenAdjusted;
    s32 nSamplesProcessed;
    s32 loopEndPos;
    s32 nSamplesToProcess;
    s32 phi_s4;
    s32 nFirstFrameSamplesToIgnore;
    s32 pad2a[3];
    s32 nTrailingSamplesToIgnore;
    s32 pad2b[3];
    s32 frameSize;
    s32 nFramesToDecode;
    s32 skipInitialSamples;
    s32 sampleDataStart;
    u8 *sampleData;
    s32 nParts;
    s32 curPart;
    s32 sampleDataStartPad;
    s32 haasEffectDelaySide;
    s32 resampledTempLen;
    u16 sampleDmemBeforeResampling;
    s32 sampleDataOffset;
    s32 combFilterDmem;
    s32 s5;
    Note *note;
    u32 numSamplesToLoad;
    u16 combFilterSize;
    u16 combFilterGain;
    s16 *filter;
    s32 bookOffset;
    s32 finished;
    s32 aligned;
    s16 addr;
    u16 unused;

    bookOffset = sampleState->bookOffset;
    finished = sampleState->finished;
    note = &gAudioCtx.notes[noteIndex];
    flags = A_CONTINUE;

    if ((s32)sampleState->needsInit == 1) {
        flags = A_INIT;
        synthState->restart = 0;
        synthState->samplePosInt = 0;
        synthState->samplePosFrac = 0;
        synthState->curVolLeft = 0;
        synthState->curVolRight = 0;
        synthState->prevHaasEffectLeftDelaySize = 0;
        synthState->prevHaasEffectRightDelaySize = 0;
        synthState->reverbVol = sampleState->reverbVol;
        synthState->numParts = 0;
        synthState->combFilterNeedsInit = 1;
        note->sampleState.finished = 0;
        finished = 0;
    }

    resamplingRateFixedPoint = sampleState->resamplingRateFixedPoint;
    nParts = sampleState->hasTwoParts + 1;
    samplesLenFixedPoint = (resamplingRateFixedPoint * aiBufLen * 2) + synthState->samplePosFrac;
    numSamplesToLoad = samplesLenFixedPoint >> 16;
    synthState->samplePosFrac = samplesLenFixedPoint & 0xFFFF;

    if (synthState->numParts == 1 && nParts == 2) {
    } else if (synthState->numParts == 2 && nParts == 1) {
    } else {
    }

    synthState->numParts = nParts;

    if (sampleState->isSyntheticWave) {
        cmd = AudioSynth_LoadWaveSamples(cmd, sampleState, synthState, numSamplesToLoad);
        sampleDmemBeforeResampling = DMEM_UNCOMPRESSED_NOTE + (synthState->samplePosInt * (s32)SAMPLE_SIZE);
        synthState->samplePosInt += numSamplesToLoad;
    } else {
        sample = sampleState->tunedSample->sample;
        loopInfo = sample->loop;
        loopEndPos = loopInfo->end;
        sampleAddr = (u32)sample->sampleAddr;
        resampledTempLen = 0;

        for (curPart = 0; curPart < nParts; curPart++) {
            nSamplesProcessed = 0;
            s5 = 0;

            if (nParts == 1) {
                samplesLenAdjusted = numSamplesToLoad;
            } else if (numSamplesToLoad & 1) {
                samplesLenAdjusted = (numSamplesToLoad & ~1) + (curPart * 2);
            } else {
                samplesLenAdjusted = numSamplesToLoad;
            }

            if (sample->codec == CODEC_ADPCM || sample->codec == CODEC_SMALL_ADPCM) {
                if (gAudioCtx.curLoadedBook != sample->book->book) {
                    u32 nEntries;

                    switch (bookOffset) {
                        case 1:
                            gAudioCtx.curLoadedBook = &gInvalidAdpcmCodeBook[1];
                            break;
                        case 2:
                        case 3:
                        default:
                            gAudioCtx.curLoadedBook = sample->book->book;
                            break;
                    }
                    if (1) {}
                    if (1) {}
                    if (1) {}
                    nEntries = SAMPLES_PER_FRAME * sample->book->order * sample->book->numPredictors;
                    aLoadADPCM(cmd++, nEntries, gAudioCtx.curLoadedBook);
                }
            }

            while (nSamplesProcessed != samplesLenAdjusted) {
                noteFinished = 0;
                restart = 0;
                phi_s4 = 0;

                nFirstFrameSamplesToIgnore = synthState->samplePosInt & 0xF;
                nSamplesUntilLoopEnd = loopEndPos - synthState->samplePosInt;
                nSamplesToProcess = samplesLenAdjusted - nSamplesProcessed;

                if (nFirstFrameSamplesToIgnore == 0 && !synthState->restart) {
                    nFirstFrameSamplesToIgnore = SAMPLES_PER_FRAME;
                }
                nSamplesInFirstFrame = SAMPLES_PER_FRAME - nFirstFrameSamplesToIgnore;

                if (nSamplesToProcess < nSamplesUntilLoopEnd) {
                    nFramesToDecode =
                        (s32)(nSamplesToProcess - nSamplesInFirstFrame + SAMPLES_PER_FRAME - 1) / SAMPLES_PER_FRAME;
                    nSamplesToDecode = nFramesToDecode * SAMPLES_PER_FRAME;
                    nTrailingSamplesToIgnore = nSamplesInFirstFrame + nSamplesToDecode - nSamplesToProcess;
                } else {
                    nSamplesToDecode = nSamplesUntilLoopEnd - nSamplesInFirstFrame;
                    nTrailingSamplesToIgnore = 0;
                    if (nSamplesToDecode <= 0) {
                        nSamplesToDecode = 0;
                        nSamplesInFirstFrame = nSamplesUntilLoopEnd;
                    }
                    nFramesToDecode = (nSamplesToDecode + SAMPLES_PER_FRAME - 1) / SAMPLES_PER_FRAME;
                    if (loopInfo->count != 0) {
                        restart = 1;
                    } else {
                        noteFinished = 1;
                    }
                }

                switch (sample->codec) {
                    case CODEC_ADPCM:
                        frameSize = 9;
                        skipInitialSamples = SAMPLES_PER_FRAME;
                        sampleDataStart = 0;
                        break;

                    case CODEC_SMALL_ADPCM:
                        frameSize = 5;
                        skipInitialSamples = SAMPLES_PER_FRAME;
                        sampleDataStart = 0;
                        break;

                    case CODEC_S8:
                        frameSize = 16;
                        skipInitialSamples = SAMPLES_PER_FRAME;
                        sampleDataStart = 0;
                        break;

                    case CODEC_S16_INMEMORY:
                        goto skip;
                }

                if (nFramesToDecode != 0) {
                    frameIndex = (synthState->samplePosInt + skipInitialSamples - nFirstFrameSamplesToIgnore) /
                                 SAMPLES_PER_FRAME;
                    sampleDataOffset = frameIndex * frameSize;
                    if (sample->medium == MEDIUM_RAM) {
                        sampleData = (u8 *)(sampleDataStart + sampleDataOffset + sampleAddr);
                    } else {
                        sampleData = AudioLoad_DmaSampleData(sampleDataStart + sampleDataOffset + sampleAddr,
                                                             ALIGN16((nFramesToDecode * frameSize) + SAMPLES_PER_FRAME),
                                                             flags, &synthState->sampleDmaIndex, sample->medium);
                    }

                    sampleDataStartPad = (u32)sampleData & 0xF;
                    aligned = ALIGN16((nFramesToDecode * frameSize) + SAMPLES_PER_FRAME);
                    addr = DMEM_COMPRESSED_ADPCM_DATA - aligned;
                    aLoadBuffer(cmd++, sampleData - sampleDataStartPad, addr, aligned);
                } else {
                    nSamplesToDecode = 0;
                    sampleDataStartPad = 0;
                }

                if (synthState->restart) {
                    aSetLoop(cmd++, sample->loop->predictorState);
                    flags = A_LOOP;
                    synthState->restart = 0;
                }

                nSamplesInThisIteration = nSamplesToDecode + nSamplesInFirstFrame - nTrailingSamplesToIgnore;
                if (nSamplesProcessed == 0) {
                    if (1) {}
                    skipBytes = nFirstFrameSamplesToIgnore * SAMPLE_SIZE;
                } else {
                    phi_s4 = ALIGN16(s5 + 8 * SAMPLE_SIZE);
                }

                switch (sample->codec) {
                    case CODEC_ADPCM:
                        aligned = ALIGN16((nFramesToDecode * frameSize) + SAMPLES_PER_FRAME);
                        addr = DMEM_COMPRESSED_ADPCM_DATA - aligned;
                        aSetBuffer(cmd++, 0, addr + sampleDataStartPad, DMEM_UNCOMPRESSED_NOTE + phi_s4,
                                   nSamplesToDecode * SAMPLE_SIZE);
                        aADPCMdec(cmd++, flags, synthState->synthesisBuffers->adpcmdecState);
                        break;

                    case CODEC_SMALL_ADPCM:
                        aligned = ALIGN16((nFramesToDecode * frameSize) + SAMPLES_PER_FRAME);
                        addr = DMEM_COMPRESSED_ADPCM_DATA - aligned;
                        aSetBuffer(cmd++, 0, addr + sampleDataStartPad, DMEM_UNCOMPRESSED_NOTE + phi_s4,
                                   nSamplesToDecode * SAMPLE_SIZE);
                        aADPCMdec(cmd++, flags | 4, synthState->synthesisBuffers->adpcmdecState);
                        break;

                    case CODEC_S8:
                        aligned = ALIGN16((nFramesToDecode * frameSize) + SAMPLES_PER_FRAME);
                        addr = DMEM_COMPRESSED_ADPCM_DATA - aligned;
                        AudioSynth_SetBuffer(cmd++, 0, addr + sampleDataStartPad, DMEM_UNCOMPRESSED_NOTE + phi_s4,
                                             nSamplesToDecode * SAMPLE_SIZE);
                        AudioSynth_S8Dec(cmd++, flags, (s16 *)OS_K0_TO_PHYSICAL(synthState->synthesisBuffers->adpcmdecState));
                        break;
                }

                if (nSamplesProcessed != 0) {
                    aDMEMMove(cmd++, DMEM_UNCOMPRESSED_NOTE + phi_s4 + (nFirstFrameSamplesToIgnore * SAMPLE_SIZE),
                              DMEM_UNCOMPRESSED_NOTE + s5, nSamplesInThisIteration * SAMPLE_SIZE);
                }

                nSamplesProcessed += nSamplesInThisIteration;

                switch (flags) {
                    case A_INIT:
                        skipBytes = SAMPLES_PER_FRAME * SAMPLE_SIZE;
                        s5 = (nSamplesToDecode + SAMPLES_PER_FRAME) * SAMPLE_SIZE;
                        break;

                    case A_LOOP:
                        s5 = nSamplesInThisIteration * SAMPLE_SIZE + s5;
                        break;

                    default:
                        if (s5 != 0) {
                            s5 = nSamplesInThisIteration * SAMPLE_SIZE + s5;
                        } else {
                            s5 = (nFirstFrameSamplesToIgnore + nSamplesInThisIteration) * SAMPLE_SIZE;
                        }
                        break;
                }

                flags = A_CONTINUE;

            skip:
                if (noteFinished) {
                    AudioSynth_ClearBuffer(cmd++, DMEM_UNCOMPRESSED_NOTE + s5,
                                           (samplesLenAdjusted - nSamplesProcessed) * SAMPLE_SIZE);
                    finished = 1;
                    note->sampleState.finished = 1;
                    func_800DB2C0(updateIndex, noteIndex);
                    break;
                } else {
                    if (restart) {
                        synthState->restart = 1;
                        synthState->samplePosInt = loopInfo->start;
                    } else {
                        synthState->samplePosInt += nSamplesToProcess;
                    }
                }
            }

            switch (nParts) {
                case 1:
                    sampleDmemBeforeResampling = DMEM_UNCOMPRESSED_NOTE + skipBytes;
                    break;

                case 2:
                    switch (curPart) {
                        case 0:
                            AudioSynth_InterL(cmd++, DMEM_UNCOMPRESSED_NOTE + skipBytes,
                                              DMEM_TEMP + (SAMPLES_PER_FRAME * SAMPLE_SIZE),
                                              ALIGN8(samplesLenAdjusted / 2));
                            resampledTempLen = samplesLenAdjusted;
                            sampleDmemBeforeResampling = DMEM_TEMP + (SAMPLES_PER_FRAME * SAMPLE_SIZE);
                            if (finished) {
                                AudioSynth_ClearBuffer(cmd++, sampleDmemBeforeResampling + resampledTempLen,
                                                       samplesLenAdjusted + SAMPLES_PER_FRAME);
                            }
                            break;

                        case 1:
                            AudioSynth_InterL(cmd++, DMEM_UNCOMPRESSED_NOTE + skipBytes,
                                              DMEM_TEMP + (SAMPLES_PER_FRAME * SAMPLE_SIZE) + resampledTempLen,
                                              ALIGN8(samplesLenAdjusted / 2));
                            break;
                    }
            }
            if (finished) {
                break;
            }
        }
    }

    flags = A_CONTINUE;
    if ((s32)sampleState->needsInit == 1) {
        sampleState->needsInit = 0;
        flags = A_INIT;
    }

    cmd = AudioSynth_FinalResample(cmd, synthState, aiBufLen * (s32)SAMPLE_SIZE, resamplingRateFixedPoint,
                                   sampleDmemBeforeResampling, flags);
    if (bookOffset == 3) {
        AudioSynth_UnkCmd19(cmd++, DMEM_TEMP, DMEM_TEMP, aiBufLen * SAMPLE_SIZE, 0);
    }

    if (bookOffset == 2) {
        AudioSynth_UnkCmd3(cmd++, DMEM_TEMP, DMEM_TEMP, aiBufLen * SAMPLE_SIZE);
    }

    gain = sampleState->gain;
    if (gain != 0) {
        if (gain < 0x10) {
            gain = 0x10;
        }
        AudioSynth_HiLoGain(cmd++, gain, DMEM_TEMP, 0, (aiBufLen + SAMPLES_PER_FRAME) * SAMPLE_SIZE);
    }

    filter = sampleState->filter;
    if (filter != NULL) {
        AudioSynth_LoadFilterSize(cmd++, aiBufLen * SAMPLE_SIZE, filter);
        AudioSynth_LoadFilterBuffer(cmd++, flags, DMEM_TEMP, synthState->synthesisBuffers->mixEnvelopeState);
    }

    combFilterSize = sampleState->combFilterSize;
    combFilterGain = sampleState->combFilterGain;
    combFilterState = (s16 *)OS_K0_TO_PHYSICAL(synthState->synthesisBuffers->combFilterState);
    if ((combFilterSize != 0) && (sampleState->combFilterGain != 0)) {
        AudioSynth_DMemMove(cmd++, DMEM_TEMP, DMEM_COMB_TEMP, aiBufLen * SAMPLE_SIZE);
        combFilterDmem = DMEM_COMB_TEMP - combFilterSize;
        if (synthState->combFilterNeedsInit) {
            AudioSynth_ClearBuffer(cmd++, combFilterDmem, combFilterSize);
            synthState->combFilterNeedsInit = 0;
        } else {
            AudioSynth_LoadBuffer(cmd++, combFilterDmem, combFilterSize, combFilterState);
        }
        AudioSynth_SaveBuffer(cmd++, DMEM_TEMP + (aiBufLen * SAMPLE_SIZE) - combFilterSize, combFilterSize,
                              combFilterState);
        AudioSynth_Mix(cmd++, (aiBufLen * (s32)SAMPLE_SIZE) >> 4, combFilterGain, DMEM_COMB_TEMP, combFilterDmem);
        AudioSynth_DMemMove(cmd++, combFilterDmem, DMEM_TEMP, aiBufLen * SAMPLE_SIZE);
    } else {
        synthState->combFilterNeedsInit = 1;
    }

    if ((sampleState->haasEffectLeftDelaySize != 0) || (synthState->prevHaasEffectLeftDelaySize != 0)) {
        haasEffectDelaySide = 1;
    } else if ((sampleState->haasEffectRightDelaySize != 0) || (synthState->prevHaasEffectRightDelaySize != 0)) {
        haasEffectDelaySide = 2;
    } else {
        haasEffectDelaySide = 0;
    }

    cmd = AudioSynth_ProcessEnvelope(cmd, sampleState, synthState, aiBufLen, DMEM_TEMP, haasEffectDelaySide, flags);

    if (sampleState->useHaasEffect) {
        if (!(flags & A_INIT)) {
            flags = A_CONTINUE;
        }
        cmd = AudioSynth_ApplyHaasEffect(cmd, sampleState, synthState, aiBufLen * (s32)SAMPLE_SIZE, flags,
                                         haasEffectDelaySide);
    }

    return cmd;
}
#undef _SHIFTL
#undef A_ADPCM
#undef A_LOADADPCM
#undef A_SETLOOP
#undef A_SETBUFF
#undef A_DMEMMOVE
#undef A_LOADBUFF
#undef A_INIT
#undef A_CONTINUE
#undef A_LOOP
#undef OS_K0_TO_PHYSICAL
#undef ALIGN16
#undef ALIGN8
#undef aLoadBuffer
#undef aSetBuffer
#undef aDMEMMove
#undef aLoadADPCM
#undef aSetLoop
#undef aADPCMdec
#undef DMEM_TEMP
#undef DMEM_UNCOMPRESSED_NOTE
#undef DMEM_COMB_TEMP
#undef DMEM_COMPRESSED_ADPCM_DATA
#undef SAMPLES_PER_FRAME
#undef SAMPLE_SIZE
#undef CODEC_ADPCM
#undef CODEC_S8
#undef CODEC_S16_INMEMORY
#undef CODEC_SMALL_ADPCM
#undef MEDIUM_RAM
#undef gAudioCtx
#undef AudioSynth_LoadWaveSamples
#undef AudioLoad_DmaSampleData
#undef AudioSynth_ClearBuffer
#undef func_800DB2C0
#undef AudioSynth_SetBuffer
#undef AudioSynth_S8Dec
#undef AudioSynth_InterL
#undef AudioSynth_FinalResample
#undef AudioSynth_UnkCmd19
#undef AudioSynth_UnkCmd3
#undef AudioSynth_HiLoGain
#undef AudioSynth_LoadFilterSize
#undef AudioSynth_LoadFilterBuffer
#undef AudioSynth_DMemMove
#undef AudioSynth_LoadBuffer
#undef AudioSynth_SaveBuffer
#undef AudioSynth_Mix
#undef AudioSynth_ProcessEnvelope
#undef AudioSynth_ApplyHaasEffect
#undef NoteSynthesisState
#undef gInvalidAdpcmCodeBook

// AudioSynth_FinalResample — STRUCTURAL PASS (0xA8 / 42 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). Small F3D/GBI display-list command-pair emitter in the
// game_libs graphics family.
//
//   Gfx *AudioSynth_FinalResample(Gfx *dl, a1, a2, a3) {
//     a3 &= 0xFFFF;
//     if (a3 == 0) {
//       jal 0x31BC8(dl, 0x3C0, …);              // 0x0C00C6F2
//       return dl + 8;                            // one cmd consumed
//     }
//     // emit GBI command #1 (8 bytes):
//     dl->word0 = 0x08000000 | hw_at_sp32;        // class-0x08 cmd
//     dl->word1 = 0x03C00000 | (a2 & 0xFFFF);
//     dl += 8;
//     // emit GBI command #2 (8 bytes):
//     dl->word0 = 0x05000000 | ((a2 & 0xFF) << 16) | (a3 & 0xFFFF);
//     dl->word1 = *(int*)(a1 + 0xC) + 0x80000020; // segmented addr
//     return dl + 8;                               // dl advanced 0x10
//   }
//
// Struct-typing reference: dl is an F3D Gfx write cursor (8-byte
//   command words). Two GBI command classes are emitted inline: a
//   0x08-class word0 paired with a 0x03C0-tagged word1, then a
//   0x05-class word0 (packing a2's low byte and a3) paired with a
//   segment-relative pointer word1 = a1[0x0C] + 0x80000020. The
//   a3==0 fast path instead delegates to fixed routine 0x0C00C6F2
//   (≈0x31BC8) and consumes a single command. Sibling of the
//   gl_func_0001D4C0 / AudioSynth_LoadReverbSamples F3D-builder family.
// Caps (DEFERRED): single jr $ra. F3D DL command emitter: if
//   (a3&0xFFFF)==0 call helper(dl,0x3C0) and return dl+8; else emit
//   two GBI command pairs into dl ((arg4|0x08000000)/((a2&0xFFFF)|
//   0x03C00000), then (((arg5&0xFF)<<16)|0x05000000|(a3&0xFFFF))/
//   (a1->0xC+0x80000020)) and return the advanced ptr.
// 2026-07-18: 67.52 -> 83.52. Levers: (1) baked jal wired to
//   gl_ref_00031BC8 (same helper the 1EF20 sibling uses); (2) the
//   cursor is the PARAM dl itself, mutated (+=8 per pair) — a separate
//   `s0 = dl` local copy-props away and the cursor stays in $a0 with a
//   spill around the call; (3) post-increment idiom in BOTH arms
//   (`q = dl; dl += 8; helper(q, 0x3C0);` in the call arm) is what tips
//   uopt into the s0 promotion (or s0,a0,zero entry copy + frame 32 +
//   addiu s0,s0,8 in the jal delay) AND keeps the or-copy cursors (v0/
//   v1) in the emit arm; (4) K&R defn with u16 a3/arg4 — u16 stack arg
//   reads lhu 50(sp); u16 reg arg homes (sw a3,44) + narrows + re-masks
//   at each int-context use (the second andi t5 is use-site narrowing,
//   NOT an explicit mask; int a3 + `a3 &= 0xFFFF` gets the in-place
//   andi but DSEs the home store). Probed and rejected: while(0)
//   ref-boost (inert for s-reg promotion); pair1 statement swap to
//   chase the target's w1-before-w0 store order (57.6, temp-FIFO
//   inversion). Residual schedule/coloring noise: bne delay sw a3 vs
//   sw ra + andi-to-v1 vs in-place, pair1 adjacent-store swap,
//   temp-FIFO +1 (target starts t7), pair2 inc-vs-final-sw order.
// 2026-10-15 EXACT (83.52 -> 100): (1) `if (!a3)` -- the logical-not test
//   is what makes uopt narrow the K&R u16 param IN PLACE (`sw a3,44;
//   andi a3,a3,0xffff`, then `bnez a3`); `a3 == 0` narrows into t0/v1;
//   (2) the second pair masks a3 again (`a3 & 0xFFFF` -> the use-site
//   `andi t5,a3`); (3) `arg4 & 0xFFFF` is the folded mask that burns t6
//   so the ring starts at t7; (4) 8-byte Gfx-pair pointer with `dl++`
//   post-increments (call arm: increment lands in the jal delay), two
//   distinct pair cursors (second takes v1), and each pair's three
//   statements on ONE line (split lines reorder the pair-1 stores and the
//   pair-2 cursor copy). docs/IDO_CODEGEN.md#knr-u16-not-test-inplace-narrow-1ee78
typedef struct { int w0, w1; } GfxPair1EE78;
extern int gl_ref_00031BC8(); /* baked USO jal 0x0C00C6F2 -> 0x31BC8 (shared with 1EF20) */
int AudioSynth_FinalResample(dl, a1, a2, a3, arg4, arg5)
GfxPair1EE78 *dl;
int *a1;
int a2;
u16 a3;
u16 arg4;
int arg5;
{
    GfxPair1EE78 *p;
    GfxPair1EE78 *r;

    if (!a3) {
        gl_ref_00031BC8(dl++, 0x3C0);
    } else {
        p = dl++; p->w0 = (arg4 & 0xFFFF) | 0x08000000; p->w1 = (a2 & 0xFFFF) | 0x03C00000;
        r = dl++; r->w0 = ((arg5 & 0xFF) << 16) | 0x05000000 | (a3 & 0xFFFF); r->w1 = a1[3] + 0x80000020;
    }
    return (int)dl;
}

/* Audio synthesis (the Zelda/EAD audio driver shared with OoT: 1EE78 =
 * AudioSynth_FinalResample, 1EF20 = AudioSynth_ProcessEnvelope, 1F248 =
 * AudioSynth_LoadWaveSamples, 1F3C8 = AudioSynth_ApplyHaasEffect; see
 * references/oot/src/audio/internal/synthesis.c). Shared aspMain ABI macros and
 * the NoteSampleState / NoteSynthesisState views, #undef'd after 1F3C8. In 1080 the
 * sample-state bitfields are ONE u32 bitfield run (the reads are lw / lbu / lhu by
 * position), followed by the u8 gain at +2. */
typedef struct { u32 w0; u32 w1; } gl_aud_Awords;
typedef union { gl_aud_Awords words; long long force_structure_alignment; } gl_aud_Acmd;
#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((0x01 << (w)) - 1)) << (s)))
#define A_CLEARBUFF 2
#define A_ADDMIXER 4
#define A_RESAMPLE_ZOH 6
#define A_SETBUFF 8
#define A_DMEMMOVE 10
#define A_LOADBUFF 20
#define A_SAVEBUFF 21
#define A_INIT 1
#define OS_K0_TO_PHYSICAL(x) (u32)(((char *)(x)-0x80000000))
#define ALIGN16(val) (((val) + 0xF) & ~0xF)
#define ALIGN64(val) (((val) + 0x3F) & ~0x3F)
#define aClearBuffer(pkt, dmem, size) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = _SHIFTL(A_CLEARBUFF, 24, 8) | _SHIFTL(dmem, 0, 24); _a->words.w1 = (u32)(size); }
#define aLoadBuffer(pkt, addrSrc, dmemDest, size) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_LOADBUFF, 24, 8) | _SHIFTL((size) >> 4, 16, 8) | _SHIFTL(dmemDest, 0, 16)); _a->words.w1 = OS_K0_TO_PHYSICAL(addrSrc); }
#define aSaveBuffer(pkt, dmemSrc, addrDest, size) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_SAVEBUFF, 24, 8) | _SHIFTL((size) >> 4, 16, 8) | _SHIFTL(dmemSrc, 0, 16)); _a->words.w1 = OS_K0_TO_PHYSICAL(addrDest); }
#define aSetBuffer(pkt, f, i, o, c) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_SETBUFF, 24, 8) | _SHIFTL(f, 16, 8) | _SHIFTL(i, 0, 16)); _a->words.w1 = _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16); }
#define aDMEMMove(pkt, i, o, c) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = _SHIFTL(A_DMEMMOVE, 24, 8) | _SHIFTL(i, 0, 24); _a->words.w1 = _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16); }
#define aAddMixer(pkt, count, dmemi, dmemo, a4) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_ADDMIXER, 24, 8) | _SHIFTL(count >> 4, 16, 8) | _SHIFTL(a4, 0, 16)); _a->words.w1 = _SHIFTL(dmemi, 16, 16) | _SHIFTL(dmemo, 0, 16); }
#define aResampleZoh(pkt, pitch, pitchAccu) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_RESAMPLE_ZOH, 24, 8) | _SHIFTL(pitch, 0, 16)); _a->words.w1 = _SHIFTL(pitchAccu, 0, 16); }
#define DMEM_TEMP 0x3C0
#define DMEM_HAAS_TEMP 0x5C0
#define DMEM_LEFT_CH 0x940
#define DMEM_RIGHT_CH 0xAE0
#define A_ENVSETUP1 18
#define A_ENVMIXER 19
#define A_ENVSETUP2 22
#define DMEM_1CH_SIZE 0x1A0
#define aEnvSetup1(pkt, a, b, c, d) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_ENVSETUP1, 24, 8) | _SHIFTL(a, 16, 8) | _SHIFTL(b, 0, 16)); _a->words.w1 = _SHIFTL(c, 16, 16) | _SHIFTL(d, 0, 16); }
#define aEnvSetup2(pkt, volLeft, volRight) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = _SHIFTL(A_ENVSETUP2, 24, 8); _a->words.w1 = (_SHIFTL(volLeft, 16, 16) | _SHIFTL(volRight, 0, 16)); }
#define aEnvMixer(pkt, dmemi, count, swapLR, x0, x1, x2, x3, m, bits) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = (bits | _SHIFTL(dmemi >> 4, 16, 8) | _SHIFTL(count, 8, 8) | _SHIFTL(swapLR, 4, 1) | _SHIFTL(x0, 3, 1) | _SHIFTL(x1, 2, 1) | _SHIFTL(x2, 1, 1) | _SHIFTL(x3, 0, 1)); _a->words.w1 = (u32)(m); }
typedef struct {
    u32 enabled : 1; u32 needsInit : 1; u32 finished : 1; u32 unused : 1;
    u32 stereoStrongRight : 1; u32 stereoStrongLeft : 1; u32 stereoHeadsetEffects : 1; u32 usesHeadsetPanEffects : 1;
    u32 reverbIndex : 3; u32 bookOffset : 2; u32 isSyntheticWave : 1; u32 hasTwoParts : 1; u32 useHaasEffect : 1;
    u8 gain; u8 haasEffectLeftDelaySize; u8 haasEffectRightDelaySize; u8 reverbVol; u8 harmonicIndexCurAndPrev; u8 combFilterSize;
    u16 targetVolLeft; u16 targetVolRight; u16 frequencyFixedPoint; u16 combFilterGain;
    s16 *waveSampleAddr;
} gl_aud_SampleState;
typedef struct { char pad[0x80]; s32 haasEffectDelayState[1]; } gl_aud_SynthBufs;
typedef struct {
    u8 restart; u8 sampleDmaIndex; u8 prevHaasEffectLeftDelaySize; u8 prevHaasEffectRightDelaySize; u8 reverbVol; u8 numParts;
    u16 samplePosFrac; s32 samplePosInt; gl_aud_SynthBufs *synthesisBuffers; s16 curVolLeft; s16 curVolRight;
} gl_aud_SynthState;
extern int gl_ref_00031BC8();
extern int gl_ref_00031D00();
extern int gl_ref_00031D8C();
extern u32 gl_aud_sEnvMixerOp;                  /* 0x1A2D0, pinned */
extern u32 gl_aud_sEnvMixerLeftHaasDmemDests;   /* 0x1A2D4, pinned */
extern u32 gl_aud_sEnvMixerRightHaasDmemDests;  /* 0x1A2D8, pinned */
extern u32 gl_aud_sEnvMixerDefaultDmemDests;    /* 0x1A2DC, pinned */
#define AudioSynth_ClearBuffer gl_ref_00031BC8
#define AudioSynth_EnvSetup1 gl_ref_00031D00
#define AudioSynth_EnvSetup2 gl_ref_00031D8C

/* AudioSynth_ProcessEnvelope EXACT 2026-10-23 (agent-c run 140, 71.65 -> 100): OoT's
 * AudioSynth_ProcessEnvelope verbatim; the three dmemDests words and the
 * envmixer op are the module data at 0x1A2D0..0x1A2DC (pinned externs: absolute
 * casts give each load its own temp register instead of a1). */
gl_aud_Acmd *AudioSynth_ProcessEnvelope(gl_aud_Acmd *cmd, gl_aud_SampleState *sampleState, gl_aud_SynthState *synthState, s32 aiBufLen,
                                 u16 dmemSrc, s32 haasEffectDelaySide, s32 flags) {
    u32 dmemDests;
    u16 curVolLeft;
    u16 targetVolLeft;
    s32 phi_t1;
    s16 reverbVol;
    u16 curVolRight;
    s16 rampLeft;
    s16 rampRight;
    s16 rampReverb;
    s16 sourceReverbVol;
    u16 targetVolRight;
    s32 pad;

    curVolLeft = synthState->curVolLeft;
    targetVolLeft = sampleState->targetVolLeft;
    targetVolLeft <<= 4;
    reverbVol = sampleState->reverbVol;
    curVolRight = synthState->curVolRight;
    targetVolRight = sampleState->targetVolRight;
    targetVolRight <<= 4;

    if (targetVolLeft != curVolLeft) {
        rampLeft = (targetVolLeft - curVolLeft) / (aiBufLen >> 3);
    } else {
        rampLeft = 0;
    }
    if (targetVolRight != curVolRight) {
        rampRight = (targetVolRight - curVolRight) / (aiBufLen >> 3);
    } else {
        rampRight = 0;
    }

    sourceReverbVol = synthState->reverbVol;
    phi_t1 = sourceReverbVol & 0x7F;

    if (sourceReverbVol != reverbVol) {
        rampReverb = (((reverbVol & 0x7F) - phi_t1) << 9) / (aiBufLen >> 3);
        synthState->reverbVol = reverbVol;
    } else {
        rampReverb = 0;
    }

    synthState->curVolLeft = curVolLeft + (rampLeft * (aiBufLen >> 3));
    synthState->curVolRight = curVolRight + (rampRight * (aiBufLen >> 3));

    if (sampleState->useHaasEffect) {
        AudioSynth_ClearBuffer(cmd++, DMEM_HAAS_TEMP, DMEM_1CH_SIZE);
        AudioSynth_EnvSetup1(cmd++, phi_t1 * 2, rampReverb, rampLeft, rampRight);
        AudioSynth_EnvSetup2(cmd++, curVolLeft, curVolRight);

        switch (haasEffectDelaySide) {
            case 1:
                dmemDests = gl_aud_sEnvMixerLeftHaasDmemDests;
                break;
            case 2:
                dmemDests = gl_aud_sEnvMixerRightHaasDmemDests;
                break;
            default:
                dmemDests = gl_aud_sEnvMixerDefaultDmemDests;
                break;
        }
    } else {
        aEnvSetup1(cmd++, phi_t1 * 2, rampReverb, rampLeft, rampRight);
        aEnvSetup2(cmd++, curVolLeft, curVolRight);
        dmemDests = gl_aud_sEnvMixerDefaultDmemDests;
    }

    aEnvMixer(cmd++, dmemSrc, aiBufLen, (sourceReverbVol & 0x80) >> 7, sampleState->stereoHeadsetEffects,
              sampleState->usesHeadsetPanEffects, sampleState->stereoStrongRight,
              sampleState->stereoStrongLeft, dmemDests, gl_aud_sEnvMixerOp);

    return cmd;
}


// AudioSynth_LoadWaveSamples — STRUCTURAL PASS (0x180 / 96 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A texture-block-load display-list builder in the game_libs
// F3D family. -0x20 frame, ra/s0 saved, a3 at sp+0x2C.
//
//   Gfx *AudioSynth_LoadWaveSamples(Gfx *dst, H *a1, B *a2, int a3) {
//     int   w   = a1[0];
//     byte  b6  = a1->b_6;
//     int   typ = (w << 11) >> 30;              // 2-bit type field
//     if (typ != 0) {
//       int   sz  = (a3 * 2 + 0xF) & ~0xF;       // 16-align size
//       void *src = a2->w_8;
//       jal 0x31D3C(dst, 0x580, sz, src|0x80000000);  // 0x0C00C74F
//       dst += 8;
//       dst->word0 = 0x14080580;                  // tex-setup GBI cmd
//       dst->word1 = ...;                          // (a2->0x10 etc.)
//       dst += 8;
//       ... a few more texture-setup GBI words ...
//     }
//     return dst;                                  // advanced cursor
//   }
//
// Struct-typing reference: a1 header — word a1[0] holds a packed
//   2-bit type selector at <<11>>30 (gates the whole emit), byte
//   a1->6 a sub-mode. a2 block — word a2->8 is the texture source
//   pointer (made segment/physical via |0x80000000), halfword/word
//   a2->0x10 feeds the tile-setup command. Emitted commands use the
//   0x580 tile descriptor and a 0x14080580 word0 (a load-block-class
//   GBI op). Fixed routine 0x0C00C74F (≈0x31D3C) does the actual
//   DMA/load setup. Sibling of the AudioSynth_FinalResample / AudioSynth_ProcessEnvelope
//   F3D-emitter family.
// Caps (DEFERRED): CLEAN single jr $ra. Texture-block-load DL
//   builder (AudioSynth_FinalResample/EF20 F3D family). Real-C STRUCTURAL
//   body below per the analysis (packed 2-bit type gate
//   (a1[0]<<11)>>30, 16-aligned size (a3*2+0xF)&~0xF, src =
//   a2->8|0x80000000, fixed 0x31D3C load-setup call, then
//   0x14080580 tile-setup GBI words). Byte-match deferred —
//   placeholder jal needs USO reloc infra + bitfield/align schedule.
//   Name pre-checked: no extern reuse (collision-safe).
//   gl_func_00000000 = canonical never-defined USO placeholder.
/* AudioSynth_LoadWaveSamples EXACT 2026-10-24 (agent-c run 141, 98.44 -> 100): OoT's
 * AudioSynth_LoadWaveSamples verbatim -- `AudioSynth_LoadBuffer(cmd++, ...)` and
 * gWaveSamples as a TYPED extern array (gl_1F248_gWaveSamples) for both the read and
 * the += (the `(s16 **)&D` cast form needed the split cursor copy and still missed
 * the `or a0,s0` cursor copy). Older notes below. */
/* run 140: OoT's AudioSynth_LoadWaveSamples (96.02 -> 98.32, 93 of 94 words). The
 * noise path's gWaveSamples[8] read goes through its own per-site alias (else the
 * base is CSE'd into a register); OS_K0_TO_PHYSICAL on both load addresses.
 * Left: the target copies the cursor back from s0 for the upload call
 * (`move a0,s0; addiu s0,s0,8`) where ours passes the parameter register a0
 * directly, so a0 is busy and the later bases move v1 -> a0 (OoT verbatim
 * `cmd++`, a named copy, a split `cmd++;`, an explicit local cursor, NCC: no). */
extern int D_00000000;
extern int D_1F248_dp;
extern int gl_ref_00031D3C();
#define AudioSynth_LoadBuffer gl_ref_00031D3C
extern s16 *gl_1F248_gWaveSamples[];
#define gWaveSamples gl_1F248_gWaveSamples
#define sNumSamplesPerWavePeriod ((u8 *)&D_00000000)
#define A_DUPLICATE 9
#define DMEM_UNCOMPRESSED_NOTE 0x580
#define WAVE_SAMPLE_COUNT 64
#define SAMPLE_SIZE 2
#define aDuplicate(pkt, numCopies, dmemSrc, dmemDest) { gl_aud_Acmd *_a = (gl_aud_Acmd *)pkt; _a->words.w0 = (_SHIFTL(A_DUPLICATE, 24, 8) | _SHIFTL(numCopies, 16, 8) | _SHIFTL(dmemSrc, 0, 16)); _a->words.w1 = _SHIFTL(dmemDest, 16, 16) | _SHIFTL(0x80, 0, 16); }
gl_aud_Acmd *AudioSynth_LoadWaveSamples(gl_aud_Acmd *cmd, gl_aud_SampleState *sampleState, gl_aud_SynthState *synthState,
                                 s32 numSamplesToLoad) {
    s32 numSamplesAvail;
    s32 harmonicIndexCurAndPrev = sampleState->harmonicIndexCurAndPrev;
    s32 samplePosInt = synthState->samplePosInt;
    s32 numDuplicates;

    if (sampleState->bookOffset != 0) {
        AudioSynth_LoadBuffer(cmd++, DMEM_UNCOMPRESSED_NOTE, ALIGN16(numSamplesToLoad * SAMPLE_SIZE), OS_K0_TO_PHYSICAL(gWaveSamples[8]));
        gWaveSamples[8] += numSamplesToLoad * SAMPLE_SIZE;
        return cmd;
    } else {
        aLoadBuffer(cmd++, sampleState->waveSampleAddr, DMEM_UNCOMPRESSED_NOTE, WAVE_SAMPLE_COUNT * SAMPLE_SIZE);
        if (harmonicIndexCurAndPrev != 0) {
            samplePosInt = samplePosInt * sNumSamplesPerWavePeriod[harmonicIndexCurAndPrev >> 2] /
                           sNumSamplesPerWavePeriod[harmonicIndexCurAndPrev & 3];
        }
        samplePosInt = (u32)samplePosInt % WAVE_SAMPLE_COUNT;
        numSamplesAvail = WAVE_SAMPLE_COUNT - samplePosInt;
        if (numSamplesToLoad > numSamplesAvail) {
            numDuplicates = ((numSamplesToLoad - numSamplesAvail + WAVE_SAMPLE_COUNT - 1) / WAVE_SAMPLE_COUNT);
            if (numDuplicates != 0) {
                aDuplicate(cmd++, numDuplicates, DMEM_UNCOMPRESSED_NOTE,
                           DMEM_UNCOMPRESSED_NOTE + (WAVE_SAMPLE_COUNT * SAMPLE_SIZE));
            }
        }
        synthState->samplePosInt = samplePosInt;
    }
    return cmd;
}
#undef AudioSynth_LoadBuffer
#undef gWaveSamples
#undef sNumSamplesPerWavePeriod
#undef A_DUPLICATE
#undef DMEM_UNCOMPRESSED_NOTE
#undef WAVE_SAMPLE_COUNT
#undef SAMPLE_SIZE
#undef aDuplicate

/* AudioSynth_ApplyHaasEffect EXACT 2026-10-23 (agent-c run 140, 63.55 -> 100): the audio
 * driver's Haas-effect stage -- the same function as OoT's
 * AudioSynth_ProcessHaasEffect (references/oot/src/audio/internal/synthesis.c),
 * compiled verbatim from that source with the aspMain ABI macros (`cmd++` packet
 * temps, _SHIFTL masks, ALIGN16 / ALIGN64) under cfe -O2. The only 1080 difference:
 * the delay-state address goes through OS_K0_TO_PHYSICAL (`+ 0x80000080` = the
 * buffer at synthesisBuffers + 0x80 minus K0). sampleState delay sizes at +3 / +4,
 * synthState previous sizes at +2 / +3, synthesisBuffers at +0xC. The trailing
 * three zero words stay an all-zero SUFFIX_BYTES_FORCE (AudioHeap_InitAdsrDecayTable's
 * alignment pad). Uses the audio block above 1EF20; its macros are #undef'd after. */
gl_aud_Acmd *AudioSynth_ApplyHaasEffect(gl_aud_Acmd *cmd, gl_aud_SampleState *sampleState, gl_aud_SynthState *synthState, s32 size, s32 flags, s32 haasEffectDelaySide) {
    u16 dmemDest;
    u16 pitch;
    u8 prevHaasEffectDelaySize;
    u8 haasEffectDelaySize;

    switch (haasEffectDelaySide) {
        case 1:
            dmemDest = DMEM_LEFT_CH;
            haasEffectDelaySize = sampleState->haasEffectLeftDelaySize;
            prevHaasEffectDelaySize = synthState->prevHaasEffectLeftDelaySize;
            synthState->prevHaasEffectRightDelaySize = 0;
            synthState->prevHaasEffectLeftDelaySize = haasEffectDelaySize;
            break;
        case 2:
            dmemDest = DMEM_RIGHT_CH;
            haasEffectDelaySize = sampleState->haasEffectRightDelaySize;
            prevHaasEffectDelaySize = synthState->prevHaasEffectRightDelaySize;
            synthState->prevHaasEffectRightDelaySize = haasEffectDelaySize;
            synthState->prevHaasEffectLeftDelaySize = 0;
            break;
        default:
            return cmd;
    }

    if (flags != A_INIT) {
        if (haasEffectDelaySize != prevHaasEffectDelaySize) {
            pitch = (((size << 0xF) / 2) - 1) / ((size + haasEffectDelaySize - prevHaasEffectDelaySize - 2) / 2);
            aSetBuffer(cmd++, 0, DMEM_HAAS_TEMP, DMEM_TEMP, size + haasEffectDelaySize - prevHaasEffectDelaySize);
            aResampleZoh(cmd++, pitch, 0);
        } else {
            aDMEMMove(cmd++, DMEM_HAAS_TEMP, DMEM_TEMP, size);
        }

        if (prevHaasEffectDelaySize != 0) {
            aLoadBuffer(cmd++, synthState->synthesisBuffers->haasEffectDelayState, DMEM_HAAS_TEMP,
                        ALIGN16(prevHaasEffectDelaySize));
            aDMEMMove(cmd++, DMEM_TEMP, DMEM_HAAS_TEMP + prevHaasEffectDelaySize,
                      size + haasEffectDelaySize - prevHaasEffectDelaySize);
        } else {
            aDMEMMove(cmd++, DMEM_TEMP, DMEM_HAAS_TEMP, size + haasEffectDelaySize);
        }
    } else {
        aDMEMMove(cmd++, DMEM_HAAS_TEMP, DMEM_TEMP, size);
        aClearBuffer(cmd++, DMEM_HAAS_TEMP, haasEffectDelaySize);
        aDMEMMove(cmd++, DMEM_TEMP, DMEM_HAAS_TEMP + haasEffectDelaySize, size);
    }

    if ((u32)haasEffectDelaySize != 0) {
        aSaveBuffer(cmd++, DMEM_HAAS_TEMP + size, synthState->synthesisBuffers->haasEffectDelayState,
                    ALIGN16(haasEffectDelaySize));
    }

    aAddMixer(cmd++, ALIGN64(size), DMEM_HAAS_TEMP, dmemDest, 0x7FFF);

    return cmd;
}
#undef A_ENVSETUP1
#undef A_ENVMIXER
#undef A_ENVSETUP2
#undef DMEM_1CH_SIZE
#undef aEnvSetup1
#undef aEnvSetup2
#undef aEnvMixer
#undef AudioSynth_ClearBuffer
#undef AudioSynth_EnvSetup1
#undef AudioSynth_EnvSetup2
#undef _SHIFTL
#undef A_CLEARBUFF
#undef A_ADDMIXER
#undef A_RESAMPLE_ZOH
#undef A_SETBUFF
#undef A_DMEMMOVE
#undef A_LOADBUFF
#undef A_SAVEBUFF
#undef A_INIT
#undef OS_K0_TO_PHYSICAL
#undef ALIGN16
#undef ALIGN64
#undef aClearBuffer
#undef aLoadBuffer
#undef aSaveBuffer
#undef aSetBuffer
#undef aDMEMMove
#undef aAddMixer
#undef aResampleZoh
#undef DMEM_TEMP
#undef DMEM_HAAS_TEMP
#undef DMEM_LEFT_CH
#undef DMEM_RIGHT_CH


/* AudioHeap_InitAdsrDecayTable EXACT 2026-10-16 (agent-c, 95.56 -> 100): fills the
 * 256-entry f32 table at D->0x2CF8 with (D->0x2054 * 256) / divisor: five fixed
 * slots 0xFB..0xFF, then i = 0x80..0xFA (0xFB - i), i = 0x10..0x7F
 * (60 + (0x80 - i) * 4), i = 1..15 (480 + (15 - i) * 60), slot 0 = 0. IDO peels
 * and unrolls the last loop x4 by itself.
 * - K * (0, 256.0f): the comma constant ranks below the inline load, so mul.s
 *   takes the constant first (docs/IDO_CODEGEN.md#comma-constant-const-first-mul-5d754).
 * - (f32)60 in the second loop vs 60.0f in the third: two literal spellings are
 *   two constant candidates, so the third loop re-materialises 60.0 (f12) and
 *   480.0 takes f2, as in the target.
 * Boundary: the .s began with three all-zero pad words (real entry 0x1F6B4);
 * they sit on AudioSynth_ApplyHaasEffect as an all-zero SUFFIX_BYTES_FORCE. */
extern f32 kRo_AudioHeap_InitAdsrDecayTable_E70, kRo_AudioHeap_InitAdsrDecayTable_E74;  /* data f32 at 0xE70 / 0xE74, pinned */
#define K1F6A8 (*(f32 *)((char *)&D_00000000 + 0x2054))
#define T1F6A8 (*(f32 **)((char *)&D_00000000 + 0x2CF8))
void AudioHeap_InitAdsrDecayTable(void) {
    s32 i;

    T1F6A8[0xFF] = (K1F6A8 * (0, 256.0f)) / 0.25f;
    T1F6A8[0xFE] = (K1F6A8 * (0, 256.0f)) / kRo_AudioHeap_InitAdsrDecayTable_E70;
    T1F6A8[0xFD] = (K1F6A8 * (0, 256.0f)) / 0.5f;
    T1F6A8[0xFC] = (K1F6A8 * (0, 256.0f)) / kRo_AudioHeap_InitAdsrDecayTable_E74;
    T1F6A8[0xFB] = (K1F6A8 * (0, 256.0f)) / 0.75f;
    for (i = 0x80; i < 0xFB; i++) {
        T1F6A8[i] = (K1F6A8 * (0, 256.0f)) / (f32)(0xFB - i);
    }
    for (i = 0x10; i < 0x80; i++) {
        T1F6A8[i] = (K1F6A8 * (0, 256.0f)) / ((f32)60 + (f32)(0x80 - i) * 4.0f);
    }
    for (i = 1; i < 0x10; i++) {
        T1F6A8[i] = (K1F6A8 * (0, 256.0f)) / (480.0f + (f32)(0xF - i) * 60.0f);
    }
    T1F6A8[0] = 0.0f;
}

/* Reset 3 byte-arrays in the global D struct: entries in D+0x2C40[48],
 * D+0x2C10[48], D+0x2C70[128]; if entry != 5 set it to 0 (beql 5,entry).
 * EXACT (unwrapped 2026-10-16; 50 words). gAudioContext_1fa20_a/b/c are base-0
 * placeholder externs (real symbols unknown), pinned to 0 in
 * undefined_syms_auto.txt; the ROM has lui 0 / addiu 0 for each.
 * Levers: distinct placeholder extern per loop busts the cross-loop base CSE
 * (each loop re-materializes cursor AND end as independent lui/addiu pairs);
 * loops 1-2 pointer `p < e` form keeps sltu + bnezl (no counted-conversion, no
 * unroll); loop 3 indexed `i != 0x80` exact-trip form triggers the x4 unroller
 * (byte offsets 0x2C70..73, addiu +4, bnel end-compare); `while (0) { e = X; }`
 * dead e-expr claims the EARLY ucode bit so end colors v0 / cursor v1 despite
 * cursor emitting first, and the for-comma-init `for (p = A, e = A + 0x30;...)`
 * pins the preheader schedule luiP,luiE,addiuE,addiuP (plain defs give p,e,p,e). */
extern u8 gAudioContext_1fa20_a[];
extern u8 gAudioContext_1fa20_b[];
extern u8 gAudioContext_1fa20_c[];
void AudioHeap_ResetLoadStatus(void) {
    unsigned char *e;
    unsigned char *p;

    while (0) { e = gAudioContext_1fa20_a + 0x30; }
    for (p = gAudioContext_1fa20_a, e = gAudioContext_1fa20_a + 0x30; p < e; p++) {
        if (5 != p[0x2C40]) {
            p[0x2C40] = 0;
        }
    }
    while (0) { e = gAudioContext_1fa20_b + 0x30; }
    for (p = gAudioContext_1fa20_b, e = gAudioContext_1fa20_b + 0x30; p < e; p++) {
        if (5 != p[0x2C10]) {
            p[0x2C10] = 0;
        }
    }
    {
        int i;
        for (i = 0; i != 0x80; i++) {
            if (5 != gAudioContext_1fa20_c[i + 0x2C70]) {
                gAudioContext_1fa20_c[i + 0x2C70] = 0;
            }
        }
    }
}

/* AudioHeap_DiscardFont: "reactivate records of group a0" sweep (exported, section
 * 0x34154). Same sym1255 block and 0xD0 record table as AudioSynth_SyncSampleStates
 * (shared typed alias gAudioContext_345c0_1CC98 / gl_1CC98_* types): for every record whose
 * byte +0x33 == a0, if +0x34 == 0 && +0x30 != 0 clear the top flag bit and set
 * bit 30 of the element it points to (+0x44), then call three in-unit callees
 * (sym1266 @0x3C42C, sym1267 @0x3D454, sym1268 @0x3EEF0; blank jal relocs) as
 * (rec), (rec), (&G+0x5378, rec). BYTE-EXACT 57/57 on the first compile. The old
 * NM (81.8) hand-wrote the idx += 0xD0 cursor, a cached count and the byte masks
 * off `char *g = &D_00000000`, which kept &D fold-per-use; member access through
 * the typed global gives the target's s5 base, SR-cursor-first `addu s0,s2,t6`,
 * the separate s3 = &G.tbl5378 call-arg pair and the post-call bound re-read.
 * docs/IDO_CODEGEN.md#typed-global-member-sr-cursor-first-addu-1cc98. */
void AudioHeap_DiscardFont(int a0) {
    int i;
    gl_1CC98_Rec *r;
    for (i = 0; i < gAudioContext_345c0_1CC98.count; i++) {
        r = &gAudioContext_345c0_1CC98.recs[i];
        if (r->b33 == a0) {
            if (r->b34 == 0 && r->b30 != 0) {
                r->elem->flag = 0;
                r->elem->live = 1;
            }
            CALL(Audio_NoteDisable)(r);
            CALL(Audio_AudioListRemove)(r);
            CALL(AudioSeq_AudioListPushBack)(gAudioContext_345c0_1CC98.tbl5378, r);
        }
    }
}


// AudioHeap_DiscardSequence -- record-array sweep, sibling of AudioHeap_DiscardFont:
// for i < *(s16*)(D+0x2048), records of stride 0x160 at base+0x2D00 whose
// word +0 has the sign bit set and whose byte +4 == key get a jal-0 USO
// callback with the record pointer. The 2-insn orphan at 1FBCC (hoisted
// lui v0 / lh v0,0x2048(v0) loop-bound load) was merged 2026-07-23.
// EXACT (unwrapped 2026-10-16): the callback is gl_func_00000000 (absolute 0)
// and the wrap-only record base gAudioContext_1fbcc is pinned to 0 in
// undefined_syms_auto.txt (ROM: lui s0,0 / addiu s0,s0,0).
extern int gl_func_00000000();
extern int D_00000000;
extern u8 gAudioContext_1fbcc[];
/* Post-merge body (2026-07-23): entry gate = the merged-in hoisted global
 * bound *(s16*)(D+0x2048) (folded lui/lh, scalar &D spelling), NOT arg a0;
 * byte gate polarity is == (bnel skips on !=, fires the callback on match);
 * record base = HELD &D in s0 (gAudioContext_1fbcc array extern, big offsets
 * 0x2D00/0x2D04, stride on the base) with call arg p+0x2D00; bound reloads
 * after the call only (uopt call-clobber), i++ dup'd into the likely delays. */
void AudioHeap_DiscardSequence(int key) {
    char *p;
    int i;
    i = 0;
    /* p = &gAudioContext shifted by i SequencePlayers: CTX_SEQP(p) = seqPlayers[i] */
#define CTX_SEQP(p) (((AudioContext *)(p))->seqPlayers[0])
    if (((AudioContext *)&gAudioContext)->numSequencePlayers > 0) {
        p = (char *)gAudioContext_1fbcc;
        do {
            if (CTX_SEQP(p).enabled) {
                if (CTX_SEQP(p).seqId == key) {
                    CALL(AudioSeq_SequencePlayerDisable)(&CTX_SEQP(p));
                }
            }
            i++;
            p += sizeof(SequencePlayer);
        } while (i < ((AudioContext *)&gAudioContext)->numSequencePlayers);
#undef CTX_SEQP
    }
}

void AudioHeap_WritebackDCache(KR_PARAM0(int kr_a0) KR_PARAM(int kr_a1)) {
    CALL(Audio_WritebackDCache)(KR_ARG0(kr_a0) KR_ARG(kr_a1));
}
/* AudioHeap_AllocZeroedAttemptExternal: MATCHED 2026-05-31 — byte-identical to AudioHeap_AllocAttemptExternal; applied
 * its body (init v1=0; if(D[0x2178]) v1=cb(&D+0x2178); if(!v1) v1=cb(a0,a1); return v1). */
/* 2026-05-31: BYTE-IDENTICAL to the now-100% AudioHeap_AllocAttemptExternal — applied its body. */
/* gAudioCtx for the AudioHeap pool / cache functions below (agent-c run 518): the
 * same symbol (D_00000000 via gAudioContext) and offsets as the raw spellings it
 * replaced; #undef after AudioHeap_DiscardSampleCaches. */
#define gAudioCtx (*(AudioContext *)&gAudioContext)
/* PORT (plan 18.9): the allocator wrappers below call AudioHeap_Alloc / AudioHeap_AllocZeroed
 * with the pool only; the size rides through in $a1 from their own second argument.  KR_ARG
 * passes it on the port (without it AudioHeap_Init's note table came back NULL). */
int AudioHeap_AllocZeroedAttemptExternal(int a0, int a1) {
    int v1 = 0;
    if (gAudioCtx.externalPool.startRamAddr != 0) {
        v1 = CALL(AudioHeap_AllocZeroed)(&gAudioCtx.externalPool KR_ARG(a1));
    }
    if (v1 == 0) {
        v1 = CALL(AudioHeap_AllocZeroed)(a0, a1);
    }
    return v1;
}

extern int gl_func_00000000();

/* AudioHeap_AllocAttemptExternal: boundary-corrected (orphan-fn delete+merge). The 2-word
 * orphan game_libs_func_0001FCC8 (`lui t6,0; lw t6,0x2178(t6)`) was a splat
 * mis-split of THIS function's prologue — it loads *(int*)(&D+0x2178), which the
 * C reads first (IDO emits it pre-prologue). Merged into AudioHeap_AllocAttemptExternal.s
 * (0x50 -> 0x58); the NM-wrap C already compiled to build[2:]==expected, so the
 * merge is byte-exact. */
int AudioHeap_AllocAttemptExternal(int a0, int a1) {
    int v1 = 0;
    if (gAudioCtx.externalPool.startRamAddr != 0) {
        v1 = CALL(AudioHeap_Alloc)(&gAudioCtx.externalPool KR_ARG(a1));
    }
    if (v1 == 0) {
        v1 = CALL(AudioHeap_Alloc)(a0, a1);
    }
    return v1;
}

int AudioHeap_AllocDmaMemory(int a0, int a1) {
    int v = CALL(AudioHeap_Alloc)(a0 KR_ARG(a1));
    if (v != 0) {
        CALL(AudioHeap_WritebackDCache)(v, a1);
    }
    return v;
}

int AudioHeap_AllocDmaMemoryZeroed(int a0, int a1) {
    int v = CALL(AudioHeap_AllocZeroed)(a0 KR_ARG(a1));
    if (v != 0) {
        CALL(AudioHeap_WritebackDCache)(v, a1);
    }
    return v;
}

// AudioHeap_AllocZeroed — STRUCTURAL PASS (0x130 / 76 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 7-jr USO bundle
// (named fn + 6 tiny trailing helpers) — deferred USO re-split. The
// named leading fn (~23 words, ends at 0x1FDEC) is an alloc-and-
// zero-clear helper.
//
//   void *AudioHeap_AllocZeroed(H *a0) {
//     void *p = (*alloc)(a0);             // jal 0 USO-reloc allocator
//     if (p == 0) return 0;
//     for (char *c = p; c < (char*)a0->w_4; c++)  // zero-fill region
//       *c = 0;                            //  [p .. a0->4)
//     return p;
//   }
//
// Struct-typing reference: a0 is a small descriptor whose word a0->4
//   holds the end address / size limit of the buffer to clear. The
//   allocator is a USO-relocated callback (the leading `jal 0` slot,
//   resolved at load); a0 is preserved across it via sp+0x18. The
//   trailing bundled helpers (FDF4+) are tiny arithmetic utilities
//   (16-align `(x+0xF)&~0xF` with a bounds-checked store, a
//   min/clamp, etc.) belonging to the same allocator support family
//   — left for the deferred USO re-split.
// Caps (DEFERRED): single jr $ra (the "7-jr bundle" note is STALE;
//   .s is 0x5C/23 words, ONE function). Alloc-and-zero-clear helper.
//   Real-C STRUCTURAL body below per the analysis (jal-0 USO-reloc
//   allocator, a0 preserved via sp+0x18; zero-fill [p .. a0->4)).
//   Byte-match deferred — placeholder jal-0 allocator needs USO
//   reloc infra + beql/bnel clear-loop schedule. Name pre-checked:
//   no extern reuse (collision-safe). gl_func_00000000 = canonical
//   never-defined USO placeholder for the allocator.
/* 23-insn alloc-then-zero-fill. CRACKED 2026-05-27 via goto-out lever:
 * `if (p == 0) goto out;` (instead of `return 0;`) routes the early-exit
 * through the SAME epilogue as the loop-completion path, allowing IDO to
 * emit `beq v0,$0,+0xC` directly to epilogue (with delay slot saving
 * a1=v0=0 as return value) — no intermediate `b skip; or v0,$0,$0` setup
 * needed. The shared epilogue lever (docs/IDO_CODEGEN.md
 * #feedback-ido-goto-epilogue-shared-saves-redundant-set) saves 2 insns
 * vs the if/return form. */
extern int gl_func_00000000();
void *AudioHeap_AllocZeroed(AudioAllocPool *pool KR_PARAM(unsigned int size)) {
    char *p = (char *)CALL(AudioHeap_Alloc)(pool KR_ARG(size));
    char *c;
    if (p == 0) goto out;
    for (c = p; c < (char *)pool->curRamAddr; c++) {
        *c = 0;
    }
out:
    return p;
}

/* Bump/arena allocator. aligned = (n+15) & ~15; if (arena->base + arena->size
 * < arena->cur + aligned) return 0 (overflow); else old = arena->cur;
 * arena->cur += aligned; arena->count++ (a0->0xC); return old.
 * MERGE: the success epilogue (count++; return old) was splat-split off as
 * game_libs_func_0001FE34 (UNSHARED — only this fn's `b 0x1FE34` reaches it,
 * verified); merged back here (size 0x40 -> 0x58).
 *
 * 2026-05-27: 73.09% → 89.23% via INVERTED-COND + `goto success` recipe.
 * The natural `if (overflow) return 0;` form let IDO merge both paths into
 * a `beqzl + load-hoist` tail (20 insns); the inverted `if (!overflow) {
 * a0[1] = newcur; goto success; } return 0; success: ...` shape forces
 * the target's structure (bnez + b success + separate fail jr-ra + success
 * jr-ra epi, 21 insns). 1 missing insn remains: target fills the bnez
 * delay slot with `move v1, a2` (saving cur for the later return) where
 * mine emits `nop` — IDO doesn't split cur's live range across the branch
 * because mine loads cur directly into v1 (no separate save needed).
 * The split needs cur loaded into $a2 first, then moved to $v1 — no clean
 * C lever (verified-ineffective: register-asm rejected by IDO; multi-decl
 * cur_ret CSE-folds; aliased-base loads). Last 1-insn diff is permuter-
 * class.
 *
 * INCLUDE_ASM remains the build path (function not yet byte-exact). */
/* Bump/arena allocator. aligned = (n+15) & ~15; limit = arena->base(a0[0]) +
 * arena->size(a0[2]); newcur = arena->cur(a0[1]) + aligned; if (limit < newcur)
 * return 0 (overflow); else old = arena->cur; arena->cur = old + aligned;
 * arena->count(a0[3])++; return old.
 *
 * 2026-06-25: CRACKED to byte-exact (fuzzy=100.000, 22/22 words). The residual
 * register-allocation cascade (saved-cur landing in $t0 instead of $v1, and the
 * limit/newcur transients in $a3/$t1 instead of $t8/$t9) was driven by the
 * named-local form of the overflow test. Folding the comparison inline --
 * `if ((unsigned)(a0[0]+a0[2]) >= (unsigned)(a0[1]+aligned))` -- removes the
 * extra candidate live ranges so IDO colors the transients from the top of the
 * temp file ($t8/$t9) and splits saved-cur's live range across the branch into
 * the return-class register $v1 (the `move v1,a2` delay-slot fill). Keeping the
 * sum operands in source order (a0[0] then a0[2]) reproduces `lw t6,0(a0); lw
 * t7,8(a0)`. The dead `goto success; if (!cur) {}` tail preserves the inverted
 * branch shape (bne + b success + separate fail jr-ra). */
void *AudioHeap_Alloc(AudioAllocPool *pool, unsigned int n) {
  unsigned int aligned = (n + 15) & (~15);
  void *new_var;
  unsigned int cur = (unsigned int)pool->curRamAddr;
  new_var = (void *) cur;
  if ((unsigned int)(pool->startRamAddr + pool->size) >= (unsigned int)(pool->curRamAddr + aligned))
  {
    pool->curRamAddr = (u8 *)(cur + aligned);
    goto success;
    if (!cur)
    {
    }
  }
  return 0;
  success:
  pool->numEntries += 1;
  return new_var;
}

/* 16-byte-align builder: a0[0]=a0[1]=(a1+0xF)&~0xF; a0[2]=a2-(a1&0xF); a0[3]=0.
 * LANDED fuzzy=100. The previously-documented 2-insn positional swap (and/subu
 * scheduling) closed naturally without the historical INSN_PATCH bridge —
 * INSN_PATCH was REMOVED 2026-05-23 as match-faking and the function still
 * matches; the scheduling difference apparently resolved via incremental
 * codegen changes upstream. */
void AudioHeap_InitPool(AudioAllocPool *pool, int a1, int a2) {
    int up = (a1 + 0xF) & ~0xF;
    pool->startRamAddr = (u8 *)up;
    pool->curRamAddr = (u8 *)up;
    pool->size = a2 - (a1 & 0xF);
    pool->numEntries = 0;
}

void AudioHeap_InitPersistentCache(AudioPersistentCache *cache) {
    cache->pool.numEntries = 0;
    cache->numEntries = 0;
    cache->pool.curRamAddr = cache->pool.startRamAddr;
}

/* 97.08% NM. 12-insn 8-store struct init with 2-reg-rename diff (-1 const
 * lands in $a1 vs target's $v1; sum lands in $v1 vs target's $t7).
 *
 * 2026-05-27 NEGATIVE: tried inlining the `sum` computation
 * (`*(int*)(a0+0x20) = v + *(int*)(a0+0xC);` directly, no named local) —
 * STANDALONE compile produces byte-exact target emit (sum→$t7, -1→$v1),
 * but the in-tree game_libs_post.c compile still emits sum→$v1, -1→$a1.
 * Documented TU-context-sensitive-scheduling cap per
 * docs/IDO_CODEGEN.md#feedback-ido-tu-context-sensitive-scheduling — the
 * surrounding TU's allocator state differs from isolated compile.
 * Permuter would need to be run in-tree to crack. */
/* 100% byte-exact. Struct init: caches v=*(a0+4), zeros 0x10/0x0, computes
 * sum=v+*(a0+0xC) into *(a0+0x20), -1 into the two shorts, stores v at 0x8/0x14.
 *
 * Crack (operand-order + regalloc, 0 relocs => landable):
 *   - INLINE-transient sum (no named `sum` local) is required to land the sum
 *     in $t7 and the -1 const in $v1 (a named `int sum` pulls both to $v1/$a1).
 *   - For the addu operand order, the inline binary add `v + *(a0+0xC)` emits
 *     `addu $t7,$t6,$v0` (later-offset load $t6 becomes $rs). Target wants
 *     `addu $t7,$v0,$t6` ($v0 first). The store-then-`+=` accumulator form
 *     (`*(a0+0x20)=v; *(a0+0x20)+= *(a0+0xC);`) holds $v0 as the accumulator
 *     base so CSE re-uses the just-stored $v0 as $rs -> `addu $t7,$v0,$t6`,
 *     WHILE keeping the transient-temp ($t7) + $v1-const allocation. */
void AudioHeap_InitTemporaryCache(AudioTemporaryCache *cache) {
    u8 *v = cache->pool.startRamAddr;
    cache->pool.numEntries = 0;
    cache->nextSide = 0;
    cache->entries[1].ramAddr = v;
    cache->entries[1].ramAddr += cache->pool.size;
    cache->entries[0].id = -1;
    cache->entries[1].id = -1;
    cache->pool.curRamAddr = v;
    cache->entries[0].ramAddr = v;
}

void AudioHeap_ResetPool(AudioAllocPool *pool) {
    pool->curRamAddr = pool->startRamAddr;
    pool->numEntries = 0;
}

// AudioHeap_InitMainPools — STRUCTURAL PASS (0x6C / 27 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A two-step subsystem register/install helper.
//
//   void AudioHeap_InitMainPools(int arg) {
//     (*reg1)(&D_2188, &D_0, arg);          // jal 0 USO-reloc
//     int g = *(int*)(&D_0 + 4);             // global ptr field
//     (*reg2)(&D_2168, &D_0 + arg, g - arg); // jal 0 USO-reloc
//     *(int*)(&D_0 + 0x2178) = 0;            // reset state flag
//   }
//
// Struct-typing reference: &D_2188 and &D_2168 are fixed
//   descriptor/format blobs (passed as the first arg to two distinct
//   USO-relocated registration routines, the `jal 0` slots resolved
//   at load). Word &D_0+0x4 is a global end/extent pointer; the
//   second call receives (base + arg) and the span (global - arg).
//   Word &D_0+0x2178 is a subsystem state flag cleared on completion.
//   This is the "install/register" entry of the same game_libs
//   support family as the AudioHeap_AllocZeroed allocator helper.
// Caps (DEFERRED): single jr $ra. Two-step subsystem
//   register/install helper (same support family as the
//   AudioHeap_AllocZeroed allocator). Real-C STRUCTURAL body below per
//   the analysis (two jal-0 USO-reloc registration calls with fixed
//   &D_2188 / &D_2168 descriptor blobs, then reset state flag
//   &D_0+0x2178). Byte-match deferred — placeholder jal-0 calls
//   need USO reloc infra. Name pre-checked: no extern reuse
//   (collision-safe). gl_func_00000000 = canonical never-defined
//   USO placeholder for the registration routines.
extern int gl_func_00000000();
extern int D_00000000;
/* Byte-exact: inlining the global load `*(int*)(D+4)` into the 2nd call's arg
 * (vs a named `int g` local) allocates it to $t7 (not $v0) to match. The
 * gl_func_00000000 calls are jal-0 placeholders = correct ROM bytes; no episode. */
void AudioHeap_InitMainPools(int arg) {
    /* OoT: InitPool(&initPool, audioHeap, initPoolSize);
     *      InitPool(&miscPool, audioHeap + initPoolSize, heapSize - initPoolSize);
     *      unusedPool.start = NULL. Three objects: gAudioContext (Sym 1255),
     *      gAudioHeap (Sym 1283), gAudioHeapInitSizes (Sym 1284, +4 = heapSize). */
    AudioContext *ctx = (AudioContext *)&gAudioContext;
    char *heap = (char *)&gAudioHeap;
    char *sizes = (char *)&gAudioHeapInitSizes;
    CALL(AudioHeap_InitPool)(&ctx->initPool, heap, arg);
    CALL(AudioHeap_InitPool)(&ctx->sessionPool, heap + arg, ((AudioHeapInitSizes *)sizes)->heapSize - arg);

    ctx->externalPool.startRamAddr = 0;
}

// AudioHeap_InitSessionPools -- report/dump-state helper (sibling of
// AudioHeap_InitMainPools): stash *(D+0x2168) at D+0x216C, then four calls to the
// printf-like USO reporter (jal 0 placeholder) with descriptor blobs
// D+0x2168 / 0x2198 / 0x2168 / 0x21C8 and arg[0] / arg[3]. The 3-insn orphan
// at 1FF28 (hoisted lui/addiu v0 + lw t6,0x2168(v0)) was merged 2026-07-23.
// EXACT (unwrapped 2026-10-16): every reloc is gl_func_00000000 /
// D_00000000, both absolute 0, so the default build links to the ROM bytes.
extern int gl_func_00000000();
extern int D_00000000;
/* Post-merge body (2026-07-23): the head store's source is the merged-in
 * hoisted load *(D+0x2168) (was extern D_00000001 pre-merge). Same
 * formulation as sibling 1FFB8. */
void AudioHeap_InitSessionPools(AudioSessionPoolSplit *split) {
    AudioContext *ctx = (AudioContext *)&gAudioContext;
    int r;
    ctx->sessionPool.curRamAddr = ctx->sessionPool.startRamAddr;
    r = CALL(AudioHeap_Alloc)(&ctx->sessionPool, split->miscPoolSize);
    r = CALL(AudioHeap_InitPool)(&ctx->miscPool, r, split->miscPoolSize);
    r = CALL(AudioHeap_Alloc)(&ctx->sessionPool, split->cachePoolSize);
    CALL(AudioHeap_InitPool)(&ctx->cachePool, r, split->cachePoolSize);
}


// AudioHeap_InitCachePools -- twin of AudioHeap_InitSessionPools with another
// descriptor set: stash *(D+0x21C8) at D+0x21CC, then four chained reporter
// calls (D+0x21C8 / 0x21D8 / 0x21C8 / 0x21E8, values arg[0] / arg[1]).
// Orphan 3-insn head merged 2026-07-23.
// EXACT (unwrapped 2026-10-16): the reporter is called through the blank
// alias gl_func_0001CA10_1FFAC (= 0 in undefined_syms_auto.txt). The ROM word
// is `jal 0`; calling gl_func_0001CA10 directly would link its real in-unit
// address (0x1CA10) into the jal and break cmp.
extern int gl_func_0001CA10_1FFAC();
void AudioHeap_InitCachePools(AudioCachePoolSplit *split) {
    AudioContext *ctx = (AudioContext *)&gAudioContext;
    int v;
    ctx->cachePool.curRamAddr = ctx->cachePool.startRamAddr;
    v = XCALL(gl_func_0001CA10_1FFAC, AudioHeap_Alloc)(&ctx->cachePool, split->persistentCommonPoolSize);
    v = XCALL(gl_func_0001CA10_1FFAC, AudioHeap_InitPool)(&ctx->persistentCommonPool, v, split->persistentCommonPoolSize);
    v = XCALL(gl_func_0001CA10_1FFAC, AudioHeap_Alloc)(&ctx->cachePool, split->temporaryCommonPoolSize);
    XCALL(gl_func_0001CA10_1FFAC, AudioHeap_InitPool)(&ctx->temporaryCommonPool, v, split->temporaryCommonPoolSize);
}


// AudioHeap_InitPersistentPoolsAndCaches -- "dump this object" report helper, fullest
// member of the gl_func_0001FF28 family: stash *(D+0x21D8) at D+0x21DC, then
// label/value reporter pairs (D+0x21D8 then D+0x21FC / 0x230C / 0x241C) fed
// from obj[0..2], chaining the reporter's return value as arg1 of each value
// line, then three footer lines (D+0x21F8 / 0x2308 / 0x2418). The reporter is
// the USO placeholder gl_func_00000000. Orphan 3-insn head merged 2026-07-23.
// EXACT (unwrapped 2026-10-16): every reloc is gl_func_00000000 /
// D_00000000, both absolute 0.
extern int gl_func_00000000();
extern int D_00000000;
/* Post-merge body (2026-07-23): head store sources the merged-in hoisted
 * load *(D+0x21D8) (was `(int)obj`); label/value call pairs chain the
 * reporter's return value as arg1 of each value line (target's
 * `move a1,v0` + delay-slot lw a2), exactly the 1FF28/1FFAC shape. */
void AudioHeap_InitPersistentPoolsAndCaches(AudioCommonPoolSplit *split) {
    AudioContext *ctx = (AudioContext *)&gAudioContext;
    int r;
    ctx->persistentCommonPool.curRamAddr = ctx->persistentCommonPool.startRamAddr;
    r = CALL(AudioHeap_Alloc)(&ctx->persistentCommonPool, split->seqCacheSize);
    r = CALL(AudioHeap_InitPool)(&ctx->seqCache.persistent.pool, r, split->seqCacheSize);
    r = CALL(AudioHeap_Alloc)(&ctx->persistentCommonPool, split->fontCacheSize);
    r = CALL(AudioHeap_InitPool)(&ctx->fontCache.persistent.pool, r, split->fontCacheSize);
    r = CALL(AudioHeap_Alloc)(&ctx->persistentCommonPool, split->sampleBankCacheSize);
    r = CALL(AudioHeap_InitPool)(&ctx->sampleBankCache.persistent.pool, r, split->sampleBankCacheSize);
    CALL(AudioHeap_InitPersistentCache)(&ctx->seqCache.persistent);
    CALL(AudioHeap_InitPersistentCache)(&ctx->fontCache.persistent);
    CALL(AudioHeap_InitPersistentCache)(&ctx->sampleBankCache.persistent);
}


// AudioHeap_InitTemporaryPoolsAndCaches -- twin of AudioHeap_InitPersistentPoolsAndCaches with another
// descriptor set: stash *(D+0x21E8) at D+0x21EC, label/value reporter pairs
// (D+0x21E8 then D+0x22D0 / 0x23E0 / 0x24F0) fed from obj[0..2], then footer
// lines D+0x22CC / 0x23DC / 0x24EC. Orphan 3-insn head merged 2026-07-23.
// EXACT (unwrapped 2026-10-16): every reloc is gl_func_00000000 /
// D_00000000, both absolute 0.
extern int gl_func_00000000();
extern int D_00000000;
/* Post-merge body (2026-07-23): head store sources the merged-in hoisted
 * load *(D+0x21E8); chained r-return label/value pairs, twin of 20030. */
void AudioHeap_InitTemporaryPoolsAndCaches(AudioCommonPoolSplit *split) {
    AudioContext *ctx = (AudioContext *)&gAudioContext;
    int r;
    ctx->temporaryCommonPool.curRamAddr = ctx->temporaryCommonPool.startRamAddr;
    r = CALL(AudioHeap_Alloc)(&ctx->temporaryCommonPool, split->seqCacheSize);
    r = CALL(AudioHeap_InitPool)(&ctx->seqCache.temporary.pool, r, split->seqCacheSize);
    r = CALL(AudioHeap_Alloc)(&ctx->temporaryCommonPool, split->fontCacheSize);
    r = CALL(AudioHeap_InitPool)(&ctx->fontCache.temporary.pool, r, split->fontCacheSize);
    r = CALL(AudioHeap_Alloc)(&ctx->temporaryCommonPool, split->sampleBankCacheSize);
    r = CALL(AudioHeap_InitPool)(&ctx->sampleBankCache.temporary.pool, r, split->sampleBankCacheSize);
    CALL(AudioHeap_InitTemporaryCache)(&ctx->seqCache.temporary);
    CALL(AudioHeap_InitTemporaryCache)(&ctx->fontCache.temporary);
    CALL(AudioHeap_InitTemporaryCache)(&ctx->sampleBankCache.temporary);
}

// AudioHeap_AllocCached -- double-buffered pool allocator (0x704, 449 insns), EXACT (agent-c run 181, below).
// mode 0/1/2 picks a Pool (sym1255 +0x21F8 / 0x2308 / 0x2418, stride 0x110) and a u8
// state table (+0x2C70 / 0x2C40 / 0x2C10). op != 0: allocate from the pool's arena
// (blank callee on &pool->p4), record {ptr, size, tag} in ent[cur++]; on failure with
// op == 2 retry with op = 0. op == 0: pick which of the two sub-buffer entries
// (pool->sub.ent[0/1], tags at +0xF2/+0xFE) to recycle from the tag states (4 = check
// the 0xD0 recs table at +0x2CFC, 2 = check the 0x160 objs at +0x2D00 / the recs table,
// 3 = stale), release the old tag (tbl[tag] = 0, mode-0 baked jal 0x34238 / mode-1
// blank), carve the block from the front (ent 0) or the 16-aligned back (ent 1) of the
// sub arena and flip sub.cur.
// Rewrite 2026-10-15 (agent-c run 64): 50.1 -> 94.3 (objdiff). Same levers as 21498: typed view
// with plain loops; cfg/tbl are maybe-uninitialised (switch with no default) so they are
// homed (0x4C / 0x30) and reloaded at entry; decl order cfg,k,v,a,r,st0,st1,sub,tbl
// reproduces every home and spill slot (st0/st1 u8 homes 0x3B/0x3A, sub/r spills
// 0x28/0x24). The sub-cur join value is per-predecessor (`sub->cur = 0; v = 0;`).
// RESIDUAL: (1) the st0 read: target tests `lh 242(cfg)` then re-reads `lh 30(sub)` in
// the taken arm with `addiu a2,a3,212` in both delay slots; this if/else CSEs the second
// load (t-regs of the first half shift by one). A ternary on sub
// (`st0 = (sub->ent[0].hA == -1) ? 0 : tbl[...]`) fixes the registers and leaves only an
// `or t3,zero` / `addiu a2` swap, but objdiff scores it 94.31 vs 94.33, so it is not used.
// (2) `v = 1` stores/compares reuse the hoisted t1 = 1 web (target materialises
// `addiu v0,zero,1` and `addiu at,zero,1` for switch(sub->cur) case 1); unsigned v /
// unsigned cur / 1U did not split it. (3) r (= &cfg->sub.base) colours v1, target v0.
// (4) tail ent[v] index: target multu by the ra = 12 web, build uses the shift chain.
// agent-c run 153 (+0.07): the mode switch arms are cfg-then-tbl on SEPARATE lines (target `lui a3; lui t2;
// addiu a3; b; addiu t2`), and the two r[0] + r[2] sums are written r[2] + r[0] (load order mirrors).
// (5) constant-first operand order on the 3/2/1 compares (`bne v0,t5`), not reproduced
// by `3 == a`. (6) the alloc tail stores hA before w4 with one fewer reload.
// agent-c run 181: EXACT. This is OoT AudioHeap_AllocCached (references/oot heap.c), an older revision without
// the temporary-pool size check and the sample-bank discards, transcribed with OoT's types and control flow
// (else-if side chain, `goto done` / `if (0) { fail: }`, switch on nextSide read through the cache, the
// CACHE_EITHER self tail call that uopt turns into the branch back to the top): 97.94 -> 99.11. The last
// swap (`or t3,zero` before the bne, `addiu a2` in its delay slot) is loadStatusEntry0 written as
// `= 0; if (id == -1) {} else { = load; }` instead of the ternary: 0 hoisted, both arms kept -> 100.
typedef struct { u8 *ramAddr; u32 size; s16 tableType; s16 id; } gl_201B8_Ent;
typedef struct { u8 *start; u8 *cur; s32 size; s32 numEntries; } gl_201B8_APool;
typedef struct { u32 nextSide; gl_201B8_APool pool; gl_201B8_Ent entries[2]; } gl_201B8_TCache;
typedef struct { u32 numEntries; gl_201B8_APool pool; gl_201B8_Ent entries[16]; } gl_201B8_PCache;
typedef struct { gl_201B8_PCache persistent; gl_201B8_TCache temporary; u8 pad[16]; } gl_201B8_Cache;
typedef struct { unsigned flag:1, rest:31; unsigned char b4; char p5[0x160 - 5]; } gl_201B8_Obj;
typedef struct {
    char p0[0x2048];
    short n2048;
    char p204A[0x2070 - 0x204A];
    int count;
    char p2074[0x21F8 - 0x2074];
    gl_201B8_Cache seqCache;
    gl_201B8_Cache fontCache;
    gl_201B8_Cache sampleCache;
    char p2528[0x2C10 - 0x2528];
    u8 sampleLS[0x30];
    u8 fontLS[0x30];
    u8 seqLS[0x30];
    char p2CA0[0x2CFC - 0x2CA0];
    gl_1CC98_Rec *recs;
    gl_201B8_Obj objs[8];
} gl_201B8_GS;
extern gl_201B8_GS gAudioContext_345c0_201B8;
#define G gAudioContext_345c0_201B8
extern void gl_ref_00034238();
extern void gl_func_00000000_201B8v();

int AudioHeap_AllocCached(s32 tableType, s32 size, s32 cache, s32 id) {
    gl_201B8_Cache *loadedCache;
    gl_201B8_TCache *temporaryCache;
    gl_201B8_APool *temporaryPool;
    void *persistentRamAddr;
    void *temporaryRamAddr;
    u8 loadStatusEntry0;
    u8 loadStatusEntry1;
    s32 i;
    u8 *loadStatus;
    

    switch (tableType) {
        case 0:
            loadedCache = &G.seqCache;
            loadStatus = G.seqLS;
            break;
        case 1:
            loadedCache = &G.fontCache;
            loadStatus = G.fontLS;
            break;
        case 2:
            loadedCache = &G.sampleCache;
            loadStatus = G.sampleLS;
            break;
    }

    if (cache == 0) {
        temporaryCache = &loadedCache->temporary;
        temporaryPool = &temporaryCache->pool;

        loadStatusEntry0 = 0;
        if (temporaryCache->entries[0].id == -1) {
        } else {
            loadStatusEntry0 = loadStatus[temporaryCache->entries[0].id];
        }
        loadStatusEntry1 =
            (temporaryCache->entries[1].id == -1) ? 0 : loadStatus[temporaryCache->entries[1].id];

        if (tableType == 1) {
            if (loadStatusEntry0 == 4) {
                for (i = 0; i < G.count; i++) {
                    if (G.recs[i].b33 == temporaryCache->entries[0].id && G.recs[i].e.flag) {
                        break;
                    }
                }
                if (i == G.count) {
                    CALL(AudioLoad_SetFontLoadStatus)(temporaryCache->entries[0].id, 3);
                    loadStatusEntry0 = 3;
                }
            }
            if (loadStatusEntry1 == 4) {
                for (i = 0; i < G.count; i++) {
                    if (G.recs[i].b33 == temporaryCache->entries[1].id && G.recs[i].e.flag) {
                        break;
                    }
                }
                if (i == G.count) {
                    CALL(AudioLoad_SetFontLoadStatus)(temporaryCache->entries[1].id, 3);
                    loadStatusEntry1 = 3;
                }
            }
        }

        if (loadStatusEntry0 == 0) {
            temporaryCache->nextSide = 0;
        } else if (loadStatusEntry1 == 0) {
            temporaryCache->nextSide = 1;
        } else if (loadStatusEntry0 == 3 && loadStatusEntry1 == 3) {
        } else if (loadStatusEntry0 == 3) {
            temporaryCache->nextSide = 0;
        } else if (loadStatusEntry1 == 3) {
            temporaryCache->nextSide = 1;
        } else {
            if (tableType == 0) {
                if (loadStatusEntry0 == 2) {
                    for (i = 0; i < G.n2048; i++) {
                        if (G.objs[i].flag && G.objs[i].b4 == temporaryCache->entries[0].id) {
                            break;
                        }
                    }
                    if (i == G.n2048) {
                        temporaryCache->nextSide = 0;
                        goto done;
                    }
                }
                if (loadStatusEntry1 == 2) {
                    for (i = 0; i < G.n2048; i++) {
                        if (G.objs[i].flag && G.objs[i].b4 == temporaryCache->entries[1].id) {
                            break;
                        }
                    }
                    if (i == G.n2048) {
                        temporaryCache->nextSide = 1;
                        goto done;
                    }
                }
            } else if (tableType == 1) {
                if (loadStatusEntry0 == 2) {
                    for (i = 0; i < G.count; i++) {
                        if (G.recs[i].b33 == temporaryCache->entries[0].id && G.recs[i].e.flag) {
                            break;
                        }
                    }
                    if (i == G.count) {
                        temporaryCache->nextSide = 0;
                        goto done;
                    }
                }
                if (loadStatusEntry1 == 2) {
                    for (i = 0; i < G.count; i++) {
                        if (G.recs[i].b33 == temporaryCache->entries[1].id && G.recs[i].e.flag) {
                            break;
                        }
                    }
                    if (i == G.count) {
                        temporaryCache->nextSide = 1;
                        goto done;
                    }
                }
            }

            if (temporaryCache->nextSide == 0) {
                if (loadStatusEntry0 == 1) {
                    if (loadStatusEntry1 == 1) {
                        goto fail;
                    }
                    temporaryCache->nextSide = 1;
                }
            } else {
                if (loadStatusEntry1 == 1) {
                    if (loadStatusEntry0 == 1) {
                        goto fail;
                    }
                    temporaryCache->nextSide = 0;
                }
            }

            if (0) {
            fail:
                return 0;
            }
        }
    done:
        if (temporaryCache->entries[temporaryCache->nextSide].id != -1) {
            loadStatus[temporaryCache->entries[temporaryCache->nextSide].id] = 0;
            if (tableType == 1) {
                CALL(AudioHeap_DiscardFont)(temporaryCache->entries[temporaryCache->nextSide].id);
            }
        }
        switch (temporaryCache->nextSide) {
            case 0:
                temporaryCache->entries[0].ramAddr = temporaryPool->start;
                temporaryCache->entries[0].id = id;
                temporaryCache->entries[0].size = size;
                temporaryPool->cur = temporaryPool->start + size;

                if (temporaryCache->entries[1].id != -1 &&
                    temporaryCache->entries[1].ramAddr < temporaryPool->cur) {
                    loadStatus[temporaryCache->entries[1].id] = 0;
                    switch (tableType) {
                        case 0:
                            gl_ref_00034238((s32)temporaryCache->entries[1].id);
                            break;
                        case 1:
                            XCALL(gl_func_00000000_201B8v, AudioHeap_DiscardFont)((s32)temporaryCache->entries[1].id);
                            break;
                    }
                    temporaryCache->entries[1].id = -1;
                    temporaryCache->entries[1].ramAddr = temporaryPool->start + temporaryPool->size;
                }
                temporaryRamAddr = temporaryCache->entries[0].ramAddr;
                break;

            case 1:
                temporaryCache->entries[1].ramAddr =
                    (u8 *)((u32)(temporaryPool->start + temporaryPool->size - size) & ~0xF);
                temporaryCache->entries[1].id = id;
                temporaryCache->entries[1].size = size;
                if (temporaryCache->entries[0].id != -1 &&
                    temporaryCache->entries[1].ramAddr < temporaryPool->cur) {
                    loadStatus[temporaryCache->entries[0].id] = 0;
                    switch (tableType) {
                        case 0:
                            gl_ref_00034238(temporaryCache->entries[0].id);
                            break;
                        case 1:
                            XCALL(gl_func_00000000_201B8v, AudioHeap_DiscardFont)(temporaryCache->entries[0].id);
                            break;
                    }
                    temporaryCache->entries[0].id = -1;
                    temporaryPool->cur = temporaryPool->start;
                }
                temporaryRamAddr = temporaryCache->entries[1].ramAddr;
                break;

            default:
                return 0;
        }

        temporaryCache->nextSide ^= 1;
        return (int)temporaryRamAddr;
    }

    persistentRamAddr = (void *)CALL(AudioHeap_Alloc)(&loadedCache->persistent.pool, size);
    loadedCache->persistent.entries[loadedCache->persistent.numEntries].ramAddr = persistentRamAddr;

    if (persistentRamAddr == NULL) {
        switch (cache) {
            case 2:
                return AudioHeap_AllocCached(tableType, size, 0, id);
            case 0:
            case 1:
                return 0;
        }
    }

    loadedCache->persistent.entries[loadedCache->persistent.numEntries].id = id;
    loadedCache->persistent.entries[loadedCache->persistent.numEntries].size = size;

    return (int)loadedCache->persistent.entries[loadedCache->persistent.numEntries++].ramAddr;
}
#undef G

/* AudioHeap_SearchCaches: 22-insn 3-arg guard/dispatch.
 *   r = gl_func_00000000(a0, a2);
 *   if (r != 0) return r;
 *   if (a1 == 3) return 0;
 *   return gl_func_00034F80(a0, a1, a2);   // jal in-segment 0x34F80
 * args spilled to sp at entry; reloaded on each path. */
extern int gl_func_00000000();
extern int gl_func_00034F80();
int AudioHeap_SearchCaches(int a0, int a1, int a2) {
    int r = CALL(AudioHeap_SearchPermanentCache)(a0, a2);
    if (r != 0) {
        return r;
    }
    if (a1 == 3) {
        return 0;
    }
    return gl_func_00034F80(a0, a1, a2);
}

/* AudioHeap_SearchRegularCaches (0x10C, 67 words, BYTE-EXACT 2026-09-06 agent-g): per-mode record lookup.
 * switch(mode) picks the per-mode table (D+0x21F8 / 0x2308 / 0x2418; the missing default
 * reads base's uninitialised frame home at sp+0x18 -- decl order `i, base, v1, t` maps it
 * there). flag==0: probe the sub-record at base+0xD4 (key at +0x1E -> set +0 = 1, return
 * +0x14; key at +0x2A -> set +0 = 0, return +0x20). Otherwise scan records of stride 12
 * from base for key == rec->0x1E, returning rec->0x14; on a miss with flag == 2 fall back
 * to AudioHeap_SearchCaches(mode, 0, key) and RETURN ITS VALUE (the USO TextReloc at section
 * 0x3506C names symval 0x34F28 = 208BC; the ROM word is the blank load-time jal, so the
 * call is spelled through the gl_func_00000000 placeholder like 31D70's; the old wrap's
 * self-recursion made IDO's f_tail_recursion turn the call into a loop).
 * Loop kit: the target reloads the count every iteration through a SECOND pointer ($a0)
 * while the pre-test reads it through `base` ($a1). Read the pre-test as `*(int *)base` and
 * the do-while bound through a distinct struct-typed copy `t->count`; uopt then treats the
 * in-loop load as non-redundant and leaves it in the loop (a for-loop / same-pointer
 * do-while gets the count hoisted into $a0, 62 words). See docs/IDO_CODEGEN.md
 * #distinct-pointer-copy-keeps-loop-bound-reload-20914. */
typedef struct { int count; } Gl20914Tbl;
int AudioHeap_SearchRegularCaches(int mode, int flag, int key) {
    int i;
    char *base;
    char *v1;
    AudioPersistentCache *t;

    switch (mode) {
    case 0:  base = (char *)&((AudioContext *)&gAudioContext)->seqCache; break;
    case 1:  base = (char *)&((AudioContext *)&gAudioContext)->fontCache; break;
    case 2:  base = (char *)&((AudioContext *)&gAudioContext)->sampleBankCache; break;
    }
#define TMP ((AudioTemporaryCache *)v1)
    v1 = (char *)&((AudioCache *)base)->temporary;
    if (flag == 0) {
        if (key == TMP->entries[0].id) {
            TMP->nextSide = 1;
            return *(int *)&TMP->entries[0].ramAddr;
        }
        if (key == TMP->entries[1].id) {
            TMP->nextSide = 0;
            return *(int *)&TMP->entries[1].ramAddr;
        }
        return 0;
    }
#undef TMP
    t = (AudioPersistentCache *)base;
    i = 0;
    if (t->numEntries != 0) {
        /* v1 walks the persistent entries: ((AudioPersistentCache *)v1)->entries[0] = entries[i] */
        v1 = base;
        do {
            if (key == ((AudioPersistentCache *)v1)->entries[0].id) {
                return *(int *)&((AudioPersistentCache *)v1)->entries[0].ramAddr;
            }
            i++;
            v1 += sizeof(AudioCacheEntry);
        } while ((unsigned)i < t->numEntries);
    }
    if (flag == 2) {
        return CALL(AudioHeap_SearchCaches)(mode, 0, key);   /* blank load-time jal; callee = AudioHeap_SearchCaches */
    }
    return 0;
}


/* AudioHeap_CalcFilterCoefs (0x3D4, 245 words, BYTE-EXACT 2026-09-05): hoisted-head
 * orphan merge -- the 0x8 "AudioHeap_CalcFilterCoefs" (lui at; lwc1 f0,0xE78(at), no
 * jr ra) + the 0x3CC "gl_func_00020A28" body are ONE function; bootup.uso's Sym
 * table exports 0x3508C (= 20A20), not 20A28 (docs/MATCHING_WORKFLOW.md
 * #uso-sym-export-oracle-orphan-sweep-arcproc-f48). The head is the import-base
 * float load k = D+0xE78 that 7.1 -O2 schedules above `addiu sp`. The old
 * "CALLER-SET $f0 permanent cap" verdict was this hoisted load.
 *
 * What it does: a 2x8 float linear-recurrence table packed to u16. Seeds
 * v[0]=y*k, v[1]=y*x*k, v[8]=x*k, v[9]=(x*x+y)*k, then for i=2..7 the recurrence
 * v[i] = y*v[i-2] + x*v[i-1] (both rows) -- but the original stores the recurrence
 * terms to out[i] / out[i+8] (a shipped bug: the second loop overwrites every
 * out[] with (u16)v[], so v[2..7]/v[10..15] are read uninitialised). Reproduced
 * as written: the first loop MUST store to out[], not v[].
 *
 * Shape notes (docs/IDO_CODEGEN.md #recurrence-pack-unroll-budget-20A20):
 *  - both loops INDEX form. Loop 2 (16 trips) is unrolled x4 by IDO = the
 *    bne/addiu v0,sp,76 tail; loop 1 (6 trips) stays rolled ONLY because loop 2
 *    consumed the per-function unroll budget -- with loop 2 as a pointer loop,
 *    loop 1 unrolls fully (637 words).
 *  - `y * v[i-2] + v[i-1] * x` = target mul/add operand order (loads-first
 *    canonicalisation flips a leading inline-load operand; k is a hoisted leaf).
 *  - frame 0x50 = k home 0x4C, v 0x0C, i home + 8 unroll slot below; any extra
 *    named local (p/q/end) costs a home (+8/+16).
 *  - k is spelled `*(float *)((char *)&D_00000000 + 0xE78)` (arcproc F48 form),
 *    NOT a `D_00000E78 = 0xE78` alias: the alias leaves the lwc1 %lo addend 0 in
 *    the .o (only the link bakes 0xE78) and the land script's reloc-blind
 *    byte_verify of build/.o vs expected/.o would fail; the inline addend bakes
 *    0xE78 into the .o -> 245/245 words byte-exact against expected/. */
void AudioHeap_CalcFilterCoefs(float x, float y, u16 *out) {
    float k;
    float v[16];
    int i;

    k = *(float *)(GL_RODATA(0xE78));
    v[0] = y * k;
    v[8] = x * k;
    v[1] = y * x * k;
    v[9] = (x * x + y) * k;
    for (i = 2; i < 8; i++) {
        out[i] = (u32)(y * v[i - 2] + v[i - 1] * x);
        out[i + 8] = (u32)(y * v[i + 6] + v[i + 7] * x);
    }
    for (i = 0; i < 16; i++) {
        out[i] = (u32)v[i];
    }
}

/* Short-array zeroing loop (8 shorts, 4/iter). NATURAL CEILING: register-
 * exact from C; IDO fills the loop-setup delay differently (li a0,8 vs
 * move v0,0 ordering) — isolated-vs-full-TU scheduling swap. Was
 * previously closed via 2-insn INSN_PATCH — REMOVED 2026-05-23 as
 * match-faking (per feedback_no_instruction_forcing_matches_policy). */
void AudioHeap_ClearFilter(short *a0) {
 do { int i = 0; short *p = a0; do {
      i += 4;
      p[1] = 0;
      p[2] = 0;
      p[3] = 0;
      p += 4;
      p[-4] = 0;
    }
    while (i != 8);
  }
  while (0);
}

/* AudioHeap_LoadLowPassFilter: copies record a1 (8 shorts, 16 bytes) of the
 * halfword table at &D (reloc-blind base, addend 0) into a0. Callee of
 * AudioHeap_LoadFilter (blank in-module jal). Byte-exact recipe (2026-09-06):
 * the record address must be spelled with a SHIFT (`(short *)&D + (a1 << 3)`,
 * a uopt-merged shift consumes temp $t6 so the live temps start at $t7), and
 * the copy must be the hand-walked 4-per-iteration do/while with `i`
 * DECLARED FIRST (i -> $v0, p -> $v1, s -> $a2); the natural
 * `for (i < 8) a0[i] = s[i]` on a `* 16` address emits the same 21 words
 * one temp register lower. Source-line tie-breaks (#same-line-brace-*):
 * the three inits and the `do {` must share ONE line -- `li a0,8` belongs
 * to the loop-header line and must schedule before `or v0,zero,zero`
 * (i = 0); inits on separate lines swap `or v1,a0` above `addiu t8`.
 * See docs/IDO_CODEGEN.md #shift-merge-phantom-temp-copy-loop-20e24. */
void AudioHeap_LoadLowPassFilter(short *a0, int a1) {
    int i = 0; short *p = a0; short *s = (short *)&D_00000000 + (a1 << 3); do {
        i += 4;
        p[0] = s[0];
        p[1] = s[1];
        p[2] = s[2];
        p[3] = s[3];
        p += 4;
        s += 4;
    } while (i != 8);
}


/* AudioHeap_LoadHighPassFilter: copies record a1-1 (8 shorts) of a SECOND halfword
 * table (&D, reloc-blind base, addend 0, explicit -16 word) into dst. Callee
 * of AudioHeap_LoadFilter (blank in-module jal, TextReloc sym1296). Same
 * byte-exact recipe as AudioHeap_LoadLowPassFilter (shift-spelled record address
 * for the phantom $t6 temp, hand-walked do/while with `i` declared first,
 * inits + `do {` on one line); the `- 8` (shorts) stays a separate
 * `addiu t8,t7,-16` before the base add. See docs/IDO_CODEGEN.md
 * #shift-merge-phantom-temp-copy-loop-20e24. */
void AudioHeap_LoadHighPassFilter(short *dst, int a1) {
    int i = 0; short *p = dst; short *s = (short *)&D_00000000 + (a1 << 3) - 8; do {
        i += 4;
        p[0] = s[0];
        p[1] = s[1];
        p[2] = s[2];
        p[3] = s[3];
        p += 4;
        s += 4;
    } while (i != 8);
}

/* AudioHeap_LoadFilter (0x12C, 75 words, BYTE-EXACT 2026-09-06 agent-g): (x,y)-presence
 * 3-way EXCLUSIVE dispatch over the two 8-short record tables, else the
 * per-element signed average (a + b) / 2 of record y from both tables into d.
 * Callees are blank in-module jals (ROM word 0C000000 -> gl_func_00000000
 * placeholder, see docs/IDO_CODEGEN.md#distinct-pointer-copy-keeps-loop-bound-reload-20914
 * companion 2): jal1/jal2 = TextReloc sym1295 = AudioHeap_LoadLowPassFilter
 * (record copy from table sym1251), jal3 = sym1296 = AudioHeap_LoadHighPassFilter
 * (record a1-1 copy from table sym1253). The second call passes NO second
 * arg -- the target leaves $a1 = x untouched. Table bases here: sym1253
 * (symval 0x1A1D8, $t6 pair = D_20ED0_a) and sym1251 (symval 0x19FE8, $t7
 * pair = D_20ED0_b); the ROM words are reloc-blind zeros, so both are
 * distinct base-0 aliases in undefined_syms_auto.txt (distinct names defeat
 * the &D CSE that would merge the two lui/addiu pairs).
 *
 * Byte-exact recipe: NO pa/pb locals and NO p = d copy -- index BOTH tables
 * inside the loop as `((short *)&D)[y * 8 + j]`. That is what makes uopt
 * (a) keep y unmodified so its web is copied to $a3 at entry and d stays
 * HOMED at 0x18(sp) (reloaded per arm and as the loop's `lw v0` in the
 * `bnez a1` delay slot), and (b) hoist the invariant `y * 8` as its OWN
 * candidate whose shift is merged with the halfword scale into an IN-PLACE
 * `or a2,a3,zero; sll a2,a2,4` (the 20E24 shift-merge phantom, hoisted
 * form). Every pa/pb-local spelling (y*16, y<<4, y<<3 short-index, 2D
 * array row) gives `sll a2,a3,4`/`sll v0,a2,4` with the `lw v0` sunk below
 * the base adds; every `y <<= 4` / `y *= 16` spelling keeps y in $a2 and
 * moves d into $a3 (no home). IDO's own x4 unroll of the `j != 8` loop
 * reproduces the rotated 4-store body. */
extern int gl_func_00000000();
extern int D_20ED0_a, D_20ED0_b; /* twin 8-short record tables (USO load-resolved, base-0 aliases) */
void AudioHeap_LoadFilter(d, x, y)
short *d;
int x;
int y;
{
    int j;

    if (x == 0 && y == 0) {
        CALL(AudioHeap_LoadLowPassFilter)(d, 0);          /* AudioHeap_LoadLowPassFilter(d, 0) */
        return;
    }
    if (y == 0) {
        CALL(AudioHeap_LoadLowPassFilter)(d KR_ARG(x));   /* AudioHeap_LoadLowPassFilter(d, x): $a1 = x untouched */
        return;
    }
    if (x == 0) {
        CALL(AudioHeap_LoadHighPassFilter)(d, y);          /* AudioHeap_LoadHighPassFilter(d, y) */
        return;
    }
    for (j = 0; j != 8; j++) {
        d[j] = (((short *)&D_20ED0_a)[y * 8 + j] + ((short *)&D_20ED0_b)[y * 8 + j]) / 2;
    }
}

#ifdef NON_MATCHING
#ifndef FW
#define FW(p, o) (*(int *)((char *)(p) + (o)))
#endif
typedef char *(*GP_00020FFC)();
#endif
/* Per-frame decay pass: for each of the *(s8*)(&D+1) records (stride 0x158),
 * decay the u16 field at +0x24 by 25% (v -= v/4), repeated var_v0 (1 or 2,
 * per &D+0x2034) times. IDO unrolls the inner loop x4 + remainder.
 * 2026-06-20 levers: (1) v0-select as ternary (explicit beq zero,zero with
 * v0=2 in the delay); (2) record base `rec = &D + v1*0x158` with +0x24 kept on
 * the access (field offset 36(rec)).
 * BYTE-EXACT 77/77 2026-09-11 (agent-c): the "genuine $a2<->$a3 coloring cap
 * in the unroller" (remainder temp / its loop-bound copy / the chained field
 * value) is the field spelling: a block-local `s32 f = *(u16 *)(rec + 0x24);
 * *(u16 *)(rec + 0x24) = f - f / 4;` colours the remainder $a2, the copy $a3
 * and the field $a2 as in the target (0 diff standalone); the inline triple
 * deref `*p = (u16)(*p - (s32)*p / 4)` and `*p -= *p / 4` mirror them
 * ($a3/$a2, 29 words). for(<)/for(!=)/count-down loops are 78-79 words.
 * docs/IDO_CODEGEN.md#same-stride-cursor-sweep-iv-init-order-33b6c (tail).
 * Reloc-blind (&D_00000000). */
void AudioHeap_UpdateReverbs(void) {
    s32 var_v0;
    s32 var_v1;
    s32 var_a1;
    char *rec;

    /* run 518: rec + 0x18 is gAudioCtx.synthesisReverbs[var_v1]; the base stays
     * `&gAudioCtx + i * 0x158` (the lever above) and the field is reached
     * through a cast of rec + 0x18 (IDO folds 0x18 + 0xC into 36(rec)). */
    var_v0 = (gAudioCtx.specUnk4 == 2) ? 2 : 1;
    var_v1 = 0;
    if (gAudioCtx.numSynthesisReverbs > 0) {
        do {
            if (var_v0 > 0) {
                rec = (char *)&gAudioContext + var_v1 * 0x158;
                var_a1 = 0;
                do {
                    s32 f = ((SynthesisReverb *)(rec + 0x18))->decayRatio;
                    ((SynthesisReverb *)(rec + 0x18))->decayRatio = f - f / 4;
                    var_a1 += 1;
                } while (var_a1 != var_v0);
            }
            var_v1 += 1;
        } while (var_v1 < gAudioCtx.numSynthesisReverbs);
    }
}

/* AudioHeap_ClearCurrentAiBuffer: copy the current-slot short, then clear the slot's
 * 0x580-entry short buffer. EXACT 2026-10-14 (agent-c). The old 99.5% wrap's
 * "irreducible base-web renumber (v1 vs a2)" was an artefact of the flat
 * byte-offset spelling: the natural typed-struct form (named idx local,
 * element-index loop `i < 0x580`, ptrs[idx][i]) lets IDO do the strength
 * reduction / x4 unroll itself and colors the &D base to a2 like the ROM. */
typedef struct {
    char pad0[0x203E];
    short val;            /* 0x203E */
    char pad1[0x2084 - 0x2040];
    int idx;              /* 0x2084 */
    char pad2[0x2140 - 0x2088];
    short *ptrs[3];       /* 0x2140 */
    short shorts[4];      /* 0x214C */
} Gl21130State;
#define GL21130 (*(Gl21130State *)&D_00000000)
void AudioHeap_ClearCurrentAiBuffer(void) {
  int idx = GL21130.idx;
  int i;
  GL21130.shorts[idx] = GL21130.val;
  for (i = 0; i < 0x580; i++) GL21130.ptrs[idx][i] = 0;
}


// AudioHeap_ResetStep — STRUCTURAL PASS (0x2FC / 191 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). The per-frame STATE-MACHINE DRIVER of the sprite-record
// subsystem whose table gl_func_0001FBD4 sweeps. -0x30 frame,
// s0/s1/ra saved.
//
//   void AudioHeap_ResetStep(void) {
//     S *g  = &D_0;
//     int md = (g->h_2034 == 2) ? 2 : 1;            // mode at +0x2034
//     int st = g->b_2CF0 - 1;                        // state at +0x2CF0
//     if ((unsigned)st >= 5) return;                 // switch default
//     goto *((void**)(&D_0 + 0xE7C))[st];            // jump table
//     // (one) state body — iterate the record array:
//     int n = g->h_2048;                             // record count
//     R *rec = &D_0 + 0x2D00;                         // shared table
//     for (int i = 0; i < n; i++) {
//       (*handler)(rec);                              // jal 0 USO-reloc
//       n = g->h_2048;                                // reload count
//       rec += 0x160;                                 // record stride
//     }
//     ... other state bodies ...
//   }
//
// Struct-typing reference: drives the SAME record table as
//   gl_func_0001FBD4 — base &D_0+0x2D00, fixed stride 0x160, live
//   count halfword at &D_0+0x2048. Control globals: halfword
//   &D_0+0x2034 (a 2-vs-1 mode selector), byte &D_0+0x2CF0 (the
//   state, 1..5). Dispatch is a real computed jump through the table
//   at &D_0+0xE7C indexed by (state-1); states out of [1,5] fall to
//   the default (early return). At least one state walks the record
//   array invoking a USO-relocated per-record handler (the `jal 0`
//   slot, resolved at load). This is the top-level tick/update entry
//   of that sprite subsystem (the AudioHeap_DiscardFont / gl_func_0001FBD4
//   sweeps are its leaf operations).
// Caps (DEFERRED): CLEAN single jr $ra. Per-frame state-machine
//   driver of the sprite-record subsystem (top-level tick/update;
//   the AudioHeap_DiscardFont/FBD4 sweeps are its leaf ops). Real-C
//   STRUCTURAL body below per the analysis (mode = g->0x2034==2?2:1,
//   state = g->0x2CF0-1, early return if state>=5, computed jump via
//   &D_0+0xE7C[state] modelled as a switch; one state walks the
//   &D_0+0x2D00 record array stride 0x160 count g->0x2048 invoking
//   a jal-0 handler). Byte-match deferred — computed jump-table +
//   placeholder jal-0 handler need USO reloc infra. Name
//   pre-checked: no extern reuse (collision-safe). gl_func_00000000
//   = canonical never-defined USO placeholder for the handler.
/* AudioHeap_ResetStep EXACT 2026-10-23 (agent-c run 141, 92.61 -> 100): OoT's
 * AudioHeap_ResetStep verbatim (case order 5..1, `volatile u8 resetStatus` as in
 * OoT's AudioContext), minus the DiscardSampleBanks call. The old decode read the
 * jumptable index as "state - 1" with the cases renumbered. WIRED via
 * REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2 donor unit
 * game_libs_o2_2119C.c (191/191 words); the splice renames the donor-local
 * .rodata jumptable reloc to AudioHeap_ResetStep_rodata, pinned to the USO table at
 * +0xE7C. Body below is a placeholder for the splice. */
int AudioHeap_ResetStep(void) {
    volatile int ret = 0;
    return ret;
}

// AudioHeap_Init — sprite record-set (re)build state (0x894, 549 insns).
// Base = bootup.uso Data sym1255 @0x345C0 through the typed alias gAudioContext_345c0_21498;
// rec table = sym1299 @0x1CC10 (stride 0x38, own zero alias D_1cc10_21498), the
// h2 divisor = sym1284 @0x1CDD0 +2, the 0xE90 float = sym1 +0xE90 (zero aliases so
// the addends stay in the immediates). Plain indexed loops over the typed view
// give every strength-reduced cursor: slots[i] fields (fresh &G IV, +0x18 folded),
// r = &slots[i] (s2), &slots[i].bits (s8), &slots[i].w128 (spilled), src = &rec->src[i]
// (s7 = i*18); the main counter is its own name (spilled home) and the 0x2D00 loop
// reuses j. Levers: named-local decl order for the homes (rec 0x60, i 0x6C, temp
// 0x40); 208u (unsigned) keeps the alloc size off the division's 208 constant web;
// void blank alias for unused-result calls (frees v0); ret = w2170 - sum - 256 into a
// named temp; statement order inside the head and the slot-init block found by an
// adjacent-move hill climb (docs/IDO_CODEGEN.md#typed-global-member-sr-cursor-first-addu-1cc98).
typedef struct { int a; int b; char p8[0xC]; } gl_21498_Buf;
typedef struct { unsigned a:4, b:2, c:2, len:24; } gl_21498_Bits;
typedef struct {
    unsigned char b0, b1, b2, b3, b4;
    signed char b5;
    unsigned short h6;
    short h8, hA, hC, hE, h10, h12;
    int w14, w18, w1C, w20, w24;
    int w28, w2C, w30, w34;
    char p38[4];
    gl_21498_Buf sub[5];
    gl_21498_Buf sub2[4];
    char pF0[0x10];
    int w100, w104, w108, w10C;
    gl_21498_Bits *p110;
    float f114;
    gl_21498_Bits bits;
    int w11C;
    int *p120;
    char p124[4];
    int w128, w12C, w130;
    char p134[0x158 - 0x134];
} gl_21498_Slot;
typedef struct {
    unsigned char b0, b1;
    unsigned short h2, h4, h6, h8;
    signed char bA;
    char pB;
    unsigned short hC;
    short hE, h10;
} gl_21498_Src;
typedef struct {
    int w0;
    unsigned char b4, b5, b6, b7;
    gl_21498_Src *src;
    int wC, w10;
    unsigned short h14;
    char p16[2];
    int w18, w1C, w20, w24, w28, w2C, w30, w34;
} gl_21498_Rec;
typedef struct {
    char p0;
    signed char nslots;
    unsigned short h2;
    unsigned short h4;
    char p6[0x18 - 6];
    gl_21498_Slot slots[11];
    char p1F50[0x1034 - 0x18 - 11 * 0x158];
    int w1034;
    char p1038[0x1E0C - 0x1038];
    int w1E0C;
    char p1E10[0x2034 - 0x1E10];
    short h2034;
    unsigned short h2036;
    unsigned short h2038;
    short h203A, h203C, h203E, n2040, h2042, h2044, h2046, n2048;
    char p204A[2];
    float f204C, f2050, f2054, f2058, f205C;
    int w2060, w2064;
    char p2068[4];
    int w206C;
    int count;
    short h2074;
    char p2076[0x2088 - 0x2076];
    int a2088[2];
    char p2090[0x2138 - 0x2090];
    float f2138;
    int w213C;
    char p2140[0x2170 - 0x2140];
    int w2170;
    char p2174[4];
    int w2178, w217C;
    char p2180[0x2198 - 0x2180];
    char tbl2198[4];
    char p219C[0x2BE0 - 0x219C];
    int g2BE0[4];
    int g2BF0[2];
    int g2BF8[3];
    int g2C04[3];
    char p2C10[0x2CF1 - 0x2C10];
    unsigned char b2CF1;
    char p2CF2[0x2CF8 - 0x2CF2];
    int w2CF8, w2CFC;
    char recs2D00[8][0x160];
} gl_21498_GS;
extern gl_21498_GS gAudioContext_345c0_21498;
extern gl_21498_Rec D_1cc10_21498[];
extern char gAudioHeapInitSizes_1cdd0_21498[];
extern char D_sym1_21498[];
#define G gAudioContext_345c0_21498
extern void gl_ref_0003408C();
extern void gl_ref_00033D20();
extern void gl_func_00000000_21498v();

void AudioHeap_Init(void) {
    int v;
    int ret;
    gl_21498_Src *src;
    gl_21498_Slot *r;
    int sum0, sum1, sum;
    int v1, t1, a2;
    int i;
    int j, n;
    gl_21498_Rec *rec;
    int a1, a3;
    int na;

    rec = &D_1cc10_21498[G.b2CF1];
    G.w1E0C = 0;
    G.h2036 = rec->w0;
    ret = CALL(osAiSetFrequency)(G.h2036);
    G.h2038 = ret;
    v1 = G.h2036;
    t1 = G.w213C;
    G.h203A = (v1 / t1 + 15) & 0xFFF0;
    a2 = G.h203A;
    G.h203E = a2 - 16;
    G.n2040 = (a2 + 16) / 208 + 1;
    a3 = G.n2040;
    G.h203C = a2 + 16;
    G.h2042 = (a2 / a3) & ~7;
    a1 = G.h2042;
    G.h2044 = a1 + 8;
    G.h2046 = a1 - 8;
    G.f204C = 32000.0f / (float)v1;
    G.f2054 = 0.00390625f / (float)a3;
    G.f2058 = (float)a3 * 0.25f;
    G.f2050 = 1.0f / (float)a3;
    G.w2060 = rec->wC;
    G.w2064 = rec->w10;
    G.count = rec->b5;
    G.n2048 = rec->b6;
    if (G.n2048 >= 5) {
        G.n2048 = 4;
    }
    G.h2 = rec->h14;
    G.h2074 = (unsigned int)((float)a3 * *(float *)(D_sym1_21498 + kRoF_tempoScale_E90) / *(short *)&((AudioHeapInitSizes *)gAudioHeapInitSizes_1cdd0_21498)->tatumsPerBeat / G.f2138); /* *(short *)&: the plain member read swaps the mul.s operands */
    G.f205C = (float)t1 * (float)a3 / (float)(unsigned int)G.h2038 / G.h2074;
    G.h2034 = rec->b4;
    n = G.h2034;
    G.h203A = a2 * n;
    G.h203C = G.h203C * n;
    G.h203E = G.h203E * n;
    G.n2040 = a3 * n;
    if (n >= 2) {
        G.h203C -= 16;
    }
    G.w206C = G.count * 16 * G.n2040 + rec->b7 * 24 + 320;
    sum0 = rec->w18 + rec->w1C + rec->w20 + 16;
    sum1 = rec->w24 + rec->w28 + rec->w2C + 16;
    sum = sum0 + sum1;
    G.g2BE0[0] = ret = G.w2170 - sum - 256;
    G.g2BE0[3] = sum;
    XCALL(gl_func_00000000_21498v, AudioHeap_InitSessionPools)(G.g2BE0);
    G.g2BF0[0] = sum0;
    G.g2BF0[1] = sum1;
    XCALL(gl_func_00000000_21498v, AudioHeap_InitCachePools)(G.g2BF0);
    G.g2BF8[0] = rec->w18;
    G.g2BF8[1] = rec->w1C;
    G.g2BF8[2] = rec->w20;
    XCALL(gl_func_00000000_21498v, AudioHeap_InitPersistentPoolsAndCaches)(G.g2BF8);
    G.g2C04[0] = rec->w24;
    G.g2C04[1] = rec->w28;
    G.g2C04[2] = rec->w2C;
    XCALL(gl_func_00000000_21498v, AudioHeap_InitTemporaryPoolsAndCaches)(G.g2C04);
    if (G.w2178 != 0) {
        G.w217C = G.w2178;
    }
    gl_ref_0003408C();
    G.w2CFC = CALL(AudioHeap_AllocZeroed)(G.tbl2198, G.count * 208u);
    XCALL(gl_func_00000000_21498v, Audio_NoteInitAll)();
    XCALL(gl_func_00000000_21498v, Audio_InitNoteFreeList)();
    for (i = 0; i != 2; i++) {
        G.a2088[i] = CALL(AudioHeap_AllocDmaMemoryZeroed)(G.tbl2198, G.w206C * 8);
    }
    G.w2CF8 = CALL(AudioHeap_Alloc)(G.tbl2198, 1024);
    gl_ref_00033D20();
    for (i = 0; i < 3; i++) {
        G.slots[i].b1 = 0;
    }
    G.nslots = rec->b7;
    for (i = 0; i < G.nslots; i++) {
        src = &rec->src[i];
        r = &G.slots[i];
        G.slots[i].b4 = src->b0;
        G.slots[i].h6 = src->b1 << 6;
        G.slots[i].h6 /= G.slots[i].b4;
        G.slots[i].hC = src->h2;
        G.slots[i].hA = src->h4;
        G.slots[i].h10 = src->h6;
        G.slots[i].h12 = src->h8;
        G.slots[i].b5 = src->bA;
        G.slots[i].h8 = src->hC;
        G.slots[i].b1 = 8;
        r->w20 = CALL(AudioHeap_AllocDmaMemoryZeroed)(G.tbl2198, G.slots[i].h6 * 2);
        r->w24 = CALL(AudioHeap_AllocDmaMemoryZeroed)(G.tbl2198, r->h6 * 2);
        na = r->h6;
        r->w14 = 0;
        r->w18 = 0;
        r->b3 = 0;
        r->b2 = 2;
        r->b0 = 1;
        r->p110 = &G.slots[i].bits;
        r->w1C = na;
        r->p120 = &G.slots[i].w128;
        r->f114 = 1.0f;
        r->bits.a = 4;
        r->bits.b = 0;
        r->bits.len = na * 2;
        r->w128 = 0;
        r->w12C = r->h6;
        r->w11C = r->w20;
        r->w130 = 1;
        if (r->b4 != 1) {
            r->hE = 0x8000 / r->b4;
            r->w28 = CALL(AudioHeap_AllocZeroed)(G.tbl2198, 32);
            r->w2C = CALL(AudioHeap_AllocZeroed)(G.tbl2198, 32);
            r->w30 = CALL(AudioHeap_AllocZeroed)(G.tbl2198, 32);
            r->w34 = CALL(AudioHeap_AllocZeroed)(G.tbl2198, 32);
            for (j = 0; j < G.n2040; j++) {
                v = CALL(AudioHeap_AllocZeroed)(G.tbl2198, 832);
                r->sub[j].a = v;
                r->sub[j].b = v + 416;
                v = CALL(AudioHeap_AllocZeroed)(G.tbl2198, 832);
                r->sub2[j].a = v;
                r->sub2[j].b = v + 416;
            }
        }
        if (src->hE != 0) {
            r->w108 = CALL(AudioHeap_AllocDmaMemory)(G.tbl2198, 32);
            r->w100 = v = CALL(AudioHeap_AllocDmaMemory)(G.tbl2198, 16);
            XCALL(gl_func_00000000_21498v, AudioHeap_LoadLowPassFilter)(v, src->hE);
        } else {
            r->w100 = 0;
        }
        if (src->h10 != 0) {
            r->w10C = CALL(AudioHeap_AllocDmaMemory)(G.tbl2198, 32);
            r->w104 = v = CALL(AudioHeap_AllocDmaMemory)(G.tbl2198, 16);
            XCALL(gl_func_00000000_21498v, AudioHeap_LoadLowPassFilter)(v, src->h10);
        } else {
            r->w104 = 0;
        }
    }
    XCALL(gl_func_00000000_21498v, AudioSeq_InitSequencePlayers)();
    for (j = 0; j < G.n2048; j++) {
        XCALL(gl_func_00000000_21498v, AudioSeq_InitSequencePlayerChannels)(j);
        XCALL(gl_func_00000000_21498v, AudioSeq_ResetSequencePlayer)(G.recs2D00[j]);
    }
    XCALL(gl_func_00000000_21498v, AudioHeap_InitSampleCaches)(rec->w30, rec->w34);
    XCALL(gl_func_00000000_21498v, AudioLoad_InitSampleDmaBuffers)(G.count);
    G.w1034 = 0;
    XCALL(gl_func_00000000_21498v, AudioLoad_InitSlowLoads)();
    G.h4 = 0x1000;
    XCALL(gl_func_00000000_21498v, AudioLoad_LoadPermanentSamples)();
    v = CALL(gl_osSetIntMask)(1); /* UNNAMED: mid-entry osSetIntMask = gl_osSetIntMask+0x8 (ROM TextReloc 0x36350; the symbol starts at 2 pad words) */
    XCALL(gl_func_00000000_21498v, gl_osWritebackDCacheAll)(); /* UNNAMED: mid-entry osWritebackDCacheAll = gl_osWritebackDCacheAll+0x4 (ROM TextReloc 0x36358; 1 pad word) */
    XCALL(gl_func_00000000_21498v, gl_osSetIntMask)(v); /* UNNAMED: mid-entry osSetIntMask = gl_osSetIntMask+0x8 (ROM TextReloc 0x36360) */
}
#undef G

/* AudioHeap_SearchPermanentCache: pair-key table search, EXACT MATCH (22/22 words,
 * 2026-07-08 agent-e). BOUNDARY MERGED 2026-06-02: absorbed over-split loop
 * tail 00021D70 (0x44 -> 0x58). n = D+0x2534 records of 12 bytes; returns
 * rec val (+0x2538) of first record matching (a0,a1) on keys +0x2540/+0x2542
 * (SIGNED shorts -> lh), else 0.
 * MATCH KEYS (each verified load-bearing):
 *  - gAudioContext_21d2c_n vs gAudioContext_21d2c_tbl DISTINCT base-0 externs: busts the
 *    lui CSE so the n-load folds (lui;lw) while the cursor materializes
 *    separately (lui;addiu) like the target;
 *  - dead n-reload inside the loop: CSE'd to ZERO insns (no stores in
 *    loop) but blocks uopt's i<n -> i!=n counted-loop conversion, keeping
 *    the target's hoisted `slt` + bottom `bnez`;
 *  - `while (0) { a0 += 1; }` ref-boost pins key_a in $a0 (else IDO
 *    evicts a0 to a2 and gives a0 to the counter);
 *  - `b = a1; a1 = 0;` e-split kill: b's copy can't coalesce with the
 *    multi-def a1 web -> `move a2,a1` materializes, freeing $a1 for the
 *    cursor (coloring i=v0/n=v1/cursor=a1/b=a2);
 *  - `cursor = (i = 0) + gAudioContext_21d2c_tbl;` fused init: orders the guard
 *    block [move;addiu] so as1 sinks i=0 (not the cursor addiu) into the
 *    blez delay slot;
 *  - do-while + the dead reload also defeats the x4 unroller (goto form
 *    alone bne-converts; for/do-while forms without the reload unroll).
 * (Historical negative findings from pass 1 2026-06-10 retained in git
 * history; the "regalloc/rotation hybrid cap" verdict is RETRACTED.) */
extern char gAudioContext_21d2c_tbl[];
extern char gAudioContext_21d2c_n[];
#define PERM (&((AudioContext *)cursor)->permanentCache[0])
int AudioHeap_SearchPermanentCache(int a0, int a1) { /* (tableType, id) */
    int i = 0;
    int n = ((AudioContext *)gAudioContext_21d2c_n)->permanentPool.numEntries;
    char *cursor; /* the context shifted by i entries: PERM = permanentCache[i] */
    int b = a1;
    a1 = 0;
    while (0) { a0 += 1; }
    if (n > 0) {
        cursor = (i = 0) + gAudioContext_21d2c_tbl;
        do {
            i++;
            if (a0 == PERM->tableType && b == PERM->id) {
                return *(int *)&PERM->ramAddr;
            }
            n = ((AudioContext *)gAudioContext_21d2c_n)->permanentPool.numEntries;
            cursor += sizeof(AudioCacheEntry);
        } while (i < n);
    }
    return 0;
}
#undef PERM

/* AudioHeap_AllocPermanent: 33-insn slot-register helper.
 *   count = D[0x2534];
 *   v0 = func(&D2[0x2528], a2);
 *   slot = &D2[count*12];
 *   slot[0x2538] = v0;
 *   if (v0 != 0) { slot[0x2540] = (s16)a0; slot[0x2542] = (s16)a1; slot[0x253C] = a2; }
 *   return v0;
 *
 * 14-insn INSN_PATCH closes: (1) count-spill slot sp+0x1C → sp+0x18; (2)
 * bnez/sw schedule reshuffle where target uses bnez v0 with sw v0 in DS
 * + b-to-epilogue with `move v0, $0` in DS for the zero-path return, vs
 * built's linear move-a0-v0 + beqz + linear body. C-level if/store
 * reorders all regressed (33.9% / 42.7% / 57.6%); INSN_PATCH is the
 * direct path. */
extern int func_00000000();
/* 2026-10-22 (agent-c run 120) EXACT: early `return 0` on a failed call and NO return
 * statement after the stores (v0 still holds the call result, as in the target); the
 * slot address recomputed per store (CSE'd) and base declared before count. */
int AudioHeap_AllocPermanent(int a0, int a1, int a2) {
    AudioContext *base = (AudioContext *)&gAudioContext;
    int count = gAudioCtx.permanentPool.numEntries;
    int v0 = FCALL(AudioHeap_Alloc)(&base->permanentPool, a2);
    base->permanentCache[count].ramAddr = (u8 *)v0;
    if (v0 == 0) {
        return 0;
    }
    base->permanentCache[count].tableType = (short)a0;
    base->permanentCache[count].id = (short)a1;
    base->permanentCache[count].size = a2;
#ifdef PORT /* the ROM falls off with the allocation still in $v0 (AsyncLoadInner / SyncLoad use it) */
    return v0;
#endif
}

/* aud_AllocSampleCacheTemporary: 20-insn alloc-via-jal-alt-entry + 3-field-set wrapper.
 * Matched 2026-05-14 via if-goto-end_zero (skip body) + explicit
 * `return *(v0+8);` at success path + `return 0;` at end_zero label.
 * The split-epilogue pattern (with `beq zero,zero,.epi` + lw-in-delay-slot
 * + `or v0,zero,zero` at the zero-arm label) requires BOTH the goto-to-
 * separate-zero-label AND the explicit return at each exit — combining
 * with `goto end; ... end: return v0;` instead hoists the lw too early.
 * Alt-entry resolved via gl_func_000365AC = 0x000365AC; in
 * undefined_syms_auto.txt (added 2026-05-13). */
extern void *gl_func_000365AC();
void *aud_AllocSampleCacheTemporary(int a0, int a1, int a2, signed char a3) {
    char *v0 = (char *)gl_func_000365AC(a0);
    if (v0 == 0) goto end_zero;
    ((SampleCacheEntry *)v0)->sampleBankId = a1;
    ((SampleCacheEntry *)v0)->sampleAddr = (void *)a2;
    ((SampleCacheEntry *)v0)->origMedium = a3;
    return ((SampleCacheEntry *)v0)->allocatedAddr;
end_zero:
    return 0;
}

/* 20-insn helper: alloc-via-callee math_bestAlignedIndex_00036A48 + 3-field-set + return
 * v0[8]. */
extern int gl_ref_00036A48();
int *aud_AllocSampleCachePersistent(int a0, int a1, int a2, signed char a3) {
    int *v0 = (int*)gl_ref_00036A48(a0);
    if (v0 == 0) goto end_zero;
    ((SampleCacheEntry *)v0)->sampleBankId = a1;
    ((SampleCacheEntry *)v0)->sampleAddr = (void *)a2;
    ((SampleCacheEntry *)v0)->origMedium = a3;
    return (int *)((SampleCacheEntry *)v0)->allocatedAddr;
end_zero:
    return 0;
}

/* AudioHeap_InitSampleCaches: 38-insn 4-call gated cleanup pair.
 *   Two parallel call pairs (one for a0, one for a1). Each pair:
 *     r = func(&D[0x2198], arg);
 *     if (r == 0) D[zero_field] = 0;
 *     else        func(&D[other_table], r, arg);   // 3 args!
 *   Then unconditional D[0x2948] = 0; D[0x2BDC] = 0;
 *
 * Matched 2026-05-14. Key insight: the `else` branch passes THREE args
 * (other_table, r, arg), not two — the `or a1, v0, zero` in the bne's
 * regular (non-likely) delay slot in target asm preserves v0 (= r) into
 * a1 for the next call. The 2-arg form (func(other_table, arg)) was the
 * cap-causing structural error. */
extern int func_00000000();
void AudioHeap_InitSampleCaches(int a0, int a1) {
    int r0 = FCALL(AudioHeap_AllocAttemptExternal)(&gAudioCtx.miscPool, a0);
    if (r0 == 0) {
        gAudioCtx.persistentSampleCache.pool.size = 0;
    } else {
        FCALL(AudioHeap_InitPool)(&gAudioCtx.persistentSampleCache.pool, r0, a0);
    }
    {
        int r1 = FCALL(AudioHeap_AllocAttemptExternal)(&gAudioCtx.miscPool, a1);
        if (r1 == 0) {
            gAudioCtx.temporarySampleCache.pool.size = 0;
        } else {
            FCALL(AudioHeap_InitPool)(&gAudioCtx.temporarySampleCache.pool, r1, a1);
        }
    }
    gAudioCtx.persistentSampleCache.numEntries = 0;
    gAudioCtx.temporarySampleCache.numEntries = 0;
}

// AudioHeap_AllocTemporarySampleCacheEntry — STRUCTURAL PASS (0x298 / 166 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A find-or-create registry/list-insert helper.
//
//   ret AudioHeap_AllocTemporarySampleCacheEntry(void *arg) {
//     S    *g    = &D_0;
//     Node *head = g->w_2950;                         // list head
//     int   r    = (*lookup)(&D_294C, arg);           // jal 0 USO-rel
//     if (r != 0) return r;                            // found: done
//     Node *save = g->w_2950;
//     g->w_2950  = *(int*)(&D_294C);                   // tentative new
//     int r2     = (*alloc_link)(&D_294C, arg);        // jal 0 USO-rel
//     if (r2 != 0) {
//       g->w_2950 = save;                              // ROLLBACK head
//       return ...;
//     }
//     ... finalize the prepended node ...
//   }
//
// Struct-typing reference: &D_294C is a fixed descriptor blob (the
//   key/format passed to both USO-relocated helpers, the `jal 0`
//   slots). Word &D_0+0x2950 is the head pointer of a registry list
//   built from that descriptor. The function does a lookup first;
//   on miss it speculatively repoints the list head, calls an
//   allocate-and-link helper, and rolls the head back if that
//   allocation/link fails — a transactional find-or-create insert.
//   Same game_libs registry support family as the AudioHeap_AllocZeroed /
//   AudioHeap_InitMainPools allocator/install helpers.
// Caps (DEFERRED): single jr $ra. Transactional find-or-create
//   registry/list-insert (same support family as AudioHeap_AllocZeroed /
//   AudioHeap_InitMainPools). Real-C STRUCTURAL body below per the analysis
//   (lookup(&D_294C,arg); on hit return; else save head, tentatively
//   repoint &D_0+0x2950, alloc-and-link; rollback head on failure).
//   Byte-match deferred — placeholder jal-0 lookup/alloc calls need
//   USO reloc infra. Name pre-checked: no extern reuse
//   (collision-safe). gl_func_00000000 = canonical never-defined
//   USO placeholder for the helpers.
/* EXACT (run 143, agent-c): OoT AudioHeap_AllocTemporarySampleCacheEntry under a
 * TYPED gAudioCtx extern (gAudioContext_21F40) with OoT's own `index =
 * cache->numEntries++;` -- run 140 needed the absolute-member spelling only
 * because of the `*(Ctx *)&D_00000000` cast form. */
extern int gl_func_00000000();
extern int D_00000000;
/* Whole-body decode 2026-06-01; REDECODE 2026-07-30 (41.49 -> 65.53): loop2 was
 * misdecoded — (1) entries gated on BYTE *(s8*)(s0+16)!=0 (lb) before any bounds
 * math; (2) skip/call senses fixed: skip iff (top<s3 && base<s3), CALL 36844 iff
 * (top<s2 || base<s2) (old code had || on the s3 pair and continue on the s2
 * pair); (3) loop bound *(D+0x2BDC) reloads EVERY iteration (do-while with the
 * load in the condition); (4) unified tail: s5==-1 only grabs a fresh index
 * (idx++), then ALWAYS writes entry[s5]: sb 1 at +16, saved r at +24, arg at
 * +32, returns &entry[s5]+16 (old code returned *(D+0x2BDC) on the found path);
 * (5) s3=*(D+0x294C) reassign happens ONLY on the second-call-nonzero path
 * (first-call-hit keeps s3=*(D+0x2950)). Residuals: s6/s7 const-webs (&D and
 * li 1/-1 s-reg promotes), r spill slot, loop1 bound recompute shape. NM. */
/* run 140: OoT's AudioHeap_AllocTemporarySampleCacheEntry (heap.c) nearly verbatim
 * (62.22 -> 95.27, 166 = 166 words); the final `numEntries++` through the absolute
 * gAudioCtx member (the cache-pointer form hoists the load above the index test).
 * Left: the target holds &gAudioCtx in s6 for the first curRamAddr read and the
 * preloadSampleStackTop guard (fn-typed base for all / some sites, direct member
 * reads: worse or no change), so every later temp is one t-register higher. */
/* run 518: the gl_heap_* views are now include/audio.h's AudioContext /
 * AudioSampleCache / SampleCacheEntry / AudioPreloadReq (same layout). */
extern AudioContext gAudioContext_21F40;
#define gl_heap_gAudioCtx gAudioContext_21F40
extern int gl_func_00036844();
#define AudioHeap_Alloc (void *)CALL(AudioHeap_Alloc)
#define AudioHeap_DiscardSampleCacheEntry gl_func_00036844

SampleCacheEntry *AudioHeap_AllocTemporarySampleCacheEntry(u32 size) {
    u8 *allocAfter;
    u8 *allocBefore;
    void *ramAddr;
    s32 index;
    s32 i;
    SampleCacheEntry *entry;
    AudioPreloadReq *preload;
    AudioSampleCache *cache;
    u8 *startRamAddr;
    u8 *endRamAddr;

    cache = &gl_heap_gAudioCtx.temporarySampleCache;
    allocBefore = cache->pool.curRamAddr;
    ramAddr = AudioHeap_Alloc(&cache->pool, size);
    if (ramAddr == NULL) {
        u8 *old = cache->pool.curRamAddr;

        cache->pool.curRamAddr = cache->pool.startRamAddr;
        ramAddr = AudioHeap_Alloc(&cache->pool, size);
        if (ramAddr == NULL) {
            cache->pool.curRamAddr = old;
            return NULL;
        }
        allocBefore = cache->pool.startRamAddr;
    }

    allocAfter = cache->pool.curRamAddr;

    index = -1;
    for (i = 0; i < gl_heap_gAudioCtx.preloadSampleStackTop; i++) {
        preload = &gl_heap_gAudioCtx.preloadSampleStack[i];
        if (!preload->isFree) {
            startRamAddr = preload->ramAddr;
            endRamAddr = preload->ramAddr + preload->sample->size - 1;

            if (endRamAddr < allocBefore && startRamAddr < allocBefore) {
                continue;
            }
            if (endRamAddr >= allocAfter && startRamAddr >= allocAfter) {
                continue;
            }

            preload->isFree = 1;
        }
    }

    for (i = 0; i < cache->numEntries; i++) {
        if (!cache->entries[i].inUse) {
            continue;
        }

        startRamAddr = cache->entries[i].allocatedAddr;
        endRamAddr = startRamAddr + cache->entries[i].size - 1;

        if (endRamAddr < allocBefore && startRamAddr < allocBefore) {
            continue;
        }
        if (endRamAddr >= allocAfter && startRamAddr >= allocAfter) {
            continue;
        }

        AudioHeap_DiscardSampleCacheEntry(&cache->entries[i]);
        if (index == -1) {
            index = i;
        }
    }

    if (index == -1) {
        index = cache->numEntries++;
    }

    entry = &cache->entries[index];
    entry->inUse = 1;
    entry->allocatedAddr = ramAddr;
    entry->size = size;

    return entry;
}
#undef gl_heap_gAudioCtx
#undef AudioHeap_Alloc
#undef AudioHeap_DiscardSampleCacheEntry

// AudioHeap_DiscardSampleCacheEntry — STRUCTURAL PASS (0x204 / 129 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 2-jr USO bundle
// (named fn + 1 trailing helper) — deferred USO re-split. The named
// leading fn is a table slot find/allocate scan.
//
//   int AudioHeap_DiscardSampleCacheEntry(K *key) {
//     S   *g   = &D_0;
//     int  n   = *(int*)(g + 0x2020);                 // entry count
//     if (n <= 0) return 0;
//     char *tbl = *(char**)(g + 0x2030);              // record table
//     int  i = 0, result = 0;
//     byte kb = key->b_2;
//     do {
//       char *e = tbl + i;
//       byte t2 = e->b_2, t3 = e->b_3;
//       if (t2 == 0xFF) { ... free slot ... }
//       if (t2 == kb)   { ... matched ...   }
//       ... advance i, accumulate result ...
//     } while (i < n);
//     return result;                                   // slot index
//   }
//
// Struct-typing reference: word &D_0+0x2020 is the live entry count,
//   pointer &D_0+0x2030 the record-table base (same &D_0 state block
//   as the AudioHeap_ResetStep / gl_func_0001FBD4 sprite subsystem).
//   Each record carries match bytes at +2 / +3 compared against the
//   key's byte +2; the constants 0xFF and 0x7F are the empty-slot and
//   mask/sentinel markers. This is the find-existing-or-claim-free
//   slot scan for that registry table (the lower-level companion to
//   the AudioHeap_AllocTemporarySampleCacheEntry list-insert helper).
// Caps (DEFERRED): single jr $ra (the "2-jr bundle" note is STALE;
//   .s is 0x204/115 words, ONE function). Find-existing-or-claim-
//   free slot scan for the registry table (lower-level companion to
//   the AudioHeap_AllocTemporarySampleCacheEntry list-insert). Real-C STRUCTURAL body below
//   per the analysis (count &D_0+0x2020, table &D_0+0x2030, per-
//   record match bytes +2/+3 vs key->2, 0xFF empty-slot / 0x7F
//   sentinel). Byte-match deferred — scan-loop / branch schedule.
//   Name pre-checked: no extern reuse (collision-safe).
/* EXACT (run 144, agent-c): the cache-entry test is a negated early `continue`
 * (OoT DiscardSampleCacheEntry spells it as one if-block); that flips the fontId /
 * fontId*20 cursor colouring to the target s5 / s4. */
/* run 141 (agent-c): OoT's AudioHeap_DiscardSampleCacheEntry with
 * AudioHeap_UnapplySampleCacheForFont written inline (instrument + drum loops, no sfx
 * loop) and gAudioCtx as a typed extern (91.21 -> 98.87 fuzzy, 112 = 112 words; decl
 * order fontId first puts numFonts at sp+0x40). Left: fontId / fontId*20 cursor colour
 * s5 / s4 swapped (s4 / s5 in the target). The run-137 hand decode is replaced. */
extern int gl_func_00036A04();
/* Instrument / Drum / SoundFont / AudioTable from audio.h (run 522); the entry is a
 * SampleCacheEntry (its s8 sampleBankId gives the lb, not lbu, in the compares). */
extern AudioContext gAudioContext_221D8;

void AudioHeap_DiscardSampleCacheEntry(SampleCacheEntry *entry) {
    s32 fontId;
    s32 numFonts;
    s32 sampleBankId1;
    s32 sampleBankId2;

    numFonts = gAudioContext_221D8.soundFontTable->header.numEntries;
    for (fontId = 0; fontId < numFonts; fontId++) {
        sampleBankId1 = gAudioContext_221D8.soundFontList[fontId].sampleBankId1;
        sampleBankId2 = gAudioContext_221D8.soundFontList[fontId].sampleBankId2;
        if (!(((sampleBankId1 != 0xFF) && (entry->sampleBankId == sampleBankId1)) ||
              ((sampleBankId2 != 0xFF) && (entry->sampleBankId == sampleBankId2)) || entry->sampleBankId == 0)) {
            continue;
        }
        {
            if (CALL(AudioHeap_SearchCaches)(1, 2, fontId) != 0) {
                if (CALL(AudioLoad_IsFontLoadComplete)(fontId) != 0) {
                    Drum *drum;
                    Instrument *inst;
                    s32 instId;
                    s32 drumId;

                    for (instId = 0; instId < gAudioContext_221D8.soundFontList[fontId].numInstruments; instId++) {
                        inst = (Instrument *)CALL(Audio_GetInstrumentInner)(fontId, instId);
                        if (inst != NULL) {
                            if (inst->normalRangeLo != 0) {
                                gl_func_00036A04(entry, inst->lowPitchTunedSample.sample);
                            }
                            if (inst->normalRangeHi != 0x7F) {
                                gl_func_00036A04(entry, inst->highPitchTunedSample.sample);
                            }
                            gl_func_00036A04(entry, inst->normalPitchTunedSample.sample);
                        }
                    }

                    for (drumId = 0; drumId < gAudioContext_221D8.soundFontList[fontId].numDrums; drumId++) {
                        drum = (Drum *)CALL(Audio_GetDrum)(fontId, drumId);
                        if (drum != NULL) {
                            gl_func_00036A04(entry, drum->tunedSample.sample);
                        }
                    }
                }
            }
        }
    }
}

/* Guarded bitfield update: if(a1 && a0->8==a1->4){ a1->4=a0->0xC;
 * *a1 = ((a0[1]<<2)&0xC)|(*a1&~0xC); }. Structure exact; the bitfield
 * intermediates renumber (allocno cap). CAP: regalloc, stays NM
 * (INSN_PATCH REMOVED 2026-05-23 per
 * feedback_no_instruction_forcing_matches_policy). */
typedef struct {
    unsigned char hi : 4;
    unsigned char f : 2;
    unsigned char lo : 2;
} B22398;
void AudioHeap_UnapplySampleCache(SampleCacheEntry *entry, Sample *sample) {
    if (sample != NULL) {
        if (sample->sampleAddr == entry->allocatedAddr) {
            sample->sampleAddr = entry->sampleAddr;
            ((B22398 *)sample)->f = entry->origMedium; /* Sample.medium through the u8 view */
        }
    }
}

// AudioHeap_AllocPersistentSampleCacheEntry — STRUCTURAL PASS (0x88 / 34 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A find-or-append slot allocator over the &D_26B8 array,
// in the AudioHeap_AllocTemporarySampleCacheEntry / AudioHeap_DiscardSampleCacheEntry registry family.
//
//   void *AudioHeap_AllocPersistentSampleCacheEntry(int key) {
//     int found = (*lookup)(&D_26B8, key);            // jal 0 USO-rel
//     if (found != 0) return found;                    // existing
//     int   i    = *(int*)(&D_0 + 0x2948);             // append index
//     char *slot = (char*)&D_26B8 + i*0x14 + 0x10;     // stride 0x14
//     slot->b_0  = 1;                                   // mark in-use
//     slot->w_8  = key;                                 // store key
//     slot->w_10 = 0;                                   // init field
//     *(int*)(&D_0 + 0x2948) = i + 1;                   // count++
//     return slot;
//   }
//
// Struct-typing reference: &D_26B8 is a fixed-stride table (entry
//   size 0x14, the live sub-record at +0x10 within each entry — the
//   index math is count*5<<2 = count*0x14). Word &D_0+0x2948 is the
//   append cursor / live count for that table. A new entry's byte +0
//   is the in-use flag (set 1), word +8 holds the key, word +0x10 an
//   init-zero field. Lookup is the USO-relocated `jal 0` helper
//   (resolved at load) keyed on the &D_26B8 descriptor. This is the
//   compact find-or-create-by-append companion to the
//   AudioHeap_AllocTemporarySampleCacheEntry list-insert / AudioHeap_DiscardSampleCacheEntry slot-scan.
// Caps (DEFERRED): single jr $ra. Compact find-or-create-by-append
//   companion to AudioHeap_AllocTemporarySampleCacheEntry / AudioHeap_DiscardSampleCacheEntry. Real-C
//   STRUCTURAL body below per the analysis (jal-0 USO-reloc lookup
//   keyed on the &D_26B8 descriptor; on hit append a 0x14-stride
//   entry at index *(&D_0+0x2948): entry[0]=1, entry[8]=lookup
//   result, entry[0x10]=arg, then count++). Byte-match deferred —
//   placeholder jal-0 lookup needs USO reloc infra + branch/index
//   schedule. Name pre-checked: no extern reuse (collision-safe).
//   gl_func_00000000 = canonical never-defined USO placeholder.
extern int gl_func_00000000();
void *AudioHeap_AllocPersistentSampleCacheEntry(int arg) {
    AudioContext *D = (AudioContext *)&gAudioContext; /* all 5 sites: Sym 1255 */
    AudioSampleCache *cache = &D->persistentSampleCache;
    int r = CALL(AudioHeap_Alloc)(&cache->pool, arg);
    if (r == 0) {
        return 0;
    }
    {
        SampleCacheEntry *e = &cache->entries[D->persistentSampleCache.numEntries];
        e->inUse = 1;
        e->allocatedAddr = (u8 *)r;
        e->size = arg;
        D->persistentSampleCache.numEntries = D->persistentSampleCache.numEntries + 1;
        return e;
    }
}

// AudioHeap_DiscardSampleCaches — redecoded 2026-07-31 (78.5% NM wrap; the old
// STRUCTURAL-PASS key-scan sketch here was WRONG: no key param, no
// 0x1E14 clear, void return; see the decode comment inside the NM
// block). Registry bulk-dispatch sibling of AudioHeap_DiscardSampleCacheEntry.
// Residual cap (probed, documented): uopt candidate-rank rotation of
// the base/off/i s-reg trio (target s5/s6/s7, built s7/s5/s6) —
// decl-order inert for the pair, proxy-extern sum spills the base
// wholesale, mutation-base (p=&D-4; if(1){p+=4;}) holds it whole-fn
// but ranks it BELOW the induction/index webs (all-%lo-foldable-lw
// use web gets the cupcosts lu->reg discount). Plus coupled 255-$at
// vs hoisted-t0 compares and continue-path n-reload delay picks.
/* EXACT (run 144, agent-c): OoT AudioHeap_DiscardSampleCaches over the persistent
 * cache only, DiscardSampleCacheForFont + UnapplySampleCacheForFont inline. Two source
 * facts: one 0xFF test compared unsigned ((u32)sampleBankId1 != 0xFF) so the two 255s
 * are separate constants (each a fresh li at,255, no hoisted t0), and a non-matching
 * cache entry BREAKS out of the entry loop (target bnezl to the font-loop tail). */
/* Fonts / instruments / drums typed from audio.h (run 522); the cache entry is audio.h's
 * SampleCacheEntry (s8 sampleBankId since run 525). */
extern AudioContext gAudioContext_22464T;
#define gl_22464_gAudioCtx gAudioContext_22464T
extern int gl_func_00036A04();
#define AudioHeap_SearchCaches (void *)CALL(AudioHeap_SearchCaches)
#define AudioLoad_IsFontLoadComplete CALL(AudioLoad_IsFontLoadComplete)
#define Audio_GetInstrumentInner (Instrument *)CALL(Audio_GetInstrumentInner)
#define Audio_GetDrum (Drum *)CALL(Audio_GetDrum)
#define AudioHeap_UnapplySampleCache gl_func_00036A04

#define GL22464_UNAPPLY(entry, fontId) \
    for (instId = 0; instId < gl_22464_gAudioCtx.soundFontList[fontId].numInstruments; instId++) { \
        inst = Audio_GetInstrumentInner(fontId, instId); \
        if (inst != NULL) { \
            if (inst->normalRangeLo != 0) { AudioHeap_UnapplySampleCache(entry, inst->lowPitchTunedSample.sample); } \
            if (inst->normalRangeHi != 0x7F) { AudioHeap_UnapplySampleCache(entry, inst->highPitchTunedSample.sample); } \
            AudioHeap_UnapplySampleCache(entry, inst->normalPitchTunedSample.sample); \
        } \
    } \
    for (drumId = 0; drumId < gl_22464_gAudioCtx.soundFontList[fontId].numDrums; drumId++) { \
        drum = Audio_GetDrum(fontId, drumId); \
        if (drum != NULL) { AudioHeap_UnapplySampleCache(entry, drum->tunedSample.sample); } \
    }

void AudioHeap_DiscardSampleCaches(void) {
    s32 fontId;
    s32 j;
    s32 numFonts;
    Drum *drum;
    Instrument *inst;
    s32 instId;
    s32 drumId;
    SampleCacheEntry *entry;
    s32 sampleBankId1;
    s32 sampleBankId2;

    numFonts = gl_22464_gAudioCtx.soundFontTable->header.numEntries;
    for (fontId = 0; fontId < numFonts; fontId++) {
        sampleBankId1 = gl_22464_gAudioCtx.soundFontList[fontId].sampleBankId1;
        sampleBankId2 = gl_22464_gAudioCtx.soundFontList[fontId].sampleBankId2;
        if ((((u32)sampleBankId1 != 0xFF) || (sampleBankId2 != 0xFF)) &&
            (AudioHeap_SearchCaches(1, 3, fontId) != NULL) && AudioLoad_IsFontLoadComplete(fontId)) {
            for (j = 0; j < gl_22464_gAudioCtx.persistentSampleCache.numEntries; j++) {
                entry = &gl_22464_gAudioCtx.persistentSampleCache.entries[j];
                if ((entry->sampleBankId != sampleBankId1) && (entry->sampleBankId != sampleBankId2) &&
                    (entry->sampleBankId != 0)) {
                    break;
                }
                GL22464_UNAPPLY(entry, fontId)
            }
        }
    }
}
#undef gl_22464_gAudioCtx
#undef gAudioCtx /* the AudioHeap pool / cache block (run 518) */
#undef GL22464_UNAPPLY
#undef AudioHeap_SearchCaches
#undef AudioLoad_IsFontLoadComplete
#undef Audio_GetInstrumentInner
#undef Audio_GetDrum
#undef AudioHeap_UnapplySampleCache

/* game_libs_func_0002266C: 2-word all-zero inter-object ROM pad (0x2266C/0x22670;
 * the predecessor AudioHeap_DiscardSampleCaches ends at 0x2266C). bootup.uso Sym 1322 exports
 * section 0x36CE0 = splat 0x22674, NOT 0x2266C -- the body below starts there. */
/* (folded 2026-10-24 agent-c run 150: the two zero words are an all-zero
 * SUFFIX_BYTES_FORCE on AudioHeap_DiscardSampleCaches; expected/ symbol deleted, AudioHeap_DiscardSampleCaches grown by 8.) */

/* AudioLoad_DecreaseSampleDmaTtls (bootup.uso Sym 1322, jal'd from TextReloc @0x3AAFC; the
 * HI16/LO16 pair @0x36CE0/0x36CE4 = Data sym1255 @0x345C0, addend 0 -> the existing
 * own zero extern gAudioContext_345c0, the registry base of the 24E28 block).
 * Two-pass countdown/timer processor over the global record array (base
 * REG[0x1E08], stride 0x10, ONE contiguous array): pass 1 covers records
 * [0, REG[0x1E10]), pass 2 continues [REG[0x1E10], REG[0x1E0C)) (0x1E0C is a
 * TOTAL). Per record: rec[14] countdown byte decremented on every nonzero tick;
 * on reaching 0, rec[13] = queue tail, queue[tail] = index, tail++ (pass 1: tail
 * REG[0x201A], queue REG[0x1E18]; pass 2: REG[0x201B]/REG[0x1F18]). Finally
 * REG[0x1E14] = 0. Levers: base referenced DIRECTLY through a macro (single a2
 * base materialization); `unsigned int cd` (NOT u8) kills the shared ucvt
 * widening web that stole $a2 from the base; store-forward reload test
 * `if (rec[14] == 0)` keeps the decrement in temps; `rec = (u8*)(i*16); rec +=
 * base;` mutation form gives the offset-first addu (008e1821). Counts reloaded
 * per iteration (char-store alias). */
extern int gAudioContext_345c0;
#define gAudioCtx_22674 (*(AudioContext *)&gAudioContext_345c0)
void AudioLoad_DecreaseSampleDmaTtls(void) {
    unsigned int i;
    unsigned int cd;
    unsigned char *rec;

    for (i = 0; i < gAudioCtx_22674.sampleDmaListSize1; i++) {
        rec = (unsigned char *)(i * 16); rec += (unsigned int)gAudioCtx_22674.sampleDmas;
        cd = rec[14];
        if (cd != 0) {
            rec[14] = cd - 1;
            if (rec[14] == 0) {
                rec[13] = gAudioCtx_22674.sampleDmaReuseQueue1WrPos;
                gAudioCtx_22674.sampleDmaReuseQueue1[gAudioCtx_22674.sampleDmaReuseQueue1WrPos] = i;
                gAudioCtx_22674.sampleDmaReuseQueue1WrPos += 1;
            }
        }
    }
    for (i = gAudioCtx_22674.sampleDmaListSize1; i < gAudioCtx_22674.sampleDmaCount; i++) {
        rec = (unsigned char *)(i * 16); rec += (unsigned int)gAudioCtx_22674.sampleDmas;
        cd = rec[14];
        if (cd != 0) {
            rec[14] = cd - 1;
            if (rec[14] == 0) {
                rec[13] = gAudioCtx_22674.sampleDmaReuseQueue2WrPos;
                gAudioCtx_22674.sampleDmaReuseQueue2[gAudioCtx_22674.sampleDmaReuseQueue2WrPos] = i;
                gAudioCtx_22674.sampleDmaReuseQueue2WrPos += 1;
            }
        }
    }
    gAudioCtx_22674.unused1E14 = 0;
}
#undef gAudioCtx_22674

// AudioLoad_DmaSampleData — STRUCTURAL PASS (0x33C / 207 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A custom HEAP ALLOCATOR (first-fit block walk) in the
// game_libs memory subsystem. -0x50 frame, s0/s1/ra saved.
//
//   void *AudioLoad_DmaSampleData(void *a0, int size, void *arena, void *a3) {
//     S *g = &D_0;
//     if (arena == 0) {                                // use default
//       arena_end  = g->w_1E10;
//       if (a3->b_0 < arena_end) { ... }
//     }
//     char *base = g->w_1E08;                           // block table
//     char *end  = g->w_1E10;
//     char *free = g->w_1E0C;                            // free cursor
//     for (int idx = 0; ; idx++) {
//       Blk *b = base + idx*0x10;                         // 0x10 hdr
//       int  sz = b->w_4;
//       if (size <= sz) {                                  // fits?
//         short cap = b->h_A;
//         if (cap - size >= ...) return b;                 // first-fit
//       }
//       ... advance / split / fail ...
//     }
//   }
//
// Struct-typing reference: a fixed-stride block-header heap. Arena
//   globals live in the &D_0 state block — word &D_0+0x1E08 is the
//   block-table base, &D_0+0x1E0C the free/alloc cursor, &D_0+0x1E10
//   the arena end (same &D_0+0x1Exx region the AudioHeap_Init /
//   AudioHeap_DiscardSampleCaches routines clear at +0x1E0C / +0x1E14). Each block
//   is a 0x10-byte header (idx<<4) with word +4 = block size and
//   halfword +0xA = capacity/free count; the loop is a first-fit
//   search comparing the requested `size` against block free space.
//   The low-level allocator under the AudioHeap_AllocZeroed alloc helper /
//   AudioHeap_AllocTemporarySampleCacheEntry registry family.
// Caps (DEFERRED): CLEAN single jr $ra. Custom first-fit HEAP
//   ALLOCATOR (low-level allocator under the AudioHeap_AllocZeroed /
//   AudioHeap_AllocTemporarySampleCacheEntry family). Real-C STRUCTURAL body below per the
//   analysis (arena globals &D_0+0x1E08 table base / +0x1E0C free
//   cursor / +0x1E10 end; 0x10-byte block headers, word+4 = size,
//   halfword+0xA = capacity; first-fit walk returning the first
//   block whose free space fits `size`). Byte-match deferred —
//   allocator loop / split-or-advance branch schedule. Name
//   pre-checked: no extern reuse (collision-safe).
// AudioLoad_DmaSampleData — DEEP RECONSTRUCTION (game_libs first-fit heap allocator).
// State block at &D_00000000: D+0x1E08 = block-table base, D+0x1E0C = block
// count, D+0x1E10 = arena-end / preferred index. Two parallel free-index
// rings: D+0x2019/0x201B cursor+limit + D+0x1F18[] index array (ring A);
// D+0x2018/0x201A/0x201B cursor+limits + D+0x1E18[] index array (ring B).
// D+0x207C = registration counter. Each block is a 0x10-byte header:
// +0x0 = base ptr, +0x4 = block size, +0x8 = capacity copy, +0xA = capacity
// (u16), +0xD = back-link byte, +0xE = state byte (0 free, 0x20/2/3 modes).
// Reconstruction ~79.9% NM, no episode. Logic + control flow match the target
// instruction-for-instruction (size 205 vs 207 words); residual is register
// COLORING + a 48-byte FRAME-SIZE gap (target -80 keeps the loop index in $a0;
// ours spills one extra local → -128). KEY LEVER: the state block must be a
// distinct array extern (gl_d_00022760[]) referenced DIRECTLY in every deref so
// IDO materializes the base once per block (lui;addiu;lw off) and reuses it —
// (char*)&D_00000000+off constant-folds to per-access lui;lw and diverges hard.
// Residual is permuter territory (coloring/frame); not reached 0 here.
/* EXACT 2026-10-24 (agent-c run 141, 98.25 -> 100): OoT's AudioLoad_DmaSampleData
 * (load.c) verbatim with OoT's RdPos-first empty tests, once gAudioCtx is a TYPED
 * extern struct (gAudioContext_22760T) instead of the `*(T *)&D` cast (run 140,
 * 98.19: 206 of 207 words, the cast form needed WrPos-first spellings).
 * gAudioCtx: curAudioFrameDmaQueue 0x16BC, curAudioFrameDmaIoMsgBuf 0x17D4,
 * curAudioFrameDmaCount 0x207C; "SUPERDMA" literal = module rodata 0x1AA84
 * (sStr_SUPERDMA_1AA84, pinned 0x1AA84). Run-140 residual (now gone):
 * `if (ttl == 0) { ...; RdPos1++; }` (target: beql with the increment in the delay
 * slot, one word longer) and two compare-operand / t-register orders. */
typedef struct { u8 *ramAddr; u32 devAddr; u16 sizeUnused; u16 size; u8 unused; u8 reuseIndex; u8 ttl; } gl_22760_SampleDma;
typedef struct { char pad[0x18]; } gl_22760_MQ;
typedef struct { char pad[0x18]; } gl_22760_IoMesg;
typedef struct {
    char pad0[0x16BC]; gl_22760_MQ curAudioFrameDmaQueue; char pad16d4[0x17D4 - 0x16D4]; gl_22760_IoMesg curAudioFrameDmaIoMsgBuf[64];
    char pad1dd4[0x1E08 - 0x17D4 - 64 * 0x18]; gl_22760_SampleDma *sampleDmas; u32 sampleDmaCount; u32 sampleDmaListSize1; char pad1e14[4];
    u8 sampleDmaReuseQueue1[0x100]; u8 sampleDmaReuseQueue2[0x100];
    u8 sampleDmaReuseQueue1RdPos; u8 sampleDmaReuseQueue2RdPos; u8 sampleDmaReuseQueue1WrPos; u8 sampleDmaReuseQueue2WrPos;
    char pad201c[0x207C - 0x201C]; s32 curAudioFrameDmaCount;
} gl_22760_Ctx;
extern gl_22760_Ctx gAudioContext_22760T;
#define gl_22760_gAudioCtx gAudioContext_22760T
extern char sStr_SUPERDMA_1AA84[];
extern int gl_ref_00038604();
#define AudioLoad_Dma gl_ref_00038604

void *AudioLoad_DmaSampleData(u32 devAddr, u32 size, s32 arg2, u8 *dmaIndexRef, s32 medium) {
    s32 pad1;
    gl_22760_SampleDma *dma;
    s32 hasDma = 0;
    u32 dmaDevAddr;
    u32 pad2;
    u32 dmaIndex;
    u32 transfer;
    s32 bufferPos;
    u32 i;

    if (arg2 != 0 || *dmaIndexRef >= gl_22760_gAudioCtx.sampleDmaListSize1) {
        for (i = gl_22760_gAudioCtx.sampleDmaListSize1; i < gl_22760_gAudioCtx.sampleDmaCount; i++) {
            dma = &gl_22760_gAudioCtx.sampleDmas[i];
            bufferPos = devAddr - dma->devAddr;
            if (0 <= bufferPos && (u32)bufferPos <= dma->size - size) {
                if (dma->ttl == 0 && gl_22760_gAudioCtx.sampleDmaReuseQueue2RdPos != gl_22760_gAudioCtx.sampleDmaReuseQueue2WrPos) {
                    if (dma->reuseIndex != gl_22760_gAudioCtx.sampleDmaReuseQueue2RdPos) {
                        gl_22760_gAudioCtx.sampleDmaReuseQueue2[dma->reuseIndex] =
                            gl_22760_gAudioCtx.sampleDmaReuseQueue2[gl_22760_gAudioCtx.sampleDmaReuseQueue2RdPos];
                        gl_22760_gAudioCtx.sampleDmas[gl_22760_gAudioCtx.sampleDmaReuseQueue2[gl_22760_gAudioCtx.sampleDmaReuseQueue2RdPos]]
                            .reuseIndex = dma->reuseIndex;
                    }
                    gl_22760_gAudioCtx.sampleDmaReuseQueue2RdPos++;
                }
                dma->ttl = 32;
                *dmaIndexRef = (u8)i;
                return &dma->ramAddr[devAddr - dma->devAddr];
            }
        }

        if (arg2 == 0) {
            goto search_short_lived;
        }

        if (gl_22760_gAudioCtx.sampleDmaReuseQueue2RdPos != gl_22760_gAudioCtx.sampleDmaReuseQueue2WrPos && arg2 != 0) {
            dmaIndex = gl_22760_gAudioCtx.sampleDmaReuseQueue2[gl_22760_gAudioCtx.sampleDmaReuseQueue2RdPos];
            gl_22760_gAudioCtx.sampleDmaReuseQueue2RdPos++;
            dma = gl_22760_gAudioCtx.sampleDmas + dmaIndex;
            hasDma = 1;
        }
    } else {
    search_short_lived:
        dma = gl_22760_gAudioCtx.sampleDmas + *dmaIndexRef;
        i = 0;
    again:
        bufferPos = devAddr - dma->devAddr;
        if (0 <= bufferPos && (u32)bufferPos <= dma->size - size) {
            if (dma->ttl == 0) {
                if (dma->reuseIndex != gl_22760_gAudioCtx.sampleDmaReuseQueue1RdPos) {
                    gl_22760_gAudioCtx.sampleDmaReuseQueue1[dma->reuseIndex] =
                        gl_22760_gAudioCtx.sampleDmaReuseQueue1[gl_22760_gAudioCtx.sampleDmaReuseQueue1RdPos];
                    gl_22760_gAudioCtx.sampleDmas[gl_22760_gAudioCtx.sampleDmaReuseQueue1[gl_22760_gAudioCtx.sampleDmaReuseQueue1RdPos]]
                        .reuseIndex = dma->reuseIndex;
                }
                gl_22760_gAudioCtx.sampleDmaReuseQueue1RdPos++;
            }
            dma->ttl = 2;
            return dma->ramAddr + (devAddr - dma->devAddr);
        }
        dma = gl_22760_gAudioCtx.sampleDmas + i++;
        if (i <= gl_22760_gAudioCtx.sampleDmaListSize1) {
            goto again;
        }
    }

    if (!hasDma) {
        if (gl_22760_gAudioCtx.sampleDmaReuseQueue1RdPos == gl_22760_gAudioCtx.sampleDmaReuseQueue1WrPos) {
            return NULL;
        }
        dmaIndex = gl_22760_gAudioCtx.sampleDmaReuseQueue1[gl_22760_gAudioCtx.sampleDmaReuseQueue1RdPos++];
        dma = gl_22760_gAudioCtx.sampleDmas + dmaIndex;
        hasDma = 1;
    }

    transfer = dma->size;
    dmaDevAddr = devAddr & ~0xF;
    dma->ttl = 3;
    dma->devAddr = dmaDevAddr;
    dma->sizeUnused = transfer;
    AudioLoad_Dma(&gl_22760_gAudioCtx.curAudioFrameDmaIoMsgBuf[gl_22760_gAudioCtx.curAudioFrameDmaCount++], 0, 0,
                  dmaDevAddr, dma->ramAddr, transfer, &gl_22760_gAudioCtx.curAudioFrameDmaQueue, medium, sStr_SUPERDMA_1AA84);
    *dmaIndexRef = dmaIndex;
    return (devAddr - dmaDevAddr) + dma->ramAddr;
}
#undef gl_22760_gAudioCtx
#undef AudioLoad_Dma

/* AudioLoad_InitSampleDmaBuffers EXACT 2026-10-23 (agent-c run 140, 79.83 -> 100): OoT's
 * AudioLoad_InitSampleDmaBuffers (load.c) with the older (SM64-era) spellings:
 * the first fill loop recomputes its bound as `specUnk4 * (numNotes * 3)` every
 * iteration (IDO holds the 3 in s3 for the multu), and the buffer allocation size is
 * `specUnk4 * (numNotes * 4 * sizeof(SampleDma))`. gAudioCtx offsets: sampleDmas
 * 0x1E08, count 0x1E0C, listSize1 0x1E10, reuse queues 0x1E18 / 0x1F18, rd/wr
 * positions 0x2018..0x201B, specUnk4 (s16) 0x2034, buf sizes 0x2060 / 0x2064 / 0x2068,
 * numNotes 0x2070, miscPool 0x2198. */
typedef struct { u8 *ramAddr; u32 devAddr; u16 sizeUnused; u16 size; u8 unused; u8 reuseIndex; u8 ttl; } gl_22A9C_SampleDma;
typedef struct { char pad[0x10]; } gl_22A9C_Pool;
typedef struct {
    char pad0[0x1E08]; gl_22A9C_SampleDma *sampleDmas; u32 sampleDmaCount; u32 sampleDmaListSize1; char pad1e14[4];
    u8 sampleDmaReuseQueue1[0x100]; u8 sampleDmaReuseQueue2[0x100];
    u8 sampleDmaReuseQueue1RdPos; u8 sampleDmaReuseQueue2RdPos; u8 sampleDmaReuseQueue1WrPos; u8 sampleDmaReuseQueue2WrPos;
    char pad201c[0x2034 - 0x201C]; s16 specUnk4; char pad2036[0x2060 - 0x2036];
    s32 sampleDmaBufSize1; s32 sampleDmaBufSize2; s32 sampleDmaBufSize; char pad206c[4]; s32 numNotes;
    char pad2074[0x2198 - 0x2074]; gl_22A9C_Pool miscPool;
} gl_22A9C_Ctx;
#define gl_22A9C_gAudioCtx (*(gl_22A9C_Ctx *)&gAudioContext)
#define AudioHeap_Alloc (void *)CALL(AudioHeap_Alloc)
#define AudioHeap_AllocAttemptExternal (u8 *)CALL(AudioHeap_AllocAttemptExternal)
#define AudioHeap_WritebackDCache CALL(AudioHeap_WritebackDCache)

void AudioLoad_InitSampleDmaBuffers(s32 numNotes) {
    gl_22A9C_SampleDma *dma;
    s32 i;
    s32 t2;
    s32 j;

    gl_22A9C_gAudioCtx.sampleDmaBufSize = gl_22A9C_gAudioCtx.sampleDmaBufSize1;
    gl_22A9C_gAudioCtx.sampleDmas = AudioHeap_Alloc(&gl_22A9C_gAudioCtx.miscPool, gl_22A9C_gAudioCtx.specUnk4 * (gl_22A9C_gAudioCtx.numNotes * 4 * sizeof(gl_22A9C_SampleDma)));
    for (i = 0; i < gl_22A9C_gAudioCtx.specUnk4 * (gl_22A9C_gAudioCtx.numNotes * 3); i++) {
        dma = &gl_22A9C_gAudioCtx.sampleDmas[gl_22A9C_gAudioCtx.sampleDmaCount];
        dma->ramAddr = AudioHeap_AllocAttemptExternal(&gl_22A9C_gAudioCtx.miscPool, gl_22A9C_gAudioCtx.sampleDmaBufSize);
        if (dma->ramAddr == NULL) {
            break;
        } else {
            AudioHeap_WritebackDCache(dma->ramAddr, gl_22A9C_gAudioCtx.sampleDmaBufSize);
            dma->size = gl_22A9C_gAudioCtx.sampleDmaBufSize;
            dma->devAddr = 0;
            dma->sizeUnused = 0;
            dma->unused = 0;
            dma->ttl = 0;
            gl_22A9C_gAudioCtx.sampleDmaCount++;
        }
    }

    for (i = 0; (u32)i < gl_22A9C_gAudioCtx.sampleDmaCount; i++) {
        gl_22A9C_gAudioCtx.sampleDmaReuseQueue1[i] = i;
        gl_22A9C_gAudioCtx.sampleDmas[i].reuseIndex = i;
    }

    for (i = gl_22A9C_gAudioCtx.sampleDmaCount; i < 0x100; i++) {
        gl_22A9C_gAudioCtx.sampleDmaReuseQueue1[i] = 0;
    }

    gl_22A9C_gAudioCtx.sampleDmaReuseQueue1RdPos = 0;
    gl_22A9C_gAudioCtx.sampleDmaReuseQueue1WrPos = gl_22A9C_gAudioCtx.sampleDmaCount;
    gl_22A9C_gAudioCtx.sampleDmaListSize1 = gl_22A9C_gAudioCtx.sampleDmaCount;
    gl_22A9C_gAudioCtx.sampleDmaBufSize = gl_22A9C_gAudioCtx.sampleDmaBufSize2;

    for (j = 0; j < gl_22A9C_gAudioCtx.numNotes; j++) {
        dma = &gl_22A9C_gAudioCtx.sampleDmas[gl_22A9C_gAudioCtx.sampleDmaCount];
        dma->ramAddr = AudioHeap_AllocAttemptExternal(&gl_22A9C_gAudioCtx.miscPool, gl_22A9C_gAudioCtx.sampleDmaBufSize);
        if (dma->ramAddr == NULL) {
            break;
        } else {
            AudioHeap_WritebackDCache(dma->ramAddr, gl_22A9C_gAudioCtx.sampleDmaBufSize);
            dma->size = gl_22A9C_gAudioCtx.sampleDmaBufSize;
            dma->devAddr = 0U;
            dma->sizeUnused = 0;
            dma->unused = 0;
            dma->ttl = 0;
            gl_22A9C_gAudioCtx.sampleDmaCount++;
        }
    }

    for (i = gl_22A9C_gAudioCtx.sampleDmaListSize1; (u32)i < gl_22A9C_gAudioCtx.sampleDmaCount; i++) {
        gl_22A9C_gAudioCtx.sampleDmaReuseQueue2[i - gl_22A9C_gAudioCtx.sampleDmaListSize1] = i;
        gl_22A9C_gAudioCtx.sampleDmas[i].reuseIndex = i - gl_22A9C_gAudioCtx.sampleDmaListSize1;
    }

    for (i = gl_22A9C_gAudioCtx.sampleDmaCount; i < 0x100; i++) {
        gl_22A9C_gAudioCtx.sampleDmaReuseQueue2[i] = gl_22A9C_gAudioCtx.sampleDmaListSize1;
    }

    gl_22A9C_gAudioCtx.sampleDmaReuseQueue2RdPos = 0;
    gl_22A9C_gAudioCtx.sampleDmaReuseQueue2WrPos = gl_22A9C_gAudioCtx.sampleDmaCount - gl_22A9C_gAudioCtx.sampleDmaListSize1;
}
#undef gl_22A9C_gAudioCtx
#undef AudioHeap_Alloc
#undef AudioHeap_AllocAttemptExternal
#undef AudioHeap_WritebackDCache

// AudioLoad_IsFontLoadComplete — STRUCTURAL PASS (0x78 / 30 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A small readiness/availability predicate over the
// per-index state-byte array at &D_0+0x2C40.
//
//   int AudioLoad_IsFontLoadComplete(int idx) {
//     if (idx != 0xFF) {
//       byte st = *(byte*)(&D_0 + 0x2C40 + idx);        // state byte
//       if (st >= 2) return 1;                           // ready
//       int j = jal 0x38174(1);                          // 0x0C00E05D
//       byte st2 = *(byte*)(&D_0 + 0x2C40 + j);
//       if (st2 >= 2) return 1;
//       return 1;                                         // (default)
//     }
//     return 1;                                           // 0xFF sentinel
//   }
//
// Struct-typing reference: &D_0+0x2C40 is a per-index byte array of
//   slot states; a value >= 2 means "ready/active". The 0xFF index is
//   a null/none sentinel (treated as trivially ready). On a not-ready
//   slot the function calls the fixed USO-relocated routine
//   0x0C00E05D (≈0x38174) with arg 1 — a poll/advance that returns a
//   (possibly different) index — then re-tests its state byte. The
//   net result is a boolean readiness flag. A status-query helper of
//   the same &D_0 sprite/registry subsystem (the 0x2C40 byte array
//   sits alongside the 0x2CF0/0x2CF1 state bytes used by
//   AudioHeap_ResetStep / AudioHeap_Init).
// Caps (DEFERRED): single jr $ra. Status-query readiness helper of
//   the &D_0 sprite/registry subsystem (0x2C40 byte status array
//   alongside the 0x2CF0/0x2CF1 state bytes). Real-C STRUCTURAL body
//   below per the analysis (a0==0xFF -> ready; else status =
//   *(&D_0+0x2C40+a0); if status<2 ready; else poll a USO-reloc
//   helper(1) and re-check its slot; ready unless that slot is also
//   <2). Byte-match deferred — placeholder jal-0 poll needs USO
//   reloc infra + branch schedule. Name pre-checked: no extern reuse
//   (collision-safe). gl_func_00000000 = canonical never-defined
//   USO placeholder for the poll.
// 2026-10-14 EXACT (agent-c): the "USO reloc infra" residual was decode
//   shape. The entry `or a1,a0,zero` is the poll's REAL second argument
//   (38174(1, a0), baked jal pinned gl_ref_00038174), and the final test
//   is `>= 2 -> 1; return 0` (the `< 2 -> 0` order inverts the bnez).
extern int D_00000000;
extern int gl_ref_00038174();
int AudioLoad_IsFontLoadComplete(int a0) {
    char *st = (char *)&gAudioContext + 0x2C40;
    int r;
    if (a0 == 0xFF) {
        return 1;
    }
    if (*(unsigned char *)(st + a0) >= 2) {
        return 1;
    }
    r = gl_ref_00038174(1, a0);
    if (*(unsigned char *)(st + r) >= 2) {
        return 1;
    }
    return 0;
}

// AudioLoad_IsSeqLoadComplete — STRUCTURAL PASS (0x78 / 30 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). Near-identical SIBLING of AudioLoad_IsFontLoadComplete — same
// readiness predicate, different state-byte array base.
//
//   int AudioLoad_IsSeqLoadComplete(int idx) {
//     if (idx != 0xFF) {
//       byte st = *(byte*)(&D_0 + 0x2C70 + idx);        // state byte
//       if (st >= 2) return 1;                           // ready
//       int j = jal 0x38174(0);                          // 0x0C00E05D
//       byte st2 = *(byte*)(&D_0 + 0x2C70 + j);
//       if (st2 >= 2) return 1;
//       return 1;                                         // (default)
//     }
//     return 1;                                           // 0xFF sentinel
//   }
//
// Struct-typing reference: structurally identical to AudioLoad_IsFontLoadComplete
//   (see its comment) — readiness test "state byte >= 2", 0xFF index
//   = trivially-ready sentinel, fixed USO-reloc poll routine
//   0x0C00E05D (≈0x38174) on the not-ready path. The ONLY difference:
//   this variant queries the per-index state-byte array at
//   &D_0+0x2C70 instead of AudioLoad_IsFontLoadComplete's &D_0+0x2C40, and passes
//   0 (not 1) to the poll routine. The two are per-resource-class
//   readiness queries (the 0x2C40 / 0x2C70 byte arrays live in the
//   same &D_0 sprite/registry state region as the 0x2CF0 state bytes).
// Caps (DEFERRED): single jr $ra. Twin of AudioLoad_IsFontLoadComplete — same
//   status-query readiness helper, table &D_0+0x2C70 (vs 0x2C40)
//   and poll arg 0 (vs 1). Real-C STRUCTURAL body below per the
//   analysis. Byte-match deferred — placeholder jal-0 poll needs USO
//   reloc infra. Name pre-checked: no extern reuse (collision-safe).
//   gl_func_00000000 = canonical never-defined USO placeholder.
// 2026-10-14 EXACT (agent-c): same recipe as AudioLoad_IsFontLoadComplete -- the entry
//   `or a1,a0,zero` is the poll's REAL second argument (38174(0, a0)), and
//   the final test is `>= 2 -> 1; return 0`.
extern int D_00000000;
extern int gl_ref_00038174();
int AudioLoad_IsSeqLoadComplete(int a0) {
    char *st = (char *)&gAudioContext + 0x2C70;
    int r;
    if (a0 == 0xFF) {
        return 1;
    }
    if (*(unsigned char *)(st + a0) >= 2) {
        return 1;
    }
    r = gl_ref_00038174(0, a0);
    if (*(unsigned char *)(st + r) >= 2) {
        return 1;
    }
    return 0;
}

// AudioLoad_IsSampleLoadComplete — readiness predicate, 0x78 / 30 words, ONE function
// (single jr $ra; the old "0x168 / 90-word 5-fn bundle" note was stale).
// Third twin of AudioLoad_IsFontLoadComplete / AudioLoad_IsSeqLoadComplete: state-byte array
// &D_0+0x2C10, poll gl_ref_00038174(2, a0).
// 2026-10-14 EXACT (agent-c): same recipe as AudioLoad_IsFontLoadComplete -- the entry
//   `or a1,a0,zero` is the poll's REAL second argument (38174(2, a0)), and
//   the final test is `>= 2 -> 1; return 0`.
int AudioLoad_IsSampleLoadComplete(int a0) {
    char *st = (char *)&gAudioContext + 0x2C10;
    int r;
    if (a0 == 0xFF) {
        return 1;
    }
    if (*(unsigned char *)(st + a0) >= 2) {
        return 1;
    }
    r = gl_ref_00038174(2, a0);
    if (*(unsigned char *)(st + r) >= 2) {
        return 1;
    }
    return 0;
}

void AudioLoad_SetFontLoadStatus(int a0, int a1) {
    if (a0 != 0xFF) {
        if (((AudioContext *)&gAudioContext)->fontLoadStatus[a0] != 5) {
            ((AudioContext *)&gAudioContext)->fontLoadStatus[a0] = a1;
        }
    }
}

void AudioLoad_SetSeqLoadStatus(int a0, int a1) {
    if (a0 != 0xFF) {
        if (((AudioContext *)&gAudioContext)->seqLoadStatus[a0] != 5) {
            ((AudioContext *)&gAudioContext)->seqLoadStatus[a0] = a1;
        }
    }
}

void AudioLoad_SetSampleFontLoadStatus(int a0, int a1) {
    if (a0 != 0xFF) {
        if (((AudioContext *)&gAudioContext)->sampleFontLoadStatus[a0] != 5) {
            ((AudioContext *)&gAudioContext)->sampleFontLoadStatus[a0] = a1;
        }
    }
}

/* Header at a0: a0[0]=s16 count, a0+2=s16 (set to a2), a0+4=int (set to a1).
 * For each of `count` 16-byte elements (starting at a0), if elem->0x14 != 0 AND
 * elem->0x18(s8) == 2, add a1 to elem->0x10. Reloc-free, 24 insns, BYTE-EXACT.
 *
 * MATCH KEYS: (a) 3rd param `unsigned short a2` -> IDO arg-home `sw a2,8(sp)`
 * with no sign-extension; (b) named `short n = *a0;` reloaded in the modify
 * branch -> count in $v1, counter in $v0; (c) `if (n>0){ do{}while(i<n); }`
 * form + a redundant `i = 0;` reassignment inside the guard -> IDO sinks the
 * counter init into the blez delay slot and colors cursor=$a2 (home-freed arg
 * reg) / const 2=$a3, keeping the two header stores adjacent before the guard. */
void AudioLoad_InitTable(AudioTable *a0, int a1, unsigned short a2) {
    int i = 0;
    short n = a0->header.numEntries;
    AudioTableEntry *cursor; /* cursor[1] = entries[i]: the header is the 0x10 slot before entries[0] */
    a0->header.unkMediumParam = a2;
    a0->header.romAddr = a1;
    if (n > 0) {
        i = 0;
        cursor = (AudioTableEntry *)a0;
        do {
            i++;
            if (cursor[1].size != 0 && cursor[1].medium == 2) { /* MEDIUM_CART: rom-relative -> absolute */
                cursor[1].romAddr += a1;
                n = a0->header.numEntries;
            }
            cursor++;
        } while (i < n);
    }
}

/* AudioLoad_SyncLoadSeqFonts (0xB0, 44 insns): run-list reader over the halfword-indexed
 * byte stream at *(D+0x2028), sibling of AudioLoad_AsyncLoadFont / AudioLoad_DiscardSeqFonts.
 * if (idx >= u16 D+0x202C) return 0; cur = buf16[idx]; cnt = buf[cur++];
 * per element last = buf[cur++], ret = f(last) (baked jal 0x37EA4 =
 * gl_ref_00037EA4); then *out = last (0xFF if the run is empty); return ret
 * (uninitialised on an empty run = the `lw v0,0x28(sp)` home fill).
 * BYTE-EXACT 2026-10-14 (agent-c), 71.68 -> 100, rewritten from the target
 * words with the 232E8 recipe: struct-TYPED extern alias gAudioContext_22FC0 (base 0,
 * own type because it also carries the +0x202C limit), `*(cur + buf)`
 * index-first run-length read, top-tested `while (cnt > 0)` with `cnt--`
 * after the call. The old body wrote a guarded do-while and initialised the
 * run length after the first load. */
extern int gl_ref_00037EA4();
typedef struct { char p0[0x2028]; unsigned char *buf; unsigned short lim; } gl_22FC0_GS;
extern gl_22FC0_GS gAudioContext_22FC0;
#define GS_22FC0 gAudioContext_22FC0
int AudioLoad_SyncLoadSeqFonts(int idx, int *out) {
    int cur;
    int cnt;
    int last;
    int ret;

    if (idx >= GS_22FC0.lim) {
        return 0;
    }
    last = 0xFF;
    cur = ((unsigned short *)GS_22FC0.buf)[idx];
    cnt = *(cur + GS_22FC0.buf);
    cur++;
    while (cnt > 0) {
        last = GS_22FC0.buf[cur++];
        ret = gl_ref_00037EA4(last);
        cnt--;
    }
    *out = last;
    return ret;
}
#undef GS_22FC0


/* AudioLoad_SyncLoadSeqParts — bounds-gated dual-flag dispatch. The orphan
 * AudioLoad_SyncLoadSeqParts (lui t6,0; lhu t6,0x202C(t6) = (u16)*(&D+0x202C))
 * was the stolen prologue of gl_func_00023078: it loads the limit compared
 * at the top (a0 < limit). Merged FORWARD (one 0x60 symbol at 0x23070,
 * successor .s deleted) and reading the limit inline at the comparison makes
 * IDO hoist the lui;lhu above the prologue — the prologue-steal is C-
 * reachable (same recipe as AudioThread_InitMesgQueuesImpl). The 2nd flag check
 * uses plain `a1 & 1` — the compiler preserves a1 across the a1&2 call by
 * itself (emits `or a2,a1,zero` + spill); an explicit `int a2=a1` copy
 * instead ADDS a frame slot (+8) and breaks the match. jal 0x37D98 resolves
 * via gl_func_00037D98=0x37D98 in undefined_syms. MATCHED 2026-05-30. */
extern int gl_func_00000000();
extern int gl_func_00037D98();
void AudioLoad_SyncLoadSeqParts(int a0, int a1) {
    int local[2];
    if (a0 < (int)*(unsigned short *)&((AudioContext *)&gAudioContext)->numSequences) {
        if (a1 & 2) {
            CALL(AudioLoad_SyncLoadSeqFonts)(a0, local);
        }
        if (a1 & 1) {
            gl_func_00037D98(a0);
        }
    }
}

/* AudioLoad_SyncLoadSample EXACT 2026-10-23 (agent-c run 140, 72.77 -> 100): OoT's
 * AudioLoad_SyncLoadSample (load.c). 1080 differences: AllocSampleCache takes four
 * arguments (size, fontId, sampleAddr, s8 medium -- the s8 prototype gives the
 * sll/sra pair), and the function returns -1 when the allocation fails (no value on
 * the other paths). The three callees are blank USO jals (jal 0): prototyped aliases
 * pinned to 0. Sample bitfields: codec:4, medium:2, unk:1, isRelocated:1, size:24. */
/* Sample / sampleBankTable typed from audio.h (run 522). */
#define gl_230D0_gAudioCtx (*(AudioContext *)&gAudioContext)
extern void *gl_230d0_allocSampleCache(u32 size, s32 fontId, void *sampleAddr, s8 medium);
extern void gl_230d0_syncDmaUnkMedium(u32 devAddr, u8 *addr, u32 size, s32 unkMediumParam);
extern void gl_230d0_syncDma(u32 devAddr, u8 *addr, u32 size, s32 medium);
#define AudioHeap_AllocSampleCache gl_230d0_allocSampleCache
#define AudioLoad_SyncDmaUnkMedium gl_230d0_syncDmaUnkMedium
#define AudioLoad_SyncDma gl_230d0_syncDma

s32 AudioLoad_SyncLoadSample(Sample *sample, s32 fontId) {
    void *sampleAddr;

    if (sample->isRelocated == 1) {
        if (sample->medium != 0) {
            sampleAddr = AudioHeap_AllocSampleCache(sample->size, fontId, (void *)sample->sampleAddr, sample->medium);
            if (sampleAddr == NULL) {
                return -1;
            }

            if (sample->medium == 1) {
                AudioLoad_SyncDmaUnkMedium((u32)sample->sampleAddr, sampleAddr, sample->size, gl_230D0_gAudioCtx.sampleBankTable->header.unkMediumParam);
            } else {
                AudioLoad_SyncDma((u32)sample->sampleAddr, sampleAddr, sample->size, sample->medium);
            }
            sample->medium = 0;
            sample->sampleAddr = sampleAddr;
        }
    }
}
#undef gl_230D0_gAudioCtx
#undef AudioHeap_AllocSampleCache
#undef AudioLoad_SyncDmaUnkMedium
#undef AudioLoad_SyncDma

// AudioLoad_SyncLoadInstrument — STRUCTURAL PASS (0xD0 / 52 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A recursive handle/node-tree walker.
//
//   int AudioLoad_SyncLoadInstrument(int handle, int depth) {
//     if (depth >= 0x7F) return 0;                      // depth cap
//     N *n = (*lookup)(handle);                          // jal 0 USO
//     if (n == 0) return -1;
//     byte k1 = n->b_1;
//     if (k1 == 0) {                                      // leaf-ish
//       jal 0x37364(n->w_10, handle);                     // 0x0C00DDCF
//       jal 0x37364(n->w_10, handle);
//     } else {
//       jal 0x37364(n->w_8,  handle);                     // recurse 8
//     }
//     byte k2 = n->b_2;
//     if (k2 != 0x7F) {
//       jal 0x37364(n->w_18, handle);                     // recurse 18
//     }
//     ...
//   }
//
// Struct-typing reference: walks a handle-resolved node graph. The
//   handle is mapped to a node N via the USO-relocated lookup (`jal 0`
//   slot). N has child/next pointers at words +8, +0x10, +0x18 and
//   classifier bytes at +1 / +2 (the value 0x7F is the stop/no-child
//   sentinel, matching the same 0x7F sentinel the AudioHeap_DiscardSampleCacheEntry /
//   AudioLoad_IsFontLoadComplete family uses). Traversal of each child goes
//   through the fixed routine 0x0C00DDCF (≈0x37364); the `depth`
//   second arg guards recursion (cap 0x7F). This is a scene/handle-
//   graph recursive visitor in the game_libs registry subsystem.
// Caps (DEFERRED): CLEAN single jr $ra. Recursive scene/handle-graph
//   visitor in the game_libs registry subsystem. Real-C STRUCTURAL
//   body below per the analysis (depth cap 0x7F; jal-0 USO-reloc
//   lookup(handle)->node; classifier byte n->1 selects leaf double-
//   visit of n->0x10 vs recurse n->8; n->2 != 0x7F sentinel ->
//   recurse n->0x18; traversal via fixed routine 0x37364). Byte-
//   match deferred — placeholder jal-0 lookup/traversal need USO
//   reloc infra + recursion schedule. Name pre-checked: no extern
//   reuse (collision-safe). gl_func_00000000 = canonical
//   never-defined USO placeholder.
extern int gl_func_00000000();
/* Whole-body decode 2026-06-01. depth>=0x7F: only depth==0x7F does work
 * (n=gl(handle,a2); gl_3773c(n->4,handle)); else return 0. depth<0x7F:
 * n=gl(handle); if(!n) return -1; if n->1!=0 gl_3773c(n->8,handle); always
 * gl_3773c(n->0x10,handle); if n->2!=0x7F gl_3773c(n->0x18,handle). The prior
 * body had the n->1 branch backwards and used the placeholder for 0x3773c. */
/* 2026-10-22 (agent-c run 120) EXACT: decode fix found with a branch-offset-aware
 * diff -- the depth < 0x7F path has no return statement (the target jumps past the
 * `or v0,zero,zero` straight to the epilogue, returning the last callee's v0), and
 * depth > 0x7F falls to the same epilogue. Callee = baked USO jal 0x3773C. */
extern int gl_ref_0003773C();
int AudioLoad_SyncLoadInstrument(int handle, int depth, int a2) {
    int *n;
    if (depth < 0x7F) {
        n = (int *)CALL(Audio_GetInstrumentInner)(handle KR_ARG(depth));
        if (n == 0) {
            return -1;
        }
        if (*((unsigned char *)n + 1) != 0) {
            gl_ref_0003773C(n[8 / 4], handle);
        }
        gl_ref_0003773C(n[0x10 / 4], handle);
        if (*((unsigned char *)n + 2) != 0x7F) {
            gl_ref_0003773C(n[0x18 / 4], handle);
        }
    } else if (depth == 0x7F) {
        n = (int *)CALL(Audio_GetDrum)(handle, a2);
        if (n == 0) {
            return -1;
        }
        gl_ref_0003773C(n[4 / 4], handle);
        return 0;
    }
}

/* AudioLoad_AsyncLoadSampleBank: 25-insn 2-callee dispatcher with conditional cleanup.
 *   v = call(2, a0);
 *   v = call2(2, v, a1, a2, a3);    // 5-arg, last via stack
 *   if (v == 0) call3(a3, 0, 0);
 *
 * Target has RESOLVED jal targets baked in (0x0C00E05D -> 0x38174,
 * 0x0C00E1C3 -> 0x3870C) pointing inside other game_libs functions, and the C
 * now calls gl_ref_00038174 / gl_ref_0003870C (undefined_syms absolutes,
 * RESOLVED 2026-06-10 full-ROM word-diff drive) for the first two; the 3rd
 * stays gl_func_00000000 (genuine runtime-reloc placeholder, base word is
 * 0C000000 there too). ROM bytes now exact at links 232A0/232BC. */
extern int gl_ref_00038174();
extern int gl_ref_0003870C();
void AudioLoad_AsyncLoadSampleBank(int a0, int a1, int a2, int a3) {
    int v;
    v = gl_ref_00038174(2, a0);
    v = gl_ref_0003870C(2, v, a1, a2, a3);
    if (v == 0) {
        CALL(gl_osSendMesg)(a3, 0, 0);
    }
}

/* AudioLoad_AsyncLoadFont (0xB8, 46 insns): run-list consumer over the halfword-indexed
 * byte stream at *(D+0x2028), sibling of AudioLoad_DiscardSeqFonts / AudioLoad_SyncLoadSeqFonts.
 * cur = buf16[idx]; cnt = buf[cur++]; per element
 * act(1, poll(1, buf[cur++]), a1, a2, a3) -- both callees baked text jals:
 * 0x38174 = gl_ref_00038174, 0x3870C = gl_ref_0003870C.
 * BYTE-EXACT 2026-10-14 (agent-c), 86.72 -> 100, rewritten from the target words:
 *   - struct view of D (`GS.buf` at +0x2028) keeps &D in s5 and re-reads the
 *     buffer pointer per element (`lw t9,0x2028(s5)` in the bgtzl delay). It
 *     must be a struct-TYPED extern alias (gAudioContext_232E8, undefined_syms = 0): the
 *     cast view `(*(GS *)&D_00000000).buf` flips the run-length `addu` to
 *     base-first;
 *   - `*(cur + buf)` (index first) for the run-length read = `addu t8,s0,v0`;
 *   - a top-tested `while (cnt > 0)` with `cnt--` AFTER the call
 *     (blezl/bgtzl pair); the poll nested inside the act call's arg list.
 * The old body passed the poll result through a named local and decremented
 * at the bottom of a guarded do-while. */
extern int gl_ref_00038174();
extern int gl_ref_0003870C();
typedef struct { char p0[0x2028]; unsigned char *buf; } gl_232E8_GS;
extern gl_232E8_GS gAudioContext_232E8;
#define GS_232E8 gAudioContext_232E8
void AudioLoad_AsyncLoadFont(int idx, int a1, int a2, int a3) {
    int cur;
    int cnt;

    cur = ((unsigned short *)GS_232E8.buf)[idx];
    cnt = *(cur + GS_232E8.buf);
    cur++;
    while (cnt > 0) {
        gl_ref_0003870C(1, gl_ref_00038174(1, GS_232E8.buf[cur++]), a1, a2, a3);
        cnt--;
    }
}
#undef GS_232E8

/* AudioLoad_GetFontsForSequence: string-table cursor advance, EXACT MATCH (17/17
 * words, 2026-07-08 agent-e; retracts the "IDO folds the &D base" NM
 * verdict). tbl = *(D+0x2028); off = ((u16*)tbl)[a0]; c = tbl[off++];
 * *out = c; returns tbl-refetched + off on nonzero c, else 0. Includes the
 * splat-split tail 000233D4 (merged 0x34 -> 0x44 earlier).
 * MATCH KEYS:
 *  - gAudioContext_233A0 base-0 ARRAY extern referenced DIRECTLY in both derefs ->
 *    base materialized ONCE (lui;addiu, colored $a2) instead of per-use
 *    scalar-fold lui;lw;
 *  - `*out = ...; if (*out == 0)` store-to-load-forwarding form: the test
 *    reads the just-stored value (no reload emitted) while keeping the
 *    loaded byte a scheduler TEMP ($t9) -- naming it or testing an
 *    assignment-expression promotes it to a candidate ($a2) and rotates
 *    the base to $a3;
 *  - the return re-derefs D+0x2028 fresh: the *out store (unknown alias)
 *    legitimately blocks CSE, reproducing the target's reload ($t1);
 *  - `off++ + (int)tbl` post-increment spelling gives the target's
 *    addu operand order (off first). */
extern char gAudioContext_233A0[];
#define SEQ_FONT_TABLE ((AudioContext *)gAudioContext_233A0)->sequenceFontTable
u8 *AudioLoad_GetFontsForSequence(int a0, int *a1) {
    char *tbl = (char *)SEQ_FONT_TABLE;
    int off = ((unsigned short *)tbl)[a0];
    *a1 = *(unsigned char *)(off++ + (int)tbl);
    if (*a1 == 0) {
        return 0;
    }
    return SEQ_FONT_TABLE + off;
}
#undef SEQ_FONT_TABLE

/* AudioLoad_DiscardSeqFonts (0xB0, 44 insns): run-list consumer over the halfword-indexed
 * byte stream at *(D+0x2028) (same buffer as AudioLoad_SyncLoadSeqFonts / AudioLoad_AsyncLoadFont).
 * cur = buf16[idx]; cnt = buf[cur++]; per element: p = poll(1, buf[cur++])
 * (baked jal 0x38174 = gl_ref_00038174); if lookup(1, p) == 0 (jal-0 USO slot)
 * run the TU-local deregister (baked jal 0x37B00 = gl_ref_00037B00) and then
 * handler(p, 0) (jal-0 USO slot), both inside the if.
 * `*(cur + buf)` for the run-length read gives the index-first `addu t8,s1,v0`
 * (only through the struct-typed alias gAudioContext_232E8 shared with AudioLoad_AsyncLoadFont;
 * the cast view of D_00000000 flips it); the struct view keeps &D in s3 across
 * the loop (`lw t9,0x2028(s3)` per element).
 * 2026-10-22 (agent-c run 120) EXACT: the "branch-likely cap" was a decode error --
 * the `bnez v0` skips BOTH calls (its target is the loop test, not the handler);
 * a branch-target-masked diff hid it. Moving handler(p, 0) into the if is exact. */
extern int gl_ref_00037B00();
#define GS_233E4 gAudioContext_232E8
void AudioLoad_DiscardSeqFonts(int idx) {
    int cur;
    int cnt;
    int p;

    cur = ((unsigned short *)GS_233E4.buf)[idx];
    cnt = *(cur + GS_233E4.buf);
    cur++;
    while (cnt > 0) {
        cnt--;
        p = gl_ref_00038174(1, GS_233E4.buf[cur++]);
        if (CALL(AudioHeap_SearchPermanentCache)(1, p) == 0) {
            gl_ref_00037B00(p);
            CALL(AudioLoad_SetFontLoadStatus)(p, 0);
        }
    }
}
#undef GS_233E4


/* AudioLoad_DiscardFont (0xA8, 42 words) = the old 2-word orphan
 * AudioLoad_DiscardFont + gl_func_0002349C, merged 2026-09-09 (agent-c).
 * Neither symbol is in bootup.uso's export table: the function is TU-local,
 * reached by the BAKED `jal 0x0C00DEC0` (text 0x37B00) in AudioLoad_DiscardSeqFonts
 * @0x2345C. The `lui t6; lh t6,0x23FA(t6)` orphan is the hoisted first
 * compare load, scheduled above `addiu sp` -- not a caller-set register.
 *
 * Deregister-by-id: every data access is one record symbol (sym1255 @ Data
 * 0x345C0) at +0x23FA (current marker), +0x2406 (selected marker) and +0x2308
 * (node-list base: count at +0, node i's owner id at +0x1E + i*0xC); the free
 * callee is a blank R_MIPS_26 import (sym1265 = text 0x34154). The target
 * folds every scalar access under its own `lui` and holds only `&rec+0x2308`
 * (baked addend) as the loop base, so each site gets its own zero alias
 * (IDO_CODEGEN#alias-budget-call-free-same-symbol-pair-349e0): D_00000000 for
 * the head load, gAudioContext_23494_a/b/c for the two marker stores + the second load,
 * gAudioContext_23494_d for the list base (a load AND a store on one symbol also fuse into
 * a held base, so the stores need their own aliases too).
 *
 * Levers (IDO_CODEGEN#loop-constant-web-split-unsigned-carrier-indexed-iv-23494):
 * (1) the loop's -1 must be a DIFFERENT u-code constant from the two arm -1s
 *     or uopt merges all three into one candidate web (`li a2,-1` x3): an
 *     `unsigned neg = 0xFFFFFFFF` local declared at the top keeps its 32-bit
 *     identity into uopt (inline 0xFFFFFFFF / ~0u / -1LL / (short) casts are
 *     cfe-folded to the same short -1; (char)-1 is 0xFF in IDO); the arms stay
 *     ring temps t7/t9 and the loop constant colours a1;
 * (2) INDEXED node access `base + i * 0xC + 0x1E` with NO cursor local: uopt
 *     strength-reduces the IV itself (`or v0,t0`, `addiu v0,v0,12`) and keeps
 *     `base` (a0, `or a0,t0` above the guard) for the per-iteration count
 *     reload `lw t3,0(a0)` -- a source-level cursor `e = base` coalesces the
 *     address into the candidate (a1) and shifts the whole t-ring;
 * (3) a plain `for (i = 0; i < count; i++)` -- uopt rotates it: the guard
 *     `beqz` reads the count once through the folded absolute address
 *     (`lui t1; lw t1,0x2308(t1)`, a separate `n` local puts it in v0), the
 *     reload inside the loop goes through the held base; `id` copies to a2 in
 *     the head bne delay by itself. BYTE-EXACT 42/42 standalone.
 * gl_func_0002349C wrap (70.8) + .s retired. */
extern int gAudioContext_23494_a;
extern int gAudioContext_23494_b;
extern int gAudioContext_23494_c;
extern int gAudioContext_23494_d;
/* run 522: typed onto AudioContext.fontCache (0x2308): temporary.entries[0/1].id
 * = 0x23FA / 0x2406, persistent.entries[i].id = 0x2308 + 0x1E + i * 0xC. Each
 * alias symbol is still its own base (one AUDIO_23494(sym) per site). */
#define AUDIO_23494(sym) ((AudioContext *)&(sym))
#ifdef PORT /* one object for the bytes these tokens share, so gcc keeps the order (scripts/port-alias-audit.py, plan 18.7) */
extern char port_bootup_bss[];
#define D_00000000 (*(__typeof__(D_00000000) *)(port_bootup_bss + 0x345C0))
#define gAudioContext_23494_a (*(__typeof__(gAudioContext_23494_a) *)(port_bootup_bss + 0x345C0))
#define gAudioContext_23494_b (*(__typeof__(gAudioContext_23494_b) *)(port_bootup_bss + 0x345C0))
#define gAudioContext_23494_c (*(__typeof__(gAudioContext_23494_c) *)(port_bootup_bss + 0x345C0))
#endif
void AudioLoad_DiscardFont(int id)
{
    AudioCache *cache;
    int i;
    unsigned neg = 0xFFFFFFFF;
    if (id == AUDIO_23494(gAudioContext)->fontCache.temporary.entries[0].id) {
        AUDIO_23494(gAudioContext_23494_a)->fontCache.temporary.entries[0].id = -1;
    } else if (id == AUDIO_23494(gAudioContext_23494_b)->fontCache.temporary.entries[1].id) {
        AUDIO_23494(gAudioContext_23494_c)->fontCache.temporary.entries[1].id = -1;
    }
    cache = &AUDIO_23494(gAudioContext_23494_d)->fontCache;
    for (i = 0; (unsigned)i < cache->persistent.numEntries; i++) {
        if (id == cache->persistent.entries[i].id) {
            cache->persistent.entries[i].id = neg;
        }
    }
    CALL(AudioHeap_DiscardFont)(id);
}
#ifdef PORT
#undef D_00000000
#undef gAudioContext_23494_a
#undef gAudioContext_23494_b
#undef gAudioContext_23494_c
#endif
#undef AUDIO_23494


/* AudioLoad_SyncInitSeqPlayer (0x50): orphan-prologue MERGE of the 0xC stub at
 * 0x2353C (`lui v0,0; addiu v0,0; lw t6,0x215C(v0)` = materialize &D_00000000 and
 * read D[0x215C]) + the 0x44 body formerly mislabeled gl_func_00023548. The two
 * are ONE routine: IDO hoists the leading global load above the prologue to
 * 0x2353C, and the body reuses $v0(=&D) as the store base (`addu t8,v0,t7`) — &D
 * is CSE-shared across the D[0x215C] read and the a0*0x160 store. Predecessor
 * AudioLoad_DiscardFont ends with its own jr ra, so 0x2353C is the true entry (not a
 * donated tail). The earlier note framed this as a now-banned PROLOGUE_STEALS/
 * SUFFIX cap; the clean symbol-merge is the real fix (cf. RiderAnim_stateCushionEnd).
 * a0*0x160 = ((a0*4 - a0)*4 - a0)*32 (sll/subu chain). */
extern int gl_func_00037C50();
int AudioLoad_SyncInitSeqPlayer(int a0) {
    if (*(int*)((char*)&D_00000000 + 0x215C) != 0) return 0;
    ((AudioContext *)&gAudioContext)->seqPlayers[a0].skipTicks = 0;
    return gl_func_00037C50(a0);
}


/* AudioLoad_SyncInitSeqPlayerSkipTicks (0x58): orphan-prologue MERGE — sibling of
 * AudioLoad_SyncInitSeqPlayer (identical 0xC donor stub `lui v0; addiu v0; lw
 * t6,0x215C(v0)`, same a0*0x160 chain) but stores a2 at the slot instead of 0.
 * The former gl_func_00023598 body (0x23598) is absorbed; entry moved to
 * 0x2358C. This replaces the previously-banned PROLOGUE_STEALS=12 + INSN_PATCH
 * jal-rewrite with the legitimate merge: the donor prologue belongs to this
 * function, and the intra-segment jal target resolves via gl_func_00037C50 =
 * 0x37C50 in undefined_syms_auto.txt (the mid-blob alt-entry, added with 2353C).
 * int-return shape gives the beq-to-work + inline `move v0,0` early-exit. */
extern int gl_func_00037C50();
int AudioLoad_SyncInitSeqPlayerSkipTicks(int a0, int a1, int a2) {
    if (*(int*)((char*)&D_00000000 + 0x215C) != 0) return 0;
    ((AudioContext *)&gAudioContext)->seqPlayers[a0].skipTicks = a2;
    return gl_func_00037C50(a0, a1, 0);
}

/* AudioLoad_SyncInitSeqPlayerInternal (0x148, 82 insns): record + run-list start. Range-checks
 * bufIdx against u16 D+0x202C, preps record recIdx (0x160-byte records at
 * D+0x2D00, jal-0 USO slot), consumes the run at buf16[bufIdx] exactly like
 * AudioLoad_SyncLoadSeqFonts (baked jal 0x37EA4 per element, last byte kept, 0xFF if
 * empty), resolves p = (baked jal 0x37D98 = gl_ref_00037D98)(bufIdx), then
 * (jal-0) refreshes the record and stores b4 = bufIdx, b5 = last, w18 = w78 = p,
 * flag bit7 = 1 / bit6 = 0, b90 = h10 = 0, and a final jal-0 on the record.
 * BYTE-EXACT 2026-10-14 (agent-c), 76.0 -> 100, rewritten from the target words:
 *   - struct-typed alias gAudioContext_235E4 + `*(cur + buf)` (232E8 recipe);
 *   - the tail `li 0; li 16; addiu 4; bnel; addiu 4` is IDO's unrolled empty
 *     delay loop `for (i = 0; i < 16; i++) {}` (falls off the end, v0 = the
 *     counter), with `if (1) {}` before it so the counter takes v0 (34180 kit);
 *   - `rec->b0 |= 0x80; ... &= 0xBF` as two 1-bit BITFIELDS (the target's t-ring
 *     skips t6/t8 -- the char |=/&= spelling packs t6/t8/t9);
 *   - `b4 = bufIdx` written FIRST after the refresh call (its home reload
 *     leads the block; the scheduler still sinks the store into the jal delay);
 *   - a second `if (1) {}` right after the first record call moves the run
 *     buffer pointer from v1 to v0.
 * The old body stored the run cursor where the target stores p and spelled the
 * tail as a do-while (folded to `li 16`). */
extern int gl_ref_00037D98();
typedef struct {
    unsigned char f7 : 1;
    unsigned char f6 : 1;
    unsigned char f0 : 6;
    char p1[3];
    unsigned char b4;
    unsigned char b5;
    char p6[0x10 - 6];
    short h10;
    char p12[0x18 - 0x12];
    int w18;
    char p1C[0x78 - 0x1C];
    int w78;
    char p7C[0x90 - 0x7C];
    unsigned char b90;
    char p91[0x160 - 0x91];
} gl_235E4_Rec;
typedef struct {
    char p0[0x2028];
    unsigned char *buf;
    unsigned short lim;
    char p202E[0x2D00 - 0x202E];
    gl_235E4_Rec recs[1];
} gl_235E4_GS;
extern gl_235E4_GS gAudioContext_235E4;
#define GS_235E4 gAudioContext_235E4
int AudioLoad_SyncInitSeqPlayerInternal(int recIdx, int bufIdx, int arg) {
    gl_235E4_Rec *rec;
    int cur;
    int cnt;
    int last;
    int p;
    int i;

    if (bufIdx >= GS_235E4.lim) {
        return 0;
    }
    rec = &GS_235E4.recs[recIdx];
    CALL(AudioSeq_SequencePlayerDisable)(rec);
    if (1) {
    }
    last = 0xFF;
    cur = ((unsigned short *)GS_235E4.buf)[bufIdx];
    cnt = *(cur + GS_235E4.buf);
    cur++;
    while (cnt > 0) {
        last = GS_235E4.buf[cur++];
        gl_ref_00037EA4(last);
        cnt--;
    }
    p = gl_ref_00037D98(bufIdx);
    if (p == 0) {
        return 0;
    }
    CALL(AudioSeq_ResetSequencePlayer)(rec);
    rec->b4 = bufIdx;
    rec->b5 = last;
    rec->w18 = p;
    rec->f7 = 1;
    rec->w78 = p;
    rec->b90 = 0;
    rec->h10 = 0;
    rec->f6 = 0;
    CALL(AudioSeq_SkipForwardSequence)(rec);
    if (1) {
    }
    for (i = 0; i < 16; i++) {
    }
}
#undef GS_235E4

extern int gl_ref_00038174();
extern int gl_ref_00037F80();
/* $v0 = AudioLoad_SyncLoad's RAM address (OoT: `return AudioLoad_SyncLoad(...)`); InitSeqPlayer keeps it */
PORT_V0_TYPE(int) AudioLoad_SyncLoadSeq(int a0) {
    int r = gl_ref_00038174(0, a0);
    int scratch;
    PORT_V0_RET gl_ref_00037F80(0, r, &scratch);
}

// AudioLoad_GetSampleBank — STRUCTURAL PASS (0xD8 / 54 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A multi-step resource acquire/resolve helper.
//
//   ret AudioLoad_GetSampleBank(int a0, int a1) {
//     int  r0 = jal 0x38204(2);                         // 0x0C00E081
//     int  j  = jal 0x38174(2);                          // 0x0C00E05D
//     int  ok = jal 0x381B0(2, j);                       // 0x0C00E06C
//     if (ok == 0) return ...;
//     int  v  = (*acquire)(j, 2);                         // jal 0 USO
//     E   *e  = tbl + j*0x10;                              // entry tbl
//     if (e->b_19 == 4) {                                  // type 4
//       byte t = e->b_18;
//       *(int*)dst = t;
//     } else {
//       int p = e->w_10;
//       ...
//     }
//   }
//
// Struct-typing reference: resolves a class-2 resource by chaining
//   the fixed USO-relocated routines 0x0C00E081 (≈0x38204),
//   0x0C00E05D (≈0x38174, the shared poll/advance used across the
//   AudioLoad_IsFontLoadComplete readiness + AudioLoad_SyncLoadSeqFonts buffer-run
//   families) and 0x0C00E06C (≈0x381B0), then a `jal 0` acquire.
//   The resolved index `j` selects an entry in a 0x10-stride table;
//   byte e->0x19 is a type tag (value 4 special-cased), byte e->0x18
//   a payload, word e->0x10 a pointer. The "obtain & dereference a
//   resource handle of class 2" entry in the game_libs resource
//   subsystem.
// 2026-05-31: body completed + register-matched 44.0->91.2%. The sketch
//   was wrong in several ways, now fixed: (1) the FIRST call's result r0 =
//   38204(2) is the TABLE BASE (e = r0 + j*0x10), not a separate func(j)
//   call; (2) ok-polarity is INVERTED — if ok!=0 the acquire path runs and
//   returns early (acquire(j,2); *out=0; return v), only ok==0 reaches the
//   table lookup; (3) param0 is passed to 38174 while param1 is the OUTPUT
//   pointer; (4) the non-type-4 arm calls 37f80(2,j,&local) and branches on
//   its result; (5) the ==4 and the res==0 arms both return e->0x10 (delay-
//   slot load). KEY LEVER: reusing the PARAM var x to hold j (x = 38174(2,x))
//   extends its live range across all calls -> IDO promotes it to saved reg
//   s0, fixing the whole register cascade (72->91%). RESIDUAL (91->100) is
//   the 4 baked-jal placeholders (38204/38174/381b0/37f80 — USO-reloc cap,
//   ~7%) + a minor frame-packing diff. Name pre-checked: no extern reuse.
//   gl_func_00000000 = canonical never-defined USO placeholder.
/* EXACT (agent-c run 122): four baked in-unit jals as gl_ref_ pins; the busy path returns the 381B0 result (not acquire's), held across the call in a copy declared first (sp+52); the type byte reuses ok (v0); the 37F80 result reuses the copy so no extra frame word. */
extern int gl_func_00000000();
extern int gl_ref_00038204(), gl_ref_00038174(), gl_ref_000381B0(), gl_ref_00037F80();
int AudioLoad_GetSampleBank(int x, int *out) {
    int nv;
    int r0 = gl_ref_00038204(2);             /* table base */
    int ok;
    x = gl_ref_00038174(2, x);               /* x := j; reuse param -> s0 */
    ok = gl_ref_000381B0(2, x);
    nv = ok;
    if (ok != 0) {
        CALL(AudioLoad_SetSampleFontLoadStatus)(x, 2);              /* acquire(j, 2) - jal 0, result dropped */
        *out = 0;
        return nv;
    }
    if ((ok = ((AudioTable *)r0)->entries[x].cachePolicy) == 4) {
        *out = ((AudioTable *)r0)->entries[x].medium;
        return ((AudioTable *)r0)->entries[x].romAddr;
    }
    {
        int local;
        if ((nv = gl_ref_00037F80(2, x, &local)) != 0) {
            *out = 0;
            return nv;
        }
    }
    *out = ((AudioTable *)r0)->entries[x].medium;
    return ((AudioTable *)r0)->entries[x].romAddr;
}

// AudioLoad_SyncLoadFont — STRUCTURAL PASS (0xDC / 55 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). Decodes a registry record's two code fields and acts.
//
//   void AudioLoad_SyncLoadFont(int a0) {
//     int  j   = jal 0x38174(1);                        // 0x0C00E05D
//     R   *rec = (char*)(&D_0 + 0x2030) + j*0x14;        // reg table
//     byte c2  = rec->b_2;
//     byte c3  = rec->b_3;
//     int  x = 0, y = 0;
//     if (c2 != 0xFF) {
//       jal 0x37DCC(c2, &x);                              // 0x0C00DF73
//     }
//     if (c3 != 0xFF) {
//       jal 0x37DCC(c3, &y);                              // 0x0C00DF73
//     }
//     jal 0x37F80(1, j, &..., x, y);                      // 0x0C00DFE0
//   }
//
// Struct-typing reference: indexes the SAME registry table as
//   AudioHeap_DiscardSampleCacheEntry / AudioHeap_DiscardSampleCaches — base &D_0+0x2030, fixed
//   0x14 entry stride, byte fields +2 / +3 are code values with 0xFF
//   = "none/empty" sentinel. The index `j` comes from the shared poll
//   routine 0x0C00E05D (≈0x38174, arg 1). Each non-empty code is
//   resolved through the fixed decoder 0x0C00DF73 (≈0x37DCC) into a
//   stack scratch slot, then the pair is committed via the fixed
//   routine 0x0C00DFE0 (≈0x37F80). The "decode & apply a record's
//   two code fields" entry of the game_libs registry subsystem.
// 2026-05-31: body completed to full logic 49.7->85.0%. The sketch was
//   wrong in several ways, now fixed: (1) 38174 takes (1, a0) — the param
//   is the 2nd arg, not dropped; (2) the table base is *(int*)(&D_0+0x2030)
//   — a POINTER LOADED from that slot, NOT the address &D_0+0x2030 itself;
//   (3) the 37dcc results + out-params + saved c2/c3 form ONE stack struct
//   int buf[7] @32..56(sp) — buf[0]=c2 buf[1]=c3 buf[2/3]=decode results
//   buf[4/5]=decode out-slots buf[6]=37f80 out; (4) the whole tail is
//   missing: res=37f80(1,j,&buf[6]); if(res==0) return 0; if(buf[6]==1)
//   39b70(j,res,&buf[0],0); return res (the buf is passed by ptr to 39b70,
//   which is why the buf[2..5] stores aren't dead). Logic correct (55=55
//   insns). RESIDUAL: 5 baked-jal placeholders (USO-reloc cap ~9%) + a
//   regalloc/slot-base diff (target keeps c2/c3 in a0/a2; build uses temps
//   + a 4-byte-lower frame). Name pre-checked: no extern reuse.
//   gl_func_00000000 = canonical never-defined USO placeholder.
// 2026-10-14 EXACT (agent-c): the 85% residual was decode shape, not a cap.
//   (1) the lookup result reuses the PARAM (`a0 = 38174(1, a0)`) -> spilled to
//   the a0 home slot 0x48 (a separate `j` local takes its own slot); (2) c2/c3
//   are their own locals copied into the struct (keeps c2 in a0, c3 in a2 with
//   its own spill slot 0x3C); (3) locals declared res, c2, c3, buf[7], rec ->
//   res 0x44 / c2 0x40 / c3 0x3C / buf 0x20 (rec never gets a slot, but declaring
//   it above buf pushed buf 4 lower). Baked jals pinned as gl_ref_<addr>.
extern int D_00000000;
extern int gl_ref_00038174();
extern int gl_ref_00037DCC();
extern int gl_ref_00037F80();
extern int gl_ref_00039B70();
int AudioLoad_SyncLoadFont(int a0) {
    int res;
    int c2;
    int c3;
    int buf[7];                                              /* @0x20..0x3B(sp) */
    SoundFont *rec;
    a0 = gl_ref_00038174(1, a0);
    rec = &((AudioContext *)&gAudioContext)->soundFontList[a0];
    c2 = rec->sampleBankId1;
    c3 = rec->sampleBankId2;
    buf[0] = c2;
    buf[1] = c3;
    if (c2 != 0xFF) {
        buf[2] = gl_ref_00037DCC(c2, &buf[4]);
    } else {
        buf[2] = 0;
    }
    if (c3 != 0xFF) {
        buf[3] = gl_ref_00037DCC(c3, &buf[5]);
    } else {
        buf[3] = 0;
    }
    res = gl_ref_00037F80(1, a0, &buf[6]);
    if (res == 0) {
        return 0;
    }
    if (buf[6] == 1) {
        gl_ref_00039B70(a0, res, &buf[0], 0);
    }
    return res;
}

// AudioLoad_SyncLoad — STRUCTURAL PASS (0x1F4 / 125 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A resource-resolve + computed jump-table dispatch (sibling
// of AudioLoad_GetSampleBank's resolve chain).
//
//   ret AudioLoad_SyncLoad(a0, a1, a2) {
//     int h = jal 0x381B0(a0, a1, a2);                  // 0x0C00E06C
//     if (h == 0) { ...; return 2; }                     // fail path
//     jal 0x38204(a0, …);                                // 0x0C00E081
//     E *e = tbl + idx*0x10;                              // entry tbl
//     int  sz  = (e->w_14 + 0xF) & ~0xF;                  // align16
//     byte pl  = e->b_18;
//     int  typ = e->b_19;                                 // type tag
//     void *p  = e->w_10;
//     if ((unsigned)typ >= 5) return;                     // default
//     goto *((void**)(&D_0 + 0xEA0))[typ];                // jump table
//     // ... 5 per-type case bodies ...
//   }
//
// Struct-typing reference: resolves a resource handle through the
//   fixed USO-relocated routines 0x0C00E06C (≈0x381B0) and
//   0x0C00E081 (≈0x38204) — the same chain AudioLoad_GetSampleBank uses.
//   The resolved index selects a 0x10-stride entry: word +0x10 a
//   pointer, word +0x14 a size (16-aligned), byte +0x18 a payload,
//   byte +0x19 the type tag. Dispatch is a REAL computed jump through
//   the table at &D_0+0xEA0 indexed by the type in [0,5); type >= 5
//   falls to the default. A second jump-table dispatcher in the
//   game_libs resource subsystem (cf. AudioHeap_ResetStep's table at
//   &D_0+0xE7C — adjacent dispatch tables).
// Caps (DEFERRED): CLEAN single jr $ra. Resource-resolve + computed
//   jump-table dispatch (sibling of AudioLoad_GetSampleBank's resolve
//   chain; second dispatcher cf. AudioHeap_ResetStep). Real-C
//   STRUCTURAL body below per the analysis (h = fixed 0x381B0(a0,
//   a1,a2); h==0 -> return 2; fixed 0x38204(a0,..); 0x10-stride
//   entry: size16=(e->0x14+0xF)&~0xF, payload e->0x18, type tag
//   e->0x19, ptr e->0x10; type>=5 default else computed jump via
//   &D_0+0xEA0[type] modelled as a switch). Byte-match deferred —
//   computed jump-table + fixed-target resolve need USO reloc infra.
//   Name pre-checked: no extern reuse (collision-safe).
//   gl_func_00000000 = canonical never-defined USO placeholder.
/* AudioLoad_SyncLoad: resource acquire (0x1F4 / 125 words). WIRED via
 * REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2 donor
 * unit game_libs_o2_23914.c (125/125 words; agent-c run 114 decode, run 122
 * baked-jal fix); the splice renames the donor-local .rodata jumptable reloc
 * to AudioLoad_SyncLoad_rodata, pinned to the USO table at +0xEA0. Body below
 * is a placeholder for the splice. */
int AudioLoad_SyncLoad(int a0, int a1, int *a2) {
    volatile int ret = a0;
    return ret;
}

extern int gl_ref_00038204();

int AudioLoad_GetRealTableIndex(int a0, int a1) {
    int r = gl_ref_00038204(a0, a1);
    int offset = a1 << 4;
    int *p = (int*)(r + offset);
    if (!p[5]) a1 = p[4];
    return a1;
}

/* AudioLoad_SearchCaches: two-stage begin. Calls a USO-relocated setup routine
 * (jal-0 placeholder) with the caller args; only on a non-zero result does it
 * invoke a second routine (constant arg 2 + original a1). Positive two-return
 * form (if r!=0 return r; ... return 0) makes IDO emit beql for the second
 * arm, matching the target. MATCHED byte-exact (21 words, reloc-filtered). */
extern int gl_func_00000000();
int AudioLoad_SearchCaches(int a0, int a1) {
    int r = CALL(AudioHeap_SearchPermanentCache)(a0, a1);
    if (r != 0) {
        return r;
    }
    r = CALL(AudioHeap_SearchCaches)(a0, 2, a1);
    if (r != 0) {
        return r;
    }
    return 0;
}

/* AudioLoad_GetLoadTable: 3-case dispatch returning USO data fields
 * (idx==0 -> D[0x201C], 1 -> D[0x2020], 2 -> D[0x2024], else 0). MERGED
 * 2026-05-26 (absorbed shared-tail fragments _00023BC0/_00023BC8/_00023BD0).
 * EXACT 2026-10-14 (agent-c), 96.18 -> 100. The documented "single-def return
 * copy always coalesces into v0" cap (case 2 = `lw v1,0x2024(v1); jr; move
 * v0,v1`) came from writing per-case `return`s: with ONE result local `r`
 * assigned in every case (break) and a single `return r;`, IDO tail-duplicates
 * the jr into cases 0/1 (loads straight into v0) and leaves the last case on
 * the shared exit with the r web in v1 -- the 2831C single-result-local rule
 * (docs/IDO_CODEGEN.md#single-result-local-if-chain-2831c). A switch is
 * required (an if/else-if chain tests with bne + fallthrough); case order
 * inside the switch is inert. */
extern char gAudioContext_23B98[];
AudioTable *AudioLoad_GetLoadTable(int idx) {
    char *g = gAudioContext_23B98;
    AudioTable *r;
    switch (idx) {
    case 0:
        r = ((AudioContext *)g)->sequenceTable;
        break;
    case 1:
        r = ((AudioContext *)g)->soundFontTable;
        break;
    case 2:
        r = ((AudioContext *)g)->sampleBankTable;
        break;
    default:
        r = NULL;
        break;
    }
    return r;
}

// AudioLoad_RelocateFont — STRUCTURAL PASS (0x284 / 161 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A registry-list maintenance / splice op over the
// &D_0+0x2030 record table.
//
//   ret AudioLoad_RelocateFont(int idx, void **listp, int a2) {
//     R *rec = (char*)(&D_0 + 0x2030) + idx*0x14;        // record
//     byte k0 = rec->b_0;
//     byte k1 = rec->b_1;
//     short n = rec->h_4;                                 // count
//     Node *head = *listp;                                // list head
//     if (head == 0) { ...; return; }                     // empty
//     for (Node *p = head; p; p = p->next) {              // walk list
//       if (match(p, rec)) {
//         *listp = ...;                                    // relink
//         ...
//       }
//     }
//     // inner: index a2 table, splice node into the record list
//   }
//
// Struct-typing reference: indexes the SAME registry record table as
//   AudioHeap_DiscardSampleCacheEntry / AudioLoad_SyncLoadFont — base &D_0+0x2030, fixed
//   0x14 entry stride; byte fields +0 / +1 are match keys, halfword
//   +4 a count. `listp` is a pointer to a linked-list head whose
//   nodes are walked and conditionally re-linked (the `*listp = …`
//   store splices the head); a parallel table indexed via a2 supplies
//   the node payloads. This is the list insert/move/maintenance entry
//   for the registry records — the structural mutator paired with the
//   AudioHeap_AllocTemporarySampleCacheEntry (insert) / gl_func_0002349C (remove) helpers.
// Caps (DEFERRED): CLEAN single jr $ra. Registry-list maintenance /
//   splice op over the &D_0+0x2030 record table (structural mutator
//   paired with AudioHeap_AllocTemporarySampleCacheEntry insert / gl_func_0002349C remove).
//   Real-C STRUCTURAL body below per the analysis (rec =
//   &D_0+0x2030 + idx*0x14; match keys rec->0/1, count rec->4;
//   empty-list early return; walk *listp conditionally re-linking
//   the head; a2-indexed parallel table supplies node payloads).
//   Byte-match deferred — list-splice / pointer-walk schedule. Name
//   pre-checked: no extern reuse (collision-safe). gl_func_00000000
//   = canonical never-defined USO placeholder.
// AudioLoad_RelocateFont — FULL RECONSTRUCTION from target asm (agent-e).
// Registry-record list-rebase op. rec = (*(char**)(&D_0+0x2030)) + idx*0x14.
// rec->b0 (u8) = loop3 count (clamped 0x7E), rec->b1 (u8) = loop1 count,
// rec->h4 (u16) = loop2 count. Three pointer-array rebase loops over arg1
// (the base/relocation pointer), then write back rebased list heads to
// rec->{0xC,0x10,0x8}.
// 74.5% NM (was 67.35%): all structural bugs fixed — frame 0x90->0x68 (now
// byte-exact), HI/LO global reloc (&D_0+0x2030, was lw 8240(zero)), correct
// field offsets/types (rec b0/b1 @0/1, h4 @4; was misread @4/0/6), byte
// fields (lbu/sb, was lwl/swl unaligned int @2), tail re-derives rec per
// store (3x global reload). RESIDUAL = pure register-coloring/spill-slot:
// target spills clamp val rec->b0 to sp+0x48 + keeps arg2 in s5 + node in s1
// (build keeps clamp in s5, arg2 in s4, node in s0). Coupled allocator
// decision — the documented permuter-immune game_libs coloring cap. No bugs.
/* EXACT (run 144, agent-c): the drum loop written with nested ifs (no `continue`s)
 * flips the fontDataStartAddr / index colouring to the target s2 / s3; the debug
 * print string is the baked 0x1ACA4 off D_00000000. */
/* run 140: OoT's AudioLoad_RelocateFont (load.c) + 1080's debug print in the
 * instrument loop (`print(str 0x1ACA4, i, fontData[i], fontDataStartAddr)` before the
 * relocation; blank jal) and drum isRelocated set before the envelope fix-up (84.83 ->
 * 98.51, 161 = 161 words; replaces the NCC NM donor). Left: fontDataStartAddr / the
 * instrument index colour s3 / s2 (target s2 / s3); declaration and initialiser orders
 * do not move it. gl_23bdc_str is NM-only. */
/* Instrument / Drum / SoundEffect / SoundFont from audio.h (run 522). */
#define gl_23BDC_gAudioCtx (*(AudioContext *)&gAudioContext)
typedef u8 gl_23BDC_FontData;
typedef struct { s32 a; } gl_23BDC_RelocInfo;
extern char gl_23bdc_str[];
extern int gl_ref_00039A30();
#define AudioLoad_RelocateSample gl_ref_00039A30
#ifdef PORT
extern void port_audio_swap_font(void *font, int numInstruments, int numDrums, int numSfx);
#endif

void AudioLoad_RelocateFont(s32 fontId, gl_23BDC_FontData *fontDataStartAddr, gl_23BDC_RelocInfo *sampleBankReloc) {
    u32 soundOffset;
    u32 soundListOffset;
    Instrument *inst;
    Drum *drum;
    SoundEffect *soundEffect;
    s32 i;
    s32 numDrums = gl_23BDC_gAudioCtx.soundFontList[fontId].numDrums;
    s32 numInstruments = gl_23BDC_gAudioCtx.soundFontList[fontId].numInstruments;
    s32 numSfx = gl_23BDC_gAudioCtx.soundFontList[fontId].numSfx;
    u32 *fontData = (u32 *)fontDataStartAddr;

#define GL23BDC_RELOC(offset) ((u32)(offset) + (u32)(fontDataStartAddr))

#ifdef PORT
    /* The font is still big-endian here: swap every field this function, RelocateSample,
     * the ADSR / note code and the mixer read (port/audio/audio_swap.c). */
    port_audio_swap_font(fontDataStartAddr, numInstruments, numDrums, numSfx);
#endif

    soundListOffset = fontData[0];
    if ((soundListOffset != 0) && (numDrums != 0)) {
        fontData[0] = GL23BDC_RELOC(soundListOffset);
        for (i = 0; i < numDrums; i++) {
            soundOffset = ((u32 *)fontData[0])[i]; /* the drum list holds font-relative offsets */
            if (soundOffset != 0) {
                soundOffset = GL23BDC_RELOC(soundOffset);
                ((Drum **)fontData[0])[i] = drum = (Drum *)soundOffset;
                if (!drum->isRelocated) {
                    AudioLoad_RelocateSample(&drum->tunedSample, fontDataStartAddr, sampleBankReloc);
                    drum->isRelocated = 1;
                    soundOffset = (u32)drum->envelope;
                    drum->envelope = (AdsrEnvelope *)GL23BDC_RELOC(soundOffset);
                }
            }
        }
    }

    /* run 143: no soundListOffset copy here (the target loads fontData[1] into its own register) */
    if ((fontData[1] != 0) && (numSfx != 0)) {
        fontData[1] = GL23BDC_RELOC(fontData[1]);
        for (i = 0; i < numSfx; i++) {
            soundOffset = (u32)(((SoundEffect *)fontData[1]) + i); /* OoT's spelling: the u32 copy is load-bearing */
            soundEffect = (SoundEffect *)soundOffset;
            if ((soundEffect == NULL) || ((u32)soundEffect->tunedSample.sample == 0)) {
                continue;
            }
            AudioLoad_RelocateSample(&soundEffect->tunedSample, fontDataStartAddr, sampleBankReloc);
        }
    }

    if (numInstruments > 126) {
        numInstruments = 126;
    }

    for (i = 2; i <= 2 + numInstruments - 1; i++) {
        if (fontData[i] != 0) {
            CALL(gl_rmonPrintf)(GL_DATA_STR(0x1ACA4, "instmap[%d]=%x,insttop= %x\n"), i, fontData[i], fontDataStartAddr);
            fontData[i] = GL23BDC_RELOC(fontData[i]);
            inst = (Instrument *)fontData[i];
            if (!inst->isRelocated) {
                if (inst->normalRangeLo != 0) {
                    AudioLoad_RelocateSample(&inst->lowPitchTunedSample, fontDataStartAddr, sampleBankReloc);
                }
                AudioLoad_RelocateSample(&inst->normalPitchTunedSample, fontDataStartAddr, sampleBankReloc);
                if (inst->normalRangeHi != 0x7F) {
                    AudioLoad_RelocateSample(&inst->highPitchTunedSample, fontDataStartAddr, sampleBankReloc);
                }
                soundOffset = (u32)inst->envelope;
                inst->envelope = (AdsrEnvelope *)GL23BDC_RELOC(soundOffset);
                inst->isRelocated = 1;
            }
        }
    }

    gl_23BDC_gAudioCtx.soundFontList[fontId].drums = (Drum **)fontData[0];
    gl_23BDC_gAudioCtx.soundFontList[fontId].soundEffects = (SoundEffect *)fontData[1];
    gl_23BDC_gAudioCtx.soundFontList[fontId].instruments = (Instrument **)(fontData + 2);
}
#undef gl_23BDC_gAudioCtx
#undef GL23BDC_RELOC
#undef AudioLoad_RelocateSample

/* AudioLoad_SyncDma EXACT 2026-10-23 (agent-c run 140, 74.49 -> 100): OoT's
 * AudioLoad_SyncDma (load.c) verbatim -- `while (1) { if (size < 0x400) break; ...}`
 * with msgQueue / ioMesg locals (gAudioCtx.syncDmaQueue at +0x1DD4, syncDmaIoMesg
 * at +0x1DF0). The two "FastCopy" literals are module rodata at 0x1ACC0 / 0x1ACCC
 * (pinned externs; real literals would add rodata to this TU). AudioLoad_Dma =
 * gl_func_00038604; Audio_InvalDCache / osRecvMesg are the blank USO calls. */
typedef struct { char pad[0x18]; } gl_23E60_MQ;
typedef struct { char pad[0x18]; } gl_23E60_IoMesg;
typedef struct { char pad0[0x1DD4]; gl_23E60_MQ syncDmaQueue; char pad1dec[4]; gl_23E60_IoMesg syncDmaIoMesg; } gl_23E60_Ctx;
extern char sStr_FastCopy_1ACC0[];  /* "FastCopy" at 0x1ACC0, pinned */
extern char sStr_FastCopy_1ACCC[];  /* "FastCopy" at 0x1ACCC, pinned */
extern int gl_func_00038604();
void AudioLoad_SyncDma(u32 devAddr, u8 *ramAddr, u32 size, s32 medium) {
    gl_23E60_MQ *msgQueue = &((gl_23E60_Ctx *)&D_00000000)->syncDmaQueue;
    gl_23E60_IoMesg *ioMesg = &((gl_23E60_Ctx *)&D_00000000)->syncDmaIoMesg;
    size = ((size) + 0xF) & ~0xF;

    CALL(Audio_InvalDCache)(ramAddr, size);

    while (1) {
        if (size < 0x400) {
            break;
        }
        gl_func_00038604(ioMesg, 1, 0, devAddr, ramAddr, 0x400, msgQueue, medium, sStr_FastCopy_1ACC0);
        CALL(gl_osRecvMesg)(msgQueue, NULL, 1);
        size -= 0x400;
        devAddr += 0x400;
        ramAddr += 0x400;
    }

    if (size != 0) {
        gl_func_00038604(ioMesg, 1, 0, devAddr, ramAddr, size, msgQueue, medium, sStr_FastCopy_1ACCC);
        CALL(gl_osRecvMesg)(msgQueue, NULL, 1);
    }
}

/* Empty 4-arg stub (byte-identical sibling of matched _00024E14,
 * SelItem_drawLabel_0000ABE0). C-emit: sw a0,0(sp); sw a1,4(sp);
 * sw a2,8(sp); jr ra; sw a3,0xC(sp). */
void AudioLoad_SyncDmaUnkMedium(int a0, int a1, int a2, int a3) {
}

/* AudioLoad_Dma EXACT 2026-10-23 (agent-c run 140, 80.22 -> 100): OoT's
 * AudioLoad_Dma (load.c) verbatim: resetTimer (u32, +0x215C) > 16 -> -1, medium
 * switch 2 / 3 -> cartHandle / driveHandle (+0x1644 / +0x1648), ALIGN16 when
 * size % 16, the five OSIoMesg stores, cmdType = 2, then sDmaHandler(handle, mesg,
 * direction) -- direction still sits in a2. sDmaHandler is its own symbol (own lui;
 * through the gAudioCtx base it shared that register): pinned blank. */
typedef struct { char pad[0x18]; } gl_23F98_MQ;
typedef struct { u16 type; u8 pri; u8 status; gl_23F98_MQ *retQueue; } gl_23F98_IoHdr;
typedef struct { gl_23F98_IoHdr hdr; void *dramAddr; u32 devAddr; u32 size; } gl_23F98_IoMesg;
typedef struct { u32 cmdType; } gl_23F98_Tranx;
typedef struct { char pad[0x14]; gl_23F98_Tranx transferInfo; } gl_23F98_PiHandle;
typedef struct { char pad0[0x1644]; gl_23F98_PiHandle *cartHandle; gl_23F98_PiHandle *driveHandle; char pad1650[0x215C - 0x164C]; u32 resetTimer; } gl_23F98_Ctx;
#define gl_23F98_gAudioCtx (*(gl_23F98_Ctx *)&gAudioContext)
typedef s32 (*gl_23F98_DmaHandler)(gl_23F98_PiHandle *handle, gl_23F98_IoMesg *mb, s32 direction);
extern gl_23F98_DmaHandler gl_23f98_sDmaHandler;
#define sDmaHandler gl_23f98_sDmaHandler

s32 AudioLoad_Dma(gl_23F98_IoMesg *mesg, u32 priority, s32 direction, u32 devAddr, void *ramAddr, u32 size,
                 gl_23F98_MQ *reqQueue, s32 medium, const char *dmaFuncType) {
    gl_23F98_PiHandle *handle;

    if (gl_23F98_gAudioCtx.resetTimer > 16) {
        return -1;
    }

    switch (medium) {
        case 2:
            handle = gl_23F98_gAudioCtx.cartHandle;
            break;
        case 3:
            handle = gl_23F98_gAudioCtx.driveHandle;
            break;
        default:
            return 0;
    }

    if ((size % 0x10) != 0) {
        size = ((size) + 0xF) & ~0xF;
    }

    mesg->hdr.pri = priority;
    mesg->hdr.retQueue = reqQueue;
    mesg->dramAddr = ramAddr;
    mesg->devAddr = devAddr;
    mesg->size = size;
    handle->transferInfo.cmdType = 2;
    sDmaHandler(handle, mesg, direction);
    return 0;
}
#undef gl_23F98_gAudioCtx
#undef sDmaHandler

void AudioLoad_Unused1(void) {}

void aud_LoadStub_00024078(void) {}

extern int gl_ref_00037F80();
int AudioLoad_SyncLoadSimple(int a0, int a1) {
    int scratch;
    return gl_ref_00037F80(a0, a1, &scratch);
}

/* AudioLoad_AsyncLoadInner EXACT 2026-10-23 (agent-c run 141, 99.57 -> 100): OoT's
 * AudioLoad_AsyncLoadInner, older form (no GetRealTableIndex, no MEDIUM_UNK
 * branch), verbatim. WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in
 * the IDO 7.1 -O2 donor unit game_libs_o2_240A0.c (164/164 words); the splice
 * renames the donor-local .rodata jumptable reloc (cachePolicy switch, 5 entries)
 * to AudioLoad_AsyncLoadInner_rodata, pinned to the USO table at +0xEB4. The old NM's
 * "case 0 / case 3 colouring" residual was the hand decode: OoT's local set
 * (size, sampleBankTable, ramAddr, medium, s8 cachePolicy, devAddr, status) and
 * shared case 3 / 4 give it as is. Body below is a placeholder for the splice. */
int AudioLoad_AsyncLoadInner(int cls, int idx, int a2, int a3, void *a4) {
    volatile int ret = cls;
    return ret;
}

/* AudioLoad_ProcessLoads: was 18-insn 3-function bundle. Split via
 * split-fragments.py 2026-05-08 into parent (12 insns / 0x30, 3-jal
 * passthrough wrapper) + AudioLoad_SetDmaHandler + AudioLoad_SetUnusedHandler
 * (each 3 insns / 0xC, no-frame setter to D_*). */
extern int gl_func_00000000();
void AudioLoad_ProcessLoads(int a0) {
    CALL(AudioLoad_ProcessSlowLoads)(a0);
    CALL(AudioLoad_ProcessSamplePreloads)(a0);
    CALL(AudioLoad_ProcessAsyncLoads)(a0);
}

extern int D_24360_a;
void AudioLoad_SetDmaHandler(int a0) { D_24360_a = a0; }

extern int D_2436C_a;
void AudioLoad_SetUnusedHandler(int a0) { D_2436C_a = a0; }

/* AudioLoad_Init EXACT 2026-10-23 (agent-c run 141, 99.87 -> 100): OoT's
 * AudioLoad_Init (load.c) in an older form: no heap / size parameters (the u64 heap
 * clear runs first, straight over gAudioHeap with gAudioHeapInitSizes.heapSize,
 * before the gAudioCtx byte clear), two cart-handle inits (0x1644 / 0x1648), and
 * AudioLoad_InitSoundFont written inline as plain gAudioCtx.soundFontList[i] /
 * soundFontTable->entries[i] member stores (the re-read of both table pointers per
 * store is what gives the x4 unroll + remainder loop). Levers: a void prototype for
 * AudioThread_InitMesgQueues (an int-returning callee coloured the aiBufLengths loop
 * cursor v1 instead of v0); decls pad[16], i, ramAddr, numFonts (numFonts spill at
 * sp+0x34). The tv-type floats are rodata words read through a pinned zero base. */
/* AudioContext from include/audio.h (run 525: the local Ctx view is gone; rspTask[] is
 * AudioTask, 0x2138 / 0x213C are maxTempoTvTypeFactors / refreshRate). */
typedef struct { s32 unk0; s32 heapSize; s32 initPoolSize; s32 permanentPoolSize; } gl_24378_HeapInitSizes;
#define gl_24378_gAudioCtx (*(AudioContext *)&gAudioContext)
extern void *gl_24378_gAudioCustomUpdateFunction;
extern u8 gAudioHeap_24378[];
extern gl_24378_HeapInitSizes gAudioHeapInitSizes_24378;
extern s32 gl_24378_osTvType;
extern u8 gl_24378_rodata[];
extern AudioTable gl_24378_gSequenceTable, gl_24378_gSoundFontTable, gl_24378_gSampleBankTable;
extern u8 gl_24378_gSequenceFontTable[];
extern u32 gl_24378_seqRom, gl_24378_fontRom, gl_24378_sampleRom;
extern void gl_24378_AudioThread_InitMesgQueues(void);
extern int gl_ref_000375CC();
#ifdef PORT
extern void port_audio_swap_static(void);
#endif

void AudioLoad_Init(void) {
    s32 pad[16];
    s32 i;
    void *ramAddr;
    s32 numFonts;

#ifdef PORT
    port_audio_swap_static(); /* bootup Data audio tables -> host order (port/audio/audio_swap.c) */
#endif
    gl_24378_gAudioCustomUpdateFunction = NULL;
    gl_24378_gAudioCtx.resetTimer = 0;

    for (i = 0; i < gAudioHeapInitSizes_24378.heapSize / 8; i++) {
        ((u64 *)gAudioHeap_24378)[i] = 0;
    }

    {
        s32 i;
        u8 *audioContextPtr = (u8 *)&gl_24378_gAudioCtx;

        for (i = 0x5C30; i >= 0; i--) {
            *audioContextPtr++ = 0;
        }
    }

    switch (gl_24378_osTvType) {
        case 0:
            gl_24378_gAudioCtx.maxTempoTvTypeFactors = *(f32 *)(gl_24378_rodata + kRoF_maxTempoPal_EC8);
            gl_24378_gAudioCtx.refreshRate = 50;
            break;
        case 2:
            gl_24378_gAudioCtx.maxTempoTvTypeFactors = *(f32 *)(gl_24378_rodata + kRoF_maxTempoMpal_ECC);
            gl_24378_gAudioCtx.refreshRate = 60;
            break;
        case 1:
        default:
            gl_24378_gAudioCtx.maxTempoTvTypeFactors = *(f32 *)(gl_24378_rodata + kRoF_maxTempoNtsc_ED0);
            gl_24378_gAudioCtx.refreshRate = 60;
            break;
    }

    gl_24378_AudioThread_InitMesgQueues();

    for (i = 0; i < 3; i++) {
        gl_24378_gAudioCtx.aiBufLengths[i] = 0xA0;
    }

    gl_24378_gAudioCtx.totalTaskCount = 0;
    gl_24378_gAudioCtx.rspTaskIndex = 0;
    gl_24378_gAudioCtx.curAiBufIndex = 0;
    gl_24378_gAudioCtx.soundOutputMode = 0;
    gl_24378_gAudioCtx.curTask = NULL;
    gl_24378_gAudioCtx.rspTask[0].task.data_size = 0;
    gl_24378_gAudioCtx.rspTask[1].task.data_size = 0;
    CALL(gl_osCreateMesgQueue)(&gl_24378_gAudioCtx.syncDmaQueue, &gl_24378_gAudioCtx.syncDmaMesg, 1);
    CALL(gl_osCreateMesgQueue)(&gl_24378_gAudioCtx.curAudioFrameDmaQueue, gl_24378_gAudioCtx.curAudioFrameDmaMsgBuf, 0x40);
    CALL(gl_osCreateMesgQueue)(&gl_24378_gAudioCtx.externalLoadQueue, gl_24378_gAudioCtx.externalLoadMsgBuf, 8);
    CALL(gl_osCreateMesgQueue)(&gl_24378_gAudioCtx.preloadSampleQueue, gl_24378_gAudioCtx.preloadSampleMsgBuf, 8);
    gl_24378_gAudioCtx.curAudioFrameDmaCount = 0;
    gl_24378_gAudioCtx.sampleDmaCount = 0;
    gl_24378_gAudioCtx.cartHandle = (void *)CALL(gl_osCartRomInit)();
    gl_24378_gAudioCtx.driveHandle = (void *)CALL(gl_osDriveRomInit)();

    CALL(AudioHeap_InitMainPools)(gAudioHeapInitSizes_24378.initPoolSize);

    for (i = 0; i < 3; i++) {
        gl_24378_gAudioCtx.aiBuffers[i] = (void *)CALL(AudioHeap_AllocZeroed)(&gl_24378_gAudioCtx.initPool, 0xB00);
    }

    gl_24378_gAudioCtx.sequenceTable = &gl_24378_gSequenceTable;
    gl_24378_gAudioCtx.soundFontTable = &gl_24378_gSoundFontTable;
    gl_24378_gAudioCtx.sampleBankTable = &gl_24378_gSampleBankTable;
    gl_24378_gAudioCtx.sequenceFontTable = gl_24378_gSequenceFontTable;
    gl_24378_gAudioCtx.numSequences = gl_24378_gAudioCtx.sequenceTable->header.numEntries;
    gl_24378_gAudioCtx.specId = 0;
    gl_24378_gAudioCtx.resetStatus = 1;

    CALL(AudioHeap_ResetStep)();

    gl_ref_000375CC(gl_24378_gAudioCtx.sequenceTable, gl_24378_seqRom, 0);
    gl_ref_000375CC(gl_24378_gAudioCtx.soundFontTable, gl_24378_fontRom, 0);
    gl_ref_000375CC(gl_24378_gAudioCtx.sampleBankTable, gl_24378_sampleRom, 0);
    numFonts = gl_24378_gAudioCtx.soundFontTable->header.numEntries;
    gl_24378_gAudioCtx.soundFontList = (void *)CALL(AudioHeap_Alloc)(&gl_24378_gAudioCtx.initPool, numFonts * sizeof(SoundFont));

    for (i = 0; i < numFonts; i++) {
        gl_24378_gAudioCtx.soundFontList[i].sampleBankId1 = (gl_24378_gAudioCtx.soundFontTable->entries[i].shortData1 >> 8) & 0xFF;
        gl_24378_gAudioCtx.soundFontList[i].sampleBankId2 = (gl_24378_gAudioCtx.soundFontTable->entries[i].shortData1) & 0xFF;
        gl_24378_gAudioCtx.soundFontList[i].numInstruments = (gl_24378_gAudioCtx.soundFontTable->entries[i].shortData2 >> 8) & 0xFF;
        gl_24378_gAudioCtx.soundFontList[i].numDrums = gl_24378_gAudioCtx.soundFontTable->entries[i].shortData2 & 0xFF;
        gl_24378_gAudioCtx.soundFontList[i].numSfx = gl_24378_gAudioCtx.soundFontTable->entries[i].shortData3;
    }

    ramAddr = (void *)CALL(AudioHeap_Alloc)(&gl_24378_gAudioCtx.initPool, gAudioHeapInitSizes_24378.permanentPoolSize);
    if (ramAddr == NULL) {
        gAudioHeapInitSizes_24378.permanentPoolSize = 0;
    }

    CALL(AudioHeap_InitPool)(&gl_24378_gAudioCtx.permanentPool, ramAddr, gAudioHeapInitSizes_24378.permanentPoolSize);
    CALL(gl_osSendMesg)(gl_24378_gAudioCtx.taskStartQueueP, gl_24378_gAudioCtx.totalTaskCount, 0);
}
#undef gl_24378_gAudioCtx

void AudioLoad_InitSlowLoads(void) {
    *(int*)((char*)&D_00000000 + 0x1590) = 0;
    *(int*)((char*)&D_00000000 + 0x15F4) = 0;
}

/* AudioLoad_SlowLoadSample: 115-insn (0x1CC) record/slot manager (D+0x157C ping-pong
 * pair of 100-byte records, counter at D+0x1578). BYTE-EXACT 2026-10-14
 * (agent-c), 84.91 -> 100. Levers: (1) a1 is a prototyped `unsigned char`
 * (the `lbu a1,0x2F(sp)` reload in the first jal delay) and it IS the
 * lookup's second arg; (2) the obj[0..3] -> rec+0x20..0x2C copy is ONE
 * 16-byte struct assignment (the old body missed the +0x28 word); (3) no
 * named locals beyond obj/rec/r -> frame 0x28 (obj/rec spill to 0x24/0x20
 * across the blank call); (4) `rec->xC = r` before the test (the
 * unconditional sw in the bnez delay); (5) `rec->tag == 1` re-reads the
 * stored u8 (the `andi 0xFF` vs the held li 1); (6) the record address is
 * `&GD.recs[GD.cnt]` through a struct-typed view of D -- every flat
 * `(char *)&D + cnt * 100 + 0x157C` spelling emits `addu v1,t3,t1`
 * (index first), only the struct member array gives `addu v1,t1,t3`. */
extern int gl_func_00000000();
extern int func_00039194();  /* K&R unspec to allow both 1-arg and 2-arg call sites */
typedef struct { unsigned int w0; int w1; int w2; int w3; } gl_2495C_Hdr;
typedef struct {
    unsigned char tag; unsigned char id; unsigned char sub; unsigned char pad3;
    int x4; int x8; int xC; int x10; int state; int size; char *out;
    gl_2495C_Hdr hdr;
    char pad[100 - 0x30];
} gl_2495C_Rec;
typedef struct { char p0[0x1578]; int cnt; gl_2495C_Rec recs[2]; } gl_2495C_GS;
/* Sample header word 0 (codec:4 medium:2 unk:1 isRelocated:1 size:24). Under PORT the
 * font loader stores it in the host bitfield order (port/audio/audio_swap.h). */
#ifdef PORT
#define GL2495C_MEDIUM(w) (((w) >> 4) & 3)
#define GL2495C_CODEC(w) ((w) & 0xF)
#define GL2495C_SIZE(w) ((w) >> 8)
#else
#define GL2495C_MEDIUM(w) (((w) << 4) >> 30)
#define GL2495C_CODEC(w) ((w) >> 28)
#define GL2495C_SIZE(w) ((w) & 0xFFFFFF)
#endif
int AudioLoad_SlowLoadSample(int a0, unsigned char a1, char *s0) {
    gl_2495C_Hdr *obj;
    gl_2495C_Rec *rec;
    int r;

    obj = (gl_2495C_Hdr *)func_00039194(a0, a1);
    if (obj == 0) {
        *s0 = 0;
        return -1;
    }
    if (GL2495C_MEDIUM(obj->w0) == 0) {
        *s0 = 2;
        return 0;
    }
    rec = &(*(gl_2495C_GS *)&gAudioContext).recs[(*(gl_2495C_GS *)&gAudioContext).cnt];
    if (rec->state == 3) {
        rec->state = 0;
    }
    rec->hdr = *obj;
    rec->out = s0;
    r = CALL(aud_AllocSampleCacheTemporary)(GL2495C_SIZE(obj->w0), a0, obj->w1, (signed char)GL2495C_MEDIUM(obj->w0));
    rec->xC = r;
    if (r == 0) {
        if (GL2495C_MEDIUM(obj->w0) == 1 || GL2495C_CODEC(obj->w0) == 2) {
            *s0 = 0;
        } else {
            *s0 = 3;
        }
        return -1;
    }
    rec->state = 1;
    rec->size = (GL2495C_SIZE(obj->w0) + 15) & ~15;
    rec->x10 = rec->xC;
    rec->x8 = obj->w1;
    rec->tag = GL2495C_MEDIUM(obj->w0);
    rec->id = a0;
    rec->sub = a1;
    if (rec->tag == 1) {
        rec->x4 = *(short *)(*(char **)((char *)&D_00000000 + 0x2024) + 2);
    }
    *(int *)((char *)&D_00000000 + 0x1578) ^= 1;
    return 0;
}
#undef GL2495C_MEDIUM
#undef GL2495C_CODEC
#undef GL2495C_SIZE

int AudioLoad_GetFontSample(int a0, int a1) {
    int v0;
    int v1;
    int a2 = a1;

    if (a1 < 0x80) {
        v0 = CALL(Audio_GetInstrumentInner)(a0, a1);
        if (v0 == 0) {
            return 0;
        }
        v1 = (int)((Instrument *)v0)->normalPitchTunedSample.sample;
    } else {
        v0 = CALL(Audio_GetDrum)(a0, a2 - 0x80);
        if (v0 == 0) {
            return 0;
        }
        v1 = (int)((Drum *)v0)->tunedSample.sample;
    }
    return v1;
}

/* 2-insn alt-entry stub split off from AudioLoad_GetFontSample on 2026-05-08
 * (just `jr ra; nop`). */
void AudioLoad_Unused2(void) {}

/* AudioLoad_FinishSlowLoad: 29-insn (0x74) lookup-and-copy. Sibling of 2495C, both
 * call func_00039194 (intra-segment helper at fixed offset 0x39194 — alt-
 * entry-jal pattern, jal target lands inside MNode_display which is
 * size 0x324).
 *
 * Decoded structure:
 *   if (a0->[0x24] == 0) return;
 *   v0 = func_00039194(a0->[1] (lbu), a0->[2] (lbu));
 *   if (v0 == 0) return;
 *   a0->[0x20..0x2C] = v0->[0..0xC];        ; 16-byte struct copy
 *   v0->[4] = a0->[0x10];                   ; field shuffle into lookup result
 *   *(char*)v0 &= 0xF3;                     ; clear bits 2,3 of header byte
 *
 * Caps:
 * (a) jal func_00039194 — alt-entry-jal pattern (target inside another
 *     function). Adding `func_00039194 = 0x00039194;` to undefined_syms
 *     gives correct LINKED ROM bytes, but objdiff scoring at .o level
 *     compares via R_MIPS_26 reloc which the C-emit produces against
 *     `func_00039194` symbol while expected has the jal already resolved
 *     to absolute target. Per docs/MATCHING_WORKFLOW.md
 *     #reloc-encoding-pinning-structurally-identical-c-body-still-scores-65.
 * (b) Register-name diffs in the struct-copy block were RESOLVED 2026-05-27
 *     via struct-assign lever (per
 *     docs/IDO_CODEGEN.md#feedback-ido-struct-copy-vs-field-copy-treg-order)
 *     PLUS `&= ~0x0C` mask form (emits andi 0xFFF3 instead of andi 0xF3,
 *     matching target — the unmasked 4-byte int constant is emitted in the
 *     andi form before the byte store truncates anyway). Net: 97.55% →
 *     99.83% objdiff. Only the reloc-encoding cap (a) remains. */
/* K&R `()` for compat with line 338's `extern int func_00039194(void *a0)`
 * decl — both decls coexist at NM build (IDO rejects type-mismatch). */
struct gl_func_00024B94_Four { int a, b, c, d; };
void AudioLoad_FinishSlowLoad(int *a0) {
    struct gl_func_00024B94_Four *v0;
    if (a0[9] == 0) return;
    v0 = (struct gl_func_00024B94_Four*)func_00039194(((unsigned char*)a0)[1], ((unsigned char*)a0)[2]);
    if (v0 == 0) return;
    *(struct gl_func_00024B94_Four*)&((AudioSlowLoad *)a0)->sample = *v0;
    ((int*)v0)[1] = a0[4];
#ifdef PORT
    ((Sample *)v0)->medium = 0; /* MEDIUM_RAM: bits 2-3 of byte 0 on IDO, 4-5 in the host's order (plan 18.3) */
#else
    *(char*)v0 &= ~0x0C;
#endif
}

/* AudioLoad_ProcessSlowLoads: 98-insn two-slot state pump over the D+0x157C record
 * pair (same gl_2495C_Rec / gl_2495C_GS view as AudioLoad_SlowLoadSample above).
 * BYTE-EXACT 2026-10-14 (agent-c), 84.68 -> 100. The old "+1 s-reg, frame
 * 0x40 vs 0x38" cap was decode shape, not colouring:
 *   - `for (i = 0; i != 2; i++)` over GS.recs[i]: IDO strength-reduces the
 *     index to a D+i*100 IV (s2) and LFTRs the test to a SEPARATELY
 *     materialised end pointer D+200 (s7 = lui/addiu 200); a hand-walked
 *     slot pointer keeps one &D and recomputes +200 every iteration.
 *   - rec = &recs[i] BEFORE the state tests, nested `if (state != 1) { if
 *     (state != 2) continue; ... }`: gives beql/bne with the rec address in
 *     both delays (a switch or if/else-if on state lays out worse).
 *   - `*rec->out = one` with `int one = 1` hoisted above the loop: a char
 *     store of the literal 1 gets its own char-typed constant register (an
 *     extra s-reg = the old frame 0x40); the copy-propagated int `one`
 *     shares s3 with the compares and the blank call's a2.
 *   - remaining lives in s1 (`or a2,s1` / `or a1,s1` before the calls):
 *     the empty `if (remaining) {}` after the 0x400 chunk's `rec->size -=`
 *     extends its range across the call (reload of rec->size stays).
 * The three callees are baked absolute jals into MNode_display (0x39200)
 * and MNode_update (0x393FC / 0x39480): gl_ref_* in
 * undefined_syms_auto.txt. */
extern int gl_ref_00039200();
extern int gl_ref_000393FC();
extern int gl_ref_00039480();
void AudioLoad_ProcessSlowLoads(int arg0) {
    gl_2495C_Rec *rec;
    int remaining;
    int i;
    int state;
    int one;

    one = 1;
    for (i = 0; i != 2; i++) {
        state = (*(gl_2495C_GS *)&gAudioContext).recs[i].state;
        rec = &(*(gl_2495C_GS *)&gAudioContext).recs[i];
        if (state != 1) {
            if (state != 2) {
                continue;
            }
            if (rec->tag != 1) {
                CALL(gl_osRecvMesg)(rec->pad, 0, 1);
            }
            if (arg0 != 0) {
                rec->state = 3;
                continue;
            }
        }
        remaining = rec->size;
        rec->state = 2;
        if (remaining == 0) {
            gl_ref_00039200(rec);
            rec->state = 3;
            *rec->out = one;
        } else if (remaining < 0x400) {
            if (rec->tag == 1) {
                gl_ref_00039480(rec->x8, rec->xC, remaining, rec->x4);
            } else {
                gl_ref_000393FC(rec, remaining);
            }
            rec->size = 0;
        } else {
            if (rec->tag == 1) {
                gl_ref_00039480(rec->x8, rec->xC, 0x400, rec->x4);
            } else {
                gl_ref_000393FC(rec, 0x400);
            }
            rec->size -= 0x400;
            if (remaining) {
            }
            rec->xC += 0x400;
            rec->x8 += 0x400;
        }
    }
}

// AudioLoad_DmaSlowCopy — STRUCTURAL PASS (0x84 / 33 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A companion object constructor to AudioLoad_SyncDma —
// same fixed init 0x0C00E181 + &D_2Axxx table.
//
//   void AudioLoad_DmaSlowCopy(O *obj, int a1) {
//     (*build1)(obj->w_C);                              // jal 0 USO
//     (*build2)(&obj->sub_30, &obj->sub_48, 1);          // jal 0 USO
//     jal 0x38604(&obj->sub_4C, 0, 0,                    // 0x0C00E181
//                 obj->w_8, a1, obj->w_C,
//                 &D_2AFCC, obj->b_0);
//   }
//
// Struct-typing reference: constructs an object `obj` by building
//   two of its sub-structures in place — at obj+0x30 / obj+0x48 (via
//   the second USO-relocated builder, `jal 0` slot) and obj+0x4C
//   (passed to the init) — then runs the shared fixed init routine
//   0x0C00E181 (≈0x38604, the SAME init AudioLoad_SyncDma calls) with
//   obj fields (word obj->8, word obj->0xC, byte obj->0) and the
//   fixed code/data blob &D_2AFCC (within the &D_2ACC0 region
//   AudioLoad_SyncDma also references). A second object-bring-up entry
//   of the same game_libs resource-construction family.
// Caps (DEFERRED): single jr $ra. Second object-bring-up of the
//   game_libs resource-construction family (sibling of
//   AudioLoad_SyncDma; same shared fixed init 0x38604 and &D_2AFCC /
//   &D_2ACC0 blob). Real-C STRUCTURAL body below per the analysis
//   (jal-0 reloc1(obj->0xC); jal-0 reloc2(obj+0x30, obj+0x48, 1);
//   fixed 0x38604(obj+0x4C, 0, 0, [stack: obj->0xC, a1, obj+0x30,
//   *(byte)obj, &D_2AFCC])). Name pre-checked: no extern reuse.
//   gl_func_00000000 = canonical never-defined USO placeholder.
// 2026-05-28: 91.8% → 99.94%. Fixed the 3rd call's arg list (9 args, was
//   missing the a3 = obj->0x8 positional + had the wrong const): it's
//   f(obj+0x4C, 0, 0, obj->0x8, obj->0xC, a1, obj+0x30, (u8)obj, &D+0x1AFCC).
//   The const is &D_00000000+0x1AFCC (lui 0x2; addiu 0xAFCC), NOT +0x2AFCC.
// MATCHED 2026-05-30 (99.94% -> 100%). The last residual was the a0 spill slot
//   (0x38 vs target 0x3c): dropping the `g = &D` local and inlining
//   `(char*)&D+0x1AFCC` as the 9th arg freed the 0x38 slot the target leaves
//   empty, shifting the spill to 0x3c. The 3rd call is a concrete `jal 0x38604`
//   (a mid-function alt-entry inside Node_updateChildren, gl_func_00038604 =
//   0x38604 in undefined_syms) — objdiff resolves that R_MIPS_26 reloc, so it
//   credits 100%. Byte-exact (no-alias verified).
extern int gl_func_00000000();
extern int gl_func_00038604();
extern int D_00000000;
#define SL ((AudioSlowLoad *)obj)
void AudioLoad_DmaSlowCopy(char *obj, int a1) {
    CALL(Audio_InvalDCache)(SL->curRamAddr KR_ARG(a1));
    CALL(gl_osCreateMesgQueue)(&SL->msgQueue, &SL->msg, 1);
    gl_func_00038604(SL->ioMesg, 0, 0, SL->curDevAddr, /* AudioLoad_Dma(&ioMesg, PRI_NORMAL, OS_READ, ...) */
                     SL->curRamAddr, a1, &SL->msgQueue,
                     SL->medium, GL_DATA_STR(0x1AFCC, "SLOWCOPY"));
}
#undef SL

void AudioLoad_DmaSlowCopyUnkMedium(int a0, int a1, int a2, int a3) {
}

/* AudioLoad_SlowLoadSeq (0x108, 66 insns): bounds-checked registry-record
 * creator over the same D+0x157C record pair as AudioLoad_SlowLoadSample (registry
 * base = bootup.uso Data sym1255 @0x345C0, own zero extern gAudioContext_345c0;
 * limit u16 @+0x202C). Callees are baked text jals 0x38174 (poll(0, idx)) and
 * 0x38204 (bank(0)) = gl_ref_00038174 / gl_ref_00038204. The 3-word orphan
 * head was merged 2026-09-06 (agent-c, 76.2 -> 78.68).
 * BYTE-EXACT 2026-10-14 (agent-c), 78.68 -> 100, with the 2495C levers:
 *   - rec = &GS.recs[GS.cnt] through the gl_2495C_GS view (base-first addu,
 *     state load at +0x1590 before the +0x157C addiu);
 *   - idx reassigned from the poll (its result spilled to a0's home 0x18);
 *   - the bank entry is a typed struct `&base->e[idx]` (entries at +0x10,
 *     16-byte stride) -> `addu a1,v0,t4` base-first, fields folded into
 *     the offsets 0x10/0x14/0x18;
 *   - size via `tmp = src->w1;` read right after `rec->out = a2`, then
 *     `tmp += 15; tmp &= ~15;` after the state/xC stores (store/load order
 *     found by a 240-way permutation of the store block);
 *   - `rec->tag = src->b8;` BEFORE `rec->id = idx;` (target: sw x8, lb, sb id). */
extern int gAudioContext_345c0;
extern int gl_ref_00038174();
extern int gl_ref_00038204();
typedef struct { int w0; int w1; signed char b8; char p9[7]; } gl_24E28_Ent;
typedef struct { short h0; short h2; char p4[12]; gl_24E28_Ent e[1]; } gl_24E28_Bank;
#define GS_24E28 (*(gl_2495C_GS *)&gAudioContext_345c0)
int AudioLoad_SlowLoadSeq(int idx, int a1, char *a2) {
    gl_24E28_Bank *base;
    gl_24E28_Ent *src;
    gl_2495C_Rec *rec;
    int tmp;

    if (idx >= *(unsigned short *)&((AudioContext *)&gAudioContext_345c0)->numSequences) {
        *a2 = 0;
        return -1;
    }
    idx = gl_ref_00038174(0, idx);
    base = (gl_24E28_Bank *)gl_ref_00038204(0);
    rec = &GS_24E28.recs[GS_24E28.cnt];
    if (rec->state == 3) {
        rec->state = 0;
    }
    src = &base->e[idx];
    rec->hdr.w1 = 0;
    rec->out = a2;
    tmp = src->w1;
    rec->state = 1;
    rec->xC = a1;
    tmp += 15;
    tmp &= ~15;
    rec->size = tmp;
    rec->x10 = a1;
    rec->x8 = src->w0;
    rec->tag = src->b8;
    rec->id = idx;
    if (rec->tag == 1) {
        rec->x4 = base->h2;
    }
    GS_24E28.cnt ^= 1;
    return 0;
}
#undef GS_24E28

/* AudioLoad_StartAsyncLoad (0x114, 69 insns): claim the first free slot of the 16-entry
 * 0x54-stride pool at D+0x1038 (signed flag byte +0 == 0); full table -> 0.
 * Init flag=1, w4=wC=a1, w10=a2, w8=a0, w14 = 4096 if arg4==0 else
 * ((a2/arg4)+255)&~0xFF floored at 256, b1=3, b2=a3, w1C=arg5, w18=arg6, then
 * gl(s->x20, s->x38, 1) and return s.
 * BYTE-EXACT 2026-10-14 (agent-c), 79.45 -> 100. The old "uopt materialises &D
 * once" cap was decode shape, same as 24C08:
 *   - an INDEX loop `for (i = 0; i != 16; i++)` over a struct member array
 *     (`GS.slots[i]`): IDO strength-reduces to a `D + i*0x54` IV with the flag
 *     folded as `lb 0x1038(v0)`, LFTRs the exit test to the end pointer D+0x540
 *     and rematerialises D+0x540 for the post-loop `i == 16` test (the three
 *     independent lui/addiu pairs);
 *   - `s = &GS.slots[i]` assigned only on the break path -> uninitialised on the
 *     exhausted path = the `lw v1,28(sp)` home fill (s lives across the call);
 *   - store order: w8 = a0 before w4/wC/w10 (lw t9 hoisted ahead of the stores),
 *     and the tail w1C, b1 = 3, b2, w18 (24-way permutation; any other order
 *     hoists the char literal 3 above the arg4 test or swaps the jal delay). */
typedef struct {
    s8 flag; s8 b1; s8 b2; char p3;
    int w4; int w8; int wC; int w10; int w14; int w18; int w1C;
    char x20[0x18]; char x38[0x1C];
} gl_24F30_Slot;
typedef struct { char p0[0x1038]; gl_24F30_Slot slots[16]; } gl_24F30_GS;
#define GS_24F30 (*(gl_24F30_GS *)&gAudioContext) /* Sym 1255 (sites K=0, 0x540) */
gl_24F30_Slot *AudioLoad_StartAsyncLoad(int a0, int a1, int a2, int a3, int arg4, int arg5, int arg6) {
    gl_24F30_Slot *s;
    int i;

    for (i = 0; i != 16; i++) {
        if (GS_24F30.slots[i].flag == 0) {
            s = &GS_24F30.slots[i];
            break;
        }
    }
    if (i == 16) {
        return 0;
    }
    s->flag = 1;
    s->w8 = a0;
    s->w4 = a1;
    s->wC = a1;
    s->w10 = a2;
    if (arg4 == 0) {
        s->w14 = 4096;
    } else {
        s->w14 = ((a2 / arg4) + 255) & ~0xFF;
        if ((u32)s->w14 < 256U) {
            s->w14 = 256;
        }
    }
    s->w1C = arg5;
    s->b1 = 3;
    s->b2 = a3;
    s->w18 = arg6;
    CALL(gl_osCreateMesgQueue)(s->x20, s->x38, 1);
    return s;
}
#undef GS_24F30

/* AudioLoad_ProcessAsyncLoads (0x84, 33 insns): slot-pool teardown sweep, the free-all
 * counterpart of AudioLoad_StartAsyncLoad (same 16 x 0x54 Slot table at D+0x1038).
 * if (D+0x215C == 1) return; for each slot with signed flag == 1 call the
 * TU-local destructor (baked jal 0x39734 = gl_ref_00039734)(slot, a0).
 * BYTE-EXACT 2026-10-14 (agent-c), 60.64 -> 100, rewritten from the target words:
 *   - the 24F30 index loop `for (i = 0; i != 16; i++)` over GS.slots[i]
 *     (pointer IV in s0, LFTR end D+0x540 in s2);
 *   - the gate compare uses its OWN `addiu at,1` while the loop's flag test
 *     holds 1 in s1: declare the gate word `unsigned` and compare `1U` (a
 *     separate u-code constant, IDO_CODEGEN #unsigned-compare-consts-separate-
 *     candidates-66eec); an int compare shares one s-reg 1 for both;
 *   - the gate read is `lui t6; addiu t6,0; lw t7,0x215C(t6)` (held base, not
 *     the folded `lw %lo`): read it through a `volatile` struct pointer local.
 * The old body walked a byte offset with a plain char view. */
extern int gl_ref_00039734();
typedef struct { char p0[0x1038]; gl_24F30_Slot slots[16]; char p1[0x215C - 0x1578]; unsigned int x215C; } gl_25044_GS;
#define GS_25044 (*(gl_25044_GS *)&D_00000000)
void AudioLoad_ProcessAsyncLoads(int a0) {
    int i;
    volatile gl_25044_GS *g = &GS_25044;

    if (g->x215C == 1U) {
        return;
    }
    for (i = 0; i != 16; i++) {
        if (GS_25044.slots[i].flag == 1) {
            gl_ref_00039734(&GS_25044.slots[i], a0);
        }
    }
}
#undef GS_25044

// AudioLoad_ProcessAsyncLoad — STRUCTURAL PASS (0x258 / 150 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A per-object state-machine step (tick) on an object's
// mode/countdown byte.
//
//   void AudioLoad_ProcessAsyncLoad(O *obj, int a1) {
//     int mode = obj->b_1;                              // signed byte
//     int g    = *(int*)(&D_0 + 0x2024);
//     if (mode >= 2) {
//       obj->b_1 = mode - 1;                              // countdown
//       ...
//     } else if (mode == 1) {
//       obj->b_1 = 0;                                     // -> idle
//       if (a1) {
//         (*onA)(&obj->sub_20, 0, 1);                      // jal 0 USO
//       }
//     } else {                                            // mode 0
//       obj->b_0 = 0;
//       (*onB)(&obj->sub_20, 0, 0);                        // jal 0 USO
//       if (obj->w_10 != 0) { ... }                        // sub state
//     }
//   }
//
// Struct-typing reference: `obj` is a stateful object — signed byte
//   obj->1 is the mode / frame-countdown (>=2 decrements toward a
//   transition, ==1 finalises to 0, 0 is the terminal/idle state),
//   byte obj->0 a secondary flag, word obj->0x10 a sub-state handle,
//   and obj+0x20 an embedded sub-structure handed to USO-relocated
//   per-mode handlers (the `jal 0` slots). Global &D_0+0x2024 is the
//   shared registry table pointer (same one AudioLoad_SyncLoadSample /
//   AudioLoad_SearchCaches read). This is the object-tick / advance-state
//   entry of the game_libs object subsystem.
// Caps (DEFERRED): CLEAN single jr $ra. Object-tick / advance-state
//   entry of the game_libs object subsystem. Real-C STRUCTURAL body
//   below per the analysis (signed byte obj->1 = mode/countdown:
//   >=2 decrements, ==1 finalises to 0 + jal-0 onA(&obj+0x20,0,1)
//   when a1, 0 = idle clears obj->0 + jal-0 onB(&obj+0x20,0,0) and
//   sub-state on obj->0x10; global &D_0+0x2024 registry ptr).
//   Byte-match deferred — multi-branch state machine + jal-0
//   transitions need USO reloc infra. Name pre-checked: no extern
//   reuse (collision-safe). gl_func_00000000 = canonical
//   never-defined USO placeholder.
// AudioLoad_ProcessAsyncLoad — RECONSTRUCTED DECODE (67.15 -> 85.15% fuzzy, no episode).
// Object-tick / advance-state entry of the game_libs object subsystem.
// Reconstructed from the linked-ELF disassembly (agent-b). All mid-function
// jal targets (0x37dcc/0x39b70/0x39a1c/0x3998c) plus the USO-relocated leaf
// calls are represented by the canonical never-defined placeholder
// gl_func_00000000 (same convention as sibling AudioLoad_SyncLoadFont) — those
// baked-jal words are the inherent USO-reloc residual, so this can NEVER be
// byte-exact / landed until USO-reloc infra exists. Globals: D+0x2024 =
// shared registry ptr (`reg`, read as *(short*)(reg+2) in the count path);
// D+0x2030 = registry table base (0x14 stride). Logic landed via: signed-byte
// mode read; switch(kind) on (field18>>16)&0xff (case 0/1/2 ordering); buf[6]
// stack-struct packing for the c2/c3/result/out-param sextet passed to 39b70;
// scalar c2/c3 (kept register-resident -> beq not beql); sub-reused-as-idx
// to coalesce the spill slot (frame -96). RESIDUAL CAPS (matches sibling's
// 85% plateau): (1) IDO -O2 cross-jumps the identical case 0 / case 2 bodies
// that the target keeps separate; (2) lower-half (count/sub) $a2-vs-temp
// register-coloring tie; (3) one bne operand-order diff. Genuine
// regalloc-coloring + cross-jump residual — NM-wrap.
// Run 129 (agent-c) 82 -> 61 raw: the target lays the switch out as
// case 0, case 2, case 1 (source order 0, 2, 1 -- the "cross-jump" was just
// order); sub/rem unsigned (sltu); decl order puts sub lowest; the compare
// reads obj->14 directly and rem is loaded for the second branch. LEFT: frame
// 104 vs 96 (two extra slots), rem homed at 48 instead of coloured a2, the
// 3998c call takes sub reloaded into a2 (target a1 reload, a2 = t2).
// Run 143 (agent-c) 92.31 -> 97.62: OoT AudioLoad_ProcessAsyncLoad with
// FinishAsyncLoad inline. The target spills bytesRemaining and fontId to ONE
// slot (sp+36) because both are compiler temps in the temp area below the
// locals, not declared variables: re-reading asyncLoad->bytesRemaining at each
// use (no cached local) moves it from its home (+84) to +36. LEFT: case-1
// fontId still homed at +84, the retMsg web coloured v0 (target a1 + v0 copy).
// Run 278 (agent-g) 99.85 -> EXACT: the OoT FinishAsyncLoad body as written --
// every case reads the retMsg local, fontId = ASYNC_ID(retMsg) (copy-propagated:
// its value is a uopt temp spilled to the bytesRemaining word +36, not a home),
// and the done message sent straight from asyncLoad->retMsg -- once the callees
// take the message / font id as u32 (no u32 -> s32 / u32 -> void * conversion on
// the argument): the osSendMesg message is OSMesg = a 32-bit word; with the
// void * parameter the cast kept the reload in a separate web (a3 + copy to a1),
// with u32 the reload loads straight into a1 and the retMsg web splits a1 / v0
// like the target. The run-144 / run-149 levers are no longer needed.
typedef struct { void *a; void *b; s32 validCount; s32 first; s32 msgCount; void *msg; } gl_250C8_OSMesgQueue;
typedef struct {
    s8 status; s8 delay; s8 medium; u8 *ramAddr; u32 curDevAddr; u8 *curRamAddr; u32 bytesRemaining; u32 chunkSize;
    u32 retMsg; gl_250C8_OSMesgQueue *retQueue; gl_250C8_OSMesgQueue msgQueue;
} gl_250C8_AudioAsyncLoad;
typedef struct { s32 sampleBankId1; s32 sampleBankId2; s32 baseAddr1; s32 baseAddr2; u32 medium1; u32 medium2; } gl_250C8_SampleBankRelocInfo;
/* sampleBankTable / soundFontList typed from audio.h (run 522). */
extern AudioContext gAudioContext_250C8;
#define gAudioCtx gAudioContext_250C8
extern s32 gl_250C8_osRecvMesg(void *, void *, s32);
extern s32 gl_250C8_osSendMesg(void *, u32, s32);
extern void gl_250C8_SetSeqLoadStatus(s32, s32);
extern void gl_250C8_SetSampleFontLoadStatus(s32, s32);
extern void gl_250C8_SetFontLoadStatus(u32, s32);
extern s32 gl_ref_00037DCC(s32, u32 *);
extern s32 gl_ref_00039B70(u32, void *, gl_250C8_SampleBankRelocInfo *, s32);
extern void gl_ref_00039A1C(u32, void *, u32, s32);
extern void gl_ref_0003998C(gl_250C8_AudioAsyncLoad *, u32);
#define AudioLoad_GetSampleBank gl_ref_00037DCC
#define AudioLoad_RelocateFontAndPreloadSamples gl_ref_00039B70
#define AudioLoad_AsyncDmaUnkMedium gl_ref_00039A1C
#define AudioLoad_AsyncDma gl_ref_0003998C
#define ASYNC_TBLTYPE(x) (((x) >> 16) & 0xFF)
#define ASYNC_ID(x) (((x) >> 8) & 0xFF)
#define ASYNC_STATUS(x) ((x) & 0xFF)

void AudioLoad_ProcessAsyncLoad(gl_250C8_AudioAsyncLoad *asyncLoad, s32 resetStatus) {
    AudioTable *sampleBankTable = gAudioCtx.sampleBankTable;
    u32 retMsg;
    u32 fontId;
    u32 pad;
    void *doneMsg;
    u32 sampleBankId1;
    u32 sampleBankId2;
    gl_250C8_SampleBankRelocInfo sampleBankReloc;

    if (asyncLoad->delay >= 2) {
        asyncLoad->delay--;
        return;
    }

    if (asyncLoad->delay == 1) {
        asyncLoad->delay = 0;
    } else if (resetStatus != 0) {
        gl_250C8_osRecvMesg(&asyncLoad->msgQueue, NULL, 1);
        asyncLoad->status = 0;
        return;
    } else if (gl_250C8_osRecvMesg(&asyncLoad->msgQueue, NULL, 0) == -1) {
        return;
    }

    if (asyncLoad->bytesRemaining == 0) {
        retMsg = asyncLoad->retMsg;
        switch ((s32)ASYNC_TBLTYPE(retMsg)) {
            case 0:
                gl_250C8_SetSeqLoadStatus(ASYNC_ID(retMsg), ASYNC_STATUS(retMsg));
                break;

            case 2:
                gl_250C8_SetSampleFontLoadStatus(ASYNC_ID(retMsg), ASYNC_STATUS(retMsg));
                break;

            case 1:
                fontId = ASYNC_ID(retMsg);
                gl_250C8_SetFontLoadStatus(fontId, ASYNC_STATUS(retMsg));
                sampleBankId1 = gAudioCtx.soundFontList[fontId].sampleBankId1;
                sampleBankId2 = gAudioCtx.soundFontList[fontId].sampleBankId2;
                sampleBankReloc.sampleBankId1 = sampleBankId1;
                sampleBankReloc.sampleBankId2 = sampleBankId2;
                sampleBankReloc.baseAddr1 =
                    sampleBankId1 != 0xFF ? AudioLoad_GetSampleBank(sampleBankId1, &sampleBankReloc.medium1) : 0;
                sampleBankReloc.baseAddr2 =
                    sampleBankId2 != 0xFF ? AudioLoad_GetSampleBank(sampleBankId2, &sampleBankReloc.medium2) : 0;
                AudioLoad_RelocateFontAndPreloadSamples(fontId, asyncLoad->ramAddr, &sampleBankReloc, 1);
                break;
        }
        asyncLoad->status = 0;
        gl_250C8_osSendMesg(asyncLoad->retQueue, asyncLoad->retMsg, 0);
        return;
    }

    if (asyncLoad->bytesRemaining < asyncLoad->chunkSize) {
        if (asyncLoad->medium == 1) {
            AudioLoad_AsyncDmaUnkMedium(asyncLoad->curDevAddr, asyncLoad->curRamAddr, asyncLoad->bytesRemaining,
                                        sampleBankTable->header.unkMediumParam);
        } else {
            AudioLoad_AsyncDma(asyncLoad, asyncLoad->bytesRemaining);
        }
        asyncLoad->bytesRemaining = 0;
        return;
    }

    if (asyncLoad->medium == 1) {
        AudioLoad_AsyncDmaUnkMedium(asyncLoad->curDevAddr, asyncLoad->curRamAddr, asyncLoad->chunkSize,
                                    sampleBankTable->header.unkMediumParam);
    } else {
        AudioLoad_AsyncDma(asyncLoad, asyncLoad->chunkSize);
    }

    asyncLoad->bytesRemaining -= asyncLoad->chunkSize;
    asyncLoad->curDevAddr += asyncLoad->chunkSize;
    asyncLoad->curRamAddr += asyncLoad->chunkSize;
}

#undef gAudioCtx
#undef AudioLoad_GetSampleBank
#undef AudioLoad_RelocateFontAndPreloadSamples
#undef AudioLoad_AsyncDmaUnkMedium
#undef AudioLoad_AsyncDma
#undef ASYNC_TBLTYPE
#undef ASYNC_ID
#undef ASYNC_STATUS

// AudioLoad_AsyncDma — STRUCTURAL PASS (0x1E4 / 121 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 3-jr USO bundle
// (named fn + 2 trailing helpers) — deferred USO re-split. The named
// leading fn is a THIRD object constructor of the AudioLoad_SyncDma /
// AudioLoad_DmaSlowCopy family — same shared fixed init 0x0C00E181.
//
//   void AudioLoad_AsyncDma(O *obj, int sz) {
//     int n = (sz + 0xF) & ~0xF;                        // align16
//     (*alloc)(obj->w_C);                                // jal 0 USO
//     (*build)(&obj->sub_20, &obj->sub_38, 1);            // jal 0 USO
//     jal 0x38604(&obj->sub_3C, 0, 0,                     // 0x0C00E181
//                 obj->w_8, n, obj->w_C,
//                 &D_2B0C0, obj->b_2);
//   }
//
// Struct-typing reference: identical construction shape to
//   AudioLoad_DmaSlowCopy (and AudioLoad_SyncDma) — round the requested
//   size up to a 16-byte multiple, allocate via a USO-relocated
//   allocator (`jal 0`), build two embedded sub-structures (here at
//   obj+0x20 / obj+0x38, plus obj+0x3C passed to the init), then run
//   the SAME shared fixed init routine 0x0C00E181 (≈0x38604) with
//   obj fields (word obj->8, word obj->0xC, byte obj->2) and a fixed
//   code/data blob &D_2B0C0 (the third pointer in the &D_2ACC0 /
//   &D_2AFCC / &D_2B0C0 family the three constructors each select).
//   The game_libs resource subsystem has at least three parallel
//   object-bring-up entries differing only in the &D_2Bxx blob and
//   sub-struct offsets.
// Caps (DEFERRED): single jr $ra (the "3-fn unsplit bundle" note is
//   STALE; .s is 0x90/36 words, ONE function). Third object-bring-up
//   of the AudioLoad_SyncDma / AudioLoad_DmaSlowCopy constructor family
//   (differs only in the &D_2Bxx blob / sub-struct offsets). Real-C
//   STRUCTURAL body below per the analysis (size16=(a1+0xF)&~0xF;
//   jal-0 reloc1(obj->0xC, size16); jal-0 reloc2(obj+0x20,
//   obj+0x38, 1); fixed 0x38604(obj+0x3C, 0, 0, [obj->0xC, size16,
//   obj+0x20, *(byte)(obj+2), &D_2B0C0])). Byte-match deferred —
//   placeholder jal-0 builders + fixed init need USO reloc infra.
//   Name pre-checked: no extern reuse (collision-safe).
//   gl_func_00000000 = canonical never-defined USO placeholder.
/* AudioLoad_AsyncDma EXACT 2026-10-24 (agent-c run 142, 75.00 -> 100): OoT's
 * AudioLoad_AsyncDma (see the donor header). WIRED via REPLACE_FUNC_BODY donor splice:
 * the real C lives in the IDO 7.1 -O2 donor unit game_libs_o2_25320.c (36/36 words).
 * Body below is a placeholder for the splice. */
void AudioLoad_AsyncDma(void *asyncLoad, u32 size) {
    volatile int x = 0;
}

/* Empty 4-arg stub (sibling of _00023F84). */
void AudioLoad_AsyncDmaUnkMedium(int a0, int a1, int a2, int a3) {
}

#ifdef PORT
/* OoT's AUDIO_RELOCATED_ADDRESS_START tests: the driver tells a relocated pointer (K0, >= 0x80000000)
 * from a font offset or garbage by its value.  Port heap pointers are below 0x80000000, so under PORT
 * the four tests (RelocateSample, ProcessNotes, GetDrum, GetSoundEffect) ask port/audio whether the
 * value is inside the port image instead.  The ProcessNotes one skipped every note that still had
 * its layer (only release tails sounded; held / legato notes never did: seq 4 silent), the GetDrum /
 * GetSoundEffect ones returned no drum / no sound effect (plan 15.8). */
extern int port_audio_is_ptr(unsigned int p);
#define AUDIO_IS_RELOCATED_PTR(p) port_audio_is_ptr((unsigned int)(p))
#endif

/* AudioLoad_RelocateSample EXACT 2026-10-23 (agent-c run 140, 73.66 -> 100): OoT's
 * AudioLoad_RelocateSample (load.c) verbatim, including the AUDIO_RELOC
 * `reloc = ...` assignment macro. usedSamples is gAudioCtx +0x430 (0x80 entries,
 * numUsedSamples +0x1030); gAudioCtx is the run 139 fn-typed blank base
 * (gAudioContext_253c4_fd, pinned 0). Sample / TunedSample / SampleBankRelocInfo /
 * AudioContext from include/audio.h (run 522). */
extern void gAudioContext_253c4_fd();
#define gl_253C4_gAudioCtx (*(AudioContext *)gAudioContext_253c4_fd)
typedef u8 gl_253C4_FontData;

void AudioLoad_RelocateSample(TunedSample *tunedSample, gl_253C4_FontData *fontData, SampleBankRelocInfo *sampleBankReloc) {
    Sample *sample;
    void *reloc;

#define AUDIO_RELOC(offset, base) (reloc = (void *)((u32)(offset) + (u32)(base)))

#ifdef PORT
    if (!AUDIO_IS_RELOCATED_PTR(tunedSample->sample)) {
#else
    if ((u32)tunedSample->sample <= 0x80000000) {
#endif

        sample = tunedSample->sample = AUDIO_RELOC(tunedSample->sample, fontData);

        if ((sample->size != 0) && (sample->isRelocated != 1)) {
            sample->loop = AUDIO_RELOC(sample->loop, fontData);
            sample->book = AUDIO_RELOC(sample->book, fontData);

            switch (sample->medium) {
                case 0:
                    sample->sampleAddr = AUDIO_RELOC(sample->sampleAddr, sampleBankReloc->baseAddr1);
                    sample->medium = sampleBankReloc->medium1;
                    break;

                case 1:
                    sample->sampleAddr = AUDIO_RELOC(sample->sampleAddr, sampleBankReloc->baseAddr2);
                    sample->medium = sampleBankReloc->medium2;
                    break;

                case 2:
                case 3:
                    break;
            }

            sample->isRelocated = 1;

            if (sample->unk_bit26 && (sample->medium != 0)) {
                gl_253C4_gAudioCtx.usedSamples[gl_253C4_gAudioCtx.numUsedSamples++] = sample;
            }
        }
    }

#undef AUDIO_RELOC
}
#undef gl_253C4_gAudioCtx

// AudioLoad_RelocateFontAndPreloadSamples — STRUCTURAL PASS (0x3C8 / 242 words ≈ 1KB, no
// episode). Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION
// (1 jr, no bundle). A per-frame subsystem UPDATE DRIVER. Large
// -0x68 frame, full s0-s7/ra save.
//
//   int AudioLoad_RelocateFontAndPreloadSamples(a0, a1, a2, a3) {
//     S *g = &D_0;
//     if (g->w_1034 == 0) { ret = 0; } else { ret = 1; }  // state gate
//     g->w_2B0  = 0;                                       // clear flag
//     g->w_1030 = 0;                                        // reset cnt
//     jal 0x38248(…, a2);                                   // 0x0C00E092
//     int n = g->w_1030;                                     // refreshed
//     if (n <= 0) return ret;
//     for (int i = 0; i < n; i++) {                          // element
//       E *e = *(E**)(&D_0 + 0x430 + i*4);                   //  table
//       ... process e (mask 0xFFF0 align, sub-calls) ...
//     }
//     return ret;
//   }
//
// Struct-typing reference: the top-level per-frame tick of the
//   subsystem keyed on &D_0+0x1034 (an enabled/state word) and
//   &D_0+0x1030 (a live element count, reset then refilled by the
//   USO-relocated routine 0x0C00E092 ≈0x38248). &D_0+0x2B0 is a
//   transient flag cleared each call. The element pointer table is
//   rooted at &D_0+0x430 (word-strided, indexed by the count); each
//   element is processed with a 0x10-aligned size and further
//   sub-calls. This is the update/advance entry that complements the
//   AudioLoad_Init init / AudioLoad_ProcessAsyncLoads teardown for that
//   subsystem.
// Caps (DEFERRED): CLEAN single jr $ra. Per-frame subsystem UPDATE
//   DRIVER (complements AudioLoad_Init init / AudioLoad_ProcessAsyncLoads
//   teardown). Real-C STRUCTURAL body below per the analysis (state
//   gate &D_0+0x1034 -> ret; clear &D_0+0x2B0 flag and &D_0+0x1030
//   count; jal-0 0x38248(..,a2) refills the count; loop the
//   &D_0+0x430 word-strided element-ptr table processing each with
//   a 0x10-aligned size + sub-calls; return ret). Byte-match
//   deferred — large element-loop + USO-reloc sub-calls need USO
//   reloc infra + s0-s7 schedule. Name pre-checked: no extern reuse
//   (collision-safe). gl_func_00000000 = canonical never-defined
//   USO placeholder.
// AudioLoad_RelocateFontAndPreloadSamples — FULL RECONSTRUCTION (&D_0-rooted), 65.06% NM (no episode).
// Per-frame subsystem update driver. Base &D_00000000 held in s1; element-ptr
// table @+0x430 (FIRST loop: byte-strided pointer walk by 4; MAIN loop: index
// s5*4), record array @+0x620 (stride 0x14, indexed by state word @+0x1034,
// reloaded + re-multu'd PER field store). Comparison keys are arg2->0x10 /
// arg2->0x14 (NOT global). Two K&R variadic emits to game_libs_func_0003443C +
// variadic gl_func_0001CA10. Logic verified byte-shape correct (multu pattern,
// loop strides, field bases, call structure all match).
// CAP: residual ~25-insn gap is IDO constant-rematerialization/coloring — target
// rematerializes the 0xFFFFFF mask 7x (lui/ori per &-use) and runs higher
// register pressure (keeps n in-reg), while clean C at -O2 holds the mask in a
// saved reg + spills n. Not forceable from C; documented coloring/remat cap.
// AudioLoad_RelocateFontAndPreloadSamples — FULL RECONSTRUCTION (&D_0-rooted), 65.58% NM (no episode).
// Per-frame subsystem update driver. Base &D_00000000 held in s1; element-ptr
// table @+0x430 (FIRST loop: pointer cursor p over &D_0, re-deref *(s32**)(p+0x430);
// MAIN loop: index s5*4), record array @+0x620 (stride 0x14, indexed by state word
// @+0x1034, reloaded + re-multu'd PER field store). Comparison keys are arg2->0x10 /
// arg2->0x14 (NOT global). Two K&R variadic emits to game_libs_func_0003443C +
// variadic gl_func_0001CA10. Logic verified byte-shape correct (multu pattern,
// loop strides, field bases, call structure all match).
// FIRST loop now uses an explicit pointer cursor p (GB..GB+n*4) re-dereffing
// *(s32**)(p+0x430), matching the target's base-0 cursor walk (was index GW(0x430+i),
// 65.06->65.58%).
// CAP: residual ~25-insn gap is IDO constant-rematerialization/coloring — target
// rematerializes the 0xFFFFFF mask 7x (lui/ori per &-use) and runs higher
// register pressure (keeps n in-reg, beql-likely 2-arm dispatch, per-record re-multu),
// while clean C at -O2 holds the mask in a saved reg + spills n. Not forceable from C.
// 2026-10-15 agent-c run 66: 65.6 -> 93.6 -- the "mask remat cap" above is the
// BITFIELD-extract tell (IDO_CODEGEN #bitfield-extract-and-with-at-macro-258cc): word0
// is the Desc258 layout {pad:4, sh:2, pad:2, msk:24} of AudioLoad_ProcessSamplePreloads (same
// registry gAudioContext_345c0: count 0x1030, pending 0x1034, records 0x620 stride 0x14,
// blob 0x1684), and `& 0xFFF3` on byte 0 is `e->sh = 0`. Other levers: both arg3
// dispatches are 2-label switches (beqz / beql s7 ladder, case bodies in order), the
// `e->key = cur; e->sh = 0` pair is duplicated into both arms of the sh==1 test (target
// has two copies; a shared tail compiles once), loop bound re-read from the global
// each iteration, separate externs for the first-loop table base, the 0x2B0 store
// and the 0x1684 arg (each re-materialised by lui in the target), baked jals
// gl_ref_00038248 / gl_ref_0003959C. cur stays maybe-uninitialised (target homes it
// at sp+92: loaded into s2 at loop entry, stored at the normal loop exit).
// Residual: first loop -- target keeps sum in a1 / p in v0 off a fresh lui t7 and
// re-zeroes i (s5) before AND after the loop; ours hoists the p lui into a1 above
// the blez with sum in v1 (an indexed `for` instead triggers the x4 unroller);
// sh==1 test -- target computes sh in v1 and copies `or a3,v1` in the bne delay,
// ours colours sh straight into a3 (bnel); a named sh2 local regresses (-1.4).
/* AudioLoad_RelocateFontAndPreloadSamples = AudioLoad_RelocateFontAndPreloadSamples (OoT load.c), EXACT
 * (run 143, agent-c; was a 97.28 m2c NM). OoT body under a typed gAudioCtx extern with
 * the 1080 deltas: preload-stack writes and the final StartAsyncLoad read as indexed
 * members (held 20, multu) instead of preload / topPreload pointers; no
 * `sampleRamAddr = NULL` per iteration (the target carries it round the loop in its
 * home, declared third); four-argument AllocSampleCache, no disk-drive arm; the
 * `if (sample) {}` after the sample load fixes the s1 / s2 choice (base / ramAddr). */
/* usedSamples / preloadSampleStack / sampleBankTable typed from audio.h (run 522). */
extern AudioContext gAudioContext_25504;
#define gAudioCtx gAudioContext_25504
extern s32 gl_25504_D_8016B780;
#define D_8016B780 gl_25504_D_8016B780
extern void gl_25504_RelocateFont(s32, void *, SampleBankRelocInfo *);
extern u8 *gl_25504_AllocSampleCache(u32, s32, void *, s8);
extern void gl_25504_SyncDmaUnkMedium(u32, u8 *, u32, s32);
extern void gl_25504_SyncDma(u32, u8 *, u32, s32);
extern void gl_25504_StartAsyncLoad(u32, u8 *, u32, s32, s32, void *, u32);
#define AudioLoad_RelocateFont gl_25504_RelocateFont
#define AudioHeap_AllocSampleCache gl_25504_AllocSampleCache
#define AudioLoad_SyncDmaUnkMedium gl_25504_SyncDmaUnkMedium
#define AudioLoad_SyncDma gl_25504_SyncDma
#define AudioLoad_StartAsyncLoad gl_25504_StartAsyncLoad
#define ALIGN16(val) (((val) + 0xF) & ~0xF)

void AudioLoad_RelocateFontAndPreloadSamples(s32 fontId, void *fontData, SampleBankRelocInfo *sampleBankReloc, s32 isAsync) {
    AudioPreloadReq *preload;
    AudioPreloadReq *topPreload;
    u8 *sampleRamAddr;
    Sample *sample;
    s32 size;
    s32 nChunks;
    s32 preloadInProgress;
    s32 i;

    preloadInProgress = 0;
    if (gAudioCtx.preloadSampleStackTop != 0) {
        preloadInProgress = 1;
    } else {
        D_8016B780 = 0; /* UNNAMED: unknown-role OoT load.c D_8016B780 (no upstream name): an s32 zeroed when no preload is in progress, never read in OoT, no read in the 1080 sources either; module word at 0x2B0 */
    }

    gAudioCtx.numUsedSamples = 0;
    AudioLoad_RelocateFont(fontId, fontData, sampleBankReloc);

    size = 0;
    for (i = 0; i < gAudioCtx.numUsedSamples; i++) {
        size += ALIGN16(gAudioCtx.usedSamples[i]->size);
    }
    if (size && size) {}

    for (i = 0; i < gAudioCtx.numUsedSamples; i++) {
        if (gAudioCtx.preloadSampleStackTop == 120) {
            break;
        }

        sample = gAudioCtx.usedSamples[i];
        if (sample) {}
        switch (isAsync) {
            case 0:
                if (sample->medium == sampleBankReloc->medium1) {
                    sampleRamAddr = XCALL(gl_25504_AllocSampleCache, aud_AllocSampleCachePersistent)(sample->size, sampleBankReloc->sampleBankId1, sample->sampleAddr, sample->medium);
                } else if (sample->medium == sampleBankReloc->medium2) {
                    sampleRamAddr = XCALL(gl_25504_AllocSampleCache, aud_AllocSampleCachePersistent)(sample->size, sampleBankReloc->sampleBankId2, sample->sampleAddr, sample->medium);
                }
                break;

            case 1:
                if (sample->medium == sampleBankReloc->medium1) {
                    sampleRamAddr = XCALL(gl_25504_AllocSampleCache, aud_AllocSampleCacheTemporary)(sample->size, sampleBankReloc->sampleBankId1, sample->sampleAddr, sample->medium);
                } else if (sample->medium == sampleBankReloc->medium2) {
                    sampleRamAddr = XCALL(gl_25504_AllocSampleCache, aud_AllocSampleCacheTemporary)(sample->size, sampleBankReloc->sampleBankId2, sample->sampleAddr, sample->medium);
                }
                break;
        }
        if (sampleRamAddr == NULL) {
            continue;
        }

        switch (isAsync) {
            case 0:
                if (sample->medium == 1) {
                    AudioLoad_SyncDmaUnkMedium((u32)sample->sampleAddr, sampleRamAddr, sample->size, gAudioCtx.sampleBankTable->header.unkMediumParam);
                    sample->sampleAddr = sampleRamAddr;
                    sample->medium = 0;
                } else {
                    AudioLoad_SyncDma((u32)sample->sampleAddr, sampleRamAddr, sample->size, sample->medium);
                    sample->sampleAddr = sampleRamAddr;
                    sample->medium = 0;
                }
                break;

            case 1:
                gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop].sample = sample;
                gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop].ramAddr = sampleRamAddr;
                gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop].encodedInfo = (gAudioCtx.preloadSampleStackTop << 24) | 0xFFFFFF;
                gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop].isFree = 0;
                gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop].endAndMediumKey = (u32)sample->sampleAddr + sample->size + sample->medium;
                gAudioCtx.preloadSampleStackTop++;
                break;
        }
    }
    gAudioCtx.numUsedSamples = 0;

    if (gAudioCtx.preloadSampleStackTop != 0 && !preloadInProgress) {
        sample = gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].sample;
        nChunks = (sample->size >> 12) + 1;
        AudioLoad_StartAsyncLoad((u32)sample->sampleAddr, gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].ramAddr, sample->size, sample->medium, nChunks,
                                 &gAudioCtx.preloadSampleQueue, gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].encodedInfo);
    }
}
#undef gAudioCtx
#undef D_8016B780
#undef AudioLoad_RelocateFont
#undef AudioHeap_AllocSampleCache
#undef AudioLoad_SyncDmaUnkMedium
#undef AudioLoad_SyncDma
#undef AudioLoad_StartAsyncLoad
#undef ALIGN16


/* AudioLoad_ProcessSamplePreloads (0x1C0, 112 insns): config-descriptor apply +
 * pending-entry drain. Registry base = bootup.uso Data sym1255 @0x345C0
 * (addend 0 -> own zero extern gAudioContext_345c0, the 24E28 block), held in a3
 * across the whole function (re-materialised after each call). Pending count
 * @+0x1034; descriptor blob @+0x1684 parsed by the blank-jal callee (sym1341 =
 * text 0x7E5D0, `jal 0` in the ROM -> gl_func_00000000) into the stack word
 * spv; spv >> 24 indexes the 0x14-stride table (+0x630..+0x640 config side,
 * +0x61C..+0x62C pending side); the drain loop calls the baked text jal
 * 0x3959C (gl_ref_0003959C) with 7 args.
 *
 * bootup.uso Sym exports section 0x39F2C = splat 0x258C0 (ROM 0xE0A998 -
 * 0xDD0A6C; jal'd from TextReloc @0x389AC); 0x39F38 = 0x258CC is NOT
 * exported. The 3-word orphan `lui a3; addiu a3; lw t6,0x1034(a3)` was the
 * hoisted first statement (the pending-count read off the held base scheduled
 * above `addiu sp`), so the old "caller-set $t6 head (blez t6, known cap)" of
 * the gl_func_000258CC wrap was the merge boundary; merged 2026-09-09
 * (agent-c), the 258CC wrap + .s retired. Old wrap 77.6 on the 109-word
 * symbol.
 *
 * Levers that landed word-exact: the loop is `while (1) { if (n <= 0) break;
 * ... continue; }` (top-tested, plain `b` back-edges -- a `while ((n = ...)
 * > 0)` rotates it into a bottom bgtz + entry blezl); declaring `v1` BEFORE
 * `spv` puts spv at 0x50 (IDO homes every declared local top-down in
 * declaration order, frame 0x58 needs exactly six words); `d->key =
 * load(v0+0x638); d->sh = 0;` in that order keeps the 0x638 load on the CSE'd
 * v0 before the byte RMW (the recompute after the sb comes from spv being
 * address-taken); `cnt2` named before the key compare = `srl/addiu t2` in the
 * beq delay.
 *
 * RESIDUAL (objdiff score in the commit): (1) held-base colour t0 vs a3 -- sh
 * (`sll/srl` of word0 bits 27..26) arg-coalesces straight into a3 so the base
 * takes t0; the target keeps sh in t0 and copies `or a3,t0` before the jal
 * (base coloured first). do-while(0) spans around the key/cnt2/call/d
 * statements, arm swap, unsigned key, `key += sh` split all leave it. (2) the
 * first-section index `spv * 20` shares the loop's promoted constant 20
 * (`li t3,20`) and becomes `multu`; the target expands it in place
 * (`sll t7,v1,2; addu t7,t7,v1; sll t7,t7,2`) while the loop keeps
 * `multu v1,t3`. Every spelling of both multiplies that folds to 20 shares
 * (int/unsigned/char/short casts, (x*5)*4, 20*x, int[][5] / (int(*)[5]) IXA,
 * a Row5* local); `(x*5)<<2` and `&D[x*5]` give the in-place *5 but a fresh
 * sll for the *4. The body below spells the LOOP multiply as `(v1 * 5) << 2`
 * so the first section gets the target's in-place chain at the cost of
 * `li t3,5` + one extra sll in the loop (fewer diff words than the shared-20
 * form). A loop const of 24 (test only) makes everything but (1) exact. */
/* EXACT (run 143, agent-c): OoT AudioLoad_ProcessSamplePreloads with every
 * preload access written as an indexed member of a TYPED gAudioCtx extern
 * (gAudioCtx.preloadSampleStack[i].f, no preload pointer) -- that fixes both
 * residuals above: the base takes a3 and the first-section `* 20` expands in
 * place while the loop multiply uses the held 20. Older driver: isFree = 1 is
 * also set after the first-section key check, and it returns 0 / 1. */
typedef struct { u32 codec : 4; u32 medium : 2; u32 unk_bit26 : 1; u32 isRelocated : 1; u32 size : 24; u8 *sampleAddr; } gl_258C0_Sample;
typedef struct { u32 endAndMediumKey; gl_258C0_Sample *sample; u8 *ramAddr; u32 encodedInfo; s32 isFree; } gl_258C0_Req;
typedef struct { char pad0[0x630]; gl_258C0_Req preloadSampleStack[0x80]; s32 numUsedSamples; s32 preloadSampleStackTop; char pad1038[0x1684 - 0x1038]; char preloadSampleQueue[0x18]; } gl_258C0_Ctx;
extern gl_258C0_Ctx gAudioContext_258C0;
#define gAudioCtx gAudioContext_258C0
extern s32 gl_258C0_osRecvMesg(void *, void *, s32);
extern void gl_258C0_StartAsyncLoad(u32, u8 *, u32, s32, s32, void *, u32);
#define osRecvMesg gl_258C0_osRecvMesg
#define AudioLoad_StartAsyncLoad gl_258C0_StartAsyncLoad

s32 AudioLoad_ProcessSamplePreloads(s32 resetStatus) {
    gl_258C0_Sample *sample;
    u32 preloadIndex;
    u32 key;
    u32 nChunks;
    s32 pad;

    if (gAudioCtx.preloadSampleStackTop > 0) {
        if (resetStatus != 0) {
            osRecvMesg(&gAudioCtx.preloadSampleQueue, &preloadIndex, 0);
            gAudioCtx.preloadSampleStackTop = 0;
            return 0;
        }
        if (osRecvMesg(&gAudioCtx.preloadSampleQueue, &preloadIndex, 0) == -1) {
            return 0;
        }

        preloadIndex >>= 24;

        if (gAudioCtx.preloadSampleStack[preloadIndex].isFree == 0) {
            sample = gAudioCtx.preloadSampleStack[preloadIndex].sample;
            key = (u32)sample->sampleAddr + sample->size + sample->medium;
            if (key == gAudioCtx.preloadSampleStack[preloadIndex].endAndMediumKey) {
                sample->sampleAddr = gAudioCtx.preloadSampleStack[preloadIndex].ramAddr;
                sample->medium = 0;
            }
            gAudioCtx.preloadSampleStack[preloadIndex].isFree = 1;
        }

        while (1) {
            if (gAudioCtx.preloadSampleStackTop <= 0) {
                break;
            }
            if (gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].isFree == 1) {
                gAudioCtx.preloadSampleStackTop--;
                continue;
            }

            sample = gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].sample;
            nChunks = (sample->size >> 12) + 1;
            key = (u32)sample->sampleAddr + sample->size + sample->medium;
            if (key != gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].endAndMediumKey) {
                gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].isFree = 1;
                gAudioCtx.preloadSampleStackTop--;
            } else {
                AudioLoad_StartAsyncLoad((u32)sample->sampleAddr, gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].ramAddr, sample->size, sample->medium,
                                         nChunks, &gAudioCtx.preloadSampleQueue, gAudioCtx.preloadSampleStack[gAudioCtx.preloadSampleStackTop - 1].encodedInfo);
                break;
            }
        }
    }
    return 1;
}
#undef gAudioCtx
#undef osRecvMesg
#undef AudioLoad_StartAsyncLoad

/* From here on gAudioCtx is the include/audio.h AudioContext laid over the
 * bootup.uso audio data block (section base D_00000000 + 0): the field form
 * keeps the symbol and the offset, so the HI16/LO16 relocations are unchanged. */
#define gAudioCtx (*(AudioContext *)&gAudioContext)

// Add a0 to the pointer array a2[0..a1) if its key (a0[1]) isn't already
// present (matched against a2[i][1]); append + bump count when absent.
// Returns the resulting count. BYTE-EXACT: current C emits the target's
// leading blez delay-slot init naturally; no instruction patching.
int AudioLoad_AddToSampleSet(int *a0, int a1, int **a2) {
    int i = 0;
    if (a1 > 0) {
        int key = a0[1];
        do {
            if (key == a2[i][1]) {
                break;
            }
            i++;
        } while (i != a1);
    }
    if (i == a1) {
        a2[a1] = (int)a0;
        a1++;
    }
    return a1;
}

/* AudioLoad_GetSamplesForFont (0x134): OoT's per-font sample walk. Drums first
 * (rec->numDrums: drum->tunedSample.sample), then instruments (low pitch if
 * normalRangeLo != 0, high pitch if normalRangeHi != 127, always normal pitch),
 * each folded through the baked AudioLoad_AddToSampleSet jal (0x3A0EC = splat 0x25A80) into acc.
 * 2026-10-22 (agent-c run 120) EXACT (permuter-assisted): n1 declared after acc/i,
 * and the first loop tests a block-scope copy q of the call result. Typed onto
 * SoundFont / Drum / Instrument in run 522 (r stays one local for both loops). */
extern int gl_func_00000000();
extern int D_00000000;
extern int gl_ref_0003A0EC(); /* baked USO jal 0x0C00E83B */
int AudioLoad_GetSamplesForFont(int idx, int a1) {
    AudioContext *g = (AudioContext *)&D_00000000;
    SoundFont *rec = &g->soundFontList[idx];
    int n2 = rec->numDrums;
    int acc = 0;
    int i;
    int n1 = rec->numInstruments;
    Instrument *r;
    for (i = 0; i < n2; i++) {
        Drum *q;
        r = (Instrument *)CALL(Audio_GetDrum)(idx, i); q = (Drum *)r; if (1) {}
        if (q != 0) {
            acc = gl_ref_0003A0EC(q->tunedSample.sample, acc, a1);
        }
    }
    for (i = 0; i < n1; i++) {
        r = (Instrument *)CALL(Audio_GetInstrumentInner)(idx, i);
        if (r != 0) {
            if (r->normalRangeLo != 0) {
                acc = gl_ref_0003A0EC(r->lowPitchTunedSample.sample, acc, a1);
            }
            if (r->normalRangeHi != 127) {
                acc = gl_ref_0003A0EC(r->highPitchTunedSample.sample, acc, a1);
            }
            acc = gl_ref_0003A0EC(r->normalPitchTunedSample.sample, acc, a1);
        }
    }
    return acc;
}

/* AudioLoad_AddUsedSample: flag-guarded D_-queue append. p=*a0; the header
 * word of *p is a packed descriptor: bits 0-23 nonzero AND bit 25 set AND
 * bits 26-27 nonzero -> append (int)p to the queue at &D_+0x430 indexed by
 * the count at &D_+0x1030, count++.
 * EXACT 2026-09-06 agent-g -- the "allocno cap" (every temp after `and t6`
 * one register LOW) was the PHANTOM `$t7`: a 1-bit BITFIELD test extracts
 * `sll 6; srl 31` and uopt folds the `srl 31 == 0` into `bgez` on the sll,
 * leaving the dead srl's temp number burned. `(x << 6) >= 0` / `!(x & bit)`
 * have no phantom; the bitfield struct (or `((unsigned)(x << 6) >> 31) == 0`,
 * or `((x << 5) << 1) >= 0`) is byte-exact. See docs/IDO_CODEGEN.md
 * #one-bit-bitfield-test-dead-srl-phantom-25bfc. */
typedef struct {
    unsigned int type : 4;     /* bits 28-31 */
    unsigned int kind : 2;     /* bits 26-27: must be nonzero */
    unsigned int queued : 1;   /* bit 25: must be set */
    unsigned int bit24 : 1;    /* bit 24 */
    unsigned int size : 24;    /* bits 0-23: must be nonzero */
} Desc25BFC;

void AudioLoad_AddUsedSample(Desc25BFC **a0) {
    Desc25BFC *p = a0[0];
    if (p->size == 0) {
        return;
    }
    if (p->queued == 0) {
        return;
    }
    if (p->kind == 0) {
        return;
    }
    *(int *)((char *)&gAudioContext + *(int *)((char *)&D_00000000 + 0x1030) * 4 + 0x430) = (int)p;
    *(int *)((char *)&D_00000000 + 0x1030) += 1;
}


/* AudioLoad_PreloadSamplesForFont EXACT 2026-10-24 (agent-c run 142, 77.21 -> 100): OoT's
 * AudioLoad_PreloadSamplesForFont, older form (see the donor header). WIRED via
 * REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2 donor unit
 * game_libs_o2_25C54.c (280/280 words). Body below is a placeholder for the splice. */
void AudioLoad_PreloadSamplesForFont(s32 fontId, s32 async, void *sampleBankReloc) {
    volatile int x = 0;
}

/* AudioLoad_LoadPermanentSamples: registry resolve sweep (TU-local; three baked in-unit jals
 * pinned gl_ref_00038204 / gl_ref_00038174 / gl_ref_0003A2C0). Base = bootup.uso
 * sym1255 (gAudioContext_345c0) through the shared typed alias gAudioContext_345c0_1CC98:
 * tbl = 38204(2); for each of nents (+0x2534) entries (+0x2540, stride 0xC) whose
 * active halfword == 1: j = 38174(1, key); rec = &regs (+0x2030)[j] (stride 0x14);
 * frame {b0,b4,..,b10,b14} gets rec's two selector bytes, each non-0xFF one is
 * re-polled 38174(2, b) and its tbl[b*16+0x18] byte stored; then 3A2C0(j, 0, &frame).
 * BYTE-EXACT 80/80. The old NM (84.7) used char *g = &D + hand cursors; the plain
 * indexed loop over the typed alias gives the fresh s0 entry IV + count re-read; tbl as
 * a typed header+16-byte-element struct gives tbl-first `addu`; the char-arith
 * `(char *)regs + j * 0x14` gives regs-first `addu v1,t7,t8` (`&regs[j]` puts the
 * product first); `int pad` is the frame-map slot (0x78, frame struct at sp+0x4C). */
extern int gl_ref_00038204();
extern int gl_ref_00038174();
extern void gl_ref_0003A2C0();
void AudioLoad_LoadPermanentSamples(void) {
    struct { char p0[0x18]; struct { signed char b; char p1[15]; } e[1]; } *tbl;
    int i;
    int j;
    gl_260B4_Reg *rec;
    int pad;
    struct { int b0; int b4; int pad8; int padc; int b10; int b14; } frame;

    tbl = (void *)gl_ref_00038204(2);
    for (i = 0; i < gAudioContext_345c0_1CC98.nents; i++) {
        if (gAudioContext_345c0_1CC98.ents[i].active == 1) {
            j = gl_ref_00038174(1, gAudioContext_345c0_1CC98.ents[i].key);
            rec = (gl_260B4_Reg *)((char *)gAudioContext_345c0_1CC98.regs + j * 0x14);
            frame.b0 = rec->sel0;
            frame.b4 = rec->sel1;
            if (frame.b0 != 0xFF) {
                frame.b0 = gl_ref_00038174(2, frame.b0);
                frame.b10 = tbl->e[frame.b0].b;
            }
            if (frame.b4 != 0xFF) {
                frame.b4 = gl_ref_00038174(2, frame.b4);
                frame.b14 = tbl->e[frame.b4].b;
            }
            gl_ref_0003A2C0(j, 0, &frame);
        }
    }
}

extern int gl_ref_0003A880();
int AudioThread_Update() {
    return gl_ref_0003A880();
}

/* AudioThread_UpdateImpl EXACT 2026-10-24 (agent-c run 142, 79.13 -> 100): OoT's
 * AudioThread_UpdateImpl, older form (see the donor header). WIRED via
 * REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2 donor unit
 * game_libs_o2_26214.c (351/351 words). Body below is a placeholder for the splice. */
void *AudioThread_UpdateImpl(void) {
    volatile int x = 0;
    return 0;
}

// AudioThread_ProcessGlobalCmd — STRUCTURAL PASS (0x3B8 / 238 words ≈ 0.9KB, no
// episode). Raw-.word USO form (game_libs). BOUNDARY NOTE: 3-jr USO
// bundle (named fn + 2 trailing helpers) — deferred USO re-split.
// The named leading fn is a command-stream OPCODE DISPATCHER (dual
// jump tables).
//
//   ret AudioThread_ProcessGlobalCmd(byte *cmd) {
//     int op = cmd[0];
//     if (op >= 0x91) { ... }                            // out of range
//     else if (op >= 0xF0 && op < 0xFC) {
//       goto *((void**)(&D_0 + 0xEE0))[op - 0xF0];        // table A
//     } else if (op >= 0x81 && op < 0x91) {
//       goto *((void**)(&D_0 + 0xF10))[op - 0x81];        // table B
//     } else return;                                       // default
//     // per-opcode case bodies read cmd[1] / cmd[2] / cmd[3]
//     // and invoke USO-relocated handlers (jal 0 slots), e.g.
//     //   handler(cmd[1], cmd[2], cmd[3]);
//   }
//
// Struct-typing reference: a bytecode/command-stream interpreter.
//   cmd[0] is the opcode; two REAL computed jump tables decode it —
//   &D_0+0xEE0 (12 entries) for opcodes 0xF0..0xFB and &D_0+0xF10
//   (16 entries) for opcodes 0x81..0x90; anything else is a no-op.
//   Operand bytes cmd[1]/cmd[2]/cmd[3] are passed to USO-relocated
//   per-opcode handlers (the `jal 0` slots). These two tables sit
//   alongside the &D_0+0xE7C (AudioHeap_ResetStep) and &D_0+0xEA0
//   (AudioLoad_SyncLoad) dispatch tables — the game_libs subsystem
//   keeps a contiguous bank of computed-jump dispatch tables in the
//   &D_0+0xExx..0xFxx region. The command interpreter / VM step of
//   the subsystem.
// Caps (DEFERRED): single jr $ra (the "3-jr bundle" note is STALE;
//   .s is 0x3B8/201 words, ONE function). Command interpreter / VM
//   step — bytecode dispatcher with DUAL computed jump tables in
//   the &D_0+0xExx..0xFxx dispatch-table bank (alongside
//   AudioHeap_ResetStep @0xE7C and AudioLoad_SyncLoad @0xEA0). Real-C
//   STRUCTURAL body below per the analysis (op=cmd[0]; opcodes
//   0xF0..0xFB modelled as 12-entry table A @0xEE0; 0x81..0x90 as
//   16-entry table B @0xF10; else no-op; operand bytes cmd[1..3]
//   passed to jal-0 per-opcode handlers). Byte-match deferred —
//   dual computed jump-table + jal-0 handlers need USO reloc infra.
//   Name pre-checked: no extern reuse (collision-safe).
//   gl_func_00000000 = canonical never-defined USO placeholder.
/* AudioThread_ProcessGlobalCmd EXACT 2026-10-24 (agent-c run 141, 97.93 -> 100): OoT's
 * AudioThread_ProcessGlobalCmd, older form. WIRED via REPLACE_FUNC_BODY donor
 * splice: the real C lives in the IDO 7.1 -O2 donor unit game_libs_o2_26790.c
 * (197/197 words); the splice renames the donor-local .rodata jumptable relocs to
 * AudioThread_ProcessGlobalCmd_rodata, pinned to the USO tables at +0xEE0. Body below is a
 * placeholder for the splice. */
void AudioThread_ProcessGlobalCmd(unsigned char *cmd) {
    volatile int x = cmd[0];
}

/* Per-entry (a0-indexed, stride 352) FP struct update at &D_+0x2D00. If a1==0,
 * a1=1; base->1=2; base->0x12=(short)a1; base->0x20 = -(base->0x1C / (float)a1).
 * The base is computed BEFORE the a1 == 0 test: in its own basic block uopt
 * keeps the full &D + a0*352 + 0x2D00 materialization (small field offsets);
 * computed after the if, the +0x2D00 folds into every access offset. */
void AudioThread_SetFadeOutTimer(int a0, int a1) {
    SequencePlayer *player;
    player = (SequencePlayer *)((char *)&gAudioContext + a0 * 352 + 0x2D00); /* &gAudioCtx.seqPlayers[a0] */
    if (a1 == 0) {
        a1 = 1;
    }
    player->state = 2;
    player->fadeTimer = a1;
    player->fadeVelocity = -(player->fadeVolume / (float)a1);
}

void AudioThread_SetFadeInTimer(int a0, int a1) {
    if (a1 == 0) {
        return;
    }
    gAudioCtx.seqPlayers[a0].state = 1;
    gAudioCtx.seqPlayers[a0].fadeTimerUnkEu = a1;
    gAudioCtx.seqPlayers[a0].fadeTimer = a1;
    gAudioCtx.seqPlayers[a0].fadeVolume = 0.0f;
    gAudioCtx.seqPlayers[a0].fadeVelocity = 0.0f;
}

// AudioThread_InitMesgQueuesImpl — global-table init (was the stolen-$v0-base
//   prologue cap). The orphan AudioThread_InitMesgQueuesImpl (lui v0,0; addiu v0,v0,0
//   = v0 = &D_00000000) was the hoisted base for the first store block; it has
//   been merged FORWARD into this function (formerly gl_func_00026B48) so the
//   symbol starts at 0x26B40 and the base-load is the function's own first two
//   words. Block1's 6 stores share that base via a NAMED pointer `p` (so IDO
//   keeps the &D base in $v0 and reuses it, rather than the $at-per-store form);
//   block2/3 re-materialize &D inline. Corrected offsets vs the old decode:
//   the byte flags are at 0x53B8/B9/BA (not 0x53C0) and D[0x53C4] = &D+0x5400.
//   STATUS: orphan-merge + hoist cracked the prologue-steal cap (0% -> 76%,
//   29/38). The hoisted lui v0;addiu v0 base + v0-base block1 + all offsets/
//   calls match. Residual now TWO insns (99.74): the first table pointer
//   (&D+0x53D0, shared by the D[0x53C8] store and call-1 arg0) materializes
//   destination-direct (lui a0; addiu a0,a0) vs target's ring-temp form
//   (lui t6; addiu a0,t6 — t6/t7/t8 ugen ring, exprs 2/3 t7/t8 match).
//   2026-07-15 hand sweep, all probed IN-TREE: named p (copy-propped, inert),
//   dead-if after def (BB barrier, $at-store regress), trailing p=0 kill
//   (inert), (unsigned)&D cast (CSEs with orphan v0 base -> addiu a0,v0,
//   37 insns), distinct =0 alias sym plain (inert) and +unsigned (3-insn
//   lui/addiu0/addiu regress), store-folded-into-call-arg (store reorders),
//   if(1){} barrier (regress). Mechanism: uopt colors the shared candidate
//   a0 (call-constrained) and ugen destination-coalesces the %hi temp;
//   target's shape needs the hi in the ring (as1 rename-at-def of the arg
//   copy) — no C grammar reaches ugen's temp choice. Same ugen-internal
//   class as the Backup_writeGhost skipped-ring-slot cap. Cap stands.
//   re-audited 2026-10-15 with lever kit: EXACT. The "ugen destination-
//   coalesce" cap was wrong source: call 1's arg0 is the RELOAD
//   *(char **)(D+0x53C8), symmetric with calls 2/3 -- uopt forwards the
//   just-stored value, which keeps the %hi in the ring (lui t6; addiu a0,t6).
//   With that, the old `if (1) { } { }` + chained `= (... = 0)` byte stores
//   burned a ring slot (t7/t8/t9); three plain byte stores give t6/t7/t8.
//   docs/IDO_CODEGEN.md#store-forwarded-reload-arg-keeps-hi-in-ring-26b40.
extern int gl_func_00000000();
extern int D_00000000;
void AudioThread_InitMesgQueuesImpl(void) {
  gAudioCtx.threadCmdWritePos = 0;
  gAudioCtx.threadCmdReadPos = 0;
  gAudioCtx.threadCmdQueueFinished = 0;
  gAudioCtx.taskStartQueueP = &gAudioCtx.taskStartQueue;
  gAudioCtx.threadCmdProcQueueP = &gAudioCtx.threadCmdProcQueue;
  gAudioCtx.audioResetQueueP = &gAudioCtx.audioResetQueue;
  CALL(gl_osCreateMesgQueue)(gAudioCtx.taskStartQueueP, gAudioCtx.taskStartMsgBuf, 1);
  CALL(gl_osCreateMesgQueue)(gAudioCtx.threadCmdProcQueueP, gAudioCtx.threadCmdProcMsgBuf, 4);
  CALL(gl_osCreateMesgQueue)(gAudioCtx.audioResetQueueP, gAudioCtx.audioResetMesgBuf, 1);
}

/* AudioThread_QueueCmd: ring-buffer push. head=u8 D[0x53B8],
 * cap=u8 D[0x53B9], 8-byte entries at D+0x5430+head*8 = {a0, *a1}.
 * Advance head; if it caught up with cap, roll it back (reject the push).
 * Levers (all load-bearing, the old note called this a whole-function
 * regalloc cap): (1) &D spelled INLINE at every site (macro), never a named
 * base local -- the inline address constant is uopt's held base (a2 across
 * the if-join); a named local is dropped at the join and the conditional
 * store re-forms `lui at`; (2) `head++` / `head--` on the byte itself, not a
 * u8 local -- the sb stores the untruncated sum, the compare/decrement use
 * the andi'd forwarded value; (3) `& 0xFF` on the byte index = one burned
 * ring temp (target's ring starts at t7); (4) the entry pointer built in TWO
 * statements (`e = ring base; e += idx;`) puts &D first in the addu (one-
 * expression spellings give `addu v0,idx,base`) and the first store folds
 * +0x5430 while the second sees the materialized `addiu v0,v0,0x5430`. */
typedef struct { int a; int b; } Ring26BD8;
#define B26BD8 ((AudioContext *)&D_00000000)
void AudioThread_QueueCmd(int a0, int *a1) {
    Ring26BD8 *e; /* an AudioCmd as its two words: {op arg0 arg1 arg2, arg} */
    e = (Ring26BD8 *)B26BD8->threadCmdBuf;
    e += B26BD8->threadCmdWritePos & 0xFF;
#ifdef PORT
    /* a0 packs {op, arg0, arg1, arg2} big-endian (0xOOAABBCC); the readers (ProcessCmds /
     * ProcessGlobalCmd / ProcessChannelCmd) take the four bytes as u8 fields at +0..+3, so the
     * word is stored with its big-endian bytes (byte order, plan 18.12) */
    e->a = PORT_BE_BYTES32(a0);
#else
    e->a = a0;
#endif
    e->b = *a1;
    B26BD8->threadCmdWritePos++;
    if (B26BD8->threadCmdWritePos == B26BD8->threadCmdReadPos) {
        B26BD8->threadCmdWritePos--;
    }
}

extern int gl_ref_0003B244();
void AudioThread_QueueCmdF32(int a0, int a1) {
    gl_ref_0003B244(a0, &a1);
}

extern int gl_ref_0003B244();
void AudioThread_QueueCmdS32(int a0, int a1) {
    gl_ref_0003B244(a0, &a1);
}

/* 2026-10-14 EXACT (agent-c): the entry `or a2,a1,zero` + `sw a1,0x24(sp)`
 * home is a `char` PARAMETER (IDO homes a narrow param and uses a copy of it);
 * the old int-param + `int *dummy = &a1` draft reached 90.4 only. The
 * standalone cc harness schedules this body differently (sll hoisted above
 * `sw ra`, `sw t6` in the jal delay) -- verify in-tree. */
extern int gl_ref_0003B244();
void AudioThread_QueueCmdS8(int a0, char a1) {
    int local;
#ifdef PORT
    local = (unsigned char)a1; /* read back as the arg union's asSbyte (its first byte; plan 18.12) */
#else
    local = a1 << 24;
#endif
    gl_ref_0003B244(a0, &local);
}

/* 2026-10-14 EXACT (agent-c): twin of AudioThread_QueueCmdS8 with a `short`
 * parameter (`sll t6,a2,16`). The old NM drafts' 3-arg / int-param decode was
 * wrong: the entry `or a2,a1,zero` + `sw a1,0x24(sp)` is IDO's narrow-param
 * home copy (docs/IDO_CODEGEN.md#char-param-home-copy-26c6c). */
extern int gl_ref_0003B244();
void AudioThread_QueueCmdU16(int a0, short a1) {
    int local;
#ifdef PORT
    local = (unsigned short)a1; /* read back as the arg union's asUShort (its first half; plan 18.12) */
#else
    local = a1 << 16;
#endif
    gl_ref_0003B244(a0, &local);
}

/* AudioThread_ScheduleProcessCmds (0x80, 32 words): the 9-word "alt-entry prologue"
 * AudioThread_ScheduleProcessCmds orphan + gl_func_00026CF0 are ONE function. bootup.uso
 * Sym exports text 0x3B338 (= splat 0x26CCC); 0x26CF0 is not exported and has
 * no reloc/baked-jal reference. The old "caller-set t6/v0/v1 cap" on 26CF0 was
 * this hoisted head: v1 = held registry base (sym1255 @ Data 0x345C0, addend 0
 * = gAudioContext_345c0), v0/a3 = the two queue bytes +0x53B8/+0x53B9, t6 = the
 * high-water word at Data base + 0x1B594 (sym2 HI/LO with the addend baked),
 * a0 = the COMPUTED pending count (cur - committed + 256) & 0xFF.
 * Enqueue-commit helper: track the high-water pending count, submit
 * (committed << 8 | cur) with the queue object at +0x53CC, and on success
 * (!= -1) promote cur into committed. Callee = blank jal (sym1333 = text
 * 0x7E470 = gl_osSendMesg). */
extern int gl_func_00000000();
extern int D_00000000;
extern int gAudioContext_345c0;
/* Lever: the registry base must be spelled INLINE at every site (macro), not
 * a named `unsigned char *reg = &sym` local -- the named pointer is its own
 * candidate (a1, dropped at the if-join, per-site lui at/t0 after the call);
 * the inline address constant is uopt's rematerialised candidate: ONE colour
 * v1 held across the if-join for the three pre-call reads and re-formed
 * (lui/addiu) for the post-call lbu/sb pair. `volatile` pointee and a typed
 * struct pointer both keep the named-candidate shape (20-21 diff words). */
#define gAudioCtx_26CCC (*(AudioContext *)&gAudioContext_345c0)
void AudioThread_ScheduleProcessCmds(void) {
    int cur, committed, n, r;

    cur = gAudioCtx_26CCC.threadCmdWritePos;
    committed = gAudioCtx_26CCC.threadCmdReadPos;
    n = (cur - committed + 256) & 0xFF;
    if (*(int *)(GL_DATA(0x1B594)) < n) {
        *(int *)(GL_DATA(0x1B594)) = n;
    }
    r = CALL(gl_osSendMesg)(gAudioCtx_26CCC.threadCmdProcQueueP, ((committed & 0xFF) << 8) | (cur & 0xFF), 0);
    if (r != -1) {
        gAudioCtx_26CCC.threadCmdReadPos = gAudioCtx_26CCC.threadCmdWritePos;
    }
}
#undef gAudioCtx_26CCC

void AudioThread_ResetCmdQueue(void) {
    *(unsigned char *)((char *)&D_00000000 + 0x53B9) = *(unsigned char *)((char *)&D_00000000 + 0x53B8);
    *(unsigned char *)((char *)&D_00000000 + 0x53BA) = 0;
}

// AudioThread_ProcessCmds — STRUCTURAL PASS (0x398 / 230 words ≈ 0.9KB, no
// episode). Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION
// (1 jr, no bundle). The command-buffer FLUSH / drain counterpart to
// the gl_func_00026CF0 packed-submit helper (same &D_0+0x53Bx /
// &D_0+0x2B5Dx state region). Large -0x68 frame.
//
//   ret AudioThread_ProcessCmds(int a0) {
//     S  *g   = &D_0;
//     int idx = g->b_53BA;                              // pending cnt
//     if (idx == 0) {
//       g->b_2B5DC = (a0 >> 8) & 0xFF;                    // re-seed
//     }
//     int lo = a0 & 0xFF;
//     for (;;) {                                          // drain queue
//       byte cur = g->b_2B5DC;
//       if (cur == lo) { g->b_53BA = 0; break; }           // done
//       E *e = (char*)g + cur*8 + ...;                     // queued ent
//       ... process e (the (a2,a3)-packed entries) ...
//       g->b_2B5DC = cur + 1;
//     }
//   }
//
// Struct-typing reference: the consumer side of the command queue
//   gl_func_00026CF0 fills. Byte &D_0+0x53BA is the pending-entry
//   count / write index (the committed shadow gl_func_00026CF0
//   promotes), byte &D_0+0x2B5DC the drain read cursor, and the
//   packed (a2<<? | a3) entries live in the &D_0+0x2B5Dx ring buffer
//   (stride 8, s7=0x30 / s6=2 / s4=0x10 are field offsets/limits).
//   It walks from the read cursor to the producer index, processes
//   each queued entry, then zeroes &D_0+0x53BA to mark the queue
//   empty. The flush/commit-all entry paired with the
//   gl_func_00026CF0 enqueue.
// Caps (DEFERRED): CLEAN single jr $ra. Command-buffer FLUSH / drain
//   — the consumer paired with gl_func_00026CF0's enqueue (same
//   &D_0+0x53Bx / &D_0+0x2B5Dx state region). Real-C STRUCTURAL body
//   below per the analysis (idx=&D_0+0x53BA pending count; idx==0
//   re-seeds &D_0+0x2B5DC = (a0>>8)&0xFF; lo=a0&0xFF; drain ring
//   while read cursor &D_0+0x2B5DC != lo, processing each entry,
//   advance cursor; zero &D_0+0x53BA on drain). Byte-match deferred —
//   queue-drain loop schedule. Name pre-checked: no extern reuse
//   (collision-safe). gl_func_00000000 = canonical never-defined
//   USO placeholder.
/* PASS-5 2026-09-06 (agent-g): address-form + frame rewrite, 88.1 -> 230/230
 * words, frame 0x68, 142/230 word-identical (mnemonic sequence differs in
 * ONE swap). Levers, each confirmed standalone (docs/IDO_CODEGEN.md
 * #extern-struct-array-base-keeps-sreg-opaque-26d64):
 *  (1) base = `extern St26D64 gAudioContext_26D64_arr[]; g = &gAudioContext_26D64_arr[0]` -- an
 *      ARRAY-element address stays a register variable ($s5 for EVERY
 *      access incl. the exit `sb zero,21434(s5)` and the in-loop
 *      `lh 8264(s5)`, base-first `addu s3,s5,t3`); `(St*)&D_00000000`
 *      folds every direct access to `lui at,%hi(D); sb %lo(at)`.
 *  (2) cursor byte +0x1B5DC: FOUR per-access zero aliases with the inline
 *      addend (D_26D64_a re-seed store, _b head load, _c RMW load, _d RMW
 *      store) -> `lui at,2 / -18980` fresh per access as the target; one
 *      symbol (even `volatile`) is CSE'd into a held `lui s8; addiu s8`.
 *  (3) `ent`/`idx` computed BEFORE the exit test (in-place
 *      `addiu s3,s3,21552`, no jal-arm re-materialisation); RMW spelled
 *      `CUR_D = CUR_C + 1` (reload, no `cur+1`); code load AFTER the RMW
 *      (alias dep keeps `lbu v0` under the `sb`).
 *  (4) TEN locals = target frame 0x68 (every decl homes a word; `f0` and
 *      the `char *g` local removed); `lo` declared first = home 0x38.
 *  (5) `u8 sel` = the `or v1,v0,zero` copy for the `== 0xFF` arm.
 * Residual: uopt sinks the `sll t3,t2,3` of `idx` into the store block
 * when the RMW immediately follows the exit test (target: andi+sll both in
 * the head, sll in the bne delay); as1 then fills the head's load stalls by
 * hoisting the RMW store's `lui at` (target keeps it under the reload).
 * Putting the RMW two statements later (after the 0xF8 test) keeps sll in
 * the head but moves the store. All 88 remaining word diffs are temp
 * renumbering downstream of that swap (target skips t7/t9 in the
 * prologue). The switch jumptable `lw t2,0xF50(at)` %lo is the USO rodata
 * offset -- needs the 2E290/6DD14 REPLACE_FUNC_BODY donor route
 * (`AudioThread_ProcessCmds_rodata = 0xF50`) once the .text is exact.
 * Run 129 (agent-c) 93 -> 61 raw: the prologue t7/t9 skips are two dead
 * masks in the source -- `CUR_A = (arg0 >> 8) & 0xFF` (the u8 store drops
 * the andi but ugen already took t7) and `lo = (u8) (arg0 & 0xFF)`; temps now
 * agree through the 0xF8 test. LEFT: idx = (cur & 0xFF) * 8 still sinks below
 * the lo == cur exit (comma-condition / no-idx / array forms flat), and the
 * case region runs one temp behind the target from there on. */
/* EXACT (run 132, agent-c): WIRED via REPLACE_FUNC_BODY donor splice -- the
 * real C lives in the IDO 7.1 -O2 donor unit game_libs_o2_26D64.c (230/230
 * words); the splice renames the switch jumptable reloc to
 * AudioThread_ProcessCmds_rodata (pinned 0xF50). Body below is a placeholder for
 * the splice. */
void AudioThread_ProcessCmds(u32 arg0) {
    volatile int ret = arg0;
}

/* AudioThread_GetAsyncLoadStatus: 25-insn parse-something-then-split-24-8 wrapper.
 * rv = func(&D + 0x164C, &local, 0). On -1, *a0=0; return 0.
 * else *a0 = local & 0xFFFFFF; return (unsigned)local >> 24. */
int AudioThread_GetAsyncLoadStatus(int *a0) {
    int local;
    int rv = FCALL(gl_osRecvMesg)((char*)&gAudioContext + 0x164C, &local, 0);
    if (rv == -1) {
        *a0 = 0;
        return 0;
    }
    *a0 = local & 0xFFFFFF;
    return (unsigned)local >> 24;
}

extern int gl_func_00000000();
#ifdef PORT /* K&R pass-through parameters (plan 18.9) */
int AudioThread_GetFontsForSequence(int kr_a0, int a1) {
#else
int AudioThread_GetFontsForSequence() {
#endif
    return CALL(AudioLoad_GetFontsForSequence)(KR_ARG0(kr_a0) KR_ARG(a1));
}

/* AudioThread_CheckSpecChange: 22-insn predicate. Loads via gl_func(&D_0+0x53C4,
 * &local, 0); returns 0 if -1, else returns local == byte(&D_0+0x2CF1). */
int AudioThread_CheckSpecChange(void) {
    int v;
    int local;
    v = CALL(gl_osRecvMesg)(gAudioCtx.audioResetQueueP, &local, 0);
    if (v == -1) return 0;
    if (local != ((AudioContext *)&gAudioContext)->specId) {
        return 0;
    }
    return 1;
}

/* AudioThread_ClearSpecChangeQueue: 21-insn do-while loop. Repeatedly calls
 * gl_func(*(int*)&D_0+0x53C4, &scratch, 0) until result is -1.
 * MATCH (permuter, 2026-06-21): assigning the sentinel `sentinel = -1`
 * INSIDE the do-loop body (rather than as a first-statement initializer)
 * flips the as1 schedule so the base-lo `addiu s1,s1,0` emits before the
 * sentinel `addiu s0,zero,-1`, matching the target. The in-loop reassign is
 * free (-1 is loop-invariant; IDO hoists it) and resolves the 2-word
 * const-materialization-order tie. Frame -48, byte-exact (84 bytes). */
void AudioThread_ClearSpecChangeQueue(void) {
    int sentinel;
    int scratch;
    do {
        sentinel = -1;
    } while (CALL(gl_osRecvMesg)(gAudioCtx.audioResetQueueP, &scratch, 0) != sentinel);
}

// AudioThread_ResetAudioHeap — STRUCTURAL PASS (0x98 / 38 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A lock-guarded subsystem operation (acquire / dispatch /
// release).
//
//   void AudioThread_ResetAudioHeap(int a0) {
//     jal 0x3B844(a0);                                  // 0x0C00EE11 lock
//     S *g = &D_0;
//     if (g->b_2CF0 != 0) {                              // subsystem on
//       int r  = (*op)(a0);                               // jal 0 USO
//       byte ss = g->b_2CF1;                              // sub-state
//       if (ss != r && r < 3) {
//         void *p = *(void**)(&D_0 + 0x53C4);              // global obj
//         (*act)(p, &local, 1);                            // jal 0 USO
//       }
//       jal 0x3B844(a0);                                  // 0x0C00EE11 unlock
//       (*fin)(0xF9000000);                                // jal 0 USO
//     }
//   }
//
// Struct-typing reference: the fixed routine 0x0C00EE11 (≈0x3B844) is
//   used as a paired acquire/release lock around the body — called
//   once at entry and again before the tail. State byte &D_0+0x2CF0
//   (the main subsystem state from AudioHeap_ResetStep) gates the whole
//   operation; byte &D_0+0x2CF1 (the sub-state from AudioHeap_Init)
//   is compared against an operation result (must be < 3) to decide
//   whether to act on the global object &D_0+0x53C4. The trailing
//   USO-reloc call takes the constant 0xF9000000 (a segment-tagged /
//   RDRAM-region pointer). A critical-section-guarded state operation
//   in the game_libs subsystem.
/* AudioThread_ResetAudioHeap: EXACT. Corrections vs the sketch above: returns int
 * (0 on the two early exits, else the last cb's result); the second cb takes
 * NO args; the `< 3` test is on the 0x2CF0 STATE byte (spilled across the
 * cb), not on a call result. Both 0x0C00EE11 jals are the baked in-unit
 * gl_ref_0003B844. Levers: the arg-less cb is the VOID blank
 * gl_func_00000000_void so it does not define $v0 and `state` (live across
 * it) colours v0 like the target (docs/IDO_CODEGEN.md
 * #void-alias-frees-v0-across-call-37bec); `int state` (not u8) and
 * `local` block-scoped give the 0x20 frame (state 0x1C, local 0x18). */
extern int gl_func_00000000();
extern void gl_func_00000000_void();
extern int D_00000000;
extern void gl_ref_0003B844();
int AudioThread_ResetAudioHeap(int a0) {
    int state;
    gl_ref_0003B844(a0);
    state = *((unsigned char *)&D_00000000 + 0x2CF0);
    if (state != 0) {
        int local;
        XCALL(gl_func_00000000_void, AudioThread_ResetCmdQueue)();
        if (a0 == *((unsigned char *)&D_00000000 + 0x2CF1)) {
            return 0;
        }
        if (state >= 3) {
            return 0;
        }
        CALL(gl_osRecvMesg)(gAudioCtx.audioResetQueueP, &local, 1);
    }
    gl_ref_0003B844();
    CALL(AudioThread_QueueCmdS32)(0xF9000000, a0);
    return CALL(AudioThread_ScheduleProcessCmds)();
}

// AudioThread_PreNMIInternal — STRUCTURAL PASS (0xB8 / 46 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 4-jr USO bundle
// (named fn + 3 tiny trailing accessors) — deferred USO re-split.
// The named leading fn (~15 words) is the subsystem SHUTDOWN / deinit.
//
//   void AudioThread_PreNMIInternal(void) {
//     S *g = &D_0;
//     g->w_215C = 1;                                    // mark torn down
//     (*cleanup)(0);                                     // jal 0 USO
//     g->b_2CF0 = 0;                                     // clear state
//   }
//
// Struct-typing reference: the deinit counterpart to the
//   AudioLoad_Init initializer. It sets the subsystem handle word
//   &D_0+0x215C to 1 — exactly the "already torn down" sentinel the
//   AudioLoad_ProcessAsyncLoads teardown sweep and AudioHeap_InitMainPools register
//   helper test — calls a USO-relocated cleanup routine (`jal 0`
//   slot) with arg 0, and clears the main subsystem state byte
//   &D_0+0x2CF0 (the AudioHeap_ResetStep state). The 3 trailing bundled
//   accessors are tiny table getters over the &D_0+0x2D00 record
//   table (idx-scaled lookups returning record bytes +0xD4 etc., and
//   a &D_0+0x2E58 byte read) — left for the deferred USO re-split.
// Caps (DEFERRED): single jr $ra (the "4-fn unsplit bundle" note is
//   STALE; .s is 0x3C/15 words, ONE function). Subsystem-shutdown
//   helper. Real-C STRUCTURAL body below per the analysis (set
//   ready/shutdown handle &D_0+0x215C=1; jal-0 reloc(0); clear main
//   state &D_0+0x2CF0=0). Now EXACT (run 95). Name pre-checked: no extern reuse
//   (collision-safe). gl_func_00000000 = canonical never-defined
//   USO placeholder.
/* 48.3 -> fuzzy-100 (agent-h): all 15 words exact vs target in standalone
 * probe. Two levers stacked: (1) int-cast base arith `int g = (int)arr;`
 * unfolds the absolute store ($at-macro sw sym+0x215C form -> compiler-held
 * lui/addiu base + disp store, matching target t7/t8); (2) per-site-extern
 * %hi-CSE-kill (27784 osAiSetNextBuffer precedent): a SECOND zero-based
 * extern (gAudioContext_272c4) for the post-call store kills the cross-call value-CSE
 * that otherwise spills the base to a frame slot (frame 0x20+spill vs target
 * 0x18+remat). EXACT (unwrapped run 95): gl_func_00000000 is a real symbol
 * at 0, and gAudioContext_23f98 / gAudioContext_272c4 are pinned to 0 in undefined_syms_auto.txt
 * (ROM words are lui 0 / addiu 0). */
extern unsigned char gAudioContext_23f98[];
extern unsigned char gAudioContext_272c4[];
extern int gl_func_00000000();
void AudioThread_PreNMIInternal(void) {
    int g = (int)gAudioContext_23f98;
    int h = (int)gAudioContext_272c4;
    ((AudioContext *)g)->resetTimer = 1;
    CALL(AudioThread_ResetAudioHeap)(0);
    ((AudioContext *)h)->resetStatus = 0;
}

/* AudioThread_GetChannelIO: a0*352-strided record lookup. If the record's
 * 0x2D00 word has its sign bit set, return the signed byte at
 * record->0x2D38[a1] + a2 + 0xD4; otherwise return -1.
 *
 * 2026-09-05 (agent-c): BYTE-EXACT after a boundary merge. The former
 * game_libs_func_00027348 (li v0,-1; jr ra; nop) was never a function: its
 * first word is a byte-identical copy of this function's `beql t9,zero` delay
 * slot at 0x27330 and the beql targets 0x2734C = 27348+4 -- IDO's branch-likely
 * dup-first-insn idiom (the target block's first insn is copied into the
 * delay slot and the branch retargeted to block+4; the original stays as dead
 * code). generate-uso-asm cut at the early `jr ra`. Both prior "cross-function
 * tail-merge cap" / "regalloc cap" notes were wrong: the 21-word merged .s IS
 * what this C compiles to. See docs/MATCHING_WORKFLOW.md
 * #feedback-beql-next-symbol-plus-4-is-mis-split-branch-likely-block.
 * Shape keys (unchanged from the 2026-06-20 body): `(unsigned)v >> 31` test
 * (not the ternary), array-index `((int*)(p+0x2D38))[a1]`, and the split
 * `char *q` inner pointer. Sibling of AudioThread_SetFadeInTimer. */
int AudioThread_GetChannelIO(int a0, int a1, int a2) {
    char *p = (char *)&gAudioContext + a0 * 352;
#ifdef PORT
    if (*(unsigned int *)&((AudioContext *)p)->seqPlayers[0] & AUDIO_WORDBIT(0)) { /* enabled */
#else
    if ((unsigned int)*(int *)&((AudioContext *)p)->seqPlayers[0] >> 31) {
#endif
        char *q = (char *)((int *)(p + 0x2D38))[a1];
        return ((SequenceChannel *)q)->seqScriptIO[a2];
    }
    return -1;
}

signed char AudioThread_GetSeqPlayerIO(int a0, int a1) {
    return gAudioCtx.seqPlayers[a0].seqScriptIO[a1];
}

// AudioThread_InitExternalPool — STRUCTURAL PASS (0x1CC / 115 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: LARGE 15-jr USO
// bundle — a dense cluster of tiny accessor/setter functions splat
// could not separate. Only the named leading fn is decoded; the ~14
// trailing bodies are deferred USO re-split.
//
//   void AudioThread_InitExternalPool(int a0, int a1) {
//     (*reg)(&D_2178, a0, a1);                          // jal 0 USO
//   }
//
// Struct-typing reference: the named leading fn is a thin register/
//   submit thunk — it forwards the caller args (a0, a1) plus the
//   fixed descriptor blob &D_2178 to a USO-relocated routine (`jal 0`
//   slot), saving a0 at sp+0x18 across the call. &D_2178 is the same
//   descriptor pool the AudioHeap_InitMainPools / AudioHeap_AllocTemporarySampleCacheEntry register
//   helpers use; word &D_0+0x2178 is the associated state slot
//   (cleared by one of the bundled siblings: `sw zero, 0x2178`). The
//   trailing bundled bodies are micro-accessors of the subsystem:
//   float readers (lwc1 +0x04 / +0x28 with c.eq.s / c.lt.s FP
//   compares), byte getters/setters (lbu +0 / +1, sb), and small bit
//   ORs (`ori …,0x40`) over the records — typical compiler-emitted
//   one-line inline-accessor functions, left for the deferred USO
//   re-split.
// Exact: single jr $ra (the "15-fn unsplit accessor bundle" note is
//   STALE; .s is 0x30/12 words, ONE function). Small 3-arg printf-like /
//   register wrapper: jal-0 reloc(&D_0+0x2178, a0, a1). Name pre-checked:
//   no extern reuse (collision-safe). gl_func_00000000 = canonical
//   never-defined USO placeholder.
extern int gl_func_00000000();
extern int D_00000000;
void AudioThread_InitExternalPool(int a0, int a1) {
    char *g = (char *)&D_00000000;
    CALL(AudioHeap_InitPool)(g + 0x2178, a0, a1);
}

void AudioThread_ResetExternalPool(void) {
    ((AudioContext *)&gAudioContext)->externalPool.startRamAddr = 0;
}

/* AudioThread_ProcessChannelCmd [0x273B8..0x27544): ONE 14-case jumptable
 * message-handler switch on msg[0] that splat shattered into 13
 * symbols (the 27534-hub "family" was its case bodies; the "shared
 * tail" was the default/epilogue). MERGED 2026-06-10 (13 -> 1, 0x18C).
 * Cases: 1/2/4 float setters (+40/+44/+56) with change-flags |=0x40/
 * 0x40/0x80 on b1; 3 s8 setter b10 flag 0x20; 5 s8 setter b4 no flag;
 * 6 indexed byte b[212+idx] idx<8; 7 UNHANDLED (jtbl entry -> default,
 * verified 2026-07-07 via extract-uso-jumptable.py: rodata roff
 * 3980..4032, 14 entries, entry7=A918 default, entry14=A910); 8 bit4
 * insert into b0; 9 b3; 10/11 sh pairs (+22 <<3 then +26=1, +20 <<5
 * then +24=1 -- VALUE-STORE FIRST, =1 SECOND: that source order makes
 * the scheduler hoist li+sh-flag into the lbu load-delay = target's
 * exact emission lbu,li,sh,sll,sh AND numbers li after sll); 12 b15;
 * 13 sh32; 14 b224 (each its own body, not shared).
 * C below is STRUCTURALLY COMPLETE: 99/99 insns, every opcode+offset
 * exact, jumptable case mapping now matches target rodata. Residual
 * 44 word-diffs are PURE temp register numbers: c8..c14 is a uniform
 * +5 rotation (build tN <-> target tN+5 mod 10, incl. the c11 li-
 * displaced-after-c12 quirk which reproduces on both sides); the +5
 * accumulates as 5 skipped slots early (2 after case1, 1 mid-case3,
 * 1 before case5, 1 before case8) plus a {t9,t8} pair inversion in
 * cases 1/4 (both start at counter slot t8; case2 starting at t2 is
 * NOT inverted). Named f32/s8 locals per case: byte-identical (0
 * effect, candidates copy-prop). Confirmed uoptlist-ceiling class
 * (coloring/numbering choice, not C-steerable); permuter inapplicable
 * (raw-.word USO).
 * 2026-10-15 re-audit (agent-c): EXACT 99/99. The five skipped ring slots
 * are the change flags (byte 1 bits 0x80/0x40/0x20, cases 1-4) and the
 * byte-0 bit-4 insert (case 8) written as 1-bit unsigned BITFIELDS: each
 * bitfield insert burns one ugen ring slot (docs/IDO_CODEGEN.md
 * #single-bit-bitfield-set-extra-ring-temp-29000). WIRED via
 * REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2
 * donor game_libs_o2_273B8.c; the splice renames the switch's donor-local
 * .rodata jumptable reloc to AudioThread_ProcessChannelCmd_rodata (pinned to the
 * USO table at +0xF88). Body below is a placeholder for the splice. */
void AudioThread_ProcessChannelCmd(unsigned char *a0, unsigned char *a1) {
    a0[0] = a1[0];
}


/* game_libs_func_00027438: leaf-branch-past-end CAP per feedback_leaf_branch_past_end_is_cross_fn_epilogue. */


/* game_libs_func_00027488: 6-insn `lb v0,4(a1); lbu t1,4(a0);
 * beq v0,t1,+0x2A; nop; jr ra; sb v0,4(a0)` byte-compare-then-copy.
 * The bne offset +0x2A * 4 = +0xA8 branches PAST function end into the
 * successor — cross-function shared-epilogue tail-merge per
 * feedback_leaf_branch_past_end_is_cross_fn_epilogue. Linker-set offset,
 * unmatchable standalone. CAP class. */


/* game_libs_func_000274C0: 8-insn bit-copy. Copies bit 0 of (signed)a1[4]
 * into bit 4 of a0[0]:  *a0 = ((a1[4] << 4) & 0x10) | (*a0 & ~0x10);
 * Logic + structure exact (lb; lbu; sll; andi 0x10; andi 0xFFEF; or; sb).
 * CAP: pure $t-register-numbering cascade — 7/8 insns differ by register only.
 * Target uses $t5/$t8/$t4/$t7/$t9/$t0 (low t-regs); inline form uses
 * $t8/$t6/$t9/$t0/$t7/$t1 (high t-regs). 2026-05-27 retest: named-locals
 * `int src = a1[4]; int dst = *a0;` pushed loads to $v0/$v1 (worse: 1/8
 * unchanged but lower-numbered regs picked $v-class not $t-class). The
 * allocno-priority for these tiny leaves favors high-numbered $t when the
 * expression is fully inlined and $v-class when split into locals. Neither
 * matches target's low-$t selection. INSN_PATCH would rewrite ~the whole
 * function (banned); permuter only. */


/* Single signed-byte copy a1[4] -> a0[3]. Reloc-free; IDO allocs the temp as
 * $t6 but target uses $t1 (register-renumber from original non-standalone
 * context). CAP: register-renumber, stays NM (INSN_PATCH REMOVED 2026-05-23
 * per feedback_no_instruction_forcing_matches_policy). */
#ifdef NON_MATCHING
void game_libs_func_000274E0(char *a0, signed char *a1) {
    /* a1 is signed char -> `lb` (was `char`=unsigned -> `lbu`).
     * 2026-06-10 FORENSIC RECLASS: the temp is $t1 in the target = IDO's
     * SIXTH temp (order t6,t7,t8,t9,t0,t1...). A standalone 3-insn leaf
     * always gets t6 (verified across 7.1/5.3 x O0-O3, and TU position
     * does NOT advance the counter -- tested). A mid-sequence temp number
     * means this symbol is the TAIL FRAGMENT of a larger original whose
     * body consumed five temps before this load -- consistent with the
     * 27xxx shattered-region census (this is a hub-region symbol). The
     * sibling stubs' t7/t9 say the same. Un-matchable as standalone fns;
     * boundary identification (which parent?) goes to the region decode.
     * INCLUDE_ASM stays. */
    a0[3] = a1[4];
}
#else

#endif

/* game_libs_func_000274EC: CAP (register-renumber, 2026-05-24). Correct C is
 *   *(short*)(a0+0x16) = a1[4] << 3;  *(short*)(a0+0x1A) = 1;
 * (write a1[4]<<3 FIRST so the load is pseudo #0 -> load-first order, matching
 * the target lbu;li;sh 0x1A;sll;jr;sh 0x16). Structure is byte-exact EXCEPT the
 * register base: target uses t2/t3/t4, every -O2 C form (and -O1/-g3) emits
 * t6/t7/t8. Permuter floored at base score 30, never 0 (33+ iters). The
 * contiguous-low-temp t2/t3/t4 allocation is unreachable from isolated C. */
/* game_libs_func_000274EC: 6-insn 2-field setter.
 *   a0[0x1A](short) = 1;
 *   a0[0x16](short) = (a1[4] << 3);   // a1 = u8*
 *
 * 6-insn match structurally; reg-rename cap (target uses $t2/$t4/$t3;
 * mine v0/t6/t7). Permuter-class register-allocation diff. */
/* 2026-06-10 TEMP-FORENSICS RECLASS: the temps here are MID-SEQUENCE
 * (standalone leaves always start at t6) -- in the known-shattered
 * 27xxx hub region this is fragment/context evidence (the 274E0-trio
 * class), NOT a permuter-class regalloc diff. Parent identification
 * goes to the region decode; do not grind registers. */


/* Stores 1 to field 0x18 and (a1[4] << 5) to field 0x14. Faithful decode but
 * a 5/6 cap: the target hoists the a1[4] load to the top (interleaving it
 * before the =1 store) and renumbers the temps; standalone AND in-tree both
 * reorder 3 insns + renumber 2, which is >half so no episode/INSN_PATCH. */
/* 2026-06-10 TEMP-FORENSICS RECLASS: the temps here are MID-SEQUENCE
 * (standalone leaves always start at t6) -- in the known-shattered
 * 27xxx hub region this is fragment/context evidence (the 274E0-trio
 * class), NOT a permuter-class regalloc diff. Parent identification
 * goes to the region decode; do not grind registers. */


/* Single unsigned-byte copy a1[4] -> a0[0xF]. Reloc-free; temp $t6 (IDO) vs
 * $t7 (target) register-renumber. CAP: stays NM (INSN_PATCH REMOVED
 * 2026-05-23 per feedback_no_instruction_forcing_matches_policy). */


/* Single halfword copy a1[2] -> a0[0x10]. Reloc-free; temp $t6 (IDO) vs $t9
 * (target) register-renumber. CAP: stays NM (INSN_PATCH REMOVED 2026-05-23
 * per feedback_no_instruction_forcing_matches_policy). */


/* game_libs_func_00027534: byte-copy accessor — *(u8*)(a0+0xE0) = *(u8*)(a1+4).
 * Target: `lbu t0,4(a1); sb t0,0xE0(a0); jr ra; nop` (UNFILLED jr delay).
 * Decode confirmed 2026-06-01. Two blockers to a real match:
 *   1. UNFILLED delay slot — the file's default -O2 fills it (`jr ra; sb` in the
 *      delay). Only -O2 -g / -O2 -g3 reproduce the `sb; jr ra; nop` form
 *      (verified standalone), so it needs a per-file -g carve-out like
 *      game_libs_o0_8A40.c.
 *   2. Even at -O2 -g the temp colors to t6, never the target's t0 (tested
 *      named-local / int-temp / uchar* args / direct-index — all t6/t7). A
 *      register-renumber cap, so a carve-out would still cap at the lbu/sb
 *      register (2 of 4 insns). Not worth the carve-out infra for a 4-insn
 *      leaf that can't reach 100%. Sibling of 00027528. Stays INCLUDE_ASM. */


/* AudioThread_Noop1Cmd: 17-insn (0x44) F3DEX2-style display-list-word builder.
 * Computes a packed 32-bit dlist word:
 *   packed = 0xFA000000 | ((a0 & 0xFF) << 16) | ((a1 & 0xFF) << 8) | (a2 & 0xFF)
 * (G_SETPRIMCOLOR-like opcode 0xFA + 3 bytes) and calls gl_func_0(packed, 1).
 *
 * MATCHED via splat boundary correction (stolen-prologue mirror, replacing the
 * banned PROLOGUE_STEALS). The leading `andi t6, a0, 0xFF` (this fn's prologue
 * computing a0&0xFF for `sll t7,t6,0x10`) was a trailing orphan in the
 * PREDECESSOR game_libs_func_00027534's range (past its jr ra; nop). Fixed by
 * shrinking 00027534.s to its real 4 insns (0x10) and prepending the andi to
 * this fn's .s (now 18 insns / 0x48, starts at 0x27544). ROM bytes preserved;
 * the natural C `(a0 & 0xFF) << 16` emits the andi at function start = exact. */
extern int gl_func_00000000();

void AudioThread_Noop1Cmd(int a0, int a1, int a2) {
    int packed = 0xFA000000 | ((a0 & 0xFF) << 16) | ((a1 & 0xFF) << 8) | (a2 & 0xFF);
    CALL(AudioThread_QueueCmdS32)(packed, 1);
}

void AudioThread_Noop1CmdZeroed(void) {
    CALL(AudioThread_QueueCmdS32)(0xFA000000, 0);
}

extern int D_gl275B0;
void AudioThread_SetExtWord_000275B0(int a0) { D_gl275B0 = a0; }

extern int D_gl275BC;
void AudioThread_ClearExtWord_000275BC(void) { D_gl275BC = 0; }

// AudioThread_WaitForAudioTask — STRUCTURAL PASS (0x11C / 71 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 8-jr USO bundle
// (named fn + 7 trailing record-accessors) — deferred USO re-split.
// The named leading fn (~10 words) is a thin process-global thunk.
//
//   void AudioThread_WaitForAudioTask(void) {
//     void *obj = *(void**)(&D_0 + 0x53C8);             // global obj
//     (*proc)(obj, 0, 1);                                // jal 0 USO
//   }
//
// Struct-typing reference: the named leading fn forwards the global
//   object pointer at &D_0+0x53C8 (the same &D_0+0x53Cx state region
//   the AudioThread_ResetAudioHeap lock-guarded op / gl_func_00026CF0
//   submit-helper use) to a USO-relocated processor (`jal 0` slot)
//   with the fixed args (0, 1) — a one-line "tick/flush the current
//   global object" entry. The 7 trailing bundled bodies are
//   compiler-emitted micro-accessors over the &D_0+0x2D00 record
//   table (index scaled idx*5<<2 = idx*0x14, table pointer
//   &D_0+0x2D00, secondary table &D_0+0x2D38; field getters
//   rec->0x50 etc. with sign-bit tests) — left for the deferred USO
//   re-split.
// Caps (DEFERRED): single jr $ra (the "8-fn unsplit accessor bundle"
//   note is STALE; .s is 0x2C/11 words, ONE function). Tiny wrapper.
//   Real-C STRUCTURAL body below per the analysis (jal-0
//   reloc(*(&D_0+0x53C8), 0, 1)). Byte-match deferred — placeholder
//   jal-0 needs USO reloc infra. Name pre-checked: no extern reuse
//   (collision-safe). gl_func_00000000 = canonical never-defined
//   USO placeholder.
extern int gl_func_00000000();
void AudioThread_WaitForAudioTask(void) {
    AudioContext *g = (AudioContext *)&gAudioContext;
    CALL(gl_osRecvMesg)(g->taskStartQueueP, 0, 1);
}

/* AudioThread_GetLayerSamplesLeft: EXACT MATCH (60/60 words, 2026-07-08 agent-e)
 * after the FULL reverse-merge. History: absorbed 2765C/27684/27694
 * (2026-06-10 census), then 2026-07-08 absorbed the remaining three
 * "adjacent leaves" 276B8/276D0/276D8 too (0xC4 -> 0xF0, ends at 276E4):
 * 275F4's beql/bne/bnezl targets 276BC/276D0/276DC all live inside them,
 * and the "leaves" were fragments (276B8 = bnezl likely-dup + parent tail
 * with caller-set regs; 276D0/276D8 = its shared return-0 blocks). The
 * "branch-into-adjacent-leaf shared-tail cap / INCLUDE_ASM faithful"
 * verdict and 276B8's "interior entry two-entry class" analysis are
 * RETRACTED -- it is ONE ordinary function (same pattern as the
 * timproc 1D1C+1DA4 merge). 276D0's trivial-leaf episode retracted.
 *
 * Semantics: per-slot record rec = D + a0*0x160; validates a chain of
 * flagged sub-records (bit31 = valid on rec+0x2D00, *p1, *p2; bit27 on
 * *p2), p2 = *(p1+0x50+a2*4) with p1 = *(rec+0x2D38+a1*4), q = *(p2+0x2C)
 * back-linked (q+0x44 == p2), r = *(q+0xC0); returns
 * *(*(*r+8)+4) - *(q+0x18) (chain-cursor minus base), else 0.
 * MATCH KEYS:
 *  - the three bit31 checks spelled `!(*(u32*)X >> 31)` -> srl+beql to a
 *    SHARED `goto ret0` tail (plain if-return emits bltzl inline, +4);
 *  - null checks plain `if (!p) return 0;` -> bnez/bnezl with inline
 *    [jr;move] return blocks + as1 likely-dup words (natural);
 *  - `flags = *(int*)p2;` named local CSEs the bit31+bit27 reads into
 *    one $v1 load (two casts re-load, 2 extra words);
 *  - `(flags << 3 << 1)` split-shift phantom-alloc re-phases the ugen
 *    temp FIFO (+1 pop) so the tail chain runs t8/t9/t0/t1 like target;
 *  - q REUSED for r (`q = *(char**)(q+0xC0)`) = multi-def web; the
 *    `q2 = q` snapshot then can't coalesce -> materializes the target's
 *    `move v1,a0` live-range split (r loads into $a0 over the dead q);
 *  - q44 mismatch exits via its own `goto ret0b` label AFTER the tail
 *    (out of as1's 9-insn dup window -> plain bne+nop to a far [jr;move]);
 *  - tail operands NAMED (`end`/`start`, end assigned first) -> color
 *    $a1/$a2 with the target's subu order.
 * Run 548 (agent-c): on audio.h members -- seqPlayers[a0] -> channels[a1]
 * -> layers[a2] -> note; returns tunedSample->sample->loop->end minus the
 * note's synthesisState.samplePosInt (same bytes). */
extern char gAudioContext_275F4[];
int AudioThread_GetLayerSamplesLeft(int a0, int a1, int a2) {
    SequencePlayer *player = &((AudioContext *)gAudioContext_275F4)->seqPlayers[a0];
    SequenceChannel *channel;
    SequenceLayer *layer;
    char *q;    /* the layer's Note, then (reused) its TunedSample */
    char *q2;   /* the Note */
    int flags;
    int end;
    int start;
    /* `word >> 31` = the `enabled` bitfield (bit 31) of each struct's flag word */
#ifdef PORT
    if (!(*(unsigned int *)player & AUDIO_WORDBIT(0))) {
#else
    if (!(*(unsigned int *)player >> 31)) {
#endif
        goto ret0;
    }
    channel = player->channels[a1];
#ifdef PORT
    if (!(*(unsigned int *)channel & AUDIO_WORDBIT(0))) {
#else
    if (!(*(unsigned int *)channel >> 31)) {
#endif
        goto ret0;
    }
    layer = channel->layers[a2];
    if (layer == 0) {
        return 0;
    }
    flags = *(int *)layer;
#ifdef PORT
    if (!((unsigned int)flags & AUDIO_WORDBIT(0))) {
#else
    if (!((unsigned int)flags >> 31)) {
#endif
        goto ret0;
    }
    q = (char *)layer->note;
    if (q == 0) {
        return 0;
    }
#ifdef PORT
    if (!((unsigned int)flags & AUDIO_WORDBIT(4))) { /* layer->bit3 clear */
#else
    if ((flags << 3 << 1) >= 0) { /* layer->bit3 (bit 27) clear */
#endif
        return 0;
    }
    q2 = q;
    if (layer != ((Note *)q)->playbackState.parentLayer) {
        goto ret0b;
    }
    q = (char *)((Note *)q)->sampleState.tunedSample;
    if (q == 0) {
        return 0;
    }
    end = ((TunedSample *)q)->sample->loop->end;
    start = ((Note *)q2)->synthesisState.samplePosInt;
    return end - start;
ret0b:
    return 0;
ret0:
    return 0;
}

/* game_libs_func_000276B8 / _000276D0 / _000276D8 MERGED into 275F4
 * 2026-07-08 (reverse-merge; symbols dropped, .s absorbed). */

extern int gl_ref_0003B1AC();
int AudioThread_InitMesgQueues() {
    return gl_ref_0003B1AC();
}

extern int gl_func_00000000();
void Audio_InvalDCache(int a0, int a1) {
    int r = gl_func_00000000(1); /* UNNAMED: mid-entry osSetIntMask = gl_osSetIntMask+0x8 (ROM TextReloc 0x3BD80; the symbol starts at 2 pad words) */
    CALL(gl_osInvalDCache)(a0, a1);
    gl_func_00000000(r); /* UNNAMED: mid-entry osSetIntMask = gl_osSetIntMask+0x8 (ROM TextReloc 0x3BD98) */
}

// Audio_WritebackDCache — STRUCTURAL PASS (0xB4 / 45 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 3-jr USO bundle
// (named fn + 2 trailing helpers) — deferred USO re-split. The named
// leading fn (~15 words) is a 3-step sequenced wrapper.
//
//   void Audio_WritebackDCache(int a0, int a1) {
//     int r = (*setup)(1);                              // jal 0 USO
//     (*op)(a0, a1);                                     // jal 0 USO
//     (*finish)(r);                                      // jal 0 USO
//   }
//
// Struct-typing reference: the named leading fn is a thin
//   begin/middle/end orchestrator — it calls a USO-relocated setup
//   routine with constant 1, saving its result; then an op with the
//   caller args (a0, a1); then a finish/teardown with the saved
//   setup result (a0/a1 are preserved across all three via the
//   sp+0x1C..0x24 spill slots). The 2 trailing bundled bodies are
//   lower-level helpers that read a state byte at &D_0+0x2B710 (mask
//   0x1FFF) and touch N64 hardware registers in the 0xA4500000 (SP /
//   RSP DMA) region — an RSP/DMA submit path — left for the deferred
//   USO re-split. NOTE: this function also carries a trailing
//   gl_func_00027744_pad.s GLOBAL_ASM (alignment/literal pad), which
//   is left untouched.
// Caps (DEFERRED): single jr $ra (the "3-fn unsplit bundle" note is
//   STALE; .s is 0x40/16 words, ONE function). Small 3-call
//   acquire/work/release sequence. Real-C STRUCTURAL body below per
//   the analysis (r1=jal-0 reloc1(1); jal-0 reloc2(a0,a1); jal-0
//   reloc3(r1)). Byte-match deferred — placeholder jal-0 chain
//   needs USO reloc infra. Name pre-checked: no extern reuse
//   (collision-safe). gl_func_00000000 = canonical never-defined
//   USO placeholder.
extern int gl_func_00000000();
void Audio_WritebackDCache(int a0, int a1) {
    int r1 = CALL(gl_osSetIntMask)(1); /* UNNAMED: mid-entry osSetIntMask = gl_osSetIntMask+0x8 (ROM TextReloc 0x3BDC0; the symbol starts at 2 pad words) */
    CALL(gl_osWritebackDCache)(a0, a1); /* UNNAMED: mid-entry osWritebackDCache = gl_osWritebackDCache+0x4 (ROM TextReloc 0x3BDD0; 1 pad word) */
    CALL(gl_osSetIntMask)(r1); /* UNNAMED: mid-entry osSetIntMask = gl_osSetIntMask+0x8 (ROM TextReloc 0x3BDD8) */
}

/* osAiSetNextBuffer = libultra osAiSetNextBuffer (2.0I aisetnextbuf.c
 * shape, __osAiDeviceBusy + OS_K0_TO_PHYSICAL inlined; static hdwrBugFlag at
 * game_libs D+0x1B710). The old game_libs_func_000277E0 "caller-set $t2/$t3
 * cap" was a MISREAD: 277E0 is the fall-through tail of this function (the
 * bgez at 277D0 branches into it) - 4th stolen-prologue/false-split
 * caller-set retraction. Symbol 277E0 absorbed. */
extern u8 gl_hdwrBugFlag;    /* hdwrBugFlag (game_libs bss) */
extern u8 gl_hdwrBugFlag_w1; /* same address; distinct per-site externs kill the
                          * %hi-CSE (uopt would otherwise materialize one
                          * lui/addiu base) and give the target's per-access
                          * at-macro lbu/sb form. */
extern u8 gl_hdwrBugFlag_w0;
s32 osAiSetNextBuffer(void *bufPtr, u32 size) {
    char *bptr = bufPtr;
    u32 status;

    if (gl_hdwrBugFlag != 0) {
        bptr -= 0x2000;
    }
    if ((((u32)bufPtr + size) & 0x1FFF) == 0) {
        gl_hdwrBugFlag_w1 = 1;
    } else {
        gl_hdwrBugFlag_w0 = 0;
    }
    status = *(volatile u32 *)0xA450000C;
    if (status & 0x80000000) {
        return -1;
    }
    *(volatile u32 *)0xA4500000 = (u32)bptr + 0x80000000;
    *(volatile u32 *)0xA4500004 = size;
    return 0;
}
#pragma GLOBAL_ASM("asm/nonmatchings/game_libs/game_libs/gl_func_00027744_pad.s")

/* Audio_InitSampleState EXACT 2026-10-24 (agent-c run 142, 78.53 -> 100): OoT's
 * Audio_InitSampleState (older Audio_InitNoteSub), older form (see the donor
 * header). WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO
 * 7.1 -O2 donor unit game_libs_o2_27804.c (273/273 words); the splice renames the
 * donor-local .rodata literal relocs to Audio_InitSampleState_rodata, pinned to the
 * USO RoData at +0xFC0. Body below is a placeholder for the splice. */
void Audio_InitSampleState(void *note, void *attrs) {
    volatile int x = 0;
}

#ifndef FW
#define FW(p, o) (*(int *)((char *)(p) + (o)))
#endif
/* Audio_NoteSetResamplingRate — EXACT 2026-07-15 (was 99.24, uniform +1 t-ring
 * residual from the else-arm lbu onward). Lever: subsumed-mask 1-slot ring
 * burn ON THE LOAD — `((*p) & 0xFFFF) | 2` (u8-ranged, uopt range-folds the
 * mask to zero insns but it consumes one ring slot BEFORE the lbu pop,
 * shifting the lbu itself to t9 + everything after: ori t0, mfc1 t2, and the
 * bc1fl annul-dup copy). Mask position matters: `(x | 2) & 0xFFFF` burns
 * between lbu and ori (only fixes ori); masking arm1's `& 0xFFFD` statement
 * burns before arm1's andi (regresses it t7->t8). */
void Audio_NoteSetResamplingRate(char *arg0, f32 arg1) {
  f32 temp_f2;
  int *new_var;
  f32 var_f0;
  char *temp_v0;
  char *temp_v0_2;
  temp_v0 = ((int) arg0) + 0xB0;
  var_f0 = arg1;
  if (arg1 < 2.0f)
  {
    temp_f2 = *((f32 *) (((char *) (&D_00000000)) + 0xFC8));
    temp_v0_2 = ((int) arg0) + 0xB0;
    if (1)
    {
#ifdef PORT
      ((NoteSampleState *)temp_v0_2)->hasTwoParts = 0; /* IDO mask 2 of byte 1 (plan 18.3) */
#else
      *((u8 *) (((char *) temp_v0_2) + 0x1)) = (u8) ((*((u8 *) (((char *) temp_v0_2) + 0x1))) & 0xFFFD);
#endif
    }
    if (temp_f2 < arg1)
    {
      var_f0 = temp_f2;
    }
    else
    {
      var_f0 = arg1;
    }
  }
  else
  {
    new_var = &D_00000000;
#ifdef PORT
    ((NoteSampleState *)temp_v0)->hasTwoParts = 1; /* IDO mask 2 of byte 1 (plan 18.3) */
#else
    *((u8 *) (((char *) temp_v0) + 0x1)) = (u8) (((*((u8 *) (((char *) temp_v0) + 0x1))) & 0xFFFF) | 2);
#endif
    if ((*((f32 *) (((char *) new_var) + 0xFCC))) < arg1)
    {
      var_f0 = *((f32 *) (((char *) new_var) + 0xFD0));
    }
    else
    {
      var_f0 = arg1 * 0.5f;
    }
  }
  *((s16 *) (((char *) arg0) + 0xBC)) = (s16) ((s32) (var_f0 * 32768.0f));
}

// Audio_NoteInit — STRUCTURAL PASS (0x124 / 73 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 2-jr USO bundle
// (named fn + 1 trailing helper) — deferred USO re-split. The named
// leading fn pulls a transform from a linked source object and
// applies it into the object's matrix/flag block.
//
//   void Audio_NoteInit(O *obj) {
//     P *p = obj->w_44;                                 // source obj
//     if (p->b_18 != 0) {
//       (*ha)(&obj->_36, p->w_1C, …);                    // jal 0 USO
//     } else {
//       (*hb)(&obj->_60, p->w_1C);                        // jal 0 USO
//     }
//     T *t = p->w_50;
//     obj->b_34 = 0;                                       // clear flag
//     obj->b_60 = (obj->b_60 & 0xF0) | 1;                  // set bit0
//     obj->w_B0 = t->w_0;                                  // copy a
//     obj->w_B4 = t->w_4;                                  //  4-word
//     obj->w_B8 = t->w_8;                                  //  block
//     obj->w_BC = t->w_C;                                  //  (Vec4/row)
//     obj->f_70 = …;                                        // swc1 +0x70
//   }
//
// Struct-typing reference: applies a transform from a linked source.
//   obj->0x44 is a pointer to the source object P; byte P->0x18 is a
//   mode gate selecting which USO-relocated handler runs (`jal 0`
//   slots) with obj sub-blocks at +0x36 / +0x60 and P->0x1C. P->0x50
//   points to a 4-word value block (matrix row / Vec4) that is copied
//   verbatim into obj->0xB0..0xBC (the same +0xB0 block
//   Audio_InitSampleState manipulates). obj flag byte +0x34 is cleared and
//   +0x60 has its low nibble reset with bit0 set (a dirty/ready
//   marker); float obj->0x70 is written. The "pull-and-apply linked
//   transform" entry of the game_libs object subsystem.
// Caps (DEFERRED): raw-word USO bundle + jal-0 USO-reloc handlers —
//   byte-match needs USO mnemonic disasm + reloc-pad jal infra.
//   Real-C STRUCTURAL body below per the analysis (placeholder calls
//   / fields). Byte-match deferred.
//   Name pre-checked: no extern reuse (collision-safe).
/* 2026-10-22 (agent-c run 120) EXACT: the nibble clear is a double mask (f60 & 0xFFFF & ~0xF) -- permuter find; the single 0xFFF0 mask allocated the store temps one register off. */
extern int gl_func_00000000();
/* run 518: Note / SequenceLayer fields (OoT playback.c Audio_NoteInit): the layer's
 * adsr.decayIndex picks the channel's or the layer's envelope; adsr.action.asByte
 * keeps the high nibble and sets state 1; sampleState = gZeroNoteSub (the 32-byte
 * block copy stays a Blk8 copy). */
void Audio_NoteInit(Note *note) {
    SequenceLayer *p = note->playbackState.parentLayer;
    int *tmpl;
    unsigned char f60;
    if (p->adsr.decayIndex == 0) {
        CALL(Audio_AdsrInit)(&note->playbackState.adsr, p->channel->adsr.envelope,
                         &note->playbackState.adsrVolScaleUnused);
    } else {
        CALL(Audio_AdsrInit)(&note->playbackState.adsr, p->adsr.envelope,
                         &note->playbackState.adsrVolScaleUnused);
    }
    f60 = note->playbackState.adsr.action.asByte;
    note->playbackState.unk_04 = 0;
#ifdef PORT
    note->playbackState.adsr.action.asByte = (f60 & ~0xF0) | 0x10; /* action.s.state = 1 (state:4 is the high nibble on the host) */
#else
    note->playbackState.adsr.action.asByte = (f60 & 0xFFFF & ~0xF) | 1;
#endif
    tmpl = (int *)&D_00000000;
    {
        struct Blk8 { int w[8]; };
        *(struct Blk8 *)&note->sampleState = *(struct Blk8 *)tmpl;
    }
}

/* Audio_NoteDisable: object reset. If bit30 of a0->0xB0 is set, clear its
 * bit6; then clear bits 7 and 5 of a0->0xB0, zero the bytes at 0x30/0x34, set
 * the words at 0x40/0x44 to -1, clear the low nibble of byte a0->0x60, and zero
 * the float at 0x70. The `&= ~0xNN` byte masks emit andi 0xffNN (16-bit imm).
 * The bit30 test needs `== 1` (not bare truthy) to emit the target's explicit
 * `sll;srl;bne ==1` extract instead of a collapsed `sll;bgezl` sign-check. The
 * target RE-READS a0->0xB0 before the bit7/bit5 clears (the intervening
 * non-aliasing byte stores let IDO CSE the just-stored value, dropping a reload);
 * routing those two clears through a `volatile unsigned char*` view forces the
 * reloads → byte-exact. */
#define NOTE ((Note *)a0)
void Audio_NoteDisable(char *a0) {
    if (NOTE->sampleState.needsInit == 1) {
        NOTE->sampleState.needsInit = 0;
    }
    NOTE->playbackState.priority = 0;
    ((volatile NoteSampleState *)&NOTE->sampleState)->enabled = 0;
    NOTE->playbackState.unk_04 = 0;
    ((volatile NoteSampleState *)&NOTE->sampleState)->finished = 0;
    NOTE->playbackState.parentLayer = (SequenceLayer *)-1; /* NO_LAYER */
    NOTE->playbackState.prevParentLayer = (SequenceLayer *)-1;
#ifdef PORT
    NOTE->playbackState.adsr.action.asByte &= ~0xF0; /* action.s.state = 0 (the high nibble on the host) */
#else
    NOTE->playbackState.adsr.action.asByte &= ~0x0F; /* action.s.state = 0 (ADSR_STATE_DISABLED) */
#endif
    NOTE->playbackState.adsr.current = 0.0f;
}
#undef NOTE

/* Audio_ProcessNotes (0x4F8): per-record attach/detach + sound-param pass over
 * the bootup.uso sym1255 record table (count +0x2070, recs +0x2CFC stride 0xD0), through
 * its own typed alias D_345c0_27E24 (pinned 0; +0x204C/+0x2050 float scales). Each
 * record has a sub-block at +0x30 (s, held s0: b0 active, b4 mode, +0x14 obj, +0x18
 * pending obj, +0x1C 0x14-byte sound params, +0x30 state bits) and a flag word at +0xB0
 * (e, held s2: bit29, 2-bit mode at bits 20..19). Baked in-unit jals: gl_ref_0003D414,
 * gl_ref_0003BE70 (the param sink, given &buf); the float-returning cross-module call is
 * the gl_func_00000000_27E24f blank. NM 73.1 -> 96.8 (2026-10-14 agent-c run 63): the old
 * m2c graft (`g = &D + (s32)&D`, hand-written off += 0xD0) was rewritten as a plain
 * indexed loop over the typed global. Levers that each closed a block: held `s = &r->s`
 * / `e = &r->e` locals (s0/s2 bases); nested if/else so the call paths share the bottom
 * count reload and only the call-free exits `continue`; the joined active test as an
 * explicit `act` var assigned in each predecessor (path 1 forwards the stored 1 as
 * `andi v0,s5,0xff`); path-1 stores in order on, f3C, b0, b4 (24-way permutation probe);
 * `o->def` spelled per use (not a `d` local) so `o` colours a0; the bits/0x40 test as
 * `if (!A || !B) { act = s->b0; goto chk; } goto detach;` (bgez/bnez + nop + `b` shape);
 * `q = &s->snd` assigned BEFORE the ==1/==2 test (stays materialised `addiu v0,s0,28`);
 * `act = s->b4` for the >0 test (v0); the decl order with two unused trailing ints for
 * the 0x98 frame (buf at sp+0x64, v at sp+0x63, f at sp+0x5C).
 * Residual (~3.2%): the target holds &buf.b3 in s7 (`addiu s7,sp,103` in the preheader,
 * 3 stores `sb tN,0(s7)`, one more saved reg, t-reg ids shift by one) -- every C
 * spelling folds the address back to sp+103 (plain `pb = &buf.b3`, register, if(1)
 * barrier, ternary store); a guarded non-dominating def `if (count > 0) pb = ...` does
 * produce s7 but adds a spill + a second blez (93.6). Also: release blocks give `beq
 * a0,s3` (target `beq s3,a0`; comparing s->obj instead flips the reg to v0), and the
 * else arm keeps obj in a0 with o->b1 CSE'd (target v1 + a re-load in the bnezl slot).
 * 2026-10-23 run 139 policy fix: the old post-loop `if (act) {}` and `if (pad0) {}`
 * tested locals that could be uninitialised there; the one empty test left is on
 * act inside proc (always assigned on every path into proc). 96.91 -> 97.02 fuzzy,
 * 318 -> 316 words (target 318). */
/* Audio_ProcessNotes EXACT 2026-10-24 (agent-c run 141, 97.37 -> 100): OoT's
 * Audio_ProcessNotes (playback.c) in the older form: Audio_InitSampleState takes
 * (note, &attrs) (no sampleStates[] entry), the two disabling arms inside `out:` end
 * with `goto skip` instead of `continue` (the loop tail is shared), and the
 * combFilterGain copy precedes combFilterSize. Load-bearing: gAudioCtx as a TYPED
 * extern struct (gAudioContext_27E24; the `*(T *)&D` cast form emits the notes[i]
 * addu base-first), NoteSampleState bitField0 + bitField1 as one u32 bitfield run
 * (lw tests), the Stereo union copies (the held &sampleStateAttrs.stereo in s7 the
 * old NM could not produce), playbackState / sampleState pointer locals. */
typedef struct { u32 enabled : 1; u32 finished : 1; u32 muted : 1; u32 rest : 29; } gl_27E24_SeqPlayer;
typedef struct {
    char pad0[3]; u8 muteBehavior; u8 targetReverbVol; char pad5[4]; u8 bookOffset; char padA[2]; u8 gain; char padD[2]; u8 combFilterGain;
    char pad10[0x20 - 0x10]; u16 combFilterSize; char pad22[0x4C - 0x22]; gl_27E24_SeqPlayer *seqPlayer;
    char pad50[0xDC - 0x50]; s16 *filter; Stereo stereo;
} gl_27E24_Channel;
typedef struct gl_27E24_Layer {
    u8 enabled : 1; u8 finished : 1; u8 muted : 1; u8 continuousNotes : 1; u8 bit3 : 1; u8 ignoreDrumPan : 1; u8 bit1 : 1; u8 notePropertiesNeedInit : 1;
    Stereo stereo; char pad2[4]; u8 notePan; char pad7[0x2C - 7]; struct gl_27E24_Note *note; char pad30[0x40 - 0x30];
    f32 noteVelocity; f32 noteFreqScale; char pad48[0x50 - 0x48]; gl_27E24_Channel *channel;
} gl_27E24_Layer;
typedef struct { u8 reverbVol; u8 gain; u8 pan; Stereo stereo; f32 frequency; f32 velocity; char padC[4]; s16 *filter; u8 combFilterGain; char pad15; u16 combFilterSize; } gl_27E24_SampleStateAttrs;
typedef struct { u8 unk0 : 1; u8 hang : 1; u8 decay : 1; u8 release : 1; u8 state : 4; } gl_27E24_AdsrBits;
typedef struct { char pad0[0xC]; char *pool; } gl_27E24_ListItem;
typedef struct {
    u8 priority; char pad1[3]; u8 unk_04; char pad5[3]; f32 portamentoFreqScale; f32 vibratoFreqScale;
    struct gl_27E24_Layer *prevParentLayer; struct gl_27E24_Layer *parentLayer; struct gl_27E24_Layer *wantedParentLayer;
    NoteAttributes attributes;
    struct { union { gl_27E24_AdsrBits s; u8 asByte; } action; char pad1[0xB]; f32 fadeOutVel; } adsr;
    char pad40[0x80 - 0x40];
} gl_27E24_PlaybackState;
typedef struct {
    union {
        struct { u32 enabled : 1; u32 needsInit : 1; u32 finished : 1; u32 unused : 1; u32 stopLoop : 1; u32 hasTwoParts : 1; u32 isSyntheticWave : 1; u32 usesHeadsetPanEffects : 1; u32 rest : 24; } bitField0;
        struct { u32 b0 : 8; u32 reverbIndex : 3; u32 bookOffset : 2; u32 isSyntheticWave : 1; u32 hasTwoParts : 1; u32 useHaasEffect : 1; u32 rest : 16; } bitField1;
    } u;
} gl_27E24_SampleState;
typedef struct gl_27E24_Note {
    gl_27E24_ListItem listItem; char pad10[0x30 - 0x10];
    gl_27E24_PlaybackState playbackState;
    gl_27E24_SampleState sampleState;
    char padB4[0xD0 - 0xB4];
} gl_27E24_Note;
typedef struct { char pad[0x204C]; f32 resampleRate; f32 ticksPerUpdateInv; char pad2054[0x2070 - 0x2054]; s32 numNotes; char pad2074[0x2CFC - 0x2074]; gl_27E24_Note *notes; } gl_27E24_Ctx;
extern gl_27E24_Ctx gAudioContext_27E24;

#define gl_27E24_NO_LAYER ((gl_27E24_Layer *)(-1))
extern f32 gl_func_00000000_27E24f();
extern void gl_ref_0003BE70();
extern void gl_ref_0003D414();

void Audio_ProcessNotes(void) {
    s32 pad[2];
    NoteAttributes *attrs;
    gl_27E24_SampleState *sampleState2;
    gl_27E24_SampleState *sampleState;
    gl_27E24_Note *note;
    gl_27E24_PlaybackState *playbackState;
    gl_27E24_SampleStateAttrs sampleStateAttrs;
    u8 bookOffset;
    f32 scale;
    s32 i;

    for (i = 0; i < gAudioContext_27E24.numNotes; i++) {
        note = &gAudioContext_27E24.notes[i];
        playbackState = &note->playbackState;
        if (playbackState->parentLayer != gl_27E24_NO_LAYER) {
#ifdef PORT
            if (!AUDIO_IS_RELOCATED_PTR(playbackState->parentLayer)) {
#else
            if ((u32)playbackState->parentLayer < 0x7FFFFFFF) {
#endif
                continue;
            }

            if (note != playbackState->parentLayer->note && playbackState->unk_04 == 0) {
                playbackState->adsr.action.s.release = 1;
                playbackState->adsr.fadeOutVel = gAudioContext_27E24.ticksPerUpdateInv;
                playbackState->priority = 1;
                playbackState->unk_04 = 2;
                goto out;
            } else if (!playbackState->parentLayer->enabled && playbackState->unk_04 == 0 &&
                       playbackState->priority >= 1) {
            } else if (playbackState->parentLayer->channel->seqPlayer == NULL) {
                CALL(AudioSeq_SequenceChannelDisable)(playbackState->parentLayer->channel);
                playbackState->priority = 1;
                playbackState->unk_04 = 1;
                continue;
            } else if (playbackState->parentLayer->channel->seqPlayer->muted &&
                       (playbackState->parentLayer->channel->muteBehavior & 0x40)) {
            } else {
                goto out;
            }

            CALL(Audio_SeqLayerNoteRelease)(playbackState->parentLayer);
            CALL(Audio_AudioListRemove)(&note->listItem);
            gl_ref_0003D414(note->listItem.pool + 0x10, &note->listItem);
            playbackState->priority = 1;
            playbackState->unk_04 = 2;
        } else if (playbackState->unk_04 == 0 && playbackState->priority >= 1) {
            continue;
        }

    out:
        if (playbackState->priority != 0) {
            if (1) {}
            sampleState = &note->sampleState;
            if (playbackState->unk_04 >= 1 || sampleState->u.bitField0.finished) {
                if (playbackState->adsr.action.s.state == 0 || sampleState->u.bitField0.finished) {
                    if (playbackState->wantedParentLayer != gl_27E24_NO_LAYER) {
                        CALL(Audio_NoteDisable)(note);
                        if (playbackState->wantedParentLayer->channel != NULL) {
                            CALL(Audio_NoteInitForLayer)(note, playbackState->wantedParentLayer);
                            CALL(Audio_NoteVibratoInit)(note);
                            CALL(Audio_NotePortamentoInit)(note);
                            CALL(Audio_AudioListRemove)(&note->listItem);
                            CALL(AudioSeq_AudioListPushBack)(note->listItem.pool + 0x30, &note->listItem);
                            playbackState->wantedParentLayer = gl_27E24_NO_LAYER;
                        } else {
                            CALL(Audio_NoteDisable)(note);
                            CALL(Audio_AudioListRemove)(&note->listItem);
                            CALL(AudioSeq_AudioListPushBack)(note->listItem.pool, &note->listItem);
                            playbackState->wantedParentLayer = gl_27E24_NO_LAYER;
                            goto skip;
                        }
                    } else {
                        if (playbackState->parentLayer != gl_27E24_NO_LAYER) {
                            playbackState->parentLayer->bit1 = 1;
                        }
                        CALL(Audio_NoteDisable)(note);
                        CALL(Audio_AudioListRemove)(&note->listItem);
                        CALL(AudioSeq_AudioListPushBack)(note->listItem.pool, &note->listItem);
                        goto skip;
                    }
                }
            } else if (playbackState->adsr.action.s.state == 0) {
                if (playbackState->parentLayer != gl_27E24_NO_LAYER) {
                    playbackState->parentLayer->bit1 = 1;
                }
                CALL(Audio_NoteDisable)(note);
                CALL(Audio_AudioListRemove)(&note->listItem);
                CALL(AudioSeq_AudioListPushBack)(note->listItem.pool, &note->listItem);
                goto skip;
            }

            scale = XCALL(gl_func_00000000_27E24f, Audio_AdsrUpdate)(&playbackState->adsr);
            CALL(Audio_NoteVibratoUpdate)(note);
            attrs = &playbackState->attributes;
            if (playbackState->unk_04 == 1 || playbackState->unk_04 == 2) {
                sampleStateAttrs.frequency = attrs->freqScale;
                sampleStateAttrs.velocity = attrs->velocity;
                sampleStateAttrs.pan = attrs->pan;
                sampleStateAttrs.reverbVol = attrs->reverb;
                sampleStateAttrs.stereo = attrs->stereo;
                sampleStateAttrs.gain = attrs->gain;
                sampleStateAttrs.filter = attrs->filter;
                sampleStateAttrs.combFilterGain = attrs->combFilterGain;
                sampleStateAttrs.combFilterSize = attrs->combFilterSize;
                bookOffset = sampleState->u.bitField1.bookOffset;
            } else {
                gl_27E24_Layer *layer = playbackState->parentLayer;
                gl_27E24_Channel *channel = layer->channel;

                sampleStateAttrs.frequency = layer->noteFreqScale;
                sampleStateAttrs.velocity = layer->noteVelocity;
                sampleStateAttrs.pan = layer->notePan;
                if (layer->stereo.asByte == 0) {
                    sampleStateAttrs.stereo = channel->stereo;
                } else {
                    sampleStateAttrs.stereo = layer->stereo;
                }
                sampleStateAttrs.reverbVol = channel->targetReverbVol;
                sampleStateAttrs.gain = channel->gain;
                sampleStateAttrs.filter = channel->filter;
                sampleStateAttrs.combFilterGain = channel->combFilterGain;
                sampleStateAttrs.combFilterSize = channel->combFilterSize;
                bookOffset = channel->bookOffset & 0x7;

                if (channel->seqPlayer->muted && (channel->muteBehavior & 8)) {
                    sampleStateAttrs.frequency = 0.0f;
                    sampleStateAttrs.velocity = 0.0f;
                }
            }

            sampleStateAttrs.frequency *= playbackState->vibratoFreqScale * playbackState->portamentoFreqScale;
            sampleStateAttrs.frequency *= gAudioContext_27E24.resampleRate;
            sampleStateAttrs.velocity *= scale;
            gl_ref_0003BE70(note, &sampleStateAttrs);
            sampleState->u.bitField1.bookOffset = bookOffset;
        skip:;
        }
    }
}
#undef gl_27E24_NO_LAYER

/* Audio_GetInstrumentTunedSample: range-bucket lookup returning &rec[0]/[1]/[2]
 * (a0+8/+16/+24). splat mis-split the two later branch targets into
 * 00028334/00028350; merged here. EXACT 2026-10-14 (agent-c), 95.67 -> 100.
 * The long-standing "multi-def web XOR per-arm jr" cap (agent-h, 2026-07-15/17:
 * ternary, goto-end, 2-def, comma-carrier, if(1) probes) dissolves with the
 * plainest spelling: ONE result local assigned in an if / else-if / else
 * chain and a single `return r;`. That gives the 3-def web (a0+24 lands in
 * v1, `jr; or v0,v1,zero`) while uopt still tail-duplicates the jr into the
 * a0+8 and a0+16 arms (each def is the only use on its path -> v0 direct). */
typedef struct {
    char pad0;
    unsigned char lo;   /* 0x01 */
    unsigned char hi;   /* 0x02 */
    char pad3[5];
    char rec[3][8];     /* 0x08 */
} Gl2831CRange;
char *Audio_GetInstrumentTunedSample(Gl2831CRange *a0, int a1) {
    char *r;
    if (a1 < a0->lo) {
        r = a0->rec[0];
    } else if (a1 <= a0->hi) {
        r = a0->rec[1];
    } else {
        r = a0->rec[2];
    }
    return r;
}

// Audio_GetInstrumentInner -- registry handle resolve, byte-+0 sub-count variant
// (0xD4 / 53 words). BYTE-EXACT 2026-10-14 (85.47 -> 100). Sibling of
// Audio_GetSoundEffect / Audio_GetDrum (see
// docs/IDO_CODEGEN.md#one-arg-lookup-a2-param-copy-28510), but here the
// jal-0 lookup DOES take (a0, a1): the a1 param stays in a1 (no a2 copy,
// `sw ra` in the 0xFF-check bne delay). a0 == 0xFF -> 0; lookup miss ->
// selection word &D+0x2158 = a0 + 0x10000000; a1 >= rec->b0 -> 0x3000000
// class; else v = rec->tbl[a1] (tbl at +0x8, no KSEG0 check), storing the
// 0x1000000 class when zero. The explicit `return v;` inside the zero arm
// is load-bearing: it gives the duplicated `or v0,v1,zero` (b-delay + join);
// a single trailing return shares one `or v0,v1` in the bnez delay.
typedef struct {
    unsigned char b0;  /* +0x0 sub-count */
    unsigned char b1;
    unsigned short h2;
    int x4;
    int *tbl;  /* +0x8 */
    int xC;
    int x10;
} gl_28358_Rec;
extern int gl_func_00000000();
extern int D_00000000;
int Audio_GetInstrumentInner(int a0, int a1) {
    int r;
    gl_28358_Rec *rec;
    int v;
    if (a0 == 0xFF) {
        return 0;
    }
    r = CALL(AudioLoad_IsFontLoadComplete)(a0, a1);
    if (r == 0) {
        *(int *)((char *)&D_00000000 + 0x2158) = a0 + 0x10000000;
        return 0;
    }
    rec = (gl_28358_Rec *)(*(int *)((char *)&D_00000000 + 0x2030) + a0 * 0x14);
    if (a1 >= rec->b0) {
        *(int *)((char *)&D_00000000 + 0x2158) = (a0 << 8) + a1 + 0x3000000;
        return 0;
    }
    v = rec->tbl[a1];
    if (v == 0) {
        *(int *)((char *)&D_00000000 + 0x2158) = (a0 << 8) + a1 + 0x1000000;
        return v;
    }
    return v;
}

// Audio_GetDrum -- registry handle resolve, byte-+1 sub-count variant
// (0xE4 / 57 words). BYTE-EXACT 2026-10-14 (88.25 -> 100). Sibling of
// Audio_GetSoundEffect (same recipe, see
// docs/IDO_CODEGEN.md#one-arg-lookup-a2-param-copy-28510): a0 == 0xFF -> 0;
// lookup(a0) miss -> selection word &D+0x2158 = a0 + 0x10000000; a1 >= rec->b1
// -> 0x4000000 class; rec->tbl not a KSEG0 pointer -> 0; else return
// rec->tbl[a1], storing the 0x5000000 class first when it is zero.
// The old 88.25 draft's "ra-save ordering + regalloc" residual was the
// lookup being called with (a0, a1): it takes ONLY a0 (a1 param -> a2).
typedef struct {
    unsigned char b0;
    unsigned char b1;  /* +0x1 sub-count */
    unsigned short h2;
    int x4;
    int x8;
    int *tbl;  /* +0xC */
    int x10;
} gl_2842C_Rec;
extern int gl_func_00000000();
extern int D_00000000;
int Audio_GetDrum(int a0, int a1) {
    int r;
    gl_2842C_Rec *rec;
    int v;
    if (a0 == 0xFF) {
        return 0;
    }
    r = CALL(AudioLoad_IsFontLoadComplete)(a0);
    if (r == 0) {
        *(int *)((char *)&D_00000000 + 0x2158) = a0 + 0x10000000;
        return 0;
    }
    rec = (gl_2842C_Rec *)(*(int *)((char *)&D_00000000 + 0x2030) + a0 * 0x14);
    if (a1 >= rec->b1) {
        *(int *)((char *)&D_00000000 + 0x2158) = (a0 << 8) + a1 + 0x4000000;
        return 0;
    }
#ifdef PORT
    if (!AUDIO_IS_RELOCATED_PTR(rec->tbl)) {
#else
    if ((unsigned int)rec->tbl < 0x80000000U) {
#endif
        return 0;
    }
    v = rec->tbl[a1];
    if (v == 0) {
        *(int *)((char *)&D_00000000 + 0x2158) = (a0 << 8) + a1 + 0x5000000;
    }
    return v;
}

// Audio_GetSoundEffect -- registry handle resolve, halfword sub-count variant
// (0xF4 / 61 words). BYTE-EXACT 2026-10-14 (89.75 -> 100). Third sibling of
// Audio_GetInstrumentInner / Audio_GetDrum: a0 == 0xFF -> 0; lookup(a0) miss ->
// selection word &D+0x2158 = a0 + 0x10000000; a1 >= rec->h4 -> 0x4000000
// class; rec->tbl not a KSEG0 pointer -> 0; else the 8-byte entry &tbl[a1]
// is returned if its first word is non-zero (NULL entry -> 0x5000000 class).
// Two levers (see docs/IDO_CODEGEN.md#one-arg-lookup-a2-param-copy-28510):
//  - the jal-0 lookup takes ONLY a0. With (a0, a1) the a1 param stays in a1;
//    with one arg uopt colours it to a2 (`or a2,a1,zero` in the 0xFF-check
//    bne delay, so `sw ra` moves up to word 2, and the home spill/reload is
//    `sw/lw a2,0x1C(sp)`).
//  - `&rec->tbl[a1]` through a typed record view gives the base-first
//    `addu v1,a1,t3`; flat `base + a1 * 8`, `a1 * 8 + base`, `<< 3`,
//    char*/int*/E8* locals all give `addu v1,t3,a1`.
// Tail: `if (*e == 0) return 0; return e;` = `or v0,v1; bnez t7; b; li v0,0`.
typedef struct {
    unsigned char b0;
    unsigned char b1;
    unsigned short h2;
    unsigned short h4;  /* +0x4 sub-count */
    unsigned short h6;
    int x8;
    int xC;
    struct { int w0; int w1; } *tbl;  /* +0x10 */
} gl_28510_Rec;
extern int gl_func_00000000();
extern int D_00000000;
int Audio_GetSoundEffect(int a0, int a1) {
    int r;
    gl_28510_Rec *rec;
    int *e;
    if (a0 == 0xFF) {
        return 0;
    }
    r = CALL(AudioLoad_IsFontLoadComplete)(a0);
    if (r == 0) {
        *(int *)((char *)&D_00000000 + 0x2158) = a0 + 0x10000000;
        return 0;
    }
    rec = (gl_28510_Rec *)(*(int *)((char *)&D_00000000 + 0x2030) + a0 * 0x14);
    if (a1 >= rec->h4) {
        *(int *)((char *)&D_00000000 + 0x2158) = (a0 << 8) + a1 + 0x4000000;
        return 0;
    }
#ifdef PORT
    if (!AUDIO_IS_RELOCATED_PTR(rec->tbl)) {
#else
    if ((unsigned int)rec->tbl < 0x80000000U) {
#endif
        return 0;
    }
    e = (int *)&rec->tbl[a1];
    if (e == 0) {
        *(int *)((char *)&D_00000000 + 0x2158) = (a0 << 8) + a1 + 0x5000000;
    }
    if (*e == 0) {
        return 0;
    }
    return (int)e;
}

// Audio_SeqLayerDecayRelease — STRUCTURAL PASS (0x268 / 154 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). An object detach / relink manager.
//
// 2026-06-02 FULL DECODE 15.2->74.9% (+59.7pp). 2026-07-18 REDECODE
// 74.9->93.9% (+19.0pp): fixed four decode errors vs hand-disasm —
// (1) the validation/early-return chain is on the obj != owner->0x44
// path (beql a0,v0 jumps to MAIN when equal; old body had it inverted);
// (2) the &0xF==6 nibble test reads owner->0x60 (NOT tag) and jumps to
// the CALLS block, it does not return; (3) the tail CALLS block is
// gated on tag==6 only: placeholder(owner) then gl_func_0003D414(
// *(owner+0xC)+0x10) — reached from BOTH the tag==7 and tag!=7 paths;
// (4) node->0x8D is lbu (unsigned) + (float)(int) cast (plain cvt.s.w,
// no u32 fixup). tag==7 sets 0x10|0x34=2, tag!=7 sets 0x20|0x34=1 +
// FP table &D+0x2CF8[obj->0x18 ? obj->0x18 : node->0x8C] -> owner->0x6C
// and owner->0x70 * (u8)node->0x8D * (1/256) -> owner->0x64.
// Levers that landed: owner assigned from CSE'd re-read of the test
// expression (keeps the move a1,v0 live-range copy); node2 = second
// *(obj+0x50) load CSE'd into the a2->reg copy; volatile test read of
// obj->1 (breaks the global CSE so the then-branch reloads, matching
// the 3-load shape); dst hoisted above the nibble-if (defeats addiu
// offset-folding); *obj &= ~8 compound RMW (temp regs, not a var).
// Now 154/154 words, all opcodes+structure byte-shape exact.
// Residual 6.1% = a single regalloc ROTATION: target colors dst=v0,
// node2=v1, -1=a3, 6=t0; build colors dst=v1, node2=a3, -1=t0, 6=t1
// (one slot shifted; v0 stays unused mid-body) + downstream temp
// renumbering. decl-order, register-hint, t-var-elimination probed —
// rotation immune. Classic coloring-search cap class; uoptlist dump
// would be the next systematic step.
//
//   void Audio_SeqLayerDecayRelease(O *obj, A *a1) {
//     if (obj == (O*)-1) return;                         // null sentinel
//     byte fl = obj->b_0;
//     if (obj->w_2C == 0) return;                         // not linked
//     obj->b_0 = fl & ~0x08;                               // clear bit3
//     int nx = obj->w_48;                                  // next link
//     if (nx != a1) ...                                     // relink:
//     obj->w_48 = -1;                                       //  unlink
//     int p = a1->w_44;                                     //  patch
//     ...                                                    //  prev
//     byte st = obj->b_60;
//     float g = *(float*)(&D_0 + 0x2050);                   // global
//     obj->b_60 = st | 0x10;                                 // set bit4
//   }
//
// Struct-typing reference: detaches object `obj` from a linked
//   structure. obj fields: byte +0 a flag set (bit3 = linked/active,
//   cleared on detach), word +0x2C a parent/owner pointer (zero ==
//   already detached, early return), word +0x48 the next-link pointer
//   (set to -1 to unlink), byte +0x60 a status flag set (bit4 set to
//   mark detached/dirty). `a1` is the neighbour node whose word +0x44
//   back-link is patched during the splice. &D_0+0x2050 is a global
//   float constant referenced in the body. The -1 value is the null/
//   end-of-list sentinel (consistent with the other game_libs
//   linked-structure helpers). The unlink/detach entry of the
//   game_libs object subsystem (counterpart to the Audio_NoteInit
//   pull-and-apply link op).
// Caps (DEFERRED): raw-word USO + linked-structure splice + FP global
//   load — byte-match needs USO mnemonic disasm. Real-C STRUCTURAL
//   body below per the analysis (placeholder calls / fields).
//   Byte-match deferred. Name pre-checked: no extern reuse.
/* Audio_SeqLayerDecayRelease EXACT 2026-10-23 (agent-c run 141, 93.34 -> 100): OoT's
 * Audio_SeqLayerDecayRelease (playback.c) in the older form without the filterBuf
 * copy (attrs->filter = channel->filter directly; combFilterSize before
 * combFilterGain). Load-bearing: the Stereo union type for layer / channel / attrs
 * stereo (the 1-byte union copies re-read layer->stereo, which the old NM faked with a
 * volatile read); NoteSampleState bitField0 with `volatile u8 enabled` as in OoT;
 * ADSR states DECAY = 6 / RELEASE = 7; 256.0f is an lui/mtc1 immediate (no rodata).
 * Offsets: note playbackState at +0x30 (prev / parent / wanted layer +0x40..0x48,
 * attributes +0x4C, adsr action +0x60, sustain +0x64, fadeOutVel +0x6C, current
 * +0x70), ticksPerUpdateInv 0x2050, adsrDecayTable 0x2CF8. */
typedef struct { u32 enabled : 1; u32 finished : 1; u32 muted : 1; u32 rest : 29; } gl_28604_SeqPlayer;
typedef struct { u8 unk0 : 1; u8 hang : 1; u8 decay : 1; u8 release : 1; u8 state : 4; } gl_28604_AdsrBits;
typedef struct {
    char pad0[3]; u8 muteBehavior; u8 targetReverbVol; char pad5; u8 someOtherPriority; char pad7[0xC - 7];
    u8 gain; char padD[2]; u8 combFilterGain; char pad10[0x20 - 0x10]; u16 combFilterSize;
    char pad22[0x4C - 0x22]; gl_28604_SeqPlayer *seqPlayer; char pad50[0x8C - 0x50];
    u8 adsrDecayIndex; u8 adsrSustain; char pad8e[0xDC - 0x8E]; s16 *filter; Stereo stereo;
} gl_28604_Channel;
typedef struct gl_28604_Layer {
    u8 bits0; Stereo stereo; char pad2[4]; u8 notePan; char pad7[0x18 - 7]; u8 adsrDecayIndex;
    char pad19[0x2C - 0x19]; struct gl_28604_Note *note; char pad30[0x40 - 0x30];
    f32 noteVelocity; f32 noteFreqScale; char pad48[0x50 - 0x48]; gl_28604_Channel *channel;
} gl_28604_Layer;
typedef struct gl_28604_Note {
    char pad0[0xC]; char *pool; char pad10[0x30 - 0x10];
    u8 priority; char pad31[3]; u8 unk_04; char pad35[0x40 - 0x35];
    gl_28604_Layer *prevParentLayer; gl_28604_Layer *parentLayer; gl_28604_Layer *wantedParentLayer;
    NoteAttributes attributes;
    union { gl_28604_AdsrBits s; u8 asByte; } action; char pad61[3]; f32 sustain; char pad68[4]; f32 fadeOutVel; f32 current;
    char pad74[0xB0 - 0x74];
    struct { volatile u8 enabled : 1; u8 needsInit : 1; u8 finished : 1; u8 rest : 5; } bitField0;
} gl_28604_Note;
#define gl_28604_gAudioCtx (*(AudioContext *)&gAudioContext)
#define gl_28604_NO_LAYER ((gl_28604_Layer *)(-1))

void Audio_SeqLayerDecayRelease(gl_28604_Layer *layer, s32 target) {
    gl_28604_Note *note;
    NoteAttributes *attrs;
    gl_28604_Channel *channel;

    if (layer == gl_28604_NO_LAYER) {
        return;
    }

#ifdef PORT
    layer->bits0 &= ~AUDIO_FLAGBIT(4); /* SequenceLayer.bit3 */
#else
    layer->bits0 &= ~8;
#endif

    if (layer->note == NULL) {
        return;
    }

    note = layer->note;
    attrs = &note->attributes;

    if (note->wantedParentLayer == layer) {
        note->wantedParentLayer = gl_28604_NO_LAYER;
    }

    if (note->parentLayer != layer) {
        if (note->parentLayer == gl_28604_NO_LAYER && note->wantedParentLayer == gl_28604_NO_LAYER &&
            note->prevParentLayer == layer && target != 6) {
            note->fadeOutVel = gl_28604_gAudioCtx.ticksPerUpdateInv;
            note->action.s.release = 1;
        }
        return;
    }

    if (note->action.s.state != 6) {
        attrs->freqScale = layer->noteFreqScale;
        attrs->velocity = layer->noteVelocity;
        attrs->pan = layer->notePan;

        if (layer->channel != NULL) {
            channel = layer->channel;
            attrs->reverb = channel->targetReverbVol;
            attrs->gain = channel->gain;
            attrs->filter = channel->filter;
            attrs->combFilterSize = channel->combFilterSize;
            attrs->combFilterGain = channel->combFilterGain;
            if (channel->seqPlayer->muted && (channel->muteBehavior & 8)) {
                note->bitField0.finished = 1;
            }

            if (layer->stereo.asByte == 0) {
                attrs->stereo = channel->stereo;
            } else {
                attrs->stereo = layer->stereo;
            }
            note->priority = channel->someOtherPriority;
        } else {
            attrs->stereo = layer->stereo;
            note->priority = 1;
        }

        note->prevParentLayer = note->parentLayer;
        note->parentLayer = gl_28604_NO_LAYER;
        if (target == 7) {
            note->fadeOutVel = gl_28604_gAudioCtx.ticksPerUpdateInv;
            note->action.s.release = 1;
            note->unk_04 = 2;
        } else {
            note->unk_04 = 1;
            note->action.s.decay = 1;
            if (layer->adsrDecayIndex == 0) {
                note->fadeOutVel = gl_28604_gAudioCtx.adsrDecayTable[layer->channel->adsrDecayIndex];
            } else {
                note->fadeOutVel = gl_28604_gAudioCtx.adsrDecayTable[layer->adsrDecayIndex];
            }
            note->sustain = ((f32)(s32)(layer->channel->adsrSustain) * note->current) / 256.0f;
        }
    }

    if (target == 6) {
        CALL(Audio_AudioListRemove)(note);
        gl_func_0003D414(note->pool + 0x10, note);
    }
}
#undef gl_28604_gAudioCtx
#undef gl_28604_NO_LAYER

extern int gl_ref_0003CC70();
int Audio_SeqLayerNoteDecay(int a0) {
    return gl_ref_0003CC70(a0, 6);
}

// Audio_SeqLayerNoteRelease — STRUCTURAL PASS (0x124 / 73 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 2-jr USO bundle
// (named fn + 1 trailing FP helper) — deferred USO re-split. The
// named leading fn (~6 words) is a tiny tail-call thunk.
//
//   void Audio_SeqLayerNoteRelease(int a0) {
//     (*op)(a0, 7);                                     // jal 0x3CC70
//   }                                                     //  (0x0C00F31C)
//
// Struct-typing reference: the named leading fn forwards its caller
//   arg plus the constant 7 to the fixed USO-relocated routine
//   0x0C00F31C (≈0x3CC70) — a one-line "do operation #7" wrapper. The
//   trailing bundled body is an FP clamp/interpolation helper: it
//   clamps a count arg to a max of 0x80, reads float fields a1->0x28
//   / a1->0x30 and byte a1->0x20, pulls a float constant from
//   &D_0+0xFD4, and runs single-precision compares/mul/add
//   (c.lt.s / mul.s / add.s) to produce a clamped interpolated value
//   written back at a1->0xC0 — a typical parameter-easing leaf, left
//   for the deferred USO re-split.
// Caps (DEFERRED): raw-word USO + jal-0 USO-reloc to 0x3CC70/op=7 —
//   byte-match needs USO mnemonic disasm + reloc-pad jal infra.
//   STALE 2-jr-bundle comment: .s is 0x20 / 8 words single fn (the
//   FP helper now lives elsewhere). Real-C STRUCTURAL body below per
//   the analysis: tail-call thunk forwarding (a0, 7). Byte-match
//   deferred. Name pre-checked: no extern reuse.
extern int gl_ref_0003CC70();
void Audio_SeqLayerNoteRelease(int a0) {
    gl_ref_0003CC70(a0, 7);
}

/* Audio_BuildSyntheticWave: 65-insn FP threshold-classifier (fresh decode 2026-05-28,
 * mnemonic disasm — m2c can't read raw-.word USO). Clamps a2 to >=128, computes a
 * weight f2 from a1->0x30 (scaled by a1->0x28+1 when a1->0x20!=0 && a1->0x28>0),
 * classifies it against 3 thresholds in the D[] float table at +0xFD4.. → tier
 * v1 (0/1/2/3) with a per-tier multiplier, writes back a1->0x30 *= multiplier,
 * stores a2 and v1 as bytes to a0->0x31/0x32, and a0->0xC0 =
 * D_table[a2] + (v1<<7). Returns v1. 75.08 -> 99.92 (2026-05-31): the 7 FP
 * threshold consts (&D+0xFD4..0xFEC) AND the D_table base now use DISTINCT
 * externs (kRo_Audio_BuildSyntheticWave_FD4.. + D_tbl_288ac in undefined_syms_auto.txt) so each lwc1
 * re-materializes its own `lui at` instead of CSE'ing the base into one reg —
 * the comment's own "separate per-threshold symbols" hypothesis was right; the
 * distinct-extern lever busts it (+24.6pp). The `f12+1.0f` scale named into a
 * local `float s` fixed the mul.s ft operand (+0.07pp). RESIDUAL (1 insn, cap):
 * `mul.s $f2,$f0,$f8` vs target `$f2,$f2,$f8` — f0 and f2 hold the SAME value
 * (f2=f0 init), and IDO uses the live original f0 as fs where the target reuses
 * the f2 copy; a register-aliasing choice not C-drivable (the lwc1 `,0(at)` vs
 * `,4052(at)` and branch-address diffs are reloc-blind/position, already matched).
 * Real wrap (correct logic); stays NM.
 *
 * 2026-06-01 re-confirmed + extra levers ruled out. The target loads a1->0x30
 * exactly ONCE (`lwc1 f0,0x30(a1)` @0x288C0), keeping f0 as the long-lived
 * "original" through the final `f4 = f0 * f2`; f2 is the short-lived working
 * copy (`f2 = f0`). So `f2 = f2 * s` value-numbers f2's source to the live f0
 * (build `mul.s f2,f0,f8`) where the target re-reads the f2 copy
 * (`mul.s f2,f2,f8`). Do NOT retry: (a) independent double-load of a1->0x30
 * for the working copy — target single-loads, a 2nd lwc1 diverges; (b) f0/f2
 * role-swap / rename — pure relabel, IDO allocates by live-range so f0 stays
 * the long-lived reg; (c) `s * f2` operand swap — value-numbering still pulls
 * f0. Live-range-bound FP value-numbering, irreducible from C. */
extern float kRo_Audio_BuildSyntheticWave_FD4, kRo_Audio_BuildSyntheticWave_FD8, kRo_Audio_BuildSyntheticWave_FDC, kRo_Audio_BuildSyntheticWave_FE0, kRo_Audio_BuildSyntheticWave_FE4, kRo_Audio_BuildSyntheticWave_FE8, kRo_Audio_BuildSyntheticWave_FEC;
extern char D_tbl_288ac;
/* 288AC TRUE GATE (2026-06-10 byte-diff with reloc awareness): the
 * lwc1-displacement "diffs" are unresolved-reloc artifacts (the
 * individual D_00000FDx externs resolve correctly at link); the SOLE
 * real diff is mul.s $f2,$f2,$f8 (target) vs $f2,$f0,$f8 (build) --
 * IDO copy-propagates f0 into the scale-mul (f2==f0 at that point).
 * Probed: fresh-load (98.77, dup lwc1), copy-inversion (99.15, web
 * shift) -- both worse than the 99.92 baseline. The original blocked
 * propagation by an unknown structure; single-operand copy-prop gate.
 */
int Audio_BuildSyntheticWave(char *a0, char *a1, int a2)
{
  float f0;
  float f2;
  float f4;
  int v1 = 0;
  if (a2 < 128)
  {
    a2 = 128;
  }
  f0 = *((float *) (a1 + 0x30));
  f2 = f0;
  if ((*((unsigned char *) (a1 + 0x20))) != 0)
  {
    float f12 = *((float *) (a1 + 0x28));
    if (f12 > 0.0f)
    {
      float s = f12 + 1.0f;
      f0 = *((float *) (a1 + 0x30));
      f2 = f2 * s;
    }
  }
  if (f2 < kRo_Audio_BuildSyntheticWave_FD4)
  {
    v1 = 0;
    f2 = kRo_Audio_BuildSyntheticWave_FD8;
  }
  else
    if (f2 < kRo_Audio_BuildSyntheticWave_FDC)
  {
    v1 = 1;
    f2 = kRo_Audio_BuildSyntheticWave_FE0;
  }
  else
    if (f2 < kRo_Audio_BuildSyntheticWave_FE4)
  {
    v1 = 2;
    f2 = kRo_Audio_BuildSyntheticWave_FE8;
  }
  else
  {
    v1 = 3;
    f2 = kRo_Audio_BuildSyntheticWave_FEC;
  }
  f4 = f0 * f2;
  *((float *) (a1 + 0x30)) = f4;
  a0[0x31] = (char) a2;
  a0[0x32] = (char) v1;
  *((int *) (a0 + 0xC0)) = (*((int *) ((((char *) (&D_tbl_288ac)) + (a2 * 4)) - (0x200 & 0xFFFF)))) + (v1 << 7);
  return v1;
}


/* Audio_InitSyntheticWave: 22-insn. sel = a1->u8[2]; if (sel==255) sel =
 * (s16)(*(int**)(a1+0x50))->[0x24]; v1 = a0->u8[0x32];
 * rv = gl_func_0003CF18(a0, a1, sel);   // jal in-segment 0x3CF18
 * if (rv != v1) a0->u8[0xB6] = (rv << 2) + v1;  (bnel sel,255). */
extern int gl_func_0003CF18();
/* sel = a1->u8[2]; if (sel==255) sel = (s16)(*(int**)(a1+0x50))->[0x24];
 * v1 = a0->u8[0x32]; rv = gl_func_0003CF18(a0,a1,sel);
 * if (rv != v1) a0->u8[0xB6] = (rv<<2)+v1. Byte-exact: declaring v1 FIRST
 * places its spill at sp+0x1C (first-declared = highest slot) to match. */
/* OoT's body: v1 = harmonicIndex (sampleCountIndex), rv = Audio_BuildSyntheticWave's result. */
void Audio_InitSyntheticWave(Note *note, SequenceLayer *layer) {
    int v1;
    int rv;
    int sel = layer->instOrWave;
    if (sel == 255) {
        sel = layer->channel->instOrWave;
    }
    v1 = note->playbackState.harmonicIndex;
    rv = gl_func_0003CF18(note, layer, sel);
    if (rv != v1) {
        note->sampleState.harmonicIndexCurAndPrev = (rv << 2) + v1;
    }
}

/* Audio_InitNoteList: 4-insn self-linked-list init. */
void Audio_InitNoteList(AudioListItem *list) {
    list->prev = list;
    list->next = list;
    list->u.value = NULL;
}

/* Audio_InitNoteLists: 20-insn 4-call init wrapper for 4 contiguous 0x10-byte
 * blocks. Calls gl_func_0003D074 (alt-entry inside fs_gdlWriteInt_0003D068 at +0xC)
 * on each block, then sets each block's [0xC] field to self-reference (= a0).
 * Byte-exact: 4 jals resolve to gl_func_0003D074 (0x3D074). */
extern void gl_func_0003D074();
void Audio_InitNoteLists(NotePool *pool) {
    gl_func_0003D074(&pool->disabled); /* Audio_InitNoteList */
    gl_func_0003D074(&pool->decaying);
    gl_func_0003D074(&pool->releasing);
    gl_func_0003D074(&pool->active);
    pool->disabled.pool = pool;
    pool->decaying.pool = pool;
    pool->releasing.pool = pool;
    pool->active.pool = pool;
}

/* Audio_InitNoteFreeList (OoT's): Audio_InitNoteLists(&noteFreeLists), then every Note of
 * notes[numNotes] gets listItem.u.value = itself, listItem.prev = NULL and is pushed onto
 * noteFreeLists.disabled. The body is in the donor (C++ operand order). */
/* EXACT via an IDO 7.1 NCC (C++) donor: src/game_libs/game_libs_ncc_28A68.cpp,
 * REPLACE_FUNC_BODY-spliced over this placeholder (agent-c run 119). */
void Audio_InitNoteFreeList(void) {
}

// Audio_NotePoolClear — STRUCTURAL PASS (0x160 / 88 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A 4-way mode dispatcher over parallel descriptor tables.
//
//   void Audio_NotePoolClear(O *obj, …, int mode) {  // mode passed on stack
//     D *t0 = &D_53A8, *t1 = &D_5398;
//     D *t2 = &D_5388, *t3 = &D_5378;                     // 4 tables
//     void *sub;
//     switch (mode) {
//       case 0:  sub = obj;        break;                 // +0x00
//       case 1:  sub = obj + 0x10; break;
//       case 2:  sub = obj + 0x20; break;
//       case 3:  sub = obj + 0x30; break;
//       default: sub = obj + 0x..; break;
//     }
//     ... register `sub` against the mode-selected &D_53xx table ...
//   }
//
// Struct-typing reference: routes by a stack-passed `mode` (0..4)
//   onto one of four parallel fixed descriptor blobs in the &D_53xx
//   pool — &D_53A8 / &D_5398 / &D_5388 / &D_5378 (the same auxiliary
//   descriptor/fn-ptr pool AudioHeap_DiscardFont / Audio_InitNoteFreeList use) —
//   and a matching object sub-structure at obj + 0x00 / 0x10 / 0x20 /
//   0x30 (parallel 0x10-stride sub-blocks). It then registers/binds
//   the selected sub-block with the selected table. A per-channel
//   binding dispatcher in the game_libs subsystem (four logical
//   channels sharing one object, one descriptor table each).
// Caps (DEFERRED): raw-word USO + 4-way mode switch over parallel
//   tables — byte-match needs USO mnemonic disasm. Real-C STRUCTURAL
//   body below per the analysis (placeholder calls / fields).
//   Byte-match deferred. Name pre-checked: no extern reuse.
/* Audio_NotePoolClear EXACT 2026-10-24 (agent-c run 141, 73.52 -> 100): OoT's
 * Audio_NotePoolClear (playback.c) verbatim, with gAudioCtx as a typed extern
 * (noteFreeLists at +0x5378). The run-140 residual (the four list addresses hoisted
 * before the loop) was the `*(T *)&D` / char-arithmetic spelling. */
typedef struct gl_28B0C_ListItem { struct gl_28B0C_ListItem *prev; struct gl_28B0C_ListItem *next; void *u; void *pool; } gl_28B0C_ListItem;
typedef struct { gl_28B0C_ListItem disabled; gl_28B0C_ListItem decaying; gl_28B0C_ListItem releasing; gl_28B0C_ListItem active; } gl_28B0C_NotePool;
typedef struct { char pad[0x5378]; gl_28B0C_NotePool noteFreeLists; } gl_28B0C_Ctx;
extern gl_28B0C_Ctx gAudioContext_28B0C;

void Audio_NotePoolClear(gl_28B0C_NotePool *pool) {
    s32 i;
    gl_28B0C_ListItem *source;
    gl_28B0C_ListItem *cur;
    gl_28B0C_ListItem *dest;

    for (i = 0; i < 4; i++) {
        switch (i) {
            case 0:
                source = &pool->disabled;
                dest = &gAudioContext_28B0C.noteFreeLists.disabled;
                break;
            case 1:
                source = &pool->decaying;
                dest = &gAudioContext_28B0C.noteFreeLists.decaying;
                break;
            case 2:
                source = &pool->releasing;
                dest = &gAudioContext_28B0C.noteFreeLists.releasing;
                break;
            case 3:
                source = &pool->active;
                dest = &gAudioContext_28B0C.noteFreeLists.active;
                break;
        }

        while (1) {
            cur = source->next;
            if (cur == source || cur == NULL) {
                break;
            }
            CALL(Audio_AudioListRemove)(cur);
            CALL(AudioSeq_AudioListPushBack)(dest, cur);
        }
    }
}

// Audio_NotePoolFill — four-template drain: gl(a0); for mode s4 = 0..3 pick
// tmpl = &D+0x5378+s4*16 and dst = a0+s4*16, then a shared counter s0 drains
// gl(tmpl) -> v (stop on 0) into gl(dst, v) while s0 < n. s1/s2 are
// maybe-uninitialised (no default case) so uopt homes them and loads/stores
// them around the loop; their home slots (0x48/0x44) follow the named-local
// decl order (s5, g, s4, s1, s2, s0), see docs/IDO_CODEGEN.md
// #feedback-ido-named-local-count-frame.
extern int gl_func_00000000();
void Audio_NotePoolFill(int a0, int n) {
    char *s5 = (char *)a0;
    char *g = (char *)&D_00000000;
    int s4;
    char *s1, *s2;
    int s0;

    CALL(Audio_NotePoolClear)(a0);
    s4 = 0;
    s0 = 0;
    while (s0 < n) {
        if (s4 == 4) return;
        switch (s4) {
        case 0: s1 = g + 21368; s2 = s5; break;
        case 1: s1 = g + 21384; s2 = s5 + 16; break;
        case 2: s1 = g + 21400; s2 = s5 + 32; break;
        case 3: s1 = g + 21416; s2 = s5 + 48; break;
        }
        while (s0 < n) {
            int v = CALL(AudioSeq_AudioListPopBack)(s1);
            if (v == 0) break;
            CALL(AudioSeq_AudioListPushBack)(s2, v);
            s0++;
        }
        s4++;
    }
}

void Audio_AudioListPushFront(int *a0, int *a1) {
    if (*a1 != 0) {
        return;
    }
    *a1 = (int)a0;
    a1[1] = a0[1];
    *(int *)a0[1] = (int)a1;
    a0[1] = (int)a1;
    a0[2] = a0[2] + 1;
    a1[3] = a0[3];
}

void Audio_AudioListRemove(int **a0) {
    int *p = a0[0];
    if (p != 0) {
        p[1] = (int)a0[1];
        *(int **)a0[1] = a0[0];
        a0[0] = 0;
    }
}

/* Audio_FindNodeWithPrioLessThan: BYTE-EXACT 2026-09-05 (agent-c) after a FOUR-symbol
 * boundary merge. The former "game_libs_func_00028E28" (17w, no prologue, $v0
 * live at entry), "28E6C" (8w, first word = dup of 28E14's `bnel v1,zero` delay
 * slot at 0x28E5C, branch target 0x28E70 = 28E6C+4) and "28E8C" (`jr ra; nop`,
 * "matched" as an empty void fn with an episode) were all pieces of THIS
 * function: 28E14's `bne v0,a0` at 0x28E18 lands on 28E28, and 28E6C's final
 * `bnez at,+3` at 0x28E7C lands on 28E8C = the `return obj` block. IDO's
 * branch-likely dup-first-insn idiom (loop back-edge `bnel v0,a0,+4` at 0x28E54
 * and the null-check `bnel v1,zero` at 0x28E5C) made generate-uso-asm cut at
 * every early `jr ra`. The two "leaf-branch-past-end CAP" notes were wrong.
 * See docs/MATCHING_WORKFLOW.md
 * #feedback-beql-next-symbol-plus-4-is-mis-split-branch-likely-block.
 *
 * Semantics: walk the circular list from head->next; `pos` follows `cur` while
 * pos->obj->prio >= cur->obj->prio (i.e. stops at the first node followed by a
 * strictly higher prio). Return pos->obj if its prio < lim, else NULL.
 * Shape keys: `while (cur != head)` (guard + rotated bottom test, both emitted),
 * `pos = cur` before the loop (lands in the guard's delay slot), the compare
 * is against CUR's obj (NOT head's -- head's would be hoisted as invariant),
 * null-arm-first `if (pos == 0) return 0;` (inline null epilogue + forward
 * bnel), and the final test as `if (obj->prio >= lim) return 0; return obj;`
 * (hoists `move v0,a0` above the bnez, trailing `jr ra; nop`). */
typedef struct PrioObj28E14 { char pad_0[0x30]; unsigned char prio; } PrioObj28E14;
typedef struct PrioNode28E14 {
    int w_0;
    struct PrioNode28E14 *next;
    PrioObj28E14 *obj;
} PrioNode28E14;

PrioObj28E14 *Audio_FindNodeWithPrioLessThan(PrioNode28E14 *head, int lim) {
    PrioNode28E14 *cur = head->next;
    PrioNode28E14 *pos;
    PrioObj28E14 *obj;
    if (cur == head) {
        return 0;
    }
    pos = cur;
    while (cur != head) {
        if (pos->obj->prio >= cur->obj->prio) {
            pos = cur;
        }
        cur = cur->next;
    }
    if (pos == 0) {
        return 0;
    }
    obj = pos->obj;
    if (obj->prio >= lim) {
        return 0;
    }
    return obj;
}

// Audio_NoteInitForLayer — object attach/init (counterpart to Audio_SeqLayerDecayRelease
// detach). FULL DECODE 35.1->93.1% (+58pp) 2026-06-02: obj->0x40=-1, obj->0x44=
// d, obj->0x30 = d->0x50->5, d->0x2C=obj, d[0]|=1 then |=8, d->0x50->0x40=obj,
// d->0x50->0x44=d, d->0x40=0.0f, call 0x3C36C(obj,d); then v1=obj+0xB0:
// a2=d->2 (==0xFF -> d->0x50->0x24 short); v1->0x10=d->0x4C; (128<=a2<192 ?
// v1->1|=4 : v1->1&=~4); if((v1->0<<0xD)<0) call 0x3CF18(obj,d); v0=obj+0x30:
// v0->3=d->0x50->7, v0->5=(d->0x50->0 bit26), v1->1=(v1->1&~0xE0)|((d->0x50->8
// &3)<<5). Residual ~7% = scheduling/regalloc (d->0x50 reload reg). Body below.
//
//   void Audio_NoteInitForLayer(O *obj, D *d) {
//     obj->w_40 = -1;                                   // init link
//     obj->w_44 = d;                                     // descriptor
//     T *t = d->w_50;
//     obj->b_30 = t->b_5;                                 // copy flag
//     d->w_2C = obj;                                      // back-link
//     d->b_0 |= 1;                                        // active bit0
//     d->b_0 |= 8;                                         // ready bit3
//     t->w_40 = obj;  t->w_44 = d;                         // cross-link
//     d->f_40 = 0.0f;
//     jal 0x3C36C(obj, d);                                // 0x0C00F0DB
//     if (d->b_2 != 0xFF) { ... bind sub d->2 ... }
//     ... init the obj+0xB0 transform block ...
//   }
//
// Struct-typing reference: the attach/bind entry. obj fields: word
//   +0x40 (link, set to -1), word +0x44 (the descriptor pointer),
//   byte +0x30 (a mode/flag copied from d->0x50->5), block at +0xB0
//   (the same matrix/Vec4 block Audio_InitSampleState / Audio_NoteInit
//   manipulate). descriptor d fields: byte +0 a flag set (bit0 =
//   active, bit3 = ready, both set here), word +0x2C the owner
//   back-link to obj, word +0x50 a shared sub-record (cross-linked at
//   its +0x40/+0x44 to obj/d), float +0x40 zeroed. byte d->2 is a
//   secondary id (0xFF = none sentinel). A leading USO-relocated
//   setup 0x0C00F0DB (≈0x3C36C) finishes the bind. The
//   construct/attach counterpart to the Audio_SeqLayerDecayRelease detach in
//   the game_libs object subsystem.
/* EXACT 2026-10-15 (agent-c): 3CF18 takes the resolved sub-id as a 3rd arg
 * (a2 live into the second jal); d->0x00 bits 0/3 and the obj+0xB0 flag /
 * 3-bit fields are BITFIELDS (the |=1/|=8 temp-numbering skips); obj+0x30
 * and obj+0xB0 are named at the TOP so uopt rematerializes them after the
 * first call (addiu v0,a0,48 kept as a base instead of folded offsets); the
 * 12-byte unused local supplies the target's 0x38 frame / v1 spill at 0x1C. */
extern int gl_func_0003C36C();
extern int gl_func_0003CF18();
#define NL_NOTE ((Note *)obj)        /* agent-c run 535: OoT Audio_NoteInitForLayer(Note *, SequenceLayer *) */
#define NL_LAYER ((SequenceLayer *)d)
void Audio_NoteInitForLayer(char *obj, char *d) {
    NoteSampleState *xf;
    NotePlaybackState *b30;
    char pad[12];
    int id;
    b30 = &NL_NOTE->playbackState;
    xf = &NL_NOTE->sampleState;
    NL_NOTE->playbackState.prevParentLayer = (SequenceLayer *)-1; /* NO_LAYER */
    NL_NOTE->playbackState.parentLayer = NL_LAYER;
    b30->priority = NL_LAYER->channel->notePriority;
    NL_LAYER->note = NL_NOTE;
    NL_LAYER->notePropertiesNeedInit = 1;
    NL_LAYER->bit3 = 1;
    NL_LAYER->channel->noteUnused = NL_NOTE;
    NL_LAYER->channel->layerUnused = NL_LAYER;
    NL_LAYER->noteVelocity = 0.0f;
    gl_func_0003C36C(obj, d);
    id = NL_LAYER->instOrWave;
    if (id == 0xFF) {
        id = NL_LAYER->channel->instOrWave;
    }
    xf->tunedSample = NL_LAYER->tunedSample;
    if (id >= 128 && id < 192) {
        xf->isSyntheticWave = 1;
    } else {
        xf->isSyntheticWave = 0;
    }
    if (xf->isSyntheticWave) {
        gl_func_0003CF18(obj, d, id);
    }
    b30->fontId = NL_LAYER->channel->fontId;
    b30->stereoHeadsetEffects = NL_LAYER->channel->stereoHeadsetEffects;
    xf->reverbIndex = NL_LAYER->channel->reverbIndex & 3;
}
#undef NL_NOTE
#undef NL_LAYER

void Audio_NoteInterTrack(int *a0, int a1) {
    volatile int **vp0 = (volatile int **)&a0;
    volatile int *vp1 = (volatile int *)&a1;
    CALL(Audio_SeqLayerNoteRelease)(a0[0x44/4]);
    a0[0x48/4] = a1;
    (void)vp0;
    (void)vp1;
}

/* Audio_NoteReleaseAndTakeOwnership: 11-insn no-frame config setter (split off from the
 * Audio_NoteInterTrack bundle 2026-05-08). EXACT 2026-10-14 (agent-c), 96.36 -> 100.
 * The old "REG_ALLOC_ORDER v0/v1 vs t6/t9 colouring cap" was a type decode
 * error: the `lbu 0x60; ori 0x10; sb 0x60` is a ONE-BIT BITFIELD set (bit 3
 * from the MSB of the word at 0x60), not a char |= 0x10. The bitfield insert
 * burns one extra ring temp (t8), so the RMW lands in t9/t0 like the ROM; a
 * plain `b60 |= 0x10` gives t8/t9. Store order b30, f6c, then the bit. */
typedef struct { char pad0[5]; unsigned char b5; } Gl29000Sub;
typedef struct {
    char pad0[0x30];
    unsigned char b30;          /* 0x30 */
    char pad1[0x48 - 0x31];
    void *w48;                  /* 0x48 */
    char pad2[0x50 - 0x4C];
    Gl29000Sub *w50;            /* 0x50 */
    char pad3[0x60 - 0x54];
    unsigned int f60_0 : 3;     /* 0x60 */
    unsigned int f60_3 : 1;     /* 0x60 bit 0x10 of the first byte */
    unsigned int f60_rest : 28;
    char pad4[0x6C - 0x64];
    float f6C;                  /* 0x6C */
} Gl29000Obj;
void Audio_NoteReleaseAndTakeOwnership(Gl29000Obj *a0, Gl29000Obj *a1) {
    a0->w48 = a1;
    a0->b30 = a1->w50->b5;
    a0->f6C = gAudioCtx.ticksPerUpdateInv;
    a0->f60_3 = 1;
}

int Audio_AllocNoteFromDisabled(char *a0, int a1) {
    int r = CALL(AudioSeq_AudioListPopBack)(a0, a1);
    if (r == 0) goto end;
    CALL(Audio_NoteInitForLayer)(r, a1);
    gl_ref_0003D414(a0 + 0x30, r);
end:
    return r;
}

/* Audio_AllocNoteFromDecaying: 20-insn cross-USO + alt-entry helper. Calls cross-USO
 * gl_func(a0+0x10, a1), then if non-NULL calls alt-entry gl_func_0003D66C
 * (inside ColourItem_handleMsg at +0x4C), then cross-USO gl_func(a0+0x20, result).
 * Returns the first call's result (or 0). */
extern int gl_func_0003D66C();
int Audio_AllocNoteFromDecaying(int a0, int a1) {
    int v0 = CALL(AudioSeq_AudioListPopBack)(a0 + 0x10, a1);
    if (v0 == 0) goto end;
    gl_func_0003D66C(v0, a1);  /* a1 reloaded in jal's delay slot */
    CALL(AudioSeq_AudioListPushBack)(a0 + 0x20, v0);
end:
    return v0;
}

/* Audio_AllocNoteFromActive: 62-insn (0xF8) sibling of Audio_AllocNoteFromDecaying. Two baked
 * in-unit lookups gl_ref_0003D480(list, key) keyed on a1->0x50->5: v1 in the
 * list at a0+0x20, then the one at a0+0x30 (result reassigned into the a0
 * param, which is why the target keeps ONE s0 = a0 then v0). Default rank 16
 * for a missing entry; if both missing return 0. If the second entry ranks
 * lower it is unlinked (cross-USO), detached (gl_ref_0003D638), re-inserted
 * into the a0+0x20 list and re-keyed; else v1 is linked to a1 and re-keyed.
 * Matching notes: `p20 = a0 + 0x20` assigned inside the first call's arg list
 * (spilled to sp+0x24 in the jal delay slot); key read into a block local
 * before that call (schedules `or s0,a0` / `addiu a0,a0,32` after the
 * t6/t7 stores); `char *v1; int pad;` declared first puts the v1 spill at
 * sp+0x34 and the frame at 0x38. The old "original-a0 spill" cap was the
 * missing param reassignment. */
extern int gl_func_00000000();
extern int gl_ref_0003D480();
extern int gl_ref_0003D638();
/* agent-c run 535: OoT Audio_AllocNoteFromActive(NotePool *pool = a0, SequenceLayer *layer = a1):
 * the key is layer->channel->notePriority, the lists are pool->releasing (+0x20) / active (+0x30). */
#define AN_NOTE(p) ((Note *)(p))
#define AN_LAYER(p) ((SequenceLayer *)(p))
int Audio_AllocNoteFromActive(char *a0, char *a1) {
    char *v1;
    int pad;
    int t3;
    int t2;
    char *p20;
    t2 = 16; t3 = 16;

    { int k = AN_LAYER(a1)->channel->notePriority;
    v1 = (char *)gl_ref_0003D480(p20 = a0 + 0x20, k); }
    if (v1 != 0) {
        t3 = AN_NOTE(v1)->playbackState.priority;
    }
    a0 = (char *)gl_ref_0003D480(a0 + 0x30, AN_LAYER(a1)->channel->notePriority);
    if (a0 != 0) {
        t2 = AN_NOTE(a0)->playbackState.priority;
    }
    if (v1 == 0 && a0 == 0) {
        return 0;
    }
    if (t2 < t3) {
        CALL(Audio_AudioListRemove)(a0);
        gl_ref_0003D638(a0, a1);
        CALL(AudioSeq_AudioListPushBack)(p20, a0);
        AN_NOTE(a0)->playbackState.priority = AN_LAYER(a1)->channel->notePriority;
        return (int)a0;
    }
    AN_NOTE(v1)->playbackState.wantedParentLayer = AN_LAYER(a1);
    AN_NOTE(v1)->playbackState.priority = AN_LAYER(a1)->channel->notePriority;
    return (int)v1;
}
#undef AN_NOTE
#undef AN_LAYER

// Audio_AllocNote — STRUCTURAL PASS (0x2D4 / 181 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). An object DESTRUCTOR / free — undoes the
// Audio_NoteInitForLayer attach.
//
//   void Audio_AllocNote(O *obj) {
//     S *sub = obj->w_50;
//     if (!(sub->b_2 & 1)) return;                       // not active
//     P *par = obj->w_2C;                                 // parent
//     if (par == 0) return;
//     if (par->w_40 == obj) {                             // unlink from
//       int nx = par->w_48;                                //  parent's
//       if (nx != -1) { ... relink ... }                   //  0x40/0x48
//     }                                                     //  list
//     (*detach)(par, obj);                                 // 0x0C00F59B
//     (*op)(...);                                           // jal 0 USO
//     (*freeBlk)(obj->w_C + 0x20);                          // 0x0C00F5A6
//     ...
//   }
//
// Struct-typing reference: the teardown/free entry, inverse of
//   Audio_NoteInitForLayer. obj->0x50 is the descriptor sub-record (byte +2
//   bit0 = active gate); obj->0x2C the parent/owner back-link; the
//   parent's word +0x40 / +0x48 form the same intrusive list
//   Audio_SeqLayerDecayRelease splices (-1 = end sentinel). It unlinks obj from
//   that list, invokes the fixed detach routine 0x0C00F59B (≈0x3D66C)
//   and the fixed block-free 0x0C00F5A6 (≈0x3D698) on obj->0xC + 0x20.
//   Completes the object lifecycle:
//   Audio_NoteInitForLayer (attach) → … → Audio_SeqLayerDecayRelease (detach link) /
//   Audio_AllocNote (destroy+free).
// Caps (DEFERRED): raw-word USO + intrusive-list unlink + fixed
//   detach/free calls (0x3D66C / 0x3D698) — byte-match needs USO
//   mnemonic disasm + reloc-pad jal infra. Real-C STRUCTURAL body
//   below per the analysis. Byte-match deferred.
//   Name pre-checked: no extern reuse.
// Audio_AllocNote — full reconstruction from clean target disasm
//   (supersedes the earlier broken m2c decode that collapsed all callees
//   into game_libs_func_0003443C/gl_func_0001CA10 with wrong args).
//   obj->w_50 (= v1) holds a descriptor whose byte +2 is a 4-bit mode mask
//   (bits 1/2/4/8). For the bit0 case it unlinks obj from its parent's
//   intrusive 0x40/0x48 list (sentinel -1) and runs detach (gl_ref_0003D66C)
//   + two frees (gl_func_00000000 = USO load-resolved). The bit1/2/3 and
//   default cases each fan a short-circuit chain of three callee families
//   B/C/D = gl_ref_0003D698 / gl_ref_0003D6E4 / gl_ref_0003D734 over the
//   sub-record tables (sub+0x94, sub->0x4C+0x9C, &D_5378), returning the
//   first nonzero; on all-zero, sets obj->0 |= 8 and returns 0.
//   gl_func_00000000 = canonical never-defined USO placeholder (jal 0);
//   gl_ref_0003D66C/698/6E4/734 = baked-jal absolute syms (undefined_syms).
//   Callees/args/globals/CFG all verified byte-for-byte against the target.
//   Name pre-checked: no extern reuse (collision-safe).
// CAP (register coloring): the short-circuit chain seeds its first call's
//   3rd arg from a *leftover* register (target: a2 holding obj->0x2C / entry
//   garbage), threads the accumulator purely through a2, and uses ONE
//   saved reg (s0=obj, frame -0x28). C semantics cannot express an
//   "uninitialized leftover register" — declaring the accumulator forces
//   IDO to keep it in a callee-saved reg (s0/s1, frame -0x30) with a
//   double-store (move s0,v0 + move a2,v0) per call → 204 insns vs the
//   target's 182. Permuter is noise-floored here (PERMUTER=1 leaves jals
//   as relocs vs the baked target → base score ~3180 dominated by jal
//   immediates; best 2995, no structural crack). Logic is exact; the
//   residual is the documented uninitialized-leftover-seed coloring class.
extern int gl_func_00000000();
extern int gl_ref_0003D66C();
extern char *gl_ref_0003D698();
extern char *gl_ref_0003D6E4();
extern char *gl_ref_0003D734();
/* Audio_AllocNote EXACT 2026-10-23 (agent-c run 140, 84.55 -> 100): OoT's
 * Audio_AllocNote (playback.c) verbatim. The old body passed a third, uninitialised
 * argument to every AllocNoteFrom* call (m2c surplus argument: it made the result
 * variable live into each call and cost the callee-saved double stores). Offsets:
 * layer->note +0x2C, layer->channel +0x50, layer bit3 = 0x08 of byte 0;
 * channel->noteAllocPolicy +2, seqPlayer +0x4C, notePool +0x94; seqPlayer->notePool
 * +0x9C; note->playbackState.prevParentLayer +0x40, wantedParentLayer +0x48;
 * gAudioCtx.noteFreeLists +0x5378. */
#define GL291C0_NO_LAYER ((gl_291C0_Layer *)(-1))
typedef struct gl_291C0_SeqPlayer { char pad[0x9C]; NotePool notePool; } gl_291C0_SeqPlayer;
typedef struct gl_291C0_Channel { u8 b0; u8 b1; u8 noteAllocPolicy; char pad3[0x4C - 3]; gl_291C0_SeqPlayer *seqPlayer; char pad50[0x94 - 0x50]; NotePool notePool; } gl_291C0_Channel;
typedef struct gl_291C0_Layer { u8 enabled : 1; u8 finished : 1; u8 stopSomething : 1; u8 continuousNotes : 1; u8 bit3 : 1; char pad1[0x2C - 1]; struct gl_291C0_Note *note; char pad30[0x50 - 0x30]; gl_291C0_Channel *channel; } gl_291C0_Layer;
typedef struct { char pad[0x30]; gl_291C0_Layer *prevParentLayer; gl_291C0_Layer *parentLayer; gl_291C0_Layer *wantedParentLayer; } gl_291C0_PlaybackState;
typedef struct gl_291C0_Note { AudioListItem listItem; gl_291C0_PlaybackState playbackState; } gl_291C0_Note;
#define gl_291C0_gAudioCtx (*(AudioContext *)&gAudioContext)
#define Audio_NoteReleaseAndTakeOwnership gl_ref_0003D66C
#define Audio_AllocNoteFromDisabled (gl_291C0_Note *)gl_ref_0003D698
#define Audio_AllocNoteFromDecaying (gl_291C0_Note *)gl_ref_0003D6E4
#define Audio_AllocNoteFromActive (gl_291C0_Note *)gl_ref_0003D734
#define Audio_AudioListRemove CALL(Audio_AudioListRemove)
#define AudioSeq_AudioListPushBack CALL(AudioSeq_AudioListPushBack)

gl_291C0_Note *Audio_AllocNote(gl_291C0_Layer *layer) {
    gl_291C0_Note *note;
    u32 policy = layer->channel->noteAllocPolicy;

    if (policy & 1) {
        note = layer->note;
        if (note != NULL && note->playbackState.prevParentLayer == layer &&
            note->playbackState.wantedParentLayer == GL291C0_NO_LAYER) {
            Audio_NoteReleaseAndTakeOwnership(note, layer);
            Audio_AudioListRemove(&note->listItem);
            AudioSeq_AudioListPushBack(&note->listItem.pool->releasing, &note->listItem);
            return note;
        }
    }

    if (policy & 2) {
        if (!(note = Audio_AllocNoteFromDisabled(&layer->channel->notePool, layer)) &&
            !(note = Audio_AllocNoteFromDecaying(&layer->channel->notePool, layer)) &&
            !(note = Audio_AllocNoteFromActive(&layer->channel->notePool, layer))) {
            goto null_return;
        }
        return note;
    }

    if (policy & 4) {
        if (!(note = Audio_AllocNoteFromDisabled(&layer->channel->notePool, layer)) &&
            !(note = Audio_AllocNoteFromDisabled(&layer->channel->seqPlayer->notePool, layer)) &&
            !(note = Audio_AllocNoteFromDecaying(&layer->channel->notePool, layer)) &&
            !(note = Audio_AllocNoteFromDecaying(&layer->channel->seqPlayer->notePool, layer)) &&
            !(note = Audio_AllocNoteFromActive(&layer->channel->notePool, layer)) &&
            !(note = Audio_AllocNoteFromActive(&layer->channel->seqPlayer->notePool, layer))) {
            goto null_return;
        }
        return note;
    }

    if (policy & 8) {
        if (!(note = Audio_AllocNoteFromDisabled(&gl_291C0_gAudioCtx.noteFreeLists, layer)) &&
            !(note = Audio_AllocNoteFromDecaying(&gl_291C0_gAudioCtx.noteFreeLists, layer)) &&
            !(note = Audio_AllocNoteFromActive(&gl_291C0_gAudioCtx.noteFreeLists, layer))) {
            goto null_return;
        }
        return note;
    }

    if (!(note = Audio_AllocNoteFromDisabled(&layer->channel->notePool, layer)) &&
        !(note = Audio_AllocNoteFromDisabled(&layer->channel->seqPlayer->notePool, layer)) &&
        !(note = Audio_AllocNoteFromDisabled(&gl_291C0_gAudioCtx.noteFreeLists, layer)) &&
        !(note = Audio_AllocNoteFromDecaying(&layer->channel->notePool, layer)) &&
        !(note = Audio_AllocNoteFromDecaying(&layer->channel->seqPlayer->notePool, layer)) &&
        !(note = Audio_AllocNoteFromDecaying(&gl_291C0_gAudioCtx.noteFreeLists, layer)) &&
        !(note = Audio_AllocNoteFromActive(&layer->channel->notePool, layer)) &&
        !(note = Audio_AllocNoteFromActive(&layer->channel->seqPlayer->notePool, layer)) &&
        !(note = Audio_AllocNoteFromActive(&gl_291C0_gAudioCtx.noteFreeLists, layer))) {
        goto null_return;
    }
    return note;

null_return:
    layer->bit3 = 1;
    return NULL;
}
#undef gl_291C0_gAudioCtx
#undef GL291C0_NO_LAYER
#undef Audio_NoteReleaseAndTakeOwnership
#undef Audio_AllocNoteFromDisabled
#undef Audio_AllocNoteFromDecaying
#undef Audio_AllocNoteFromActive
#undef Audio_AudioListRemove
#undef AudioSeq_AudioListPushBack

/* Audio_NoteInitAll: reset every record of the sym1255 record table (shared typed alias
 * gAudioContext_345c0_1CC98; count +0x2070, recs +0x2CFC stride 0xD0): copy the 0x20-byte template
 * element (bootup.uso Data sym1243 @0x197A4 -> own zero alias D_197a4_29494) into rec->e,
 * clear the state bytes/halves, set the three handles to -1, f58 = 0.0f, then
 * rec->w1C = AudioHeap_AllocDmaMemory(&G.tbl2198, 0x1C0) (sym1276; ROM TextReloc 0x3DBD8).
 * Oracle: section 0x3DB00 exported (sym1301, TextReloc ref @0x35F48). BYTE-EXACT 74/74.
 * The old NM (71.3) hand-wrote `off += 0xD0`, 8 FW() word copies and a hoisted zero.
 * The -1 into the +0x44 pointer slot goes through an int lvalue: a pointer-typed
 * `(Elem *)-1` is a separate constant web (two s-regs, frame +8). */
extern int gl_func_00000000();
extern gl_1CC98_Elem D_197a4_29494;
void Audio_NoteInitAll(void) {
    int i;
    gl_1CC98_Rec *r;
    for (i = 0; i < gAudioContext_345c0_1CC98.count; i++) {
        r = &gAudioContext_345c0_1CC98.recs[i];
        r->e = D_197a4_29494;
        r->b30 = 0;
        r->b34 = 0;
        *(int *)&r->elem = -1;
        r->w48 = -1;
        r->w40 = -1;
        r->b31 = 0;
        r->f58 = 0.0f;
        r->h36 = 0;
        r->b60 = 0;
        r->bA0 = 0;
        r->h82 = 0;
        r->h84 = 0;
        r->b35 = 0;
        r->w1C = CALL(AudioHeap_AllocDmaMemory)(gAudioContext_345c0_1CC98.tbl2198, 0x1C0);
    }
}

/* EXACT 2026-10-15 agent-c (98.15 -> 114/114): the last two t-reg residuals
 * were ring numbering. The arg0 byte-1 sign test is a signed 1-bit bitfield
 * read (BF1_000295BC.f80: lb with one slot fewer than (s8)*(u8 *)), and the
 * bit-22 test is spelled << 8 << 1 (one slot more than << 7 << 1 << 1). */
#ifndef FW
#define FW(p, o) (*(int *)((char *)(p) + (o)))
#endif
typedef char *(*GP_000295BC)();
typedef struct { unsigned b0:8; int f80:1; unsigned rest:23; } BF1_000295BC;
/* SequenceChannel byte 0x1, the change bits (audio.h changesFreqScale 0x80 / changesVolume 0x40 /
 * changesPan 0x20; AudioSeq_InitSequenceChannel sets the byte to 0xFF, ProcessSound clears it).
 * The tests keep the matched spellings (see above): freqScale a signed 1-bit field read (lb),
 * volume / pan word shifts of word 0 (bits 22 / 21). */
#define CH_CHANGES(c) (*(u8 *)((char *)(c) + 0x1))
#ifdef PORT
#define CH_CHANGE_FREQSCALE AUDIO_FLAGBIT(8)
#define CH_CHANGED_FREQSCALE(c) (((BF1_000295BC *)(c))->f80)
#define CH_CHANGED_VOLUME(c) ((FW(c, 0x0) & AUDIO_WORDBIT(9)) != 0)
#define CH_CHANGED_PAN(c) ((FW(c, 0x0) & AUDIO_WORDBIT(10)) != 0)
#else
#define CH_CHANGE_FREQSCALE 0x80
#define CH_CHANGED_FREQSCALE(c) (((BF1_000295BC *)(c))->f80)
#define CH_CHANGED_VOLUME(c) ((FW(c, 0x0) << 8 << 1) < 0)
#define CH_CHANGED_PAN(c) ((FW(c, 0x0) << 9 << 1) < 0)
#endif
typedef struct { unsigned p0:2; unsigned b29:1; unsigned rest:29; } BF_000295BC;
#ifndef FF
#define FF(p, o) (*(f32 *)((char *)(p) + (o)))
#endif
/* agent-c run 530: channel / seqPlayer fields as SequenceChannel / SequencePlayer members.
 * Byte levers: as members the float products need the operand order written here
 * ((volume * volumeScale) * appliedFadeVolume, layer 0x38 * appliedVolume; the raw form had them
 * the other way round), and the layer pan sum keeps the raw FW(arg0, 0x30) (channel->pan): as a
 * member, in either order, the addu operands and the t-temps after it swap. */
#define CH ((SequenceChannel *)arg0)
#define LAYER ((SequenceLayer *)temp_v1)
void Audio_SequenceChannelProcessSound(char *arg0, s32 arg1, s32 arg2) {
    f32 var_f0;
    f32 var_f0_2;
    s32 b;
    char *temp_v0;
    char *temp_v1;

    if ((CH_CHANGED_VOLUME(arg0)) || (arg1 != 0)) {
        temp_v0 = (char *)CH->seqPlayer;
        var_f0 = (CH->volume * CH->volumeScale) * ((SequencePlayer *)temp_v0)->appliedFadeVolume;
        if ((((BF_000295BC *)temp_v0)->b29) && (CH->muteBehavior & 0x20)) {
            var_f0 = ((SequencePlayer *)temp_v0)->muteVolumeScale * var_f0;
        }
        CH->appliedVolume = var_f0 * var_f0;
    }
    if (CH_CHANGED_PAN(arg0)) {
        CH->pan = CH->newPan * CH->panChannelWeight;
    }
    var_f0_2 = CH->freqScale;
    if (arg2 != 0) {
        var_f0_2 *= CH->seqPlayer->bend;
        CH_CHANGES(arg0) = (CH_CHANGES(arg0) & 0xFF) | CH_CHANGE_FREQSCALE;
    }
    for (arg2 = 0; arg2 != 0x20; arg2 += 4) {
        temp_v1 = (char *)((SequenceChannel *)(arg0 + arg2))->layers[0]; /* layers[arg2 / 4] */
        if ((temp_v1 != 0) && LAYER->enabled && (LAYER->note != 0)) {
            b = *(u8*)temp_v1;
#ifdef PORT
            if (b & AUDIO_FLAGBIT(7)) { /* layer->notePropertiesNeedInit */
#else
            if (b & 1) {
#endif
                LAYER->noteFreqScale = LAYER->freqScale * var_f0_2;
                LAYER->noteVelocity = LAYER->velocitySquare * CH->appliedVolume;
                LAYER->notePan = (s32) ((LAYER->pan * (0x80 - CH->panChannelWeight)) + *(int *)&CH->pan) >> 7;
#ifdef PORT
                *(u8*)temp_v1 = b & ~AUDIO_FLAGBIT(7);
#else
                *(u8*)temp_v1 = b & 0xFFFE;
#endif
            } else {
                if (CH_CHANGED_FREQSCALE(arg0)) {
                    LAYER->noteFreqScale = LAYER->freqScale * var_f0_2;
                }
                if ((CH_CHANGED_VOLUME(arg0)) || (arg1 != 0)) {
                    LAYER->noteVelocity = LAYER->velocitySquare * CH->appliedVolume;
                }
                if ((CH_CHANGED_PAN(arg0))) {
                    LAYER->notePan = (s32) ((LAYER->pan * (0x80 - CH->panChannelWeight)) + *(int *)&CH->pan) >> 7;
                }
            }
        }
    }
    CH_CHANGES(arg0) = 0;
}
#undef LAYER
#undef CH

// Audio_SequencePlayerProcessSound — STRUCTURAL PASS (0x1EC / 123 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 3-jr USO bundle
// (named fn + 2 trailing helpers) — deferred USO re-split. The named
// leading fn is a per-object FP ramp / clamp updater.
//
//   void Audio_SequencePlayerProcessSound(O *obj) {
//     int n = obj->h_12;                                // iteration cnt
//     if (n == 0) return;
//     for (int i = 0; i < n; i++) {
//       float v   = obj->f_1C;                            // accumulator
//       float lim = obj->f_20;                            // limit
//       v += 1.0f;                                         // ramp up
//       obj->b_0 |= 0x04;                                  // mark dirty
//       if (v < lim) {
//         obj->f_1C = v;
//       } else {
//         obj->f_1C = 0.0f;                                // wrap / clamp
//         ...                                              //  (bc1fl)
//       }
//       n = obj->h_12;                                     // reload cnt
//     }
//   }
//
// Struct-typing reference: a per-object single-precision counter /
//   timer ramp. obj fields: halfword +0x12 the iteration/active count
//   (zero == inactive, early return; reloaded each pass), float +0x1C
//   the accumulator (incremented by 1.0 each step), float +0x20 the
//   wrap limit, byte +0 a flag set whose bit2 is OR-set as a
//   dirty/advanced marker. On reaching the limit the accumulator
//   resets to 0.0 (a saw-tooth/wrap, c.lt.s + bc1fl branch-likely).
//   A frame-timer/phase-accumulator leaf in the game_libs object
//   subsystem (same object whose +0xB0 matrix block the
//   Audio_InitSampleState / Audio_NoteInitAll family loads).
// Caps (DEFERRED): raw-word USO + FP ramp/clamp with bc1fl branch-
//   likely — byte-match needs USO mnemonic disasm. STALE 3-jr-bundle
//   comment: grep -c 03E00008 = 1 (.s now single fn). Real-C
//   STRUCTURAL body below per the analysis. Byte-match deferred.
//   Name pre-checked: no extern reuse.
/* Whole-body decode 2026-06-01 (prior body looped + wrong increment). When
 * obj->0x12 != 0: step obj->0x1C += obj->0x20 (clamp [0,1]), set obj->0|=4, dec
 * obj->0x12; if it hit 0 and obj->1==2, gl(obj) and return. Then if bit26 of
 * obj->0 set, obj->0x30 = obj->0x1C * obj->0x2C. Finally a 16-slot loop: e =
 * *(p+0x38) for p=obj..obj+60 step 4; if *e<0 (sign) call gl_3dc30(e, bit26 of
 * obj->0, obj->0&1). Clear obj->0&~4.
 * EXACT 2026-10-15 (agent-c, was NM 97.06): the flag word at obj+0 is a
 * bitfield (bit 26 = byte-0 0x04, bit 24 = byte-0 0x01). Writing the set, the
 * test, both call args and the clear as Fl_2978C members burns the two ring
 * slots the byte/shift spellings missed (docs IDO_CODEGEN
 * #bitfield-flags-five-ring-slots-273b8). `+=` and `0x2C * 0x1C` give the
 * target's FP load order (#commutative-fp-add-reversed-operands-spill-home-5dbb0);
 * `for (s0 = 0, p = obj; ...)` gives obj s2 / p s1 / s0 counter. The in-unit
 * callee 0x3DC30 is a baked jal (gl_ref_0003DC30 pin). */
typedef struct { unsigned int pad:5; unsigned int f4:1; unsigned int p25:1; unsigned int f1:1; unsigned int rest:24; } Fl_2978C;
extern int gl_ref_0003DC30();
#define SP ((SequencePlayer *)obj)
void Audio_SequencePlayerProcessSound(char *obj) {
    char *p;
    int s0;

    if (SP->fadeTimer != 0) {
        SP->fadeVolume += SP->fadeVelocity;
        ((Fl_2978C *)obj)->f4 = 1;
        if (1.0f < SP->fadeVolume) {
            SP->fadeVolume = 1.0f;
        }
        if (SP->fadeVolume < 0.0f) {
            SP->fadeVolume = 0.0f;
        }
        SP->fadeTimer = SP->fadeTimer - 1;
        if (SP->fadeTimer == 0 && SP->state == 2) {
            CALL(AudioSeq_SequencePlayerDisable)(obj);
            return;
        }
    }
    if (((Fl_2978C *)obj)->f4) {
        SP->appliedFadeVolume = SP->fadeVolume * SP->fadeVolumeScale;
    }
    for (s0 = 0, p = obj; s0 != 64; s0 += 4) {
        char *e = (char *)((SequencePlayer *)p)->channels[0]; /* p is obj shifted s0 bytes: channels[s0 / 4] */
#ifdef PORT
        if (*(unsigned int *)e & AUDIO_WORDBIT(0)) { /* channel->enabled */
#else
        if (((unsigned)*(int *)e >> 31) == 1) {
#endif
            gl_ref_0003DC30(e, ((Fl_2978C *)obj)->f4, ((Fl_2978C *)obj)->f1);
        }
        p += 4;
    }
    ((Fl_2978C *)obj)->f4 = 0;
}
#undef SP

/* Audio_GetPortamentoFreqScale (0x5C, 23 words, BYTE-EXACT 2026-09-06 agent-g):
 * accumulate-and-scale. Adds the two u16 fields at a0+2 and a0+4, stores the
 * sum back to a0+2, takes (sum>>8)&0xFF (arith sra), clamps it to 127 (and
 * zeroes byte a0+0 when clamped), then returns
 * a0->8 * (floatTable[v] - 1.0f) + 1.0f, floatTable at D+0x200 (reloc-blind
 * &D_00000000, inline addend). The 98.48% wrap had two residuals, both
 * spelling: (1) int temp one register low (`sll t8` vs target `sll t9`) --
 * the 20E24 shift-merge phantom: spell the table index as a SHORT-index
 * shift, `(short *)&D + 0x100 + (v << 1)`, so uopt merges the `<< 1` with the
 * halfword scale into the target's single `sll v0,2` while the pre-merge temp
 * still burns $t8 (a char-offset `+ 0x200 + v * 4` has no phantom); (2) the
 * FP temp ring / mul operand order -- cfe ranks the register-rooted cast-deref
 * `*(float *)(a0 + 8)` FIRST regardless of textual position when it is the
 * second operand, so write it textually FIRST: `a0->8 * (tbl - 1.0f)` gives
 * tbl -> $f4, sub -> $f6, a0->8 -> $f8, `mul.s f10,f6,f8` (a two-level typed
 * member chain per docs #cfe-rank also works here). The `r` result temp and
 * the `h[2] + h[1]` operand order still pin the return path (add -> $f2;
 * mov.s $f0,$f2) and the u16 load order. See docs/IDO_CODEGEN.md
 * #shift-merged-phantom-temp-record-copy-20e24. */
float Audio_GetPortamentoFreqScale(void *a0) {
    unsigned short *h = (unsigned short *)a0;
    int v = h[2] + h[1];
    h[1] = (unsigned short)v;
    v = (v >> 8) & 0xFF;
    if ((unsigned int)v >= 127) {
        v = 127;
        *(char *)a0 = 0;
    }
    {
        float r = ((Portamento *)a0)->extent
                  * (*(float *)((short *)&D_00000000 + 0x100 + (v << 1)) - 1.0f) + 1.0f;
        return r;
    }
}

/* Phase-accumulator table oscillator: advance a0[1] by (int)a0->0x10f, index
 * the 64-entry s16 table at a0[2] by (acc>>10)&0x3F, return (s16)(table[idx]>>8).
 * Structurally exact (17/17 insns, same opcodes/immediates); ~10 $t-register
 * fields differ. Straight-line + reloc-free → permuter-crackable episode target. */
int Audio_GetVibratoPitchChange(int *a0) {
  int idx = (((unsigned int)(a0[1] += (int)((VibratoState *)a0)->rate)) >> 10) & 0x3F;
  return (short)(((short *)a0[2])[idx] >> 8);
}


// Audio_GetVibratoFreqScale — STRUCTURAL PASS (0x1F4 / 125 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A heavily-FPU per-object keyframe / tween step.
//
//   void Audio_GetVibratoFreqScale(O *obj) {
//     int t = obj->h_1A;                                // tween timer
//     int s = obj->w_0;
//     if (t == 0) { obj->h_1A = -1; obj->f_C = 1.0f; ... } // expired
//     else {
//       obj->h_1A = t - 1;                                // tick down
//       int mode = obj->h_18;
//       if (mode == 1) { ... linear ... }
//       float cur = obj->f_C;                              // current t
//       int   tgt = obj->h_16;                             // target
//       float a = (float)something;                        // cvt.s.w
//       float b = (float)tgt;
//       obj->f_C = cur + (b - cur) / a;                     // interp
//       ... mul.s / div.s / sub.s easing ...
//     }
//   }
//
// Struct-typing reference: a per-object animation/tween advance.
//   halfword obj->0x1A is a frame countdown timer (-1 sentinel when
//   finished), float obj->0xC the current interpolation parameter
//   (0..1), halfword obj->0x16 a target value, halfword obj->0x18 an
//   easing/mode selector (mode 1 special-cased), word obj->0 a config
//   pointer. The body is a chain of integer→float conversions
//   (cvt.s.w) and single-prec sub/div/mul producing the next
//   interpolated value written back to obj->0xC. A keyframe stepper
//   leaf in the game_libs object subsystem — paired with the
//   Audio_SequencePlayerProcessSound ramp updater on the same object.
// Caps (DEFERRED): raw-word USO + heavy FP interpolation idiom (mul/
//   div/sub + cvt.s.w) — byte-match needs USO mnemonic disasm.
//   Real-C STRUCTURAL body below per the analysis. Byte-match
//   deferred. Name pre-checked: no extern reuse.
/* Audio_GetVibratoFreqScale EXACT 2026-10-24 (agent-c run 142, 71.84 -> 100): SM64 (Shindou)
 * get_vibrato_freq_scale / OoT AudioEffects_GetVibratoFreqScale in the SM64 form (the
 * gPitchBendFrequencyScale curve, [128] at +0x200), with OoT's held `channel` local
 * and NO_CHANNEL guard: reading vib->seqChannel through the local keeps it in v1 (the
 * member re-read after the extent store cost a reload). */
typedef struct {
    char pad0[0x14]; u16 vibratoRateTarget; u16 vibratoExtentTarget; u16 vibratoRateChangeDelay;
    u16 vibratoExtentChangeDelay;
} gl_29978_SequenceChannel;
typedef struct {
    gl_29978_SequenceChannel *seqChannel; u32 time; s16 *curve; f32 extent; f32 rate; u8 active; char pad15;
    u16 rateChangeTimer; u16 extentChangeTimer; u16 delay;
} gl_29978_VibratoState;
extern s32 gl_ref_0003DFA0(gl_29978_VibratoState *);
extern f32 gl_29978_gPitchBendFrequencyScale[];
#define get_vibrato_pitch_change gl_ref_0003DFA0
#define gPitchBendFrequencyScale gl_29978_gPitchBendFrequencyScale
#define NO_CHANNEL ((gl_29978_SequenceChannel *)-1)

f32 Audio_GetVibratoFreqScale(gl_29978_VibratoState *vib) {
    s32 pitchChange;
    f32 extent;
    f32 result;
    gl_29978_SequenceChannel *channel = vib->seqChannel;

    if (vib->delay != 0) {
        vib->delay--;
        return 1;
    }

    if (channel != NO_CHANNEL) {
        if (vib->extentChangeTimer) {
            if (vib->extentChangeTimer == 1) {
                vib->extent = (s32)channel->vibratoExtentTarget;
            } else {
                vib->extent +=
                    ((s32)channel->vibratoExtentTarget - vib->extent) / (s32)vib->extentChangeTimer;
            }

            vib->extentChangeTimer--;
        } else if (channel->vibratoExtentTarget != (s32)vib->extent) {
            if ((vib->extentChangeTimer = channel->vibratoExtentChangeDelay) == 0) {
                vib->extent = (s32)channel->vibratoExtentTarget;
            }
        }

        if (vib->rateChangeTimer) {
            if (vib->rateChangeTimer == 1) {
                vib->rate = (s32)channel->vibratoRateTarget;
            } else {
                vib->rate += ((s32)channel->vibratoRateTarget - vib->rate) / (s32)vib->rateChangeTimer;
            }

            vib->rateChangeTimer--;
        } else if (channel->vibratoRateTarget != (s32)vib->rate) {
            if ((vib->rateChangeTimer = channel->vibratoRateChangeDelay) == 0) {
                vib->rate = (s32)channel->vibratoRateTarget;
            }
        }
    }

    if (vib->extent == 0) {
        return 1.0f;
    }

    pitchChange = get_vibrato_pitch_change(vib);
    extent = (f32)vib->extent / 4096.0f;

    result = 1.0f + extent * (gPitchBendFrequencyScale[pitchChange + 128] - 1.0f);
    return result;
}

// Audio_NoteVibratoUpdate — STRUCTURAL PASS (0x49C / 295 words ≈ 1.2KB, no
// episode). Raw-.word USO form (game_libs). BOUNDARY NOTE: LARGE
// 8-jr USO bundle (named fn + ~7 trailing accessor/setter helpers) —
// deferred USO re-split. Also carries a trailing
// gl_func_00029B6C_pad.s GLOBAL_ASM (alignment/literal pad), left
// untouched. The named leading fn (~22 words) resets two object
// animation sub-channels.
//
//   void Audio_NoteVibratoUpdate(O *obj) {
//     byte f0 = obj->b_80;
//     if (f0 != ...) (*reset0)(&obj->_80);              // 0x0C00F7D1
//     obj->f_38 = 0.0f;                                  // chan-0 phase
//     byte f1 = obj->b_A0;
//     if (f1 != ...) (*reset1)(&obj->_8C);               // 0x0C00F7F9
//     obj->f_3C = 0.0f;                                  // chan-1 phase
//   }
//
// Struct-typing reference: an object dual-channel animation reset.
//   obj+0x80 and obj+0x8C are two parallel animation sub-channel
//   sub-structs (each with a state byte at +0x80 / +0xA0); each is
//   conditionally reset via its fixed USO-relocated init —
//   0x0C00F7D1 (≈0x3DF44) for channel 0, 0x0C00F7F9 (≈0x3DFE4) for
//   channel 1 — and its float phase accumulator (obj->0x38 /
//   obj->0x3C) zeroed. The 7 trailing bundled bodies are this
//   subsystem's micro-accessors (1.0f / byte / float field
//   setter-getters over the same sub-channels — e.g. set f_3C, set
//   b_A0=1, store w_90/w_94/w_8C) left for the deferred USO
//   re-split. Companion reset to the Audio_GetVibratoFreqScale tween /
//   Audio_SequencePlayerProcessSound ramp steppers on the same object.
// Caps (DEFERRED): raw-word USO + fixed-target channel resets
//   (0x3DF44 / 0x3DFE4) — byte-match needs USO mnemonic disasm +
//   reloc-pad jal infra. STALE 8-jr-bundle comment: grep -c
//   03E00008 = 1 (.s now single fn). Real-C STRUCTURAL body below
//   per the analysis. Byte-match deferred. Name pre-checked: no
//   extern reuse.
// DECODE-CORRECTNESS 2026-07-11: target STORES the reset callback's float
// return ($f0) into the phase accumulator, INSIDE the guard (swc1 $f0,56/60(a1)
// only on the call path), and the guard is `!= 0` (beqzl), not `!= 0xFF`. Prior
// decode stored 0.0f UNCONDITIONALLY (mtc1 zero; swc1) and mis-read the guard.
// Callback typed float-returning + called DIRECTLY (jal, per K&R direct-call).
// Unwrapped EXACT 2026-10-16 (run 96): the two ROM jal words are baked in-unit
// targets 0x3DF44 / 0x3DFE4, so each call site has its own alias pinned to
// its real address in undefined_syms_auto.txt.
extern float gl_ref_00029B6C_3DF44();
extern float gl_ref_00029B6C_3DFE4();
void Audio_NoteVibratoUpdate(Note *note) {
    if (note->playbackState.portamento.mode != 0) {
        note->playbackState.portamentoFreqScale = gl_ref_00029B6C_3DF44(&note->playbackState.portamento);
    }
    if (note->playbackState.vibratoState.active != 0) {
        note->playbackState.vibratoFreqScale = gl_ref_00029B6C_3DFE4(&note->playbackState.vibratoState);
    }
}

#ifdef NON_MATCHING
#ifndef FW
#define FW(p, o) (*(int *)((char *)(p) + (o)))
#endif
typedef char *(*GP_00029BC8)();
void Audio_NoteVibratoInit(char *arg0) {
    u16 temp_a1;
    u16 temp_a1_2;
    char *temp_t9;
    char *var_v0;

    *(u8*)((char*)arg0 + 0xA0) = 1;
    FW(arg0, 0x90) = 0;
    *(f32*)((char*)arg0 + 0x3C) = 1.0f;
    FW(arg0, 0x94) = *(s32*)((char*)&D_00000000 + 8);
    temp_t9 = FW(FW(arg0, 0x44), 0x50);
    FW(arg0, 0x8C) = temp_t9;
    temp_a1 = *(u16*)((char*)temp_t9 + 0x1A);
    *(s16*)((char*)arg0 + 0xA4) = temp_a1;
    if (temp_a1 == 0) {
        var_v0 = (int)arg0 + 0x8C;
        *(f32*)((char*)var_v0 + 0xC) = (f32)(s32)*(u16*)((char*)temp_t9 + 0x16);
    } else {
        var_v0 = (int)arg0 + 0x8C;
        *(f32*)((char*)var_v0 + 0xC) = (f32)(s32)*(u16*)((char*)temp_t9 + 0x12);
    }
    temp_a1_2 = *(u16*)((char*)temp_t9 + 0x18);
    *(s16*)((char*)var_v0 + 0x16) = temp_a1_2;
    if (temp_a1_2 == 0) {
        *(f32*)((char*)var_v0 + 0x10) = (f32)(s32)*(u16*)((char*)temp_t9 + 0x14);
    } else {
        *(f32*)((char*)var_v0 + 0x10) = (f32)(s32)*(u16*)((char*)temp_t9 + 0x10);
    }
    *(s16*)((char*)var_v0 + 0x1A) = *(u16*)((char*)temp_t9 + 0x1C);
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", Audio_NoteVibratoInit);
#endif

/* 1.0f init + 3-field pointer copy from a0->0x44. The base pointer + loaded
 * values renumber ($v0 vs target $t6, alternating t7/t8 vs t7/t6).
 *
 * 2026-05-27 retest: scoped-block isolation of p (place 1.0f store first,
 * then p++copies in {} block) — no effect on allocator (6/11 unchanged).
 * The $v0-vs-$t6 base-reg choice is allocator-priority driven; no C
 * scope/placement lever shifts it.
 *
 * 2026-05-27 retest: struct-assign lever (3-int struct copy) regressed to
 * 4/11 — alternation became t7/t6 (vs target t8/t7) AND base stayed $v0
 * (vs target $t6). The base-pointer-as-$t6 needs the p-load to NOT pick
 * $v0; IDO's allocator preference for $v0 as the function-local pointer
 * isn't overrideable from C. Permuter-class. */
/* CRACKED 2026-06-25: base→$t6 (not $v0) + result alternation $t8/$t7/$t8
 * achieved via a FULLY-INLINED 3-int struct block-copy whose SOURCE base
 * pointer is computed inline inside the cast expression (NO named `int *p`
 * local). Naming `p` (or inline-deref of the three reads) CSEs the base
 * into $v0 (97.27% cap). The inline struct-copy form keeps the base off
 * $v0 → IDO colors it $t6, shifting the whole body up to match; the block
 * copy supplies the $t8/$t7/$t8 (X/Y/X reuse) alternation. Byte-exact. */
void Audio_NotePortamentoInit(Note *note) {
    note->playbackState.portamentoFreqScale = 1.0f;
    note->playbackState.portamento = note->playbackState.parentLayer->portamento;
}

void Audio_AdsrInit(AdsrState *adsr, AdsrEnvelope *envelope, s16 *volOut) {
    adsr->action.asByte = 0;
    adsr->delay = 0;
    adsr->envelope = envelope;
    adsr->sustain = 0.0f;
    adsr->current = 0.0f;
}

/* Audio_AdsrUpdate: envelope/keyframe stepper (9-state jumptable
 * switch on the packed status byte, returns the value clamped to [0,1]).
 * BOUNDARY FIX (2026-09-05, agent-c): ONE function that splat had split
 * into FOUR symbols -- 29CCC (15-word `jr t6` dispatcher), 29D08 (case
 * bodies), 29FDC and 29FFC (the beql/bc1fl dup-first-insn null blocks of
 * the clamp epilogue). The old "caller-set $f2 float move CAP" note on
 * 29FFC is RETIRED -- it was this function's own `return v` block. Merged
 * .s = 0x33C / 207 words.
 * WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO
 * 7.1 -O2 donor unit game_libs_o2_29CCC.c (207/207 word-exact); the
 * splice renames the switch's donor-local .rodata jumptable reloc to
 * Audio_AdsrUpdate_rodata (pinned to the USO table at +0xFF0).
 * Body below is a placeholder for the splice. */
float Audio_AdsrUpdate(void *p) {
    volatile float ret = 0.0f;
    if (p != 0) {
        ret = 1.0f;
    }
    return ret;
}
#pragma GLOBAL_ASM("asm/nonmatchings/game_libs/game_libs/gl_func_00029B6C_pad.s")

/* AudioSeq_GetScriptControlFlowArgument: byte-table 2-way dispatch (0x68 / 26 words since the
 * 2026-09-11 boundary fix: its former last word 0x2A07C `addiu t6,a2,-242`
 * is the head of AudioSeq_HandleScriptFlowControl below).
 * EXACT: a1 is an `unsigned char` param (entry `sw a1,home; andi a1,a1,0xff`
 * narrowing in place), a0 passes straight through to both baked jals
 * (gl_ref_0003F010 / gl_ref_0003F024), and the folded `(unsigned short)v`
 * cast on the table byte burns the one ring slot that puts the tests in t7/t8
 * (docs/IDO_CODEGEN.md#subsumed-mask-single-ring-slot-burn-2a55c-2a740-cracked-2026-07-03).
 * The table base is the baked `lui 0 / lbu -176` pair. */
extern int gl_ref_0003F010();
extern int gl_ref_0003F024();
extern unsigned char D_2A014_table[];
int AudioSeq_GetScriptControlFlowArgument(int a0, unsigned char a1) {
    int v1 = 0;
    int v;
    v = (D_2A014_table - 0xB0)[a1];
    if (((unsigned short)v & 3) == 1) {
        if ((v & 0x80) == 0) {
            v1 = gl_ref_0003F010(a0) & 0xFFFF;
        } else {
            v1 = gl_ref_0003F024(a0) & 0xFFFF;
        }
    }
    return v1;
}

// AudioSeq_HandleScriptFlowControl -- command-buffer VM step (0x1DC / 119 words; was
// gl_func_0002A080 + the LAST word of AudioSeq_GetScriptControlFlowArgument). BOUNDARY FIX
// 2026-09-11 agent-c: the word at 0x2A07C `addiu t6,a2,-242` (three baked
// jal targets land on 0x2A07C, per the fake-param sweep oracle) is this
// function's hoisted `switch (a2)` range-normalise, sheared onto the tail
// of 2A014 (whose `jr ra; nop` ends at 0x2A078). The old "CALLER-SET $t6
// dispatch, permanent cap" on 2A080 was this head: the opcode is a2, the
// 14-entry jumptable at RoData +0x1020 is indexed by a2 - 242 (opcodes
// 242..255; arms in source order = target layout: 255 pop, 253 call, 254
// return 1, 252 push, 248 set-counter, 247 loop, 246 pop-frame, 245/249/
// 250/251 conditional jump, 242/243/244 conditional add, default).
// a0 = interpreter (+0x18 = pc/base), a1 = buffer (+0x0 value, +0x4 value
// stack, +0x13.. loop counters, +0x18 stack cursor, +0x19 flag byte).
// Exact route when the two copies fall: the 29CCC/44B78 jumptable donor
// splice (GAMELIBS_2A07C_DONOR + REPLACE_FUNC_BODY on the post objects +
// AudioSeq_HandleScriptFlowControl_rodata = 0x1020 pin + C_FILES filter-out).
/* AudioSeq_HandleScriptFlowControl EXACT 2026-10-24 (agent-c run 142, 96.64 -> 100): OoT's
 * AudioSeq_HandleScriptFlowControl with the CALL / LOOP pushes as depth copy + store +
 * separate increment (see the donor header). WIRED via REPLACE_FUNC_BODY donor splice:
 * the real C lives in the IDO 7.1 -O2 donor unit game_libs_o2_2A07C.c (119/119 words);
 * the splice renames the donor-local .rodata jumptable reloc to
 * AudioSeq_HandleScriptFlowControl_rodata, pinned to the USO table at +0x1020. Body below is a
 * placeholder for the splice. */
s32 AudioSeq_HandleScriptFlowControl(void *seqPlayer, void *state, s32 cmd, s32 cmdArg) {
    volatile int x = 0;
    return 0;
}


// AudioSeq_InitSequenceChannel (MERGED 2026-07-23: orphan 2A258 2-insn lui/addiu
// $t6 base pair is this fn's own hoisted preamble; was gl_func_0002A260,
// merged 0x8+0x14C=0x154; 4th hoisted-prologue mis-split retraction) —
// STRUCTURAL PASS (0x154 / 85 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). An object reset-to-defaults routine.
//
//   void gl_func_0002A260(O *obj) {
//     if (obj == &D_5280) return;                       // null sentinel
//     byte f = obj->b_0;
//     f &= ~0x80; f &= ~0x40; f &= ~0x20; f &= ~0x10;     // clear flag
//     f &= ~0x08; f &= ~0x04; f &= ~0x02;                  //  bits 1..7
//     obj->b_0 = f;
//     obj->h_14 = 0xF0;                                    // default
//     obj->h_10 = ...;                                      //  field
//     obj->h_26 = 0;                                        //  constants
//     obj->b_9  = ...;
//     ...  (0xFF / 0x40 / 0x80 / 0x03 / 0x01 literals) ...
//   }
//
// Struct-typing reference: clears the object's primary flag byte
//   (obj->0) bit-by-bit — bits 1 through 7 each masked off
//   individually (the GCC-emitted sequential andi 0xFF7F / 0xBF /
//   0xDF / 0xEF / 0xF7 / 0xFB / 0xFD pattern) — then stores a fixed
//   set of default constants into the object's fields (halfwords
//   obj->0x10 / 0x14 (=0xF0) / 0x26, byte obj->0x9, etc.; immediates
//   0xFF / 0x40 / 0x80 / 0x03 / 0x01). &D_5280 is the
//   no-object/null sentinel (early return). This is the
//   "reinitialise object to its default/idle state" entry of the
//   game_libs object subsystem (the state-clear counterpart to the
//   Audio_NoteInitForLayer attach / Audio_NoteVibratoUpdate channel-reset).
// Caps (DEFERRED): raw-word USO + sequential single-bit andi flag-
//   clear idiom (must match GCC's bit-by-bit emit order) — byte-
//   match needs USO mnemonic disasm. Real-C STRUCTURAL body below
//   per the analysis. Byte-match deferred.
//   Name pre-checked: no extern reuse.
/* AudioSeq_InitSequenceChannel EXACT 2026-10-23 (agent-c run 140, 95.29 -> 100):
 * AudioSeq_InitSequenceChannel (seqplayer.c). The residual was store order: OoT sets
 * vibratoRateTarget / vibratoRateStart (0x14 / 0x10 = 0x800) right before the extent
 * fields, not after the flag clears; with that order the old `if (1) {}` and the
 * hand-unrolled soundScriptIO fill are unnecessary (plain 8-iteration loop). */
extern int D_00000000;
extern int D_2A260_deflt; /* distinct placeholder: the obj+0x90 default-target global is a
                           * SEPARATE symbol from the sentinel base (target materializes two
                           * independent lui/addiu pairs; one shared extern would CSE). */
/* Whole-body decode 2026-06-01; redecoded 2026-07-18 (69.1 -> 87.8). Object reset:
 * skip the &D+0x5280 sentinel (base+0x5280 arithmetic NOT reloc-folded; the 2-insn
 * lui/addiu base pair is the AudioSeq_InitSequenceChannel stolen-prologue orphan, our
 * build emits it byte-identically as rows 0-1). 7-step clear cascade as direct RMW
 * statements `*p &= K` with first mask ~0x80 (andi 0xff7f) and the rest as 8-bit
 * literals 0xBF..0xFD (local-var chain narrows or DSEs; volatile widens to 0xffXX).
 * The &=0xFD step sits AFTER the sh 0x14/0x10/0x26 stores (sinks its sb below them,
 * and realigns the t-temp parity of the whole downstream). obj+0x90 default ptr is a
 * DISTINCT symbol from the sentinel base (shared extern would CSE into one lui pair).
 * -1 fill: 0xd0 store inside the loop after v1+=4 (becomes the bne delay slot).
 * Residual: sh 0x14/0x10 + addiu 0x800 scheduled ~10 slots earlier than target
 * (const-block interleave), or v1,a1 copy 2 slots early, prologue-orphan boundary. */
#define CH ((SequenceChannel *)obj)
void AudioSeq_InitSequenceChannel(char *obj) {
    unsigned char *p;
    int c, i;
    char *v1;

    if (obj == (char *)&gAudioCtx.sequenceChannelNone) {
        return;
    }
    p = (unsigned char *)obj;
    *p &= ~0x80;
    *p &= 0xBF;
    *p &= 0xDF;
    *p &= 0xEF;
    *p &= 0xF7;
    *p &= 0xFB;
    CH->transposition = 0;
    *p &= 0xFD;
    CH->bookOffset = 0;
    CH->stereo.asByte = 0;
    *(unsigned char *)(obj + 1) = 255; /* changes.asByte (the bitfield container's second byte) */ /* RAW: byte-lock: SequenceChannel models this byte as u32 bitfields with no byte member; lever tried: the four bitfield stores (changesFreqScale / Volume / Pan / Rest) emit an lbu read-modify-write, not the single sb 0xFF */

    CH->scriptState.depth = 0;
    CH->newPan = 64;
    CH->panChannelWeight = 128;
    CH->velocityRandomVariance = 0;
    CH->gateTimeRandomVariance = 0;
    CH->noteUnused = 0;
    CH->reverbIndex = 0;
    CH->targetReverbVol = 0;
    CH->gain = 0;
    CH->notePriority = 3;
    CH->someOtherPriority = 1;
    CH->delay = 0;
    CH->adsr.envelope = (AdsrEnvelope *)&D_2A260_deflt;
    CH->adsr.decayIndex = 240;
    CH->adsr.sustain = 0;
    CH->vibratoRateTarget = 2048;
    CH->vibratoRateStart = 2048;
    CH->vibratoDepthTarget = 0;
    CH->vibratoDepthStart = 0;
    CH->vibratoRateChangeDelay = 0;
    CH->vibratoDepthChangeDelay = 0;
    CH->vibratoDelay = 0;
    CH->filter = 0;
    CH->combFilterGain = 0;
    CH->combFilterSize = 0;
    CH->volume = 1.0f;
    CH->volumeScale = 1.0f;
    CH->freqScale = 1.0f;
    for (i = 0; i < 8; i++) {
        CH->seqScriptIO[i] = -1;
    }
    *(unsigned char *)obj = *(unsigned char *)obj & ~1;
    CALL(Audio_InitNoteLists)(obj + 0x94);
}
#undef CH

// AudioSeq_SeqChannelSetLayer — STRUCTURAL PASS (0x124 / 73 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A slot-array lazy-construct (allocate-on-demand).
//
//   int AudioSeq_SeqChannelSetLayer(S *base, int idx) {
//     Slot *s = base + idx*4;                           // slot array
//     if (s->w_50 != 0) { ... already built ... }
//     void *o = (*alloc)(&D_5368);                       // jal 0 USO
//     if (o == 0) { s->w_50 = 0; return -1; }             // alloc fail
//     s->w_50 = o;
//     (*initObj)(o);                                      // jal 0 USO
//     O *no = s->w_50;
//     byte fl = no->b_0;
//     no->b_0 = (fl | 0x80) & ~0x40;                       // mark ready
//     no->w_18 = src->w_8C;                                // copy field
//     ...
//   }
//
// Struct-typing reference: a per-index lazy object constructor over a
//   word-strided slot array (`base[idx]`, the live object pointer at
//   slot field +0x50). On first use it obtains the object from a
//   USO-relocated allocator (`jal 0` slot) keyed on the fixed
//   descriptor &D_5368 (same &D_53xx descriptor pool as
//   AudioHeap_DiscardFont / Audio_NotePoolClear), stores it back into
//   slot->0x50, runs a USO-relocated initializer, then stamps the new
//   object's flag byte +0 (set bit7 ready / clear bit6) and copies a
//   word into newobj->0x18 from a source +0x8C. Returns -1 on
//   allocation failure. The allocate-on-demand entry of the game_libs
//   object subsystem (companion to the Audio_NoteInitForLayer attach /
//   Audio_AllocNote destroy lifecycle).
// Caps (DEFERRED): raw-word USO + jal-0 USO-reloc alloc/init —
//   byte-match needs USO mnemonic disasm + reloc-pad jal infra.
//   Real-C STRUCTURAL body below per the analysis. Byte-match
//   deferred. Name pre-checked: no extern reuse.
#ifdef NON_MATCHING
extern int gl_func_0001CA10();
extern int D_00000000;
/* Whole-body decode 2026-06-27 (structural refit toward target shape). Slot array
 * base[idx] strided by 4; live object pointer at slot+0x50. Reuse branch passes the
 * already-loaded slot->0x50 directly (no reload); base is referenced via its param
 * (home-slot spill) so a3 is not separately stack-saved. Init: node->0x50=base,
 * node->0x18=base->0x8C, an 8-step flag cascade on node->0 (|0x80 then clear bits
 * 0x40..0x01 one at a time, each stored - volatile), node->0x1c=base->0x90, then
 * ~20 field clears + node->3=128, node->5=64, node->2=255, node->0x30/0x34=1.0,
 * node->0x38=0.0. */
int AudioSeq_SeqChannelSetLayer(char *base, int idx) {
    char *slot = base + idx * 4;
    char *s = *(char **)(slot + 0x50);
    char *no;
    volatile unsigned char *p;
    int c;

    if (s != 0) {
        gl_func_0001CA10(s);
    } else {
        no = (char *)gl_func_0001CA10((char *)&gAudioCtx.layerFreeList);
        if (no == 0) {
            *(int *)(slot + 0x50) = 0;
            return -1;
        }
        *(int *)(slot + 0x50) = (int)no;
    }
    no = *(char **)(slot + 0x50);
    *(int *)(no + 0x50) = (int)base;
    p = (volatile unsigned char *)no;
    c = *p;
    c |= 0x80;  *p = c;
    c &= ~0x40; *p = c;
    *(int *)(no + 0x18) = *(int *)(base + 0x8C);
    c &= ~0x20; *p = c;
    c &= ~0x10; *p = c;
    c &= ~0x08; *p = c;
    c &= ~0x04; *p = c;
    c &= ~0x02; *p = c;
    *(int *)(no + 0x1C) = *(int *)(base + 0x90);
    c &= ~0x01; *p = c;
    *(unsigned char *)(no + 0x18) = 0;
    *(unsigned char *)(no + 1) = 0;
    *(unsigned char *)(no + 0x20) = 0;
    *(unsigned char *)(no + 0x6C) = 0;
    *(unsigned char *)(no + 3) = 128;
    *(unsigned char *)(no + 5) = 64;
    *(short *)(no + 0x10) = 0;
    *(short *)(no + 8) = 0;
    *(short *)(no + 0xA) = 0;
    *(short *)(no + 0xC) = 0;
    *(int *)(no + 0x2C) = 0;
    *(int *)(no + 0x48) = 0;
    *(unsigned char *)(no + 2) = 255;
    *(float *)(no + 0x30) = 1.0f;
    *(float *)(no + 0x34) = 1.0f;
    *(float *)(no + 0x38) = 0.0f;
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", AudioSeq_SeqChannelSetLayer);
#endif

/* AudioSeq_SeqLayerDisable: MATCH 2026-07-15 (agent-h) via DE-NAMING: no locals at
 * all — `*a0 &= 0xFF7F; *a0 |= 0x40;` puts every value in the ugen t-ring
 * (named raw/val forms colored to $v0/$v1 = the old "post-call $v-vs-$t
 * regalloc cap"). Store-to-load forwarding supplies the masked value to the
 * |= statement (ori before both sb's). Final ring slot (andi $t9 not $t8,
 * ori $t0): the masked store needs an `(unsigned short)` cast — the folded
 * narrowing cvt burns exactly one ring temp. 15/15 words. */
extern int gl_func_00000000();

void AudioSeq_SeqLayerDisable(unsigned char *a0) {
  if (a0 == 0)
  {
    return;
  }
  CALL(Audio_SeqLayerNoteDecay)((void *) a0);
#ifdef PORT
  *a0 &= ~AUDIO_FLAGBIT(0); /* layer->enabled = 0 */
  *a0 |= AUDIO_FLAGBIT(1);  /* layer->finished = 1 */
#else
  *a0 = (unsigned short)(*a0 & 0xFF7F);
  *a0 |= 0x40;
#endif
}

/* AudioSeq_SeqLayerFree: obj-deinit helper. obj = a0[a1].field_0x50 (slot = a0 + a1*4,
 * field at +0x50); if non-NULL: gl_func(&D_0+0x5368, obj+0x70), gl_func(obj), then
 * clear the slot to NULL.
 * MATCH: indexing a0 as int** with element index (a1 + 0x14)  [0x14 = 0x50/4]
 * makes IDO pack the two pointer spills tightly (frame -0x20); the char*-pointer-
 * arithmetic form (a0 + a1*4) left a 4-byte spill gap (-0x28). Array-index vs
 * char*-arith changes spill-slot frame packing. Byte-exact (80 bytes). */
void AudioSeq_SeqLayerFree(SequenceChannel *channel, int layerIndex) {
    SequenceLayer *layer = channel->layers[layerIndex];
    if (layer != 0) {
        CALL(AudioSeq_AudioListPushBack)(&gAudioCtx.layerFreeList, &layer->listItem);
        CALL(AudioSeq_SeqLayerDisable)(layer);
        channel->layers[layerIndex] = 0;
    }
}

// AudioSeq_SequenceChannelDisable — STRUCTURAL PASS (0x164 / 89 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 2-jr USO bundle
// (named fn + 1 trailing helper) — deferred USO re-split. The named
// leading fn is an object multi-element constructor.
//
//   void AudioSeq_SequenceChannelDisable(O *obj) {
//     for (int i = 0; i < 8; i++)
//       (*initElem)(obj, i);                            // 0x0C00FADE
//     (*initTail)(&obj->_94);                            // jal 0 USO
//     byte f = obj->b_0;
//     f &= ~0x80;                                         // clear bit7
//     obj->b_0 = f;
//     obj->b_0 = f | 0x40;                                // set bit6
//   }
//
// Struct-typing reference: constructs a composite object by running
//   the fixed USO-relocated per-element initializer 0x0C00FADE
//   (≈0x3EB78) for each of its 8 sub-elements (index 0..7), then a
//   second USO-relocated init on the embedded sub-block at obj+0x94,
//   and finally stamps the object's primary flag byte +0 — clearing
//   bit7 and setting bit6 (the "constructed / not-yet-active" marker
//   the AudioSeq_SeqChannelSetLayer lazy-construct also uses). An 8-channel
//   object constructor in the game_libs object subsystem (the
//   build-all-channels counterpart to Audio_NoteVibratoUpdate's
//   reset-all-channels). The 1 trailing bundled helper is its
//   per-channel leaf, left for the deferred USO re-split.
// Caps (DEFERRED): raw-word USO + fixed/jal-0 USO-reloc per-element
//   inits (0x3EB78) — byte-match needs USO mnemonic disasm + reloc-
//   pad jal infra. STALE 2-jr-bundle comment: grep -c 03E00008 = 1
//   (.s now single fn). Real-C STRUCTURAL body below per the
//   analysis. Byte-match deferred. Name pre-checked: no extern reuse.
/* AudioSeq_SequenceChannelDisable — EXACT (2026-07-03, agent-e): 26/27 raw words in build/non_matching .o;
 * the single word-9 "diff" is the R_MIPS_26 site jal gl_ref_0003EB78, which ld bakes to
 * 0x0C00FADE (0x3EB78 >> 2 = 0xFADE) = the target word. objdiff fuzzy = 100.0.
 *
 * Levers used:
 *  - NONZERO baked jal 0x0C00FADE -> gl_ref_0003EB78 call-side mapping (MATCHING_WORKFLOW
 *    2026-06-22 entry). Added `gl_ref_0003EB78 = 0x0003EB78;` to undefined_syms_auto.txt.
 *  - `i != 8` loop condition -> bnel + register-held bound (li s2,8).
 *  - Natural both-store RMW pair on the flag byte (IDO_CODEGEN 31784 entry) gives the
 *    andi/sb/ori/sb order + reload CSE; the subsumed `& 0xFFFF` on statement 1 burns
 *    EXACTLY ONE ucode rotation slot, moving the whole tail temp ring +1:
 *    t6/t8/t9 -> t6/t9/t0 (target). (LL mask = +5 quantum, too many; bitfield-clear and
 *    compound-assign = 0.)
 */
extern int gl_func_00000000();
extern int gl_ref_0003EB78();  /* baked USO jal 0x0C00FADE = real per-element init @0x3EB78 */

void AudioSeq_SequenceChannelDisable(unsigned char *obj) {
    int i;
    for (i = 0; i != 8; i++) {
        gl_ref_0003EB78(obj, i);
    }
    CALL(Audio_NotePoolClear)(obj + 0x94);  /* real callee: jal-0 USO placeholder (sub-block init) */
#ifdef PORT
    obj[0] &= ~AUDIO_FLAGBIT(0); /* enabled = 0 */
    obj[0] |= AUDIO_FLAGBIT(1);  /* finished = 1 */
#else
    obj[0] = (obj[0] & 0xFF7F) & 0xFFFF;
    obj[0] = obj[0] | 0x40;
#endif
}

/* Required in undefined_syms_auto.txt:
 * gl_ref_0003EB78 = 0x0003EB78;
 */

/* AudioSeq_SequencePlayerSetupChannels — EXACT 62/62 words (2026-07-08, agent-e). Reloc-free.
 * Bitmask scatter-copy: for each set bit i of the low 16 bits of a1, copy 3 bytes
 * (base[5]->p[7], base[3]->p[3], base[2]->p[2]) where p = *(int*)(base + 0x38 + i*4).
 * IDO unrolls by 4 (i steps 0,4,8,12; bound 16 register-held in a3).
 *
 * Levers (closed the 90.73% 35-diff base/i/chain rotation v0/v1/a2 -> a2/v0/v1):
 *  - Explicit int chain var `s = a1; if (s & 1) ...; a1 = s >> 1;` — int s gives sra
 *    (not srl) and materializes the per-step andi 0xFFFF / move v1 normalize chain.
 *  - Coloring = unconstrained greedy in first-ucode-appearance order: dead
 *    `while (0) { i = 0; }` + `while (0) { s = a1; }` anchors BEFORE `base = a0`
 *    put i and s ahead of base -> i=$v0, s=$v1, base=$a2 (target), zero emission.
 *  - Real inits ordered `base = a0; i = 0;` AFTER the anchors so the two entry
 *    moves EMIT in target order (move a2,a0 before move v0,zero) while the dead
 *    appearances still control coloring.
 *  - Param a0 evicted (dead after base copy) -> loaded element ptr reuses $a0.
 * The while(0) anchors are LOAD-BEARING — do not clean them up. */
void AudioSeq_SequencePlayerSetupChannels(a0, a1)
unsigned char *a0;
unsigned short a1;
{
    unsigned char *base;
    int i;
    int s;
    while (0) { i = 0; }
    while (0) { s = a1; }
    base = a0;
    i = 0;
    for (; i != 16; i++) {
        s = a1;
        if (s & 1) {
            a0 = *(unsigned char **)&((SequencePlayer *)base)->channels[i];
            a0[7] = base[5];
            a0[3] = base[3];
            a0[2] = base[2];
        }
        a1 = s >> 1;
    }
}

// AudioSeq_SequencePlayerDisableChannels — STRUCTURAL PASS (0x80 / 32 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A 0x40-slot table sweep over the &D_5280 array.
//
//   void AudioSeq_SequencePlayerDisableChannels(S *tbl, int arg) {
//     S *dflt = &D_5280;                                // default ptr
//     for (int i = 0; i < 0x40; i++) {                    // 64 slots
//       void *e = tbl->w_38;                              // slot value
//       if (e != dflt) {                                  // non-default
//         (*handler)(e, …);                                // jal 0 USO
//       }
//       tbl += 4;                                          // word stride
//     }
//   }
//
// Struct-typing reference: walks a fixed 0x40 (64)-entry word-strided
//   table, comparing each slot's pointer field (+0x38) against the
//   shared default/sentinel &D_5280 (the same null-object sentinel
//   gl_func_0002A260 / AudioSeq_SequenceChannelDisable test). Every slot that has
//   been populated (differs from the &D_5280 default) is passed to a
//   USO-relocated per-slot handler (`jal 0` slot). The caller arg is
//   threaded through. A bulk "apply to all live slots" sweep over a
//   bounded object table in the game_libs object subsystem (the
//   apply-all counterpart to the AudioSeq_SeqChannelSetLayer lazy slot
//   constructor).
// Caps (DEFERRED): raw-word USO + jal-0 USO-reloc per-slot handler —
//   byte-match needs USO mnemonic disasm + reloc-pad jal infra.
//   Real-C STRUCTURAL body below per the analysis. Byte-match
//   deferred. Name pre-checked: no extern reuse.
// AudioSeq_SequencePlayerDisableChannels (game_libs, -O2 USO) — BYTE-EXACT (agent-b 2026-06-21).
//   Bulk "apply to all live slots" sweep: for each of 16 table entries, if the
//   slot's +0x38 word differs from the default object (&D_0+0x5280), invoke the
//   per-slot handler. Landed via the held-base-pointer lever + 3 codegen
//   levers: (1) the `(x != dflt) == 1` boolean form reproduces the target's
//   xor/sltu/bnel-against-1 idiom and 5-saved-reg/0x30 frame; (2) declaring
//   the held base as `s32` (its integer value, used only by-value) — not a
//   `char *` — colors it into s2 (lower) ahead of the held constant 1 (s3),
//   matching target (char* form mis-colored: 9 diffs); (3) the `for`-loop
//   with comma-init `(var_s0=0, var_s1=arg0; ...)` schedules the dflt-lo addiu
//   ahead of the two zero-cost moves in the prologue, closing the last 3-word
//   as1 scheduler tie. gl_func_00000000 = canonical USO placeholder callee.
extern int gl_func_00000000();
void AudioSeq_SequencePlayerDisableChannels(char *arg0, s32 arg1) {
    s32 dflt = (s32)&gAudioCtx.sequenceChannelNone;
    s32 var_s0;
    char *var_s1;

    for (var_s0 = 0, var_s1 = arg0; var_s0 != 0x40; var_s0 += 4, var_s1 += 4) {
        s32 temp_a0 = *(s32 *)&((SequencePlayer *)var_s1)->channels[0]; /* var_s1 walks channels[i] */
        if ((temp_a0 != dflt) == 1) {
            CALL(AudioSeq_SequenceChannelDisable)(temp_a0);
        }
    }
}

// AudioSeq_SequenceChannelEnable — STRUCTURAL PASS (0x98 / 38 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A slot-object reinitializer — SIBLING of the
// AudioSeq_SequenceChannelDisable 8-channel constructor.
//
//   void AudioSeq_SequenceChannelEnable(S *base, int idx, int a2) {
//     idx &= 0xFF;
//     O *o = (base + idx*4)->w_38;                       // slot object
//     byte f = o->b_0;
//     o->b_88 = 0;
//     o->w_70 = a2;                                       // store arg
//     o->b_0  = (f | 0x80) & ~0x40;                        // ready mark
//     o->h_1E = 0;
//     for (int i = 0; i < 8; i++)
//       (*initElem)(o, i);                                // 0x0C00FADE
//   }
//
// Struct-typing reference: reinitialises the object held in slot
//   base[idx*4]->0x38 (the same word-strided slot array
//   AudioSeq_SeqChannelSetLayer lazily fills / AudioSeq_SequencePlayerDisableChannels sweeps). It
//   clears byte o->0x88 and halfword o->0x1E, stores the caller arg
//   into word o->0x70, stamps the flag byte o->0 (set bit7 ready /
//   clear bit6 — same constructed marker as AudioSeq_SequenceChannelDisable /
//   AudioSeq_SeqChannelSetLayer), then re-runs the fixed per-element initializer
//   0x0C00FADE (≈0x3EB78) for all 8 sub-elements. The
//   reinit-existing-slot counterpart to the AudioSeq_SequenceChannelDisable
//   construct-fresh path.
// 2026-05-31: 72.58% -> 93.39% by fixing two errors: (1) the flag byte o->0 is
//   stored TWICE — `o->0 = f|0x80` then `o->0 = (f|0x80)&~0x40` (set bit7, then
//   clear bit6, as separate stores), not one combined store; (2) the per-element
//   loop is CONDITIONAL — `if ((o + i*4)->0x50 != 0) initElem(o, i)` — not
//   unconditional.
// 2026-06-20 (agent-b): body now BYTE-EXACT (38/38 words, 7 diffs left, ALL pure
//   temp-register-ring numbering). Re-derived 3 real fixes: (a) idx is an
//   `unsigned char` PARAM (homes `sw a1,44` + `andi a1,0xff`); (b) addu operand
//   order base+idx*4 (a0 as rs) via array-index form `((char**)(base+0x38))[idx]`
//   (plain `base+idx*4` puts the scaled index as rs); (c) keep BOTH flag stores
//   via `*o = *o|0x80; *o &= 0xBF` (mask 0xBF not ~0x40). Residual: lbu result
//   lands in t8 (cached form: v0), target wants t9 — uniform +1 temp-ring offset
//   invariant to every C form tried; permuter 38k iters no crack. Genuine
//   allocno-numbering cap.
/* AudioSeq_SequenceChannelEnable — EXACT (2026-07-03, agent-e): 37/38 raw words in build/non_matching .o;
 * the single word-26 "diff" is the R_MIPS_26 site jal gl_ref_0003EB78, which ld bakes to
 * 0x0C00FADE (0x3EB78 >> 2 = 0xFADE) = the target word. objdiff fuzzy = 100.0.
 *
 * The 2026-06-20 agent-b "uniform +1 temp-ring offset / genuine allocno-numbering cap
 * (permuter 38k iters)" is DISPROVEN: one subsumed `& 0xFFFF` mask on the flag-byte load
 * (byte-ranged value, so uopt range-folds it to ZERO emitted instructions) burns exactly
 * one ucode rotation slot ahead of the lbu, shifting the whole temp ring +1:
 * lbu t8->t9, ori t0->t1, andi t1->t2, loop lw t2->t3 (incl. beqzl operand). All other
 * agent-b levers retained: unsigned char idx param (sw a1,44 + andi a1,0xff homes),
 * array-index form ((char**)(base+0x38))[idx] for the addu operand order, both flag
 * stores via `|0x80` then `&= 0xBF`.
 * Same lever as AudioSeq_SequenceChannelDisable's tail (subsumed-mask single-slot ring burn).
 */
extern int gl_func_00000000();
extern int gl_ref_0003EB78();  /* baked USO jal 0x0C00FADE = real per-element init @0x3EB78 */

void AudioSeq_SequenceChannelEnable(SequencePlayer *seqPlayer, unsigned char idx, u8 *script) {
    SequenceChannel *o;
    char *p;
    int i;
    o = seqPlayer->channels[idx];
    o->scriptState.depth = 0;
    o->scriptState.pc = script;
#ifdef PORT
    *(unsigned char *)o |= AUDIO_FLAGBIT(0);  /* enabled = 1 */
    *(unsigned char *)o &= ~AUDIO_FLAGBIT(1); /* finished = 0 */
#else
    *(unsigned char *)o = (*(unsigned char *)o & 0xFFFF) | 0x80; /* enabled = 1 (byte form) */
    *(unsigned char *)o &= 0xBF;                                  /* finished = 0 */
#endif
    o->delay = 0;
    p = (char *)o; /* layers[i] through a shifted cursor */
    for (i = 0; i < 8; i++) {
        if (((SequenceChannel *)p)->layers[0] != NULL) {
            gl_ref_0003EB78(o, i);
        }
        p += 4;
    }
}

/* Required in undefined_syms_auto.txt:
 * gl_ref_0003EB78 = 0x0003EB78;
 */

// AudioSeq_SequencePlayerDisable — STRUCTURAL PASS (0x12C / 75 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 4-jr USO bundle
// (named fn + 3 trailing helpers) — deferred USO re-split. The named
// leading fn is an object commit / select-finalize.
//
//   void AudioSeq_SequencePlayerDisable(O *o) {
//     (*pre)(o, 0xFFFF);                                // 0x0C00FB4B
//     (*sub)(&o->_9C);                                   // jal 0 USO
//     byte f = o->b_0;
//     o->b_0 = f | 0x40;                                  // set bit6
//     int m = o->b_4 & 0x7F;
//     o->b_0 = ... & ~0x80;                                // clear bit7
//     int r = (*dispatch)(m);                              // jal 0 USO
//     if (r) (*onA)(o->b_4, 3);                            // mode 3
//     if (o->b_5 == ...) (*onB)(o->b_5, 4);                // mode 4
//     short cur = *(short*)(&D_0 + 0x23FA);                 // selection
//     if (o->b_5 != 1) cur = *(short*)(&D_0 + 0x2406);
//     *(int*)(&D_0 + 0x23DC) = ...;                         // commit
//   }
//
// Struct-typing reference: finalises/commits an object selection.
//   The object's flag byte +0 has bit6 set and bit7 cleared (the
//   "committed/selected" transition); bytes +0x4 / +0x5 are mode
//   selectors masked to 7-bit and dispatched to USO-relocated
//   handlers (`jal 0` slots) with mode constants 3 / 4; the embedded
//   sub-block at o+0x9C gets its own init. The selection-state
//   globals updated — halfword &D_0+0x23FA / &D_0+0x2406 and word
//   &D_0+0x23DC — are the same current-selection region the
//   gl_func_0002349C teardown / gl_func_00026CF0 submit / gl_func_
//   00023838 decoder touch. The "commit the active selection" entry
//   of the game_libs registry/object subsystem.
// 2026-06-22 STRUCTURAL FIX (96.16->98.37%): target keeps BOTH stores to
//   o[0] (sb f|0x40 ; sb (f|0x40)&0x7F) — IDO dead-store-eliminated the
//   first when the masked value was computed from a register. Forcing the
//   masked store to RE-READ o[0] (`*o = *o & 0x7F`) makes IDO retain store1
//   and forward the register (no extra reload), matching the target's
//   sb/andi/sb shape. Residual: uniform register-coloring shift from the
//   first body temp (target lbu->t7 skips v1; build lbu->v1, then tN->t(N-2)
//   cascade) — call-return v0/v1 liveness coloring; not C-reachable.
// Caps (DEFERRED): raw-word USO + jal-0 USO-reloc dispatch + register
//   coloring (above) — byte-match deferred. STALE 4-jr-bundle comment:
//   grep -c 03E00008 = 1 (.s now single fn). Name pre-checked: no extern reuse.
// re-audited 2026-10-15 with lever kit: EXACT. The "call-return v0/v1
//   colouring" residual was the flag byte's SPELLING: bit6 set / bit7 clear
//   are BITFIELD stores (`o->b6 = 1; o->b7 = 0;`, MSB-first u8 bitfield), not
//   a named `f` + masks -- the named byte took v1 and the bitfield's
//   zero-emission `& 0xFF` burns the one ring slot (lbu t7, ori t9, andi t0).
//   Equivalent byte form: `*o = (*o & 0xFF) | 0x40; *o &= 0x7F;`. The arg
//   `m` is the plain reload *(u8 *)(o + 4) in the call.
extern int gl_func_00000000();
extern int gl_func_0003ED2C();
extern int D_00000000;
typedef struct { unsigned char b7 : 1; unsigned char b6 : 1; unsigned char rest : 6; } BF2A7D8;
/* run 518: SequencePlayer / gAudioCtx fields (OoT seqplayer.c). b6 / b7 are
 * finished / enabled through the u8-container view (the u32 audio.h bitfield
 * would change the loads). */
void AudioSeq_SequencePlayerDisable(SequencePlayer *seqPlayer) {
    int r;
    gl_func_0003ED2C(seqPlayer, 0xFFFF);
    CALL(Audio_NotePoolClear)(&seqPlayer->notePool);
    ((BF2A7D8 *)seqPlayer)->b6 = 1;
    ((BF2A7D8 *)seqPlayer)->b7 = 0;
    r = CALL(AudioLoad_IsSeqLoadComplete)(seqPlayer->seqId);
    if (r != 0) {
        CALL(AudioLoad_SetSeqLoadStatus)(seqPlayer->seqId, 3);
    }
    if (CALL(AudioLoad_IsFontLoadComplete)(seqPlayer->defaultFont) != 0) {
        CALL(AudioLoad_SetFontLoadStatus)(seqPlayer->defaultFont, 4);
    }
    if (seqPlayer->defaultFont == gAudioCtx.fontCache.temporary.entries[0].id) {
        gAudioCtx.fontCache.temporary.nextSide = 1;
    } else if (seqPlayer->defaultFont == gAudioCtx.fontCache.temporary.entries[1].id) {
        gAudioCtx.fontCache.temporary.nextSide = 0;
    }
}

// Doubly-linked-list insert-at-head: link a1 before a0's current head.
void AudioSeq_AudioListPushBack(int *a0, int *a1) {
    if (*a1 != 0) {
        return;
    }
    ((AudioListItem *)*a0)->next = (AudioListItem *)a1;
    *a1 = *a0;
    a1[1] = (int)a0;
    *a0 = (int)a1;
    a0[2] = a0[2] + 1;
    a1[3] = a0[3];
}

/* AudioSeq_AudioListPopBack: doubly-linked-list node detach. splat's jr-ra
 * heuristic mis-split this into 0002A8C4 (the v1==a0 early-return preamble)
 * and 0002A8D8 (the detach body, reached via the bnel over the early return);
 * both were mislabeled caps. Merged it is one function: $v1 is a0->next set in
 * the preamble, NOT caller-set. */
int AudioSeq_AudioListPopBack(AudioListItem *list) {
    AudioListItem *item = list->prev;
    if (item == list) {
        return 0;
    }
    item->prev->next = list;
    list->prev = item->prev;
    item->prev = 0;
    list->u.count = list->u.count - 1;
    return (int)item->u.value;
}

/* AudioSeq_InitLayerFreelist: pool bring-up over the registry block (bootup.uso Data
 * sym1255 @0x345C0 = gAudioContext_345c0; every HI16/LO16 pair in the body is that
 * symbol with the offset baked as the addend). The list anchor at +0x5368 is
 * made empty (head = tail = &anchor, +0x5370/+0x5374 = 0), then 64 0x80-byte
 * elements at +0x32F0 get w8 = &table[i] (+0x3280, stride 0x80), w0 = 0 and are
 * registered with the anchor through the blank jal (TextReloc sym1268 = text
 * 0x3EEF0 = splat 0x2A884). BYTE-EXACT 40/40 from the plain INDEXED loop: IDO's
 * strength reduction makes the s0 store cursor (&REG + i*0x80, a fresh `lui s0;
 * addiu s0,0` separate from the v0 used by the 4 anchor stores), the s1 element
 * cursor (the call arg) and the s2 table cursor, and replaces `i < 64` with
 * `s1 != s4` (s4 = &REG + 0x52F0). The old NM wrap (70.65) spelled the cursors
 * as hand-held pointers, which is what made IDO merge/derive the bases. */
/* gAudioCtx through this function's own base (gAudioContext_345c0 = the same
 * Data block, sym1255 addend 0). */
#define gAudioCtx_2A904 (*(AudioContext *)&gAudioContext_345c0)
void AudioSeq_InitLayerFreelist(void) {
    int i;
    gAudioCtx_2A904.layerFreeList.prev = &gAudioCtx_2A904.layerFreeList;
    gAudioCtx_2A904.layerFreeList.next = &gAudioCtx_2A904.layerFreeList;
    gAudioCtx_2A904.layerFreeList.u.count = 0;
    gAudioCtx_2A904.layerFreeList.pool = NULL;
    for (i = 0; i < 64; i++) {
        gAudioCtx_2A904.sequenceLayers[i].listItem.u.value = &gAudioCtx_2A904.sequenceLayers[i];
        gAudioCtx_2A904.sequenceLayers[i].listItem.prev = NULL;
        CALL(AudioSeq_AudioListPushBack)(&gAudioCtx_2A904.layerFreeList, &gAudioCtx_2A904.sequenceLayers[i].listItem);
    }
}
#undef gAudioCtx_2A904

unsigned char AudioSeq_ScriptReadU8(unsigned char **a0) {
    unsigned char v = **a0;
    *a0 = *a0 + 1;
    return v;
}

/* AudioSeq_ScriptReadS16: big-endian signed 16-bit reader over a byte-stream
 * cursor (**a0). Reads two bytes via *p++, storing the advanced cursor back to
 * *a0 after each byte. The intermediate `short v` keeps IDO's inner sign-extend
 * ((v<<8)<<16>>16) that a folded int expr elides, and `byte | v` (not v | byte)
 * fixes the OR operand order. Byte-exact. */
short AudioSeq_ScriptReadS16(unsigned char **a0) {
    short v;
    v = *(*a0)++ << 8;
    v = *(*a0)++ | v;
    return v;
}

/* AudioSeq_ScriptReadCompressedU16: 1-or-2-byte big-endian varint reader over a cursor
 * (**a0). EXACT 16/16 (2026-07-08, re-grind of the documented delay-copy cap).
 * Recipe: (1) named p decl'd FIRST = candidate 0 -> cursor colors $v0, byte $v1;
 * (2) pre-branch copy r = v with r read ONLY inside the if (at the shift) and
 * v live on both paths -> copyprop can't kill it, uopt emits move a1,v1 and
 * as1 steals it into the beqz delay (this was the old residual: post-branch
 * copies always CSE'd; the pre-branch return-web split survives); (3) second
 * access as bare *(*a0) -> store-to-load forwarding reuses $t6, fresh addiu $t9
 * (never post-inc a single named p through both reads: folds to in-place addiu);
 * (4) dead while-zero { v += 1; } anchors after v = r << 8 and v &= 0x7F00
 * give each single-use def a second (zero-emission) ref so uopt materializes
 * the chain in $v1 instead of folding into t9/t0 expression temps; (5) (*a0)++
 * as its own LAST statement puts the sw $t9 after the andi 0xFFFF. Reloc-free;
 * game_libs baked-reloc => objdiff-fuzzy is the metric (no per-fn ROM verify). */
int AudioSeq_ScriptReadCompressedU16(unsigned char **a0) {
    unsigned char *p = *a0;
    int v = *p;
    int r = v;
    *a0 = p + 1;
    if (v & 0x80) {
        v = r << 8;
        while (0) { v += 1; }
        v &= 0x7F00;
        while (0) { v += 1; }
        v = *(*a0) | v;
        v &= 0xFFFF;
        (*a0)++;
    }
    return v;
}

// AudioSeq_SeqLayerProcessScript — STRUCTURAL PASS (0x104 / 65 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). An object per-frame advance / step with a fixed step
// chain.
//
//   void AudioSeq_SeqLayerProcessScript(O *o) {
//     int s = o->w_0;
//     if (s < 0) return;                                // sign-bit gate
//     short c = o->h_8;                                  // frame counter
//     if (c >= 2) {
//       o->h_8 = c - 1;                                   // tick down
//       if (o->h_A < o->h_8) return;                       // not yet
//     }
//     (*pre)();                                           // jal 0 USO
//     o->b_0 |= 0x20;                                     // mark stepped
//     jal 0x3F1A0(o);                                     // 0x0C00FC68
//     jal 0x3F388(o);                                     // 0x0C00FCE2
//     int r = ...;
//     if (r == -1) return;
//     jal 0x3FC60(o);                                     // 0x0C00FF18
//   }
//
// Struct-typing reference: a per-frame keyframe/animation advance.
//   word o->0 carries an enable in its sign bit (negative = inactive,
//   early return) and a flag set whose bit5 is OR-marked once a step
//   fires; halfword o->8 is a frame countdown decremented toward the
//   halfword o->0xA threshold. When the counter reaches the threshold
//   the function runs a fixed three-stage USO-relocated step pipeline
//   — 0x0C00FC68 (≈0x3F1A0) → 0x0C00FCE2 (≈0x3F388) → 0x0C00FF18
//   (≈0x3FC60) — short-circuiting if the middle stage returns -1.
//   The object-tick/advance leaf of the game_libs object subsystem
//   (sibling to the Audio_GetVibratoFreqScale tween / Audio_SequencePlayerProcessSound ramp
//   steppers).
// Caps (DEFERRED): raw-word USO + fixed-target step pipeline
//   (0x3F1A0 → 0x3F388 → 0x3FC60) — byte-match needs USO mnemonic
//   disasm + reloc-pad jal infra. Real-C STRUCTURAL body below per
//   the analysis. Byte-match deferred. Name pre-checked: no extern
//   reuse.
// EXACT 2026-10-15 (agent-c; was NM 82.5). Fixes vs the old wrap:
//   (1) word 0 is a bitfield word: b31 gates entry (srl 31; beqzl), b29 is
//   both the countdown latch (sll 2; bltz) and the `o->b0 |= 0x20` set
//   (lbu/ori/sb), b28 is the final OR term; (2) the countdown decrements
//   BEFORE testing b29 -- the `sh` sits in the bltz delay slot, executed on
//   both paths, which is why `addiu t7,v1,-1` fills the earlier bnez slot;
//   (3) the 3f22c call takes the 3f708 result as a second arg (target
//   `or a1,v0,zero` after 3f708 keeps r in a1 for the merge); (4) the five
//   in-unit jals are baked words -> gl_ref_<addr> pins.
extern int gl_ref_0003F1A0();
extern int gl_ref_0003F388();
extern int gl_ref_0003FC60();
extern int gl_ref_0003F708();
extern int gl_ref_0003F22C();
typedef struct {
    unsigned b31 : 1;
    unsigned b30 : 1;
    unsigned b29 : 1;
    unsigned b28 : 1;
    unsigned rest : 28;
    int w4;
    short h8;
    short hA;
    char pad[0x2C - 0xC];
    int w2C;
} AA30;
void AudioSeq_SeqLayerProcessScript(AA30 *o) {
    int r;
    if (!o->b31) return;
    if (o->h8 >= 2) {
        o->h8--;
        if (o->b29) return;
        if (o->hA < o->h8) return;
        CALL(Audio_SeqLayerNoteDecay)(KR_ARG0(o));
        o->b29 = 1;
        return;
    }
    gl_ref_0003F1A0(o);
#ifdef PORT /* a layer script outside its sequence (garbage control flow): free the layer (plan 15.13) */
    {
        extern int port_audio_seq_has(SequencePlayer *seqPlayer, u8 *pc);
        extern void port_audio_layer_fault(SequenceLayer *layer);
        SequenceLayer *layer = (SequenceLayer *)o;
        if (!port_audio_seq_has(layer->channel->seqPlayer, layer->scriptState.pc)) {
            port_audio_layer_fault(layer);
            return;
        }
    }
#endif
    r = gl_ref_0003F388(o);
    if (r == -1) return;
    r = gl_ref_0003FC60(o, r);
    if (r != -1) {
        r = gl_ref_0003F708(o, r);
    }
    if (r != -1) {
        gl_ref_0003F22C(o, r);
    }
    if (o->b29 != 1) return;
    if (o->w2C != 0 || o->b28) {
        CALL(Audio_SeqLayerNoteDecay)(o);
    }
}

// AudioSeq_SeqLayerProcessScriptStep1 — STRUCTURAL PASS (0x8C / 35 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A small object state-transition / latch.
//
//   void AudioSeq_SeqLayerProcessScriptStep1(O *o) {
//     int s = o->w_0;
//     if ((s << 3) >= 0) {                              // flag bit gate
//       (*notify)(o->w_2C);                              // jal 0 USO
//     }
//     if (o->w_2C != 0 && o->w_48 == ...) {
//       int st = o->b_20 & ~0x80;                         // strip bit7
//       if (st == 1 || st == 2) {
//         o->b_20 = 0;                                     // reset state
//         o->b_0 |= 0x01;                                  // set bit0
//       }
//     }
//   }
//
// Struct-typing reference: a per-object phase latch. word o->0 holds
//   a flag set (one bit, exposed by the `s << 3` sign test, gates a
//   USO-relocated notify on the parent); word o->0x2C is the
//   parent/owner back-link, o->0x48 a link pointer. Byte o->0x20 is a
//   transient state code whose bit7 is masked off; if the remaining
//   value is 1 or 2 the state is consumed (o->0x20 = 0) and the
//   object's primary flag o->0 has bit0 set (a "transition complete /
//   needs-redraw" marker). A state-acknowledge leaf in the game_libs
//   object subsystem (operates on the same o->0/0x20/0x2C fields the
//   Audio_SeqLayerDecayRelease detach / AudioSeq_SequencePlayerDisable commit use).
// Caps (DEFERRED): raw-word USO + jal-0 USO-reloc notify — byte-
//   match needs USO mnemonic disasm + reloc-pad jal infra. Real-C
//   STRUCTURAL body below per the analysis. Byte-match deferred.
//   Name pre-checked: no extern reuse.
// AudioSeq_SeqLayerProcessScriptStep1 — STRUCTURAL PASS (0x8C / 35 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A small object state-transition / latch.
//
//   void AudioSeq_SeqLayerProcessScriptStep1(O *o) {
//     int s = o->w_0;
//     if ((s << 3) >= 0) {                              // flag bit gate
//       (*notify)(o->w_2C);                              // jal 0 USO
//     }
//     if (o->w_2C != 0 && o == o->w_48) {                // self back-link
//       (*notify)();                                     // second jal 0 USO
//       int st = o->b_20 & ~0x80;                        // strip bit7
//       if (st == 1 || st == 2) {
//         o->b_20 = 0;                                    // reset state
//         o->b_0 |= 0x01;                                 // set bit0
//       }
//     }
//   }
//
// Struct-typing reference: a per-object phase latch. word o->0 holds
//   a flag set (one bit, exposed by the `s << 3` sign test, gates a
//   USO-relocated notify on the parent); word o->0x2C is the
//   parent/owner back-link, o->0x48 a self/link pointer (the gate is
//   `o == o->0x48`, beql/bnel-likely guarded). Byte o->0x20 is a
//   transient state code whose bit7 is masked off; if the remaining
//   value is 1 or 2 the state is consumed (o->0x20 = 0) and the
//   object's primary flag o->0 has bit0 set (a "transition complete /
//   needs-redraw" marker). A state-acknowledge leaf in the game_libs
//   object subsystem (operates on the same o->0/0x20/0x2C fields the
//   Audio_SeqLayerDecayRelease detach / AudioSeq_SequencePlayerDisable commit use).
// 2026-07-17 AUDIT REWRITE (agent-h, 68.69% -> 27/35 words exact, all 8
//   residual diffs pure temp-ring numbering). THREE decode errors fixed vs
//   the old lift: (1) the self-link check is `o == PARENT->w_48` — target
//   `lw t9,0x48(v0)` bases off the w_2C value (named local p, colored v0),
//   not off o; (2) the two notify calls are IF / ELSE-IF arms (bltzl to the
//   else check; taken-likely delay holds p's load) and take NO args;
//   (3) `b_20 = 0` is guarded by st==1||st==2 but `b_0 |= 1` is
//   UNCONDITIONAL (bnel v0,at skips only the sb zero, with the |=1 lbu
//   hoisted into its likely-delay).
// RESIDUAL (cap, C28C skipped-ring-slot class): target temp ring runs
//   t6,[t7 skipped],t8,t9,[t0 skipped],t1,t2 — two 1-quantum ring burns
//   (before the sll, and between the w_48 load and the final lbu) that no
//   probed spelling reproduces (named s/b locals steal v0; void-alias
//   dead-$v0, <<0 shift-chain phantom, dead st=call() capture all
//   byte-inert). Placeholder jal-0 callees — stays NM wrap regardless.
// 2026-10-14 agent-c: BYTE-EXACT 35/35. The two "skipped ring slots" were
//   two 1-BIT BITFIELDS in the flag word at o->0: the `sll 3; bltzl` test is
//   `!o->b3` (bitfield extract burns t7) and the final `lbu; ori 1; sb` is the
//   bitfield store `o->b7 = 1` (burns t0). Recipe: docs/IDO_CODEGEN.md
//   #call-result-named-plus-nested-same-line-42144 (bitfield transfer).
typedef struct {
    unsigned int b0 : 1, b1 : 1, b2 : 1, b3 : 1, b4 : 1, b5 : 1, b6 : 1, b7 : 1;
    unsigned int rest : 24;
} ObjFlags2AB34;
extern int gl_func_00000000();
/* OoT's body (ObjFlags2AB34's b3 / b7 are SequenceLayer's continuousNotes /
 * notePropertiesNeedInit: same u32 container, same bytes); the decay test is note->wantedParentLayer == layer. */
void AudioSeq_SeqLayerProcessScriptStep1(char *o) {
    int st;
    if (!((SequenceLayer *)o)->continuousNotes) {
        CALL(Audio_SeqLayerNoteDecay)(KR_ARG0(o));
    } else {
        Note *p = ((SequenceLayer *)o)->note;
        if ((p != NULL) && (p->playbackState.wantedParentLayer == (SequenceLayer *)o)) {
            CALL(Audio_SeqLayerNoteDecay)(KR_ARG0(o));
        }
    }
    st = ((SequenceLayer *)o)->portamento.mode & ~0x80;
    if (st == 1 || st == 2) {
        ((SequenceLayer *)o)->portamento.mode = 0;
    }
    ((SequenceLayer *)o)->notePropertiesNeedInit = 1;
}

// AudioSeq_SeqLayerProcessScriptStep5 — STRUCTURAL PASS (0x15C / 87 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A packed-id decode + list lookup / state toggle.
//
//   void AudioSeq_SeqLayerProcessScriptStep5(O *o) {
//     int w = o->w_0;
//     if ((w << 2) < 0) { ... bit29 path ... }
//     N *list = o->w_4C;
//     if (list != 0) {
//       int e   = list->w_0;
//       int typ = (unsigned)e >> 28;                      // 4-bit type
//       int sub = ((e << 4) >> 30);                        // 2-bit sub
//       if (typ == 2 && sub == 0) {
//         o->b_0 |= 0x20;                                  // mark bit5
//       }
//     }
//     ... further sign-bit / sub-field branches ...
//   }
//
// Struct-typing reference: a packed-handle classifier. word o->0 is a
//   bit-packed control word (the type/kind field at bits[31:28], sub-
//   selectors below it, an enable in the sign bit — the same packed-
//   word layout AudioLoad_SyncLoadSample / AudioLoad_SyncLoad decode); word
//   o->0x4C points to a list whose head element word likewise carries
//   a 4-bit type (>>28) and a 2-bit sub-field. When the list entry's
//   type is 2 (sub 0) the object's primary flag byte o->0 has bit5
//   set (a "matched/active" marker). A handle-classify-and-latch leaf
//   in the game_libs registry/object subsystem.
// Caps (DEFERRED): raw-word USO + packed-bitfield decode (the same
//   layout AudioLoad_SyncLoadSample / 00023914 use) — byte-match needs USO
//   mnemonic disasm. Real-C STRUCTURAL body below per the analysis.
//   Byte-match deferred. Name pre-checked: no extern reuse.
/* AudioSeq_SeqLayerProcessScriptStep5 EXACT 2026-10-23 (agent-c run 140, 84.24 -> 100): OoT's
 * AudioSeq_SeqLayerProcessScriptStep5 (seqplayer.c) verbatim, with the layer flags as
 * one u32 bitfield run (lw + shifts) and `sameTunedSample` declared u32: then its
 * `== 1` test shares the unsigned constant 1 the bitfield compares hold in a0 (an s32
 * parameter gets its own `li at,1`). All five callees are blank USO jals. */
typedef struct gl_2ABC0_Layer {
    u32 enabled : 1; u32 finished : 1; u32 muted : 1; u32 continuousNotes : 1; u32 bit3 : 1; u32 ignoreDrumPan : 1; u32 bit1 : 1; u32 notePropertiesNeedInit : 1;
    char pad1[0x2C - 4]; struct gl_2ABC0_Note *note; char pad30[0x4C - 0x30]; TunedSample *tunedSample;
} gl_2ABC0_Layer;
typedef struct { char pad[0x30]; gl_2ABC0_Layer *prevParentLayer; gl_2ABC0_Layer *parentLayer; gl_2ABC0_Layer *wantedParentLayer; } gl_2ABC0_PlaybackState;
typedef struct gl_2ABC0_Note { char listItem[0x10]; gl_2ABC0_PlaybackState playbackState; } gl_2ABC0_Note;
#define Audio_InitSyntheticWave CALL(Audio_InitSyntheticWave)
#define Audio_SeqLayerNoteDecay CALL(Audio_SeqLayerNoteDecay)
#define Audio_AllocNote (gl_2ABC0_Note *)CALL(Audio_AllocNote)
#define Audio_NoteVibratoInit CALL(Audio_NoteVibratoInit)
#define Audio_NotePortamentoInit CALL(Audio_NotePortamentoInit)

s32 AudioSeq_SeqLayerProcessScriptStep5(gl_2ABC0_Layer *layer, u32 sameTunedSample) {
    gl_2ABC0_Note *note;

    if (!layer->muted && (layer->tunedSample != NULL) && (layer->tunedSample->sample->codec == 2) &&
        (layer->tunedSample->sample->medium != 0)) {
        layer->muted = 1;
        return -1;
    }

    if (layer->continuousNotes == 1 && layer->bit1 == 1) {
        return 0;
    }

    if (layer->continuousNotes == 1 && layer->note != NULL && layer->bit3 && sameTunedSample == 1 &&
        layer->note->playbackState.parentLayer == layer) {
        if (layer->tunedSample == NULL) {
            Audio_InitSyntheticWave(layer->note, layer);
        }
    } else {
        if (!sameTunedSample) {
            Audio_SeqLayerNoteDecay(layer);
        }

        layer->note = Audio_AllocNote(layer);
        if (layer->note != NULL && layer->note->playbackState.parentLayer == layer) {
            Audio_NoteVibratoInit(layer->note);
        }
    }

    if (layer->note != NULL && layer->note->playbackState.parentLayer == layer) {
        note = layer->note;

        Audio_NotePortamentoInit(note);
    }

    return 0;
}
#undef Audio_InitSyntheticWave
#undef Audio_SeqLayerNoteDecay
#undef Audio_AllocNote
#undef Audio_NoteVibratoInit
#undef Audio_NotePortamentoInit

// AudioSeq_SeqLayerProcessScriptStep2 — STRUCTURAL PASS (0x380 / 224 words ≈ 0.9KB, no
// episode). Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION
// (1 jr, no bundle). The command-script VM RUN LOOP — the
// interpreter main loop for the AudioThread_ProcessGlobalCmd / gl_func_0002A080
// opcode family.
//
//   void AudioSeq_SeqLayerProcessScriptStep2(O *o) {
//     char *buf = o->w_50;                              // script buf
//     int   cur = o->w_4C;                               // cursor
//     for (;;) {
//       int op = jal 0x3F010(cur) & 0xFF;                 // 0x0C00FC04
//       if (op >= 0xC1 && op < 0xF2) {                     // dispatch
//         jal 0x3E680(op - 0xC1, …);                       // 0x0C00F9A0
//         int r = jal 0x3E6E8(op, …);                      // 0x0C00F9BA
//         if (r == 0) continue;                             // keep going
//       } else {
//         break;                                            // terminator
//       }
//     }
//   }
//
// Struct-typing reference: the per-object bytecode interpreter loop.
//   o->0x50 is the script/instruction buffer base, o->0x4C the
//   read cursor, o->0x54 the VM working state, &D_0+0x1058 a float
//   constant loaded into f20 for the duration. Each iteration fetches
//   the next opcode through the fixed routine 0x0C00FC04 (≈0x3F010);
//   opcodes in [0xC1, 0xF2) are decoded via the fixed handler pair
//   0x0C00F9A0 (≈0x3E680, indexed by op-0xC1) and 0x0C00F9BA
//   (≈0x3E6E8), looping until a handler signals stop or an
//   out-of-range opcode terminates. This is the execution engine the
//   AudioThread_ProcessGlobalCmd / gl_func_0002A080 jump-table dispatchers feed
//   (the VM "interpret the whole script" entry).
// Caps (DEFERRED): raw-word USO + bytecode interpreter loop with
//   fixed-target handlers (0x3F010/0x3E680/0x3E6E8) — byte-match
//   needs USO mnemonic disasm + reloc-pad jal infra. Real-C
//   STRUCTURAL body below per the analysis. Byte-match deferred.
//   Name pre-checked: no extern reuse.
/* AudioSeq_SeqLayerProcessScriptStep2 EXACT 2026-10-24 (agent-c run 141, 82.16 -> 100): OoT's
 * AudioSeq_SeqLayerProcessScriptStep2 verbatim (same layer opcodes 0xC1..0xCF).
 * WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2
 * donor unit game_libs_o2_2AD1C.c (224/224 words); the splice renames the
 * donor-local .rodata relocs (SQ(127.0f) literal at +0, 15-entry jumptable at +4)
 * to AudioSeq_SeqLayerProcessScriptStep2_rodata, pinned to the USO RoData at +0x1058. Body below is
 * a placeholder for the splice. */
s32 AudioSeq_SeqLayerProcessScriptStep2(void *o) {
    volatile s32 ret = 0;
    return ret;
}

// AudioSeq_SeqLayerProcessScriptStep4 — STRUCTURAL PASS (0x558 / 342 words ≈ 1.4KB, no
// episode). Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION
// (1 jr, no bundle). The per-opcode command-step EXECUTOR body that
// the AudioSeq_SeqLayerProcessScriptStep2 VM run loop calls. Large -0x70 frame.
//
//   int AudioSeq_SeqLayerProcessScriptStep4(O *o, int a1) {
//     char *buf = o->w_50;                              // script buf
//     int   cur = o->w_4C;                               // cursor
//     if (o->b_2 != 0xFF) {
//       int t = o->w_0;
//       if ((t << 4) < 0) { short n = o->h_24; return -1; }
//     }
//     short sub = o->h_24;                                // subcommand
//     switch (sub) {
//       case 0: ...; case 1: ...;
//       default:
//         short d  = o->h_26;
//         short k  = buf->h_10;
//         byte  m  = buf->b_7;
//         int pos = a1 + d + k;                            // target
//         (*act)(pos, m & 0xFF);                           // jal 0 USO
//     }
//     ...
//   }
//
// Struct-typing reference: executes one decoded command. o->0x50 is
//   the script buffer, o->0x4C the read cursor, byte o->2 a
//   stop/none flag (0xFF sentinel), word o->0 a packed status whose
//   sign bit aborts (return -1). The command operands live at
//   halfwords o->0x24 (subcommand selector), o->0x26 (a delta), and
//   in the buffer record (halfword +0x10, byte +7); a target position
//   is computed as a1 + o->0x26 + buf->0x10 and handed to USO-
//   relocated per-subcommand handlers (`jal 0` slots). This is the
//   instruction-execution body the AudioSeq_SeqLayerProcessScriptStep2 interpreter loop
//   invokes per opcode (the VM's "execute one command" entry, peer to
//   AudioThread_ProcessGlobalCmd / gl_func_0002A080 in the script-VM family).
// Caps (DEFERRED): raw-word USO + multi-subcommand executor with
//   jal-0 USO-reloc handlers — byte-match needs USO mnemonic disasm
//   + reloc-pad jal infra. Real-C STRUCTURAL body below per the
//   analysis. Byte-match deferred. Name pre-checked: no extern reuse.
/* Per-opcode script-VM executor; var_v1 (selector) chooses load-next (case 0) /
 * load-loop (case 1) / default (positioned read with a nested transform switch
 * on the o->0x20 byte). f32(u32) conversions via the +4294967296 idiom. Globals
 * &D+0x205C/0x2074/0x2040; the *(pos*4) frame-time table + the (v1*0x158) object
 * base are USO-relative (&D + folded). gl_func_0001CA10 = real callee.
 *
 * CORRECTNESS PASS 2026-06-22 (agent-b): decoded the TARGET from
 * expected/.../game_libs_post.c.o (objdump -d) and corrected the C body:
 *   - buf+0x24, buf+0x26, o+0x10 are s16 (lh), not u8 (lbu).
 *   - o+0x48 (va0) is a full word (lw), not a byte.
 *   - o+0x20 (transform flags) is an unsigned-char byte, re-read each use.
 *   - sp38+8 reads as u16 (lhu) in the &0x80 branch.
 *   - block-46 frame-rate divisor walks THREE derefs + 4:
 *       *(int*)( *(int*)( *(int*)(o->w_4C) + 8 ) + 4 )  (was a 2-deep chain).
 * Logic is instruction-for-instruction faithful (difflib finds the full block
 * structure); residual is a register-coloring renumber cascade (b_2 vs selector
 * vs arg1 -> v1/a3 first-temp tie; frame 0x68 vs 0x70).
 *
 * STRUCTURAL CAP (byte-match infeasible from this expected .o): the nested
 * transform switch (cases 1..5 on o->0x20 & ~0x80) compiles in the TARGET to a
 * JUMPTABLE accessed USO-relative -- `lui at,0x0 ; lw t8,4248(at) ; jr t8` --
 * i.e. an external/named-global jump table at &D+0x1098. The expected .o is
 * .text-only (TRUNCATE_TEXT), so the table entries are not present, and a C
 * switch emits either a local-label jumptable (wrong reloc form) or a beq/beql
 * chain (current build). Reproducing the USO-relative jumptable needs the
 * uso-jumptable + reloc-pad infra. Reported, not ground. Permuter (700s/j4)
 * found no byte-exact -- consistent with the cap. NON_MATCHING. */
/* PASS 2026-10-15 (agent-c run 66): 74.0 -> 87.8. The "external jumptable" cap is
 * void (game_libs_post.c.o is reloc-free). ROM table at RoData +0x1098 (module
 * 0xD9FE28 sec 7, value - 0x1466C - 0x2B09C): cases 1,3,5 -> +0x29C, 2,4 -> +0x2A8,
 * else default: the transform picks numerator/denominator from {tbl[pos]*m,
 * tbl[o->4]*m} and o->0x30 = the DENOMINATOR (old body had only cases 1/3 and
 * stored f2). Also: callee takes 2 args (a2/a3 are arg0/arg1 copies, not args);
 * old 0x4C read AFTER the call (lw/sw/xor order); pos = volatile int home (sp24,
 * reloaded per use) + u8 pb (sb/lbu 55(sp) spill, final sb); distinct externs for
 * the float table / 0x2040+0x2074 shorts / 0x205C float / 0x158 object base; e20
 * pointer reads b20; o->0xE is u16. Residual: arg1 is HOMED here (sw a1,60(sp),
 * per-use lw) where the target copies it to a3 (or a3,a1) -- b_2/selector then
 * colour a3/t0 instead of t0/v1 and the frame is 0x38 vs 0x70 (target homes
 * t3 at 108 and spills a2 into the a0 slot 112); probes (u32 param, local copy,
 * decl order, t3 init order) all keep the home. Tail: target loads the 3-deep
 * 0x4C chain before sp38->8 and puts sh zero,10 after the lwc1s. */
/* AudioSeq_SeqLayerProcessScriptStep4 EXACT 2026-10-24 (agent-c run 141, 87.77 -> 100): OoT's
 * AudioSeq_SeqLayerProcessScriptStep4 in its older form (no semitone field, no
 * delay guard on the special portamento speed, short zero-delay tail). WIRED via
 * REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2 donor unit
 * game_libs_o2_2B09C.c (342/342 words); the splice renames the donor-local
 * .rodata jumptable reloc to AudioSeq_SeqLayerProcessScriptStep4_rodata, pinned to the USO table at
 * +0x1098. Body below is a placeholder for the splice. */
int AudioSeq_SeqLayerProcessScriptStep4(char *arg0, int arg1) {
    volatile int ret = arg1;
    return ret;
}

// AudioSeq_SeqLayerProcessScriptStep3 — STRUCTURAL PASS (0x444 / 273 words ≈ 1.1KB, no
// episode). Raw-.word USO form (game_libs). BOUNDARY NOTE: 2-jr USO
// bundle (named fn + 1 trailing helper) — deferred USO re-split. The
// named leading fn is the 0xC0-class command-step executor — SIBLING
// of the AudioSeq_SeqLayerProcessScriptStep4 per-opcode executor.
//
//   int AudioSeq_SeqLayerProcessScriptStep3(O *o, int op) {
//     char *buf = o->w_50;                              // script buf
//     int   cur = o->w_4C;                               // cursor
//     if (op != 0xC0) { ... other groups ... }
//     int v = jal 0x3F05C(&o->_54);                      // 0x0C00FC17
//     o->h_8 = v;
//     o->b_0 = (o->b_0 | 0x20) & ~0x02;                   // flag toggle
//     o->b_0 &= ~0x20;
//     int w = o->w_0;
//     if (((w << 6) >> 31) ...) { ... }                    // packed bit
//     switch (op & 0xC0) {                                  // 0xC0 group
//       case 0x40: ...; case 0xC0: ...;
//     }
//   }
//
// Struct-typing reference: a second per-opcode command-step body for
//   the script VM (the 0xC0..0xFF opcode class; AudioSeq_SeqLayerProcessScriptStep4
//   covers a different range). o->0x50 / o->0x4C are the same script
//   buffer / cursor; o->0x54 the operand sub-block fed to the shared
//   fixed fetch routine 0x0C00FC17 (≈0x3F05C, the same opcode reader
//   AudioThread_ProcessGlobalCmd uses); halfword o->8 receives the fetched value;
//   byte o->0 is the flag set toggled (bit5 set then cleared, bit1
//   cleared — a transient processing marker); word o->0 also carries
//   packed control bits (the `<<6>>31` test). The opcode group is
//   `op & 0xC0` with the 0x40 / 0xC0 sub-cases dispatched. Peer to
//   AudioSeq_SeqLayerProcessScriptStep4 in the AudioSeq_SeqLayerProcessScriptStep2 interpreter's executor
//   set. The trailing bundled helper is its leaf, left for the
//   deferred USO re-split.
// Caps (DEFERRED): raw-word USO + opcode-group executor with fixed-
//   target fetch (0x3F05C) — byte-match needs USO mnemonic disasm +
//   reloc-pad jal infra. STALE 2-jr-bundle comment: grep -c
//   03E00008 = 1 (.s now single fn). Real-C STRUCTURAL body below
//   per the analysis. Byte-match deferred. Name pre-checked: no
//   extern reuse.
// AudioSeq_SeqLayerProcessScriptStep3 — RECONSTRUCTION (75.96% fuzzy, no episode).
// 0xC0-class command-step executor; game_libs script-VM sibling of
// AudioSeq_SeqLayerProcessScriptStep4. Reads an argument byte/halfword from the script
// buffer (o->0x54 cursor) gated by op&0xC0, computes a normalized
// intensity (o->0x3C = arg^2/CONST), applies a per-frame random ramp
// (o->0x38), and a percent-modulated secondary value (o->0xA). The
// argument reader is game_libs_func_0003443C (jal 0x3F05C, single-arg
// K&R). Globals at &D_00000000+0x2154 (RNG state int) and +0x10AC
// (float divisor const). Logic verified branch-for-branch against the
// target (full trace in /tmp during reconstruction); this supersedes
// the prior 52.75% m2c decode (which had a bogus extra gl_func_0001CA10
// call, -128 frame, and wrong arg counts).
// 2026-07-17 agent-h: 75.96 -> 94.11 via spelling levers:
//   (1) fast path `*p |= 0x20; *p &= 0xFD;` (store-forwarded double sb,
//       de-names b0, kills a dead arg1 copy);
//   (2) DE-NAMED group: `arg1 & 0xC0` per use (per-arm andi recompute w/
//       delay-slot copy; CSE temp colors into $a1 = target, not homed);
//   (3) named `cur` char** passed to the reader call (pre-call addiu
//       a0,a2,84 + spill/reload, *cur accesses via 0(a0));
//   (4) `ptr += 1; *cur = ptr; o->3 = *ptr; *cur = *cur + 1;` (target
//       insn-for-insn minus one `or` copy; the `*cur = ptr + 1; ptr =
//       *cur` store-forward variant REGRESSES to 92.9 — don't re-try);
//   (5) u32 m + plain `(f32)m` (IDO emits its own bgez/add.s 2^32
//       lowering; hand-written adjust makes a phi copy);
//   (6) fresh `nv = base + ramp` (in-place `base +=` diverges);
//   (7) u32 r in the percent block (divu + no break-6 overflow check);
//   (8) per-site base-0 aliases gl_d_2b5f4_{f,r1,r2} for the three
//       &D_0 folds (lui;lw per site; shared D_00000000 CSE'd a base).
//   Group/buf/var_a3 coloring cycle (a3/t1/t0 -> a1/t0/a3) resolved by
//   (2)+(3)+(4) together.
// CAP (residual ~6%): frame -96 vs -64 (8 ghost words: block-scope
// named locals cur/ptr/r/base/ramp/nv/v/d/v2 keep dead homes; de-naming
// candidates exhausted without regressing shape), two missing
// `or rX,rY,zero` ptr copies in cases 0/0x80, second-block v-copy +
// multu operand order (v*mod spells mod-first here; swap is neutral),
// ring-number offsets downstream of the above. Honest NON_MATCHING.
// Run 129 (agent-c) 197 -> 168 raw: all locals at function scope (ramp first,
// then sp3A / var_a3 / t0 / sp2C / ptr / cur / r; only d stays block-scoped)
// and base / nv / v / v2 de-named: frame 96 -> 72 (target 64), and the
// ours-only `or` copy of v in the percent block is gone (length 258 -> 257;
// --nosp --noreg now differs only by the two missing ptr copies of cases 0 /
// 0x80, so the remaining length gap is exactly those). LEFT: one more name
// too many for frame 64; the two ptr copies (dead-copy spellings via r are
// all eliminated).
/* AudioSeq_SeqLayerProcessScriptStep3 EXACT 2026-10-24 (agent-c run 141, 96.67 -> 100): OoT's
 * AudioSeq_SeqLayerProcessScriptStep3 verbatim, audioRandom through its own symbol.
 * WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2
 * donor unit game_libs_o2_2B5F4.c; the splice renames the donor-local .rodata
 * reloc (the SQ(127.0f) literal) to AudioSeq_SeqLayerProcessScriptStep3_rodata, pinned to the USO
 * RoData word at +0x10AC. Body below is a placeholder for the splice. */
s32 AudioSeq_SeqLayerProcessScriptStep3(char *arg0, s32 arg1) {
    volatile s32 ret = arg1;
    return ret;
}

/* AudioSeq_SetChannelPriorities: nibble-splitter — store low/high nibble of (arg1&0xFF)
 * to arg0->5 / arg0->6 (skip if zero). BYTE-EXACT.
 * `int *p = &arg1; ...*p` forces the dead arg-home `sw a1,4(sp)` (the prologue-less
 * arg-home, per docs/IDO_CODEGEN). The `v0++; v0--; new_var = hi;` nudges (found by
 * the permuter, base->0) move the high-nibble temp into $a1 to match the target's
 * register reuse. No episode (prologue-less reloc-blind context). */
void AudioSeq_SetChannelPriorities(void *arg0, int arg1) {
    int *p = &arg1;
    int v0 = *p & 0xFF;
    int hi;
    int new_var;
    if ((v0 & 0xF) != 0) {
        *((char *)arg0 + 5) = v0 & 0xF;
    }
    hi = (v0 >> 4) & 0xFF;
    if (hi != 0) {
        v0++;
        v0--;
        new_var = hi;
        *((char *)arg0 + 6) = new_var;
    }
}

/* AudioSeq_GetInstrument: EXACT 2026-10-15 (agent-c; was NM 92.6). The entry
 * `sw a1,0x24(sp); lbu a1,0x27(sp)` + `sw a1,0x18(sp)` in the jal delay is
 * a NARROW (unsigned char) param that is the alloc call's SECOND ARG (the
 * old wrap called it with one arg, so a1 was never narrowed at entry or
 * spilled to its own slot; frame 0x18 vs 0x20). Returns (u8)(a1 + 2). */
extern int gl_func_00000000();
int AudioSeq_GetInstrument(char *a0, unsigned char a1, int **a2, char *a3)
{
  char *rv;
  rv = (char *) CALL(Audio_GetInstrumentInner)(*((unsigned char *) (a0 + 7)), a1);
  if (rv == 0) {
    *a2 = 0;
    return 0;
  }
  *((int *) (a3 + 4)) = *((int *) (rv + 4));
  *((unsigned char *) a3) = *((unsigned char *) (rv + 3));
  *a2 = (int *) rv;
  a1 += 2;
  return a1;
}

/* AudioSeq_SetInstrument: script-VM operand decoder (0xAC / 43 words, EXACT).
 * op >= 0x80 -> literal (h24 = op, w48 = 0); 0x7F / 0x7E -> fixed
 * modes (0/1, 1/2); anything else fetches a halfword via the in-unit
 * reader 0x400A4 (baked jal -> gl_ref_000400A4 pin) and clears flag
 * bit3 when it reads 0; every other path falls through to set bit3.
 * Levers: the param is `unsigned char` (entry `sw a1,home; andi a1`,
 * #uchar-param-inplace-narrow-ushort-burn-2a014) and the reader is
 * PROTOTYPED with an `unsigned char` 2nd param, so op reaches the jal in
 * a1 untouched while the tests use a v0 copy (K&R / int prototype copies
 * op into s0 and grows the frame). Flag bit3 as an unsigned-char
 * bitfield burns t3 (the `|= 8` mask form rings at t3/t4). Run 544: bit3 is
 * SequenceChannel.hasInstrument (audio.h's u32 bitfield gives the same bytes), h24
 * instOrWave, w48 instrument, the reader's last two args &instrument / &adsr. */
extern int gl_ref_000400A4(char *, unsigned char, char *, char *);
void AudioSeq_SetInstrument(char *o, unsigned char op) {
    int a;
    if (op >= 0x80) {
        ((SequenceChannel *)o)->instOrWave = op;
        *(int *)&((SequenceChannel *)o)->instrument = 0;
    } else if (op == 0x7F) {
        ((SequenceChannel *)o)->instOrWave = 0;
        *(int *)&((SequenceChannel *)o)->instrument = 1;
    } else if (op == 0x7E) {
        ((SequenceChannel *)o)->instOrWave = 1;
        *(int *)&((SequenceChannel *)o)->instrument = 2;
    } else {
        a = gl_ref_000400A4(o, op, (char *)&((SequenceChannel *)o)->instrument, (char *)&((SequenceChannel *)o)->adsr);
        ((SequenceChannel *)o)->instOrWave = a;
        if ((short)a == 0) {
            ((SequenceChannel *)o)->hasInstrument = 0;
            return;
        }
    }
    ((SequenceChannel *)o)->hasInstrument = 1;
}

/* AudioSeq_SequenceChannelSetVolume: 9-insn byte-to-float-scale leaf (EXACT).
 * `a0[0x2C] = (float)(a1 & 0xFF) / 127.0f` (div.s, not mul.s).
 * The entry `sw a1,4(sp); andi a1,a1,0xff` is an `unsigned char` param
 * narrowed in place (#uchar-param-inplace-narrow-ushort-burn-2a014) --
 * not an arg-home sentinel. `(int)a1` before the convert keeps the plain
 * cvt.s.w (a bare u8 operand goes through the unsigned bgez/2^32 fixup). */
void AudioSeq_SequenceChannelSetVolume(int *a0, unsigned char a1) {
    ((SequenceChannel *)a0)->volume = (int)a1 / 127.0f;

}

/* AudioSeq_SequenceChannelProcessScript EXACT 2026-10-24 (agent-c run 142, 95.61 -> 100): OoT's
 * AudioSeq_SequenceChannelProcessScript, older form (eight layers, no 0xBD; see
 * the donor header). WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in
 * the IDO 7.1 -O2 donor unit game_libs_o2_2BB7C.c (778/778 words); the splice
 * renames the donor-local .rodata jumptable relocs (0xB0..0xF1 at +0, 0x70..0x98
 * at +0x108, 0x00..0x60 at +0x1AC) to AudioSeq_SequenceChannelProcessScript_rodata, pinned to the USO
 * tables at +0x10B0. Body below is a placeholder for the splice. */
void AudioSeq_SequenceChannelProcessScript(void *o) {
    volatile int x = 0;
}

// AudioSeq_SequencePlayerProcessSequence — STRUCTURAL PASS (0x7CC / 499 words ≈ 2KB, no
// episode). Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION
// (1 jr, no bundle) — another major per-object command/state
// processor in the AudioSeq_SequenceChannelProcessScript script-VM family. -0x68 frame.
//
//   void AudioSeq_SequencePlayerProcessSequence(O *o) {
//     int w = o->w_0;
//     if (w >= 0) return;                               // sign-bit gate
//     if ((*pre)(o->b_4)) {                              // jal 0 USO
//       (*onA)(o->b_5);                                  // jal 0 USO
//       if (...) (*onB)(o->b_4, 2);
//       (*onC)(o->b_5);
//       ... per-(b_4/b_5) USO-reloc dispatch chain ...
//     }
//     int idx = o->w_0;                                   // packed idx
//     T *t = &D_0 + (idx << 2);                            // table walk
//     ...
//     short n = *(short*)(&D_0 + 0x2040);                  // sprite cnt
//     int   m = *(int*)(&D_0 + 0x2070);
//     ... ~450-word body ...
//   }
//
// Struct-typing reference: the active-bit-gated per-object processor
//   (word o->0 sign bit = active; the same packed-status word the
//   AudioSeq_SequenceChannelProcessScript tick / AudioSeq_SeqLayerProcessScriptStep5 classifier use). Byte
//   fields o->4 / o->5 are mode/type selectors driving a long chain
//   of USO-relocated handler calls (`jal 0` slots, several with the
//   constant 2). The body then indexes a &D_0 table by a packed index
//   derived from o->0 and reads the sprite-subsystem count globals
//   &D_0+0x2040 (halfword) / &D_0+0x2070 (word — the same record
//   count AudioSynth_ProcessNote / Audio_ProcessNotes use). A heavyweight
//   command/state-advance peer to AudioSeq_SequenceChannelProcessScript — the
//   AudioSeq_SeqLayerProcessScriptStep2 interpreter's other large per-object driver.
// Caps (DEFERRED): raw-word USO + large multi-phase command
//   processor with many jal-0 USO-reloc calls — byte-match needs
//   USO mnemonic disasm + reloc-pad jal infra. Real-C STRUCTURAL
//   body below per the analysis (top-level early-out + first-phase
//   sketch). Byte-match deferred. Name pre-checked: no extern reuse.
/* AudioSeq_SequencePlayerProcessSequence GRAFT-CLASSIFIED 2026-06-10: EXTREME dense-
 * dispatcher -- two jumptables with bounds 45 and 113 and NO block-walk-
 * discoverable case heads (1 each; the case bodies are fully shared/
 * interleaved). The worst shape in the graft predictor (docs/
 * TOOLING_DECOMP item 16): loader-RE-gated. Do not graft until the
 * kernel game_libs loader RE yields true table extraction. */
/* AudioSeq_SequencePlayerProcessSequence EXACT 2026-10-24 (agent-c run 141, 97.93 -> 100): OoT's
 * AudioSeq_SequencePlayerProcessSequence, older form (see the donor header).
 * WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1 -O2
 * donor unit game_libs_o2_2C7A4.c (499/499 words); the splice renames the
 * donor-local .rodata jumptable relocs (0xC5..0xF1 at +0, 0x40..0xB0 at +0xB4) to
 * AudioSeq_SequencePlayerProcessSequence_rodata, pinned to the USO tables at +0x13E0. Body below is a
 * placeholder for the splice. */
void AudioSeq_SequencePlayerProcessSequence(void *o) {
    volatile int x = 0;
}


/* AudioSeq_ProcessSequences (0xB4, 45 insns): per-record activate sweep over the
 * 0x160-stride record table @+0x2D00 of the registry block (bootup.uso Data
 * sym1255 @0x345C0, addend 0 -> own zero extern gAudioContext_345c0; the
 * 24E28 / 258C0 base). Head: caches (h2040 - a0 - 1) * w2070 into +0x5364.
 * Loop: for each of the h2048 records whose word0 sign bit is set, call the
 * baked text jal 0x40E10 (gl_ref_00040E10, mid-body alt-entry of
 * QNode_hostioParms -- the 2D014 callee) then the blank jal sym1414 (text
 * 0x3DDF8 = Audio_SequencePlayerProcessSound); afterwards the blank jal sym1397 (text 0x3C490
 * = Audio_ProcessNotes) with no args.
 *
 * bootup.uso Sym exports section 0x415CC = splat 0x2CF60 (ROM 0xE12038 -
 * 0xDD0A6C; jal'd from TextReloc @0x3142C); 0x415DC = 0x2CF70 is NOT
 * exported. The 4-word orphan `lui v1; addiu v1; lh t6,0x2040(v1);
 * lw t9,0x2070(v1)` was the hoisted head of the +0x5364 store scheduled
 * above `addiu sp` (the "cached calc" of the old gl_func_0002CF70 wrap, 60.3);
 * merged 2026-09-09 (agent-c), the 2CF70 wrap + .s retired.
 *
 * Word-exact levers: the multiply is spelled `w2070 * (h2040 - a0 - 1)` --
 * IDO emits `mult <right>, <left>` and numbers the head temps in operand
 * order (t6 = lh, t7 = subu, t8 = addiu, t9 = lw), the source-order product
 * loads 0x2070 first into t6 (docs/IDO_CODEGEN.md#mult-operand-order-head-temp-ring-2cf60);
 * `i` unsigned (sltu against the sign-extended lh reload, CSE'd on the
 * no-call path); `(w0 >> 31) == 1` = the loop-promoted constant `li s3,1`
 * and the bnel tail-dup `addiu s2,s2,1`; the record pointer as
 * `REG + 0x2D00 + i * 0x160` = s1 induction on REG with 0x2D00 folded into
 * the lw / `addiu s0,s1,0x2D00`. */
extern int gAudioContext_345c0;
extern int gl_func_00000000();
extern int gl_ref_00040E10();    /* mid-body alt-entry (baked jal 0x0C010384) */
#define gAudioCtx_2CF60 (*(AudioContext *)&gAudioContext_345c0)
void AudioSeq_ProcessSequences(int a0) {
    unsigned int i;

    gAudioCtx_2CF60.noteSubEuOffset = gAudioCtx_2CF60.numNotes * (gAudioCtx_2CF60.ticksPerUpdate - a0 - 1);
    for (i = 0; i < gAudioCtx_2CF60.numSequencePlayers; i++) {
        if (gAudioCtx_2CF60.seqPlayers[i].enabled == 1) {
            gl_ref_00040E10(&gAudioCtx_2CF60.seqPlayers[i]);
            CALL(Audio_SequencePlayerProcessSound)(&gAudioCtx_2CF60.seqPlayers[i]);
        }
    }
    CALL(Audio_ProcessNotes)();
}
#undef gAudioCtx_2CF60

/* AudioSeq_SkipForwardSequence — EXACT (2026-07-03, agent-e): 19/20 raw words in build/non_matching .o;
 * the single word-7 "diff" is the R_MIPS_26 site jal gl_ref_00040E10, which ld bakes to
 * 0x0C010384 (0x40E10 >> 2 = 0x10384) = the target word (mid-function alt-entry into
 * QNode_hostioParms's body; gl_ref_00040E10 = 0x00040E10; already in undefined_syms_auto.txt).
 * objdiff fuzzy = 100.0.
 *
 * Crack (old comment's "$tN-vs-$vN allocator-weight cap" DISPROVEN): the counter must be
 * a NATURAL both-store RMW on the field, not a named local. `n = load - 1; store n;
 * while (n > 0)` makes n a uopt candidate -> colors $v0. Writing the decrement in-place
 * (`field = field - 1;`) and the while condition as a re-read (`while (field > 0)`)
 * keeps load(t7)/dec(t8) as pure ucode ring temps (ring continues after entry t6), and
 * the condition reload CSE-folds onto the stored t8 -> bgtz t8 with sw t8 in the delay.
 * Same mechanism family as IDO_CODEGEN "natural both-store RMW pair" (31784, 2026-07-02).
 */
extern int gl_func_00000000();
extern int gl_ref_00040E10();    /* mid-body alt-entry (baked jal 0x0C010384) */

void AudioSeq_SkipForwardSequence(SequencePlayer *a0) {
    register SequencePlayer *s0 = a0;
    if (s0->skipTicks > 0) {
        do {
            gl_ref_00040E10(s0);
            CALL(Audio_SequencePlayerProcessSound)(s0);   /* real callee: jal-0 USO placeholder */
            s0->skipTicks = s0->skipTicks - 1;
        } while (s0->skipTicks > 0);
    }
}

/* AudioSeq_ResetSequencePlayer: 51-insn (0xCC) per-frame init with 16-iter call loop.
 * Matched 2026-05-14 via 4-step refinement chain: ~K andi mask form,
 * cse-bust-via-distinct-externs for &D_0 stores at +148/+152, $s0
 * priority via `i = 0;` first body assignment, and store-statement
 * reordering to match target's emit sequence (0,16,1,18,20,10,8,12,14,2). */
extern char D_2D064_148;
extern char D_2D064_152;
extern int gl_ref_0003E8C4();
#define SP ((SequencePlayer *)a0)
void AudioSeq_ResetSequencePlayer(char *a0) {
    char *p;
    int i;
    CALL(AudioSeq_SequencePlayerDisable)(KR_ARG0(a0)); /* a0 rides through (plan 18.9) */
    i = 0;
    SP->stopScript = 0;
    SP->delay = 0;
    SP->state = 1;
    SP->fadeTimer = 0;
    SP->fadeTimerUnkEu = 0;
    SP->tempoAcc = 0;
    SP->tempo = 0x1680; /* 120 bpm * 48 */
    SP->tempoChange = 0;
    SP->transposition = 0;
    SP->noteAllocPolicy = 0;
    SP->shortNoteVelocityTable = (u8 *)&D_2D064_148;
    SP->shortNoteGateTimeTable = (u8 *)&D_2D064_152;
    SP->scriptCounter = 0;
    SP->fadeVolume = 1.0f;
    SP->fadeVelocity = 0.0f;
    SP->volume = 0.0f;
    SP->muteVolumeScale = 0.5f;
    p = a0;
    for (; i < 64; i += 4) {
        gl_ref_0003E8C4(((SequencePlayer *)p)->channels[0]); /* p walks channels[i] (OoT: per-channel init / disable) */
        p += 4;
    }
}
#undef SP

/* 61 instructions: initialize 16 per-record objects and their two groups
 * of four words. Store allocator result before testing it, then reload the
 * stored pointer in the success arm (distinct from the call-result web).
 * Initializing the walking pointer in the for clause preserves the target
 * prologue schedule. The final call is the nonzero 0x3E8C4 import. */
extern int gl_alloc_2D130();
void AudioSeq_InitSequencePlayerChannels(int a0) {
    char *base = (char *)&gAudioContext;
    int *s3 = (int*)&((AudioContext *)base)->seqPlayers[a0];
    char *d5280 = (char *)&((AudioContext *)base)->sequenceChannelNone;
    int *s1;    /* walks seqPlayers[a0].channels[0..15] (+0x38) */
#define CHANNEL_SLOT(cur) (((SequencePlayer *)(cur))->channels[0]) /* cur shifted j words: channels[j / 4] */
    int j;
    for (s1 = s3, j = 0; j < 64; j += 4) {
        int *retval = (int*)gl_alloc_2D130(&((AudioContext *)base)->miscPool, 228);
        CHANNEL_SLOT(s1) = (SequenceChannel *)retval;
        if (retval == 0) {
            CHANNEL_SLOT(s1) = (SequenceChannel *)d5280;
        } else {
            int *p;
            int i;
            p = (int *)CHANNEL_SLOT(s1);
            ((SequenceChannel *)p)->seqPlayer = (SequencePlayer *)s3;
#ifdef PORT
            *(unsigned char*)p &= ~AUDIO_FLAGBIT(0); /* enabled = 0 */
#else
            *(unsigned char*)p &= 0xFF7F; /* enabled = 0 */
#endif
            for (i = 0; i < 8; i += 4) { /* layers[0..7] = NULL, four per pass */
                ((SequenceChannel *)p)->layers[1] = NULL;
                ((SequenceChannel *)p)->layers[2] = NULL;
                ((SequenceChannel *)p)->layers[3] = NULL;
                p = (int*)((char*)p + 16);
                ((SequenceChannel *)((char *)p - 16))->layers[0] = NULL; /* the previous p's */
            }
        }
        gl_ref_0003E8C4(CHANNEL_SLOT(s1));
        s1 = (int*)((char*)s1 + 4);
    }
}
#undef CHANNEL_SLOT

#ifdef NON_MATCHING
/* AudioSeq_InitSequencePlayer: 52-insn (0xD0) init with 2 loops + bit-clear chain.
 *
 *   self = a0;
 *   v1 = self;
 *   for (i = 0; i < 16; i += 4) {              ; 4 iters
 *       v1->[0x3C] = &D_5280;
 *       v1->[0x40] = &D_5280;
 *       v1->[0x44] = &D_5280;
 *       v1 += 16;
 *       v1->[0x28] = &D_5280;                  ; delay-slot, post-incr
 *   }
 *   ; bit-clear chain on self->[0]:
 *   self->[0] &= ~0x80; &= ~0x20; &= ~0x08; &= ~0x10; &= ~0x01;
 *   v1 = self;
 *   for (i = 0; i < 8; i += 4) {               ; 2 iters
 *       v1->[345] = v1->[346] = v1->[347] = (s8)-1;
 *       v1 += 4;
 *       v1->[340] = (s8)-1;                     ; delay-slot, post-incr
 *   }
 *   self->[3] = 96;
 *   self->[44] = 1.0f; self->[52] = 1.0f;
 *   gl_func(self + 156);                        ; alt-entry call
 *   gl_func(self);                              ; alt-entry call (recursive into init?)
 *
 * Initial structural pass; cross-USO alt-entry call shape caps expected. */
void AudioSeq_InitSequencePlayer(char *a0) {
    char *base = &D_00000000;
    char *v1;
    int i;
    v1 = a0;
    for (i = 0; i != 16; i += 4) {
        *(int*)(v1 + 0x3C) = (int)(base + 0x5280);
        *(int*)(v1 + 0x40) = (int)(base + 0x5280);
        *(int*)(v1 + 0x44) = (int)(base + 0x5280);
        v1 += 16;
        *(int*)(v1 + 0x28) = (int)(base + 0x5280);
    }
    *(char*)a0 &= ~0x80;
    *(char*)a0 &= 0xDF;
    *(char*)a0 &= 0xF7;
    *(char*)a0 &= 0xEF;
    *(char*)a0 &= 0xFE;
    v1 = a0;
    for (i = 0; i != 8; i += 4) {
        *(char*)(v1 + 0x159) = -1;
        *(char*)(v1 + 0x15A) = -1;
        *(char*)(v1 + 0x15B) = -1;
        v1 += 4;
        *(char*)(v1 + 0x154) = -1;
    }
    *(char*)(a0 + 3) = 96;
    *(float*)(a0 + 0x2C) = 1.0f;
    *(float*)(a0 + 0x34) = 1.0f;
    gl_func_00000000(a0 + 0x9C);
    gl_func_00000000(a0);
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", AudioSeq_InitSequencePlayer);
#endif

/* AudioSeq_InitSequencePlayers: per-frame reset. Call 0x3EF70; for the 64 0x80-byte
 * records at D+0x3280 clear bit 7 of byte 0 and zero the int at +0x50;
 * then call 0x41890 on each of the 4 0x160-byte entries at D+0x2D00.
 * Baked in-unit jals pinned as gl_ref_0003EF70 / gl_ref_00041890.
 * Levers (the old NM called the shared &D base a CSE/coloring cap):
 * do-while loops with NAMED limit pointers (one per loop, so the first limit
 * stays a v1 temp and only the second loop's limit takes s1); the cursor
 * bumps BEFORE the field writes (offsets 0x3250/0x3200 relative to the
 * advanced cursor, so the pre-increment lbu schedules first); the bit clear
 * as an unsigned-char `&= 0xFF7F` with no named byte local (temp t6/t7, not
 * a v1 variable); and each loop's cursor/limit init JOINED ON ONE LINE
 * (`s0 = ..; end2 = ..;`) -- on separate lines the second loop's lui/addiu
 * pairs schedule s0,s1,s0,s1 / s1,s0,s1,s0 instead of the target's s0,s1,s1,s0. */
extern void gl_ref_0003EF70();
extern void gl_ref_00041890();
void AudioSeq_InitSequencePlayers(void) {
    char *p, *s0, *end, *end2;
    gl_ref_0003EF70();
    p = (char*)&gAudioContext; end = (char*)&gAudioContext + 0x2000;
    do {
        p += 0x80;
        ((AudioContext *)p)->sequenceLayers[-1].channel = 0; /* p runs one layer (0x80) ahead */
#ifdef PORT
        *(unsigned char *)&((AudioContext *)p)->sequenceLayers[-1] &= ~AUDIO_FLAGBIT(0); /* enabled = 0 */
#else
        *(unsigned char *)&((AudioContext *)p)->sequenceLayers[-1] &= 0xFF7F; /* enabled = 0 */
#endif
    } while (p < end);
    s0 = (char*)&gAudioContext + 0x2D00; end2 = (char*)&gAudioContext + 0x3280;
    do {
        gl_ref_00041890(s0);
        s0 += 0x160;
    } while (s0 != end2);
}


/* game_libs_func_0002D36C: 2-word all-zero inter-function ROM pad (0x2D36C/0x2D370).
 * The old 4-word orphan also carried `lui t6; lw t6,0(t6)` = the hoisted first
 * statement (mode read) of snd_UpdateTimers below (merged 2026-09-06). */
/* (folded 2026-10-24 agent-c run 150: the two zero words are an all-zero
 * SUFFIX_BYTES_FORCE on AudioSeq_InitSequencePlayers; expected/ symbol deleted, AudioSeq_InitSequencePlayers grown by 8.) */

// snd_UpdateTimers (ex gl_func_0002D37C; bootup.uso Sym exports section
// 0x419E0 = splat 0x2D374, the `lui t6; lw t6` mode read that splat had lumped
// into the 2D36C pad orphan; 0x2D37C is NOT exported -- merged 2026-09-06 agent-c)
// -- full hand re-derivation from ground truth (2026-09-04
// agent-g). Countdown-timer tick: six down-counters in a global record S
// (+0 phase timer, +4/+8/+10 plain, +18 fade (127-n)/127 -> 1010300 cb,
// +C 256-step ramp: at 256 snapshot u16 raw -> fp[358] (float)(u32)raw,
// fp[360] = (raw>>1)/256, fp[35C]=0; each step fp[35C] -= fp[360],
// 4E010000 cb with trunc, 4D010000 cb with (i+fp358)/fp358). Phase timer
// expiry fires the 423C4/41E9C pair (state==15) or 42490/41ED4 pair plus
// the 5/13/0 -> cb(51) and 1 -> {4,10} -> cb(1010300,0) chains. Tail:
// if rec[2] 46324(rec); 44E14(); cb(). Mode==1 pre-empts: if cb() flag=0.
// The `lui t6; lw t6` (mode read) head is now part of THIS symbol (2026-09-06
// merge; the 2 zero words before it stay as the game_libs_func_0002D36C pad).
//
// NM 95.12 -> 96.69 (2026-09-06 agent-c, merged 0x2A4 = 169 words, build 170):
//   FIXED: `d = f35C; d -= f360;` (in-place) gives the target's
//   `lwc1 $f0; sub.s $f0,$f0,$f16; trunc.w.s $f18,$f0; swc1 $f0; mfc1 a1,$f18`.
//   RESIDUAL (all colouring, one shape knot): target holds the timer base in a2
//   everywhere with c=v1 / half=a0 and z=$f0 / fr=$f2, and stores n via the
//   held base (`sw t0,12(a2)` between the two d loads); build colours base=v1,
//   c=a0, half=v1, z=$f12, fr=$f0, stores n via a fresh `lui at` (+1 word), and
//   the post-call i reload is a2 (target t2) with fp temps f6/f8/f10/f16 vs
//   f4/f6/f8/f10 and the 358 reload in $f0 vs $f2.
//   The `if (z) {} if (fr) {} if (half) {}` keep-alives pin the 256-block
//   schedule (z first, unsigned fr cvt+fixup before the 360 product, then the
//   360/35C/358 stores) but EVERY empty conditional flips the base colour to v1.
//   Without them the int colouring is exact (base a2, c v1) but IDO forward-
//   substitutes the single-use fr and sinks its cvt+bgez fixup to the 358 store
//   and hoists the 1/256 constant (87.8). Also probed: store orders 358/35C/360
//   and 35C/358/360 (stores stay in source order, no LIFO across symbols),
//   `register` locals (no effect), explicit `if ((int)raw < 0) fr += 2^32`
//   (right placement but a `mov.s $f0,$f2` phi and the base flips again),
//   z initialised at function scope (same as no hack). Open lever: a source
//   construct that keeps fr/z as candidates without an extra basic block.
// EXACT (agent-g run 228, 99.91 -> 100): the post-call 0x358 reload is written into fr
//   (`fr = f358; cb(0x4D010000, ((f32)i + fr) / fr)`) and an `if (fr) {}` sits before
//   the 256-block 0x358 store, so the 256-block fr web colours first (f2) and the reload
//   web takes the same register (target `lwc1 $f2, 0x358`). See docs/IDO_CODEGEN.md
//   kit CCXXXIII.
extern int gl_func_00000000_f(int, PORT64_BITS(float)); /* AudioThread_QueueCmdF32 takes the bits (plan 21.10) */
extern int gl_ref_000423C4(), gl_ref_00041E9C(), gl_ref_00042490(), gl_ref_00041ED4(), gl_ref_00046324(), gl_ref_00044E14();
extern int D_2D37C_mode, D_2D37C_flag, D_2D37C_st, D_2D37C_arg, D_2D37C_g5, D_2D37C_g13, D_2D37C_gz, D_2D37C_g1, D_2D37C_g4;
extern int D_2D37C_tmr;
#define TW_2D37C(o) (*(int *)((char *)&D_2D37C_tmr + (o)))
extern int D_2D37C_rec[];
extern u16 gAudioContext_2D37C_raw[];
extern f32 D_2D37C_f358s[], D_2D37C_f358l[], D_2D37C_f35Cs[], D_2D37C_f35Cl[], D_2D37C_f35Cw[], D_2D37C_f360s[], D_2D37C_f360l[];   /* per-site pool aliases of &D_0+0x358/35C/360 (fresh lui at per access) */
/* agent-c run 179: the decremented count is written as `c - 1` at the store (no named n):
 * 680 -> 676 bytes = target; the count store after the d load and no `if (half) {}`
 * (target order: `lwc1 d` then `sw t0,0xC(a2)`). Residual: z / fr colour f12 / f0 (target
 * f0 / f2) and the c-1 / half t-registers.
 * agent-c run 180: `raw` de-named to a #define of the u16 load (lever-sweep denaming hit):
 * 99.59 -> 99.64, the c-1 / half t-registers now match; left: z/fr f12/f0 (target f0/f2),
 * the post-call i reload a3 (t2) and rec[2] t2 (t3). Note the target stores z to 35C BEFORE fr
 * to 358 (swapping the two stores reads 0.03 lower only because f0 then lines up by chance).
 * Spelling-grid over assign order x keep-alives x store order x i spelling x decl order: flat. */
#ifdef PORT /* one object for the bytes these tokens share, so gcc keeps the order (scripts/port-alias-audit.py, plan 18.7) */
extern char port_bootup_bss[];
extern char port_bootup_data[];
#define D_2D37C_f358l (*(__typeof__(D_2D37C_f358l) *)(port_bootup_bss + 0x0))
#define D_2D37C_f358s (*(__typeof__(D_2D37C_f358s) *)(port_bootup_bss + 0x0))
#define D_2D37C_f35Cl (*(__typeof__(D_2D37C_f35Cl) *)(port_bootup_bss + 0x0))
#define D_2D37C_f35Cs (*(__typeof__(D_2D37C_f35Cs) *)(port_bootup_bss + 0x0))
#define D_2D37C_f35Cw (*(__typeof__(D_2D37C_f35Cw) *)(port_bootup_bss + 0x0))
#define D_2D37C_f360l (*(__typeof__(D_2D37C_f360l) *)(port_bootup_bss + 0x0))
#define D_2D37C_f360s (*(__typeof__(D_2D37C_f360s) *)(port_bootup_bss + 0x0))
#define D_2D37C_flag (*(__typeof__(D_2D37C_flag) *)(port_bootup_data + 0x1C0A0))
#define D_2D37C_mode (*(__typeof__(D_2D37C_mode) *)(port_bootup_data + 0x1C0A0))
#endif
void snd_UpdateTimers(void) {
    int st;
    int v;
    int i;
    int c;
    int half;
    f32 fr;
    f32 z;
    f32 d;

    if (D_2D37C_mode == 1) {
        if (CALL(AudioThread_CheckSpecChange)()) {
            D_2D37C_flag = 0;
        }
        return;
    }
    if (TW_2D37C(0) != 0) {
        TW_2D37C(0)--;
        if (TW_2D37C(0) == 0) {
            st = D_2D37C_st;
            if (st == 15) {
                gl_ref_000423C4((u8)st);
                gl_ref_00041E9C();
            } else {
                gl_ref_00042490((u8)st, D_2D37C_arg);
                gl_ref_00041ED4();
                if (D_2D37C_g5 == 5 && D_2D37C_g13 == 13 && D_2D37C_gz == 0) {
                    CALL(snd_PostEvent)(51);
                }
                if (D_2D37C_g1 == 1) {
                    v = D_2D37C_g4;
                    if (v == 4 || v == 10) {
                        XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x1010300, 0.0f);
                    }
                }
            }
        }
    }
    if (TW_2D37C(4) != 0) {
        TW_2D37C(4)--;
    }
    if (TW_2D37C(8) != 0) {
        TW_2D37C(8)--;
    }
    if (TW_2D37C(0x10) != 0) {
        TW_2D37C(0x10)--;
    }
    if (TW_2D37C(0x18) != 0) {
        TW_2D37C(0x18)--;
        XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x1010300, (f32)(127 - TW_2D37C(0x18)) / 127.0f);
    }
    c = TW_2D37C(0xC);
    if (c != 0) {
        if (c == 256) {
#define raw (gAudioContext_2D37C_raw[0x2E68 / 2])
            z = 0; /* agent-g run 227: own literal spelling (kit CCXXVIII), not the 0x1010300 call's 0.0f */
            fr = (f32)raw;
            half = (int)raw >> 1;
            if (z) {}
            SND_CUEQ_AT_BASE(D_2D37C_f360s).rampStep = (f32)half * (1.0f / 256.0f);
            SND_CUEQ_AT_BASE(D_2D37C_f35Cs).rampValue = z;
            if (fr) {} /* agent-g run 228: with the reload below also written into fr, a use here lifts this fr web's priority so it colours first (f2) and the reload web takes the same register */
            SND_CUEQ_AT_BASE(D_2D37C_f358s).rampBase = fr;
            if (z) {} /* agent-g run 227: a second counted use of the 0 constant in the store block lifts its LR's adjsave to fr's: constant f0 / fr f2 = target */
        }
        d = SND_CUEQ_AT_BASE(D_2D37C_f35Cl).rampValue;
        TW_2D37C(0xC) = c - 1;
        d -= SND_CUEQ_AT_BASE(D_2D37C_f360l).rampStep;
        SND_CUEQ_AT_BASE(D_2D37C_f35Cw).rampValue = d;
        i = (int)d;
        if (0) { gl_func_00000000(&i); } /* UNNAMED: no-reloc dead if (0) call, never emitted (no jal; a homing lever for i). agent-g run 226/227: i homed at its decl slot (frame 0x28, i at 0x1c = target) */
        CALL(AudioThread_QueueCmdS32)(0x4E010000, i);
        fr = SND_CUEQ_AT_BASE(D_2D37C_f358l).rampBase; /* agent-g run 228: the post-call 0x358 reload is fr (target f2, not a fresh f0 temp) */
        XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x4D010000, ((f32)i + fr) / fr);
        if (i) {} /* agent-g run 227: a post-call read of i splits its web -- the reload goes uncoloured (t2, rec[2] t3 = target) instead of a3 */
    }
    if (D_2D37C_rec[2] != 0) {
        gl_ref_00046324(D_2D37C_rec);
    }
    gl_ref_00044E14();
    CALL(AudioThread_ScheduleProcessCmds)();
}
#ifdef PORT
#undef D_2D37C_f358l
#undef D_2D37C_f358s
#undef D_2D37C_f35Cl
#undef D_2D37C_f35Cs
#undef D_2D37C_f35Cw
#undef D_2D37C_f360l
#undef D_2D37C_f360s
#undef D_2D37C_flag
#undef D_2D37C_mode
#endif
#undef raw

/* snd_MuteAll: boundary-corrected (orphan-fn delete+merge). The 2-word
 * orphan game_libs_func_0002D618 (`lui t6,0; lw t6,0(t6)`) was a splat mis-split
 * of THIS function's prologue — it loads *(int*)&D for the `== 1` test, which the
 * C reads first (IDO emits it pre-prologue). Merged into snd_MuteAll.s
 * (0x50 -> 0x58); NM-wrap C already built build[2:]==expected -> byte-exact. */
void snd_MuteAll(void) {
    if (*(int*)&D_00000000 == 1) {
        CALL(snd_UnmuteAll)();
    } else {
        CALL(snd_PostEvent)(0x95);
        CALL(AudioThread_QueueCmdS32)(0xF1000000, 0);
        *(int*)&D_00000000 = 1;
    }
}

extern int gl_func_00000000();
extern int D_00000000;
void snd_UnmuteAll() {
    CALL(AudioThread_QueueCmdS32)((void*)0xF2000000, 0);
    CALL(snd_PostEvent)(0x91);
    D_00000000 = 0;
}

extern int gl_func_00000000();
extern int D_00000000;
void snd_Unmute() {
    CALL(AudioThread_QueueCmdS32)((void*)0xF2000000, 0);
    D_00000000 = 0;
}

/* snd_SetSoundOutputMode: 17-insn 2-call function. MATCHED.
 *   gl_func_00000000(0xF0000000, a0);
 *   if (a0 >= 2) a0 = 3;
 *   gl_func_00000000(0xF0000000, a0);
 * Was 94.4% NM with a trailing orphan `move a2, a0` (0x00803025) past this
 * fn's jr ra; nop — it is the successor snd_SetPlayer1VolumeLevel's mis-attributed
 * arg-setup prologue (a2 = a0; 0002D710 uses a2). Fixed PROPERLY (replacing
 * the banned SUFFIX_BYTES) by a splat boundary correction: shrank this .s to
 * 17 insns (0x44) and moved the orphan word into snd_SetPlayer1VolumeLevel.s as its
 * leading insn. ROM byte sequence preserved. */
void snd_SetSoundOutputMode(int a0) {
    CALL(AudioThread_QueueCmdS32)(0xF0000000, a0);
    if (a0 >= 2) {
        a0 = 3;
    }
    CALL(AudioThread_QueueCmdS32)(0xF0000000, a0);
}

/* 14-insn main body + 1-insn SUFFIX (`or $a2, $a0, $zero` = stolen
 * prologue for next fn) — declared size 0x3C / 15 words.
 *
 * Decoded:
 *   void f(int a0, int unused_a1, int a2) {
 *       D_store = a0;
 *       gl_func_00000000(0x41010000, ((int*)&D_load)[a2], a2);
 *   }
 *
 * 2026-05-06: BREAKTHROUGH — promoted from 1/15 to 14/15 word match by
 * splitting the cross-USO placeholder into TWO distinct externs
 * (`D_2D710_store` for the write, `D_2D710_load` for the array read).
 * Both alias to 0x00000000 in undefined_syms_auto.txt; both runtime-
 * relocate identically. Declaring them as DISTINCT C externs forces
 * IDO -O2 to emit 2 separate `lui` instructions (one into $at for the
 * store base, one into $a1 for the array base) instead of CSE-folding
 * them into a shared `lui v0; addiu v0, 0` pair. Matches target's
 * `lui $at, 0; sll t6; lui $a1, 0; ...` schedule exactly.
 *
 * Remaining 1-insn diff: target has no `sw a1, 0x1C(sp)` (unused-arg
 * spill) at offset 0x4. IDO -O2 always spills incoming arg regs even
 * when unused (per docs/IDO_CODEGEN.md feedback-ido-unused-arg-save).
 * Cannot elide from C without dropping the a1 parameter, which would
 * change ABI (a2 would shift into $a1 reg). The 1-insn cap is the
 * unused-arg-save residual.
 *
 * Promotion path to byte-correct: SUFFIX_BYTES injection of
 * `0x00803025` at offset 0x38 + INSN_PATCH at offset 0x4 to overwrite
 * the spill with `lui $at, 0` (= 0x3C010000) — but that creates two
 * luis at 0x4 and 0x8 to $at, breaking the second's value. Untrivial.
 * Defer to next pass; current wrap captures the structural fix.
 *
 * 2026-05-11: was promoted with the measured C body plus INSN_PATCH
 * (post-cc unused-$a1-spill rewrite + trailing successor setup word).
 * INSN_PATCH REMOVED 2026-05-23 as match-faking per
 * feedback_no_instruction_forcing_matches_policy — fn rolled back to
 * NM-wrap.
 *
 * 2026-07-17 WORD-EXACT (agent-h): the "unused-arg-save residual" was a
 * DECODE ERROR from a stale boundary. The leading `or a2,a0,zero`
 * (0x00803025, at 0x2D70C) belongs to THIS fn: the real source is a
 * ONE-parameter function passing its arg as the 3rd call arg —
 * `f(a0){ D_store=a0; cb(0x41010000, load[a0], a0); }`. IDO hoists the
 * a2 arg-copy above the stack adjust and indexes off a2 via copy-prop;
 * there never was an a1 spill. Same fix chained through siblings
 * 2D74C/2D788 (each fn's leading move was sitting at the previous .s
 * tail; boundary words shifted one file forward, ROM order preserved).
 * All 15/15 words exact vs .s. EXACT (unwrapped run 95): gl_func_00000000
 * is a real symbol at 0 and D_2D710_store/_load are pinned to 0. */
extern int D_2D710_store;
extern int D_2D710_load;
void snd_SetPlayer1VolumeLevel(int a0) {
    D_2D710_store = a0;
    CALL(AudioThread_QueueCmdF32)(0x41010000, ((int*)&D_2D710_load)[a0], a0);
}

/* snd_SetPlayer0VolumeLevel: byte-for-byte SIBLING of snd_SetPlayer1VolumeLevel (above)
 * with one differing constant — `lui $a0, 0x4100` (= 8.0f) instead of
 * 0x4101 (= 8.0625f). Same structure, same trailing SUFFIX
 * `or $a2, $a0, $zero` stolen-prologue for next fn.
 *
 * 2026-05-06: applied feedback-ido-cse-bust-via-distinct-externs
 * (docs/IDO_CODEGEN.md) — promoted from 1/15 to 14/15 word match by
 * splitting D_00000000 into D_2D74C_store + D_2D74C_load (both
 * aliased to 0x0 in undefined_syms_auto.txt). 1-insn cap remains: the
 * unused-a1 spill at offset 0x4 (`sw a1, 0x1C(sp)` per
 * docs/IDO_CODEGEN.md feedback-ido-unused-arg-save). Same cap class
 * as sibling 0x2D710.
 *
 * 2026-05-11: was promoted with the same measured INSN_PATCH class as
 * sibling snd_SetPlayer1VolumeLevel (call constant 0x41000000). INSN_PATCH REMOVED
 * 2026-05-23 as match-faking per
 * feedback_no_instruction_forcing_matches_policy — fn rolled back to
 * NM-wrap.
 *
 * 2026-07-17 WORD-EXACT (agent-h): same decode fix as 2D710 — one-param
 * fn, arg passed as 3rd call arg; leading `or a2,a0,zero` pulled in from
 * 2D710.s tail, own tail move pushed to 2D788.s. 15/15 words exact.
 * EXACT (unwrapped run 95): D_2D74C_store/_load pinned to 0. */
extern int D_2D74C_store;
extern int D_2D74C_load;
void snd_SetPlayer0VolumeLevel(int a0) {
    D_2D74C_store = a0;
    CALL(AudioThread_QueueCmdF32)(0x41000000, ((int*)&D_2D74C_load)[a0], a0);
}

/* snd_SetPlayer2VolumeLevel: 14-insn main body + 4-insn trailing alt-entry
 * (`li v0, 8; lui at, 0; sw v0, 0(at); lui at, 0`) — declared size 0x48
 * (18 insns). Same MERGE-BLOCKED post-epilogue alt-entry class as
 * AnimData_waitFrames (per existing in-source doc).
 *
 * Main body decodes:
 *   *(int*)&D_a = a0;
 *   gl_func_00000000(0x41020000, ((int*)&D_b)[a2]);
 *
 * Two distinct globals (D_a and D_b) need separate externs to break
 * IDO CSE on the placeholder D_00000000 address.
 *
 * Source 2 (sibling): in the same offset region as recently-wrapped
 * snd_SetSoundOutputMode (94.4% in-place mutate) and the 0x2D838/0x2D870
 * prologue-stolen-successor family. Wrap captures the main body decode
 * for permuter / future-pass refinement; alt-entry stays in INCLUDE_ASM. */
extern int D_2D788_a;
extern int D_2D788_b;
/* Skipping unused middle arg ($a1) via K&R: declare prototype with 3 args
 * but use only a0 and a2 — IDO -O2 still spills unused $a1 (per
 * docs/IDO_CODEGEN.md feedback-ido-unused-arg-save). The wrap caps at
 * ~85 % via that one extra `sw a1, 0x1C(sp)` insn that natural C cannot
 * elide; target was likely built with $a1 actually used or with a flag
 * variant.
 *
 * 2026-05-06 retry: tried `register int unused_a1` — confirmed no-op
 * (IDO -O2 still emits the spill regardless of `register` hint on the
 * unused arg). Cap class is genuinely structural per the existing
 * feedback-ido-unused-arg-save doc; no C-level lever found for elision.
 *
 * 2026-05-07 retry: confirmed two-extern split (D_2D788_a, D_2D788_b
 * both at addr 0x0 in undefined_syms_auto.txt) does NOT promote — the
 * blocking diff is the `sw a1, 0x1C(sp)` unused-arg spill that target
 * lacks. Same shape as snd_SetPlayer1VolumeLevel / 0002D74C siblings. Adding
 * symbols just keeps emit identical at 11.1% byte-exact (target reorders
 * sll/lui sequence which built can't reach, plus the spill diff). The
 * actual cap is the unused-arg-save not the &D shared-base — splitting
 * the externs solves the wrong problem here.
 *
 * 2026-05-11: was promoted with the same measured INSN_PATCH family as
 * snd_SetPlayer1VolumeLevel/snd_SetPlayer0VolumeLevel, plus instruction-appending SUFFIX_BYTES
 * for the 3 words after the C body's natural epilogue. Both INSN_PATCH and
 * instruction-appending SUFFIX_BYTES REMOVED 2026-05-23 as match-faking per
 * feedback_no_instruction_forcing_matches_policy — fn rolled back to
 * NM-wrap.
 *
 * 2026-07-17 WORD-EXACT (agent-h): same decode fix as 2D710/2D74C —
 * one-param fn, arg passed as 3rd call arg; leading `or a2,a0,zero`
 * pulled in from 2D74C.s tail (the old "alt-entry tail" words had
 * already been re-attributed to 2D7D0.s). 15/15 words exact. EXACT
 * (unwrapped run 95): D_2D788_a/_b pinned to 0 (ROM words lui 0). */
void snd_SetPlayer2VolumeLevel(int a0) {
    D_2D788_a = a0;
    CALL(AudioThread_QueueCmdF32)(0x41020000, (&D_2D788_b)[a0], a0);
}

/* snd_ResetVolumeLevels: 24-insn 4-call wrapper that does a leading store to
 * D_0 (size 8, set up by predecessor 0x2D788's tail) then 4 sequential
 * gl_func calls each loading a different float-encoded constant
 * (0x4101=8.0625f, 0x4100=8.0f, 0x4102=8.125f, 0xF000=cross-USO marker)
 * with a shared `*(int*)&D_array[0x20]` payload.
 *
 * Decoded:
 *   D_0 = D_pred_size8;             // predecessor's stolen-tail set 8 here
 *                                    // (sw $v0, 0($at) using predecessor's
 *                                    // trailing `addiu v0,zero,8; lui at,0`)
 *   D_0 = ...;                       // 2nd store same target via fresh lui
 *   gl_func_00000000(0x41010000, ((int*)&D_2D7D0_arr)[0x8], ...);
 *   gl_func_00000000(0x41000000, ((int*)&D_2D7D0_arr)[0x8], ...);
 *   gl_func_00000000(0x41020000, ((int*)&D_2D7D0_arr)[0x8], ...);
 *   gl_func_00000000(0xF0000000, 0);
 *
 * Cap class: PROLOGUE-STOLEN-SUCCESSOR (per docs/MATCHING_WORKFLOW.md
 * feedback-prologue-stolen-successor-no-recipe). Predecessor 0x2D788
 * has a 4-insn alt-entry stub at its tail (`addiu v0, zero, 8;
 * lui at, 0; sw v0, 0(at); lui at, 0`) where the LAST insn `lui at, 0`
 * sets $at for the successor's first `sw v0, 0($at)`. C-only emit will
 * produce a redundant `lui $at, 0` at the start of the successor,
 * +4 bytes vs expected.
 *
 * Promotion path: write C body with the leading store form
 * (`D_2D7D0_target = D_2D7D0_value;`) and add
 * `build/src/game_libs/game_libs_post.c.o: PROLOGUE_STEALS := snd_ResetVolumeLevels=4`
 * to the Makefile. Defer to multi-tick — needs sibling identification to
 * confirm value tracked in the predecessor's stolen tail.
 *
 * Also potential beneficiary of feedback-ido-cse-bust-via-distinct-externs
 * (docs/IDO_CODEGEN.md) since the target uses 4 separate luis for the
 * float constants and the array reads — already separate-symbol via the
 * 0xF000 constant, but the array reads might benefit from 4-extern split.
 *
 * 2026-05-07 attempt: write C body matching the 4-call shape. The
 * leading 2 stores to D_0 (one via predecessor's stolen-$at, one via
 * fresh lui) cannot be written directly in C — the first store uses
 * $at from the predecessor's tail and $v0 also from the predecessor.
 * Both are non-standard C carryovers. Wrapping the 4 calls only gives
 * a partial body; the leading stores would need PROLOGUE_STEALS=4 to
 * splice off the redundant lui+sw IDO emits.
 *
 * 2026-05-07 follow-up: the trailing 2 words at offsets 0x60-0x64 in
 * this function's symbol are `lui t6, 0; lw t6, 0(t6)` — the stolen-
 * prologue donation to SUCCESSOR gl_func_0002D838 (whose comment at
 * line 795 confirms PROLOGUE_STEALS=8 expects `lui t6; lw t6, 0(t6)`
 * pair as predecessor tail). Full promotion recipe is therefore:
 *   build/src/game_libs/game_libs_post.c.o:
 *     PROLOGUE_STEALS := snd_ResetVolumeLevels=4 \
 *     SUFFIX_BYTES := snd_ResetVolumeLevels=0x3C0E0000,0x8DCE0000
 * (Note: SUFFIX target is `lui t6, %hi(D_2D838_X); lw t6, %lo(D_2D838_X)(t6)`;
 * actual emitted bytes use 0x0000 for the relocated symbol, runtime-
 * resolved by USO loader — same convention as the gl_ref_*=0 placeholder.)
 * Combo recipe is in scope per
 * docs/POST_CC_RECIPES.md#feedback-prefix-bytes-plus-insn-patch-breaks-documented-caps.
 *
 * 2026-05-07 attempt 2 — `volatile int *p = &D_2D7D0_target; *p = 8; *p = 8;`
 * to defeat dead-store elim on the duplicate leading stores. Build emits 2
 * stores correctly via volatile, BUT register-name mismatch:
 *   - target: `sw $v0, 0($at)` (predecessor's stolen $v0=8, $at=&D)
 *   - built:  `sw $v1, 0($v0)` (IDO chose $v1 for value, $v0 for address)
 * PROLOGUE_STEALS=12 (=3 insns) would splice the lui/addiu/li-8 trio IDO
 * emits up front, but the spliced .o then has `sw $v1, 0($v0)` accessing
 * uninitialized $v1 at runtime (predecessor only sets $v0/$at). C-level
 * register-pinning isn't possible (`register T x asm("$N")` rejected by
 * IDO per feedback_ido_no_gcc_register_asm). Reverted; cap stands.
 *
 * 2026-05-08 re-verify: diff unchanged from 2026-05-07. Built has 11 insns
 * before the first jal (prologue + 4-arg-setup), target has 8 insns (prologue
 * + 2 stolen-stores + 1 a1-load-via-fresh-lui-pair-CSE'd-from-leading-store).
 * The 3-insn delta matches the 12-byte PROLOGUE_STEALS suggestion above, but
 * the spliced bytes still wouldn't carry valid runtime semantics for the
 * non-$at base register IDO insists on. **Confirmed dead-end via current
 * IDO + asm-processor pipeline.** Leaving as-is for permuter / future
 * compiler-update revisit.
 *
 * 2026-05-08 agent-f iteration: retried the volatile store form
 * (`volatile int *p = &D_00000000; *p = 8; *p = 8;`). It reaches the
 * target's 0x68-byte size but emits the setup before the stack prologue:
 *   lui v0; addiu v0; addiu v1,8; addiu sp; sw v1,0(v0) ...
 * That is worse than the current body for promotion: PROLOGUE_STEALS=12
 * leaves the second store in the wrong slot, while exacting it up would
 * require rewriting most of the function body via INSN_PATCH.
 *
 * 2026-05-08 agent-e re-eval: with the recent splice-script extensions
 * (ANDI 4-byte / R-type 8-byte), neither directly applies — the leading
 * stolen-state here is `sw v0, 0(at)` (opcode 0x2B / SW). To extend the
 * splice script to accept SW would still leave the C-emit's pre-store
 * register-name issue unresolved (IDO insists on $v0 for address, $v1
 * for value, vs target's $at for address, $v0 for value).
 *
 * Possible next-pass approach (deferred): combine PROLOGUE_STEALS=12
 * with INSN_PATCH at offsets 0x0/0x4 to overwrite the wrong-register
 * lui+sw with the correct AC220000 bytes. The patch would need to
 * coordinate with the rest of the function's emit being byte-correct,
 * which requires the volatile-store body to first reach the right
 * post-store shape — currently UNVERIFIED. INSN_PATCH+PROLOGUE_STEALS
 * combo precedent exists in feedback-prefix-bytes-plus-insn-patch-
 * breaks-documented-caps.
 *
 * 2026-05-08 (later, after SnowChaseActorCam_update `0.0f*0.0f` → memory-load
 * +0.73pp finding): no zero-term cite-applicable here — this function uses
 * integer args (0x41010000 etc as int constants, not float-zero terms).
 * 2026-05-11: had promoted with the measured C body plus
 * SUFFIX_BYTES_FORCE + INSN_PATCH; both mechanisms REMOVED 2026-05-23 as
 * match-faking. Now at honest 87.04% NM (4-call body C-emit is correct;
 * the predecessor-stolen store + successor suffix bytes diverge from
 * target without the banned post-cc recipes). */
extern int D_2D7D0_arr;
/* EXACT (agent-c run 122): the raw diff showed three leading stores of 8 to three blank USO data refs (distinct zero aliases) that the NM had dropped. */
void snd_ResetVolumeLevels(void) {
    extern int D_2D7D0_a, D_2D7D0_b, D_2D7D0_c;
    D_2D7D0_a = 8;
    D_2D7D0_b = 8;
    D_2D7D0_c = 8;
    CALL(AudioThread_QueueCmdF32)(0x41010000, ((int*)&D_2D7D0_arr)[8]);
    CALL(AudioThread_QueueCmdF32)(0x41000000, ((int*)&D_2D7D0_arr)[8]);
    CALL(AudioThread_QueueCmdF32)(0x41020000, ((int*)&D_2D7D0_arr)[8]);
    CALL(AudioThread_QueueCmdS32)(0xF0000000, 0);
}

/* gl_func_0002D838: 12-insn prologue-stolen-successor (sibling of 0002D8A8,
 * 0002D870). NATURAL CEILING: 83.33% NM. Predecessor's tail
 * (`lui $t6,0; lw $t6,0(t6)`) loads $t6=*(int*)D_2D838_X; this function
 * uses $t6 as an array index into D_2D838_Y. C body emits the lui+lw pair
 * which the historical PROLOGUE_STEALS=8 spliced off; trailing 2 words
 * were stolen-prologue for successor 0002D870 added via SUFFIX_BYTES.
 * Both mechanisms REMOVED 2026-05-23 as match-faking.
 *
 * Calls gl_func_00000000(0x41030000, D_2D838_Y[D_2D838_X]) — passes float
 * bits 8.1875f as a0 and indexed table value as a1. */
extern int D_2D838_X;
extern int D_2D838_Y[];
void snd_ApplyPlayer3VolumeLevel(void) {
    CALL(AudioThread_QueueCmdF32)(0x41030000, D_2D838_Y[D_2D838_X]);
}

/* gl_func_0002D870: 12-insn prologue-stolen-successor (sibling of 0002D838,
 * 0002D8A8). Predecessor's tail loads $t6 = *(int*)D_2D870_X; this function
 * uses $t6 as index into D_2D870_Y. PROLOGUE_STEALS=8 splices the duplicate
 * `lui t6, 0; lw t6, 0(t6)` IDO emits at start. SUFFIX_BYTES appends the
 * same 2-insn pair as stolen-prologue for successor 0002D8A8.
 *
 * Calls gl_func_00000000(0x41010000, D_2D870_Y[D_2D870_X]) — passes float
 * bits 8.0625f as a0 and indexed table value as a1. */
extern int D_2D870_X;
extern int D_2D870_Y[];
void snd_ApplyPlayer1VolumeLevel(void) {
    CALL(AudioThread_QueueCmdF32)(0x41010000, D_2D870_Y[D_2D870_X]);
}

/* snd_ApplyPlayer0VolumeLevel: table-dispatch, third sibling of 0002D830/0002D868
 * (cross-TU orphan merge). Orphan snd_ApplyPlayer0VolumeLevel (lui t6; lw t6,0 =
 * the index) was in game_libs.c; merged into the body .s (one 0x38 symbol),
 * INCLUDE_ASM removed from game_libs.c. a0 = 0x41000000 (8.0f). Index/table via
 * the shared D_2D870_X / D_2D870_Y (all the X/Y unique externs resolve to &D+0;
 * the names just force separate lui materializations, not CSE). MATCHED 2026-05-30. */
void snd_ApplyPlayer0VolumeLevel(void) {
    CALL(AudioThread_QueueCmdF32)(0x41000000, D_2D870_Y[D_2D870_X]);
}

/* snd_ApplyPlayer2VolumeLevel: 14-insn sibling of 0002D838/0002D870/0002D8A8.
 * Stolen prologue (lui t6, 0; lw t6, 0(t6)) lives INSIDE this symbol's
 * range (first 2 insns), unlike 0002D838 family which has it in the
 * predecessor's SUFFIX_BYTES — so no PROLOGUE_STEALS here.
 *
 * Calls gl_func_00000000(0x41020000, D_2D8D8_Y[D_2D8D8_X]) — float bits 8.125f. */
extern int *D_2D8D8_X;
extern int D_2D8D8_Y[];
void snd_ApplyPlayer2VolumeLevel(void) {
    CALL(AudioThread_QueueCmdF32)(0x41020000, D_2D8D8_Y[(int)D_2D8D8_X]);
}

#ifdef NON_MATCHING
/* snd_SetPlayer1Channel15IO_2D910: 219-insn (0x36C) multi-armed input/state-machine
 * handler. 0x18-byte stack frame, spills all 4 args (sw a0/a1/a2/a3 to
 * caller slots sp+0x18/0x1C/0x20/0x24) — K&R signature.
 *
 * TOP-LEVEL DISPATCH:
 *   t6 = *(int*)&D_00000000;        ; some "mode" global (loaded via lui/lw)
 *   if (t6 != 10) goto alt_path;     ; bne t6, 10, +0xCC (~204 insns ahead)
 *
 * STATE==10 ARM (insns 12-160 @ 0x2D938-0x2DB80, 148 insns):
 *   t7 = *(int*)&D_00000004;        ; "subsystem ready" flag
 *   if (t7 != 1) return;             ; bnel (branch-likely with ra-reload in delay slot)
 *
 *   // Static counters/state at BSS offsets 0x2C1BC..0x2C1D4:
 *   //   D_2C1BC = previous-key (input edge detector)
 *   //   D_2C1C0 = secondary key state
 *   //   D_2C1C4 = repeat counter (key-hold delay)
 *   //   D_2C1C8 = step counter
 *   //   D_2C1CC = repeat-flag (-1 = held, 0 = released)
 *   //   D_2C1D0 = step direction
 *   //   D_2C1D4 = sub-state value
 *
 *   if (D_2C1BC != a0) {
 *       // edge: key value changed
 *       if (D_2C1CC == 0 && a0 == 0) {
 *           gl_func_0(0x06010F00, 2);     ; play_sound(EDGE_DOWN, 2)
 *           D_2C1CC = -1;
 *           goto conv1;
 *       } else if (a0 == 1) {
 *           gl_func_0(0x06010F00, 0);     ; play_sound(EDGE_UP, 0)
 *           D_2C1CC = 0;
 *           goto conv1;
 *       }
 *       // ... more dispatch on a0 ==/!=1
 *   }
 *
 *   // Following blocks (0x2DA00-0x2DB80, ~96 insns):
 *   //   - if (D_2C1C0 != a1) { ... similar edge logic for secondary key ... }
 *   //   - step-counter update D_2C1C8: increment with bound D_2C1C4
 *   //   - direction toggle D_2C1D0 based on sub-state D_2C1D4
 *   //   - 3 more gl_func_0(0x06010F00 | flags, ...) calls
 *   //   - 2 sl/srl pairs (sll/sra by 5 = *32 indexing into 32-byte struct)
 *
 * STATE!=10 ALT-PATH (insns 161-218 @ 0x2DB84-0x2DC74, 58 insns):
 *   // Different dispatch arm — used when game in non-menu mode.
 *   // Similar pattern with D_2C1D0 / D_2C1D4 updates, different play_sound args.
 *
 * EPILOGUE (insns 219-220 @ 0x2DC64-0x2DC70):
 *   lw ra, 0x14(sp); addiu sp, 0x18; jr ra; nop
 *
 * The 2 words after the epilogue (0x2DC74/0x2DC78: `lui $t6,0; lw $t6,0($t6)`)
 * are NOT a stolen prologue of this function: they are the exported entry
 * snd_SetPlayer3FreqScaleFromStick (its hoisted mode-word read; merged + matched
 * 2026-09-06, see below).
 *
 * Multi-tick decomp expected: 5+ arms × ~10 insns of dispatch each.
 * Default INCLUDE_ASM keeps ROM exact; partial C body provides
 * grep-discoverable structural skeleton + named BSS-offset constants
 * for future tightening passes.
 *
 * FULL-BODY RECONSTRUCTION (agent-d 2026-06-22): structure verified
 * correct against expected/ disasm; ~57% -> 59.58% (objdiff fuzzy).
 * Real-bug fixes this pass:
 *   - D_00000000 and *(+4) are TWO DISTINCT absolute symbols (target does
 *     `lui;lw 0()` twice, not base+disp) -> split into D_00000000 / D_00000004.
 *   - The D+0x1C1xx BSS slots must emit the assembler `$at` macro form
 *     (`lui at; sw -159xx(at)`); IDO only does that for NAMED EXTERN symbols
 *     (`*(int*)LITERAL` allocates a GPR and GCSE-merges the address into
 *     `lui 0x1; ori`). So the macros now alias named externs D_0001C1xx.
 * 2026-08 agent-g pass (59.58 -> 86.72 fuzzy): three real levers landed:
 *   (1) PER-ACCESS-SITE ALIAS EXTERNS (docs/IDO_CODEGEN band-sweep-2026-07-15):
 *       target NEVER address-CSEs the D_1C1xx slots — every access is a fresh
 *       lui/$at-macro. One shared extern let uopt cache 3 addresses in GPRs
 *       (lui/addiu + 0(reg)). 42 per-site aliases restored per-site macro form.
 *       (volatile is WRONG here: it materializes lui/addiu per access.)
 *   (2) casts are (signed char), not (char) — target sll/sra 24; plain (char)
 *       compiles unsigned here (lbu/andi). Direct (signed char)GLOBAL as a call
 *       arg gets load-NARROWED to lb — hoist into `int c8 = GLOBAL;` then pass
 *       (signed char)c8 to keep the full lw + sll/sra pair.
 *   (3) compare operand order: IDO emits ==/!= operands REVERSED from source
 *       (`a0 != D` -> beq D,a0; `1 == D` -> bne D,v1).
 * RESIDUAL (~13%, mostly register renames riding two webs):
 *   - the -1 constant GCSEs into a held $a2 web (stores share it, compares emit
 *     `bne a2,tX`); target materializes -1 PER SITE (fresh addiu temp per store,
 *     $at-macro `addiu at,-1; bne tX,at` per compare). Same cap class as the
 *     66AF0 per-compare $at-macro entry (value-CSE with call-clobber remat).
 *   - `(signed char)` of a value VN'd to const 1 folds to `or a1,v1` (target
 *     keeps sll/sra of $v1); int-local/signed-char-local spellings all fold.
 *   - arm-1 exit `beq zero,zero` jump-delay filling (a0-reload vs v1-remat).
 * Default emit remains INCLUDE_ASM (ROM exact). */
/* Reloc-blind globals: the target's D+0x1C1xx slots emit the `lui $at;
 * sw -159xx($at)` assembler-macro form, which IDO produces only for NAMED
 * EXTERN symbols (HI16/LO16 relocs), NOT for `*(int*)LITERAL` (that takes a
 * GPR and GCSE-merges the address into `lui 0x1; ori`). D_00000000/+4 are two
 * separate symbols (target re-loads each at offset 0). */
/* Per-access-site alias externs (all same address, resolved identically at
 * link): the target NEVER address-CSEs these BSS slots — every access is a
 * fresh lui/$at-macro form. One shared extern lets uopt cache &sym in a GPR
 * (lui/addiu + 0(reg) accesses); distinct per-site symbols defeat that
 * byte-honestly (docs/IDO_CODEGEN.md band-sweep-2026-07-15 / write-site-alias
 * entries). Suffix letters follow target instruction order. */
extern int D_00000004;
extern int D_0001C1BC, D_0001C1BC_b;
extern int D_0001C1C0, D_0001C1C0_b;
extern int D_0001C1C4, D_0001C1C4_b, D_0001C1C4_c, D_0001C1C4_d, D_0001C1C4_e,
    D_0001C1C4_f, D_0001C1C4_g, D_0001C1C4_h, D_0001C1C4_i, D_0001C1C4_j;
extern int D_0001C1C8, D_0001C1C8_b, D_0001C1C8_c;
extern int D_0001C1CC, D_0001C1CC_b, D_0001C1CC_c, D_0001C1CC_d, D_0001C1CC_e,
    D_0001C1CC_f, D_0001C1CC_g, D_0001C1CC_h, D_0001C1CC_i, D_0001C1CC_j, D_0001C1CC_k;
extern int D_0001C1D0, D_0001C1D0_b, D_0001C1D0_c, D_0001C1D0_d, D_0001C1D0_e,
    D_0001C1D0_f, D_0001C1D0_g, D_0001C1D0_h;
extern int D_0001C1D4, D_0001C1D4_b, D_0001C1D4_c, D_0001C1D4_d, D_0001C1D4_e,
    D_0001C1D4_f, D_0001C1D4_g;

void snd_SetPlayer1Channel15IO_2D910(int a0, int a1, int a2, int a3) {
    int v0;
    if (D_00000000 != 10) {
        return;
    }
    if (D_00000004 != 1) {
        return;
    }
    if (a0 != D_0001C1BC) {
        if (D_0001C1CC == 0 && a0 == 0) {
            gl_func_0001CA10(0x06010F00, 2);
            D_0001C1CC_b = -1;
        } else if (a0 == 1) {
            gl_func_0001CA10(0x06010F00, 0);
            D_0001C1CC_c = 0;
        }
    } else if (a1 != D_0001C1C0) {
        if (1 == D_0001C1CC_d && a1 == 0) {
            gl_func_0001CA10(0x06010F00, 2);
            D_0001C1CC_e = -1;
        } else if (a1 == 1) {
            gl_func_0001CA10(0x06010F00, 1);
            D_0001C1CC_f = 1;
        }
    }
    D_0001C1BC_b = a0;
    D_0001C1C0_b = a1;
    v0 = (D_0001C1C4 + a2) / 2;
    D_0001C1C8_b = (D_0001C1C8 + a3) / 2;
    if (D_0001C1D4 == 0) {
        D_0001C1CC_g = -1;
        if (v0 < -8) {
            D_0001C1D4_b = -1;
            D_0001C1D0 = v0;
        }
        D_0001C1C4_b = v0;
        if (v0 >= 9) {
            D_0001C1D4_c = 1;
            D_0001C1D0_b = v0;
            D_0001C1C4_c = v0;
        }
        {
            int c8 = D_0001C1C8_c;
            gl_func_0001CA10(0x06010F02, (signed char)c8);
        }
        v0 = D_0001C1C4_d;
    }
    if (1 == D_0001C1D4_d) {
        if (v0 < D_0001C1D0_c) {
            if (D_0001C1CC_h == -1) {
                D_0001C1C4_e = v0;
                gl_func_0001CA10(0x06010F00, 1);
                gl_func_0001CA10(0x06010F02, (signed char)((D_0001C1D0_d * 4) - 0x40));
                D_0001C1CC_i = 1;
                v0 = D_0001C1C4_f;
            }
            if (v0 < 0x10) {
                D_0001C1D4_e = 0;
            }
        } else {
            D_0001C1D0_e = v0;
        }
    }
    D_0001C1C4_g = v0;
    if (D_0001C1D4_f == -1) {
        if (D_0001C1D0_f < v0) {
            D_0001C1C4_h = v0;
            if (D_0001C1CC_j == -1) {
                gl_func_0001CA10(0x06010F00, 0);
                gl_func_0001CA10(0x06010F02, (signed char)(-D_0001C1D0_g * 4 - 0x40));
                D_0001C1CC_k = 0;
            }
            if (D_0001C1C4_i >= -0xF) {
                D_0001C1D4_g = 0;
            }
        } else {
            D_0001C1D0_h = v0;
            D_0001C1C4_j = v0;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_SetPlayer1Channel15IO_2D910);
#endif


/* snd_SetPlayer3FreqScaleFromStick (0x84, 33 insns): if the Data mode word @0x1C0AC
 * (bootup.uso sym1430, addend 0 -> its own zero extern D_00000000_1c0ac) is 15,
 * pick a float from the 4-entry table at Data+0x1C1D8 (sym2 base + 0x1C1D8 in-word)
 * by the sign/magnitude of the two stick axes -- default 1.0f, [0] if a0 >= 17,
 * [1] if a1 >= 17, [2] if a0 < -16, [3] if a1 < -16 (later tests win) -- and
 * pass it as the second (o32 int-reg -> `mfc1 a1,$f0`) arg of the blank
 * (int, float)-prototyped callee gl_func_00000000_f with 0x04030F00. The
 * R_MIPS_26 is sym1374 = text 0x3B290 = AudioThread_QueueCmdF32 (blank 0C000000 in
 * the ROM, so the placeholder spelling is the byte-honest one).
 *
 * bootup.uso Sym exports section offset 0x422E0 = splat 0x2DC74 (ROM 0xE12D4C -
 * 0xDD0A6C; jal'd from TextReloc @0x3E0); 0x422E8 = 0x2DC7C is NOT exported.
 * The 2-word orphan `lui t6; lw t6,0(t6)` was the hoisted first statement (the
 * mode-word read scheduled above `addiu sp`), not a "prologue-stolen $t6
 * dispatch global" of snd_SetPlayer1Channel15IO_2D910. The old gl_func_0002DC7C wrap's
 * "mfc1-from-C cap" was the K&R callee: the (int, float) prototype puts the
 * float in a1 via mfc1 with no frame slot. BYTE-EXACT 33/33 on the first
 * compile (agent-c 2026-09-06). */
extern int D_00000000_1c0ac;
extern int gl_func_00000000_f(int, PORT64_BITS(float)); /* AudioThread_QueueCmdF32 takes the bits (plan 21.10) */
void snd_SetPlayer3FreqScaleFromStick(int a0, int a1) {
    /* volatile pointee = held-base pin: uopt materialises the pointer VALUE
     * (`lui v0,2; addiu v0,-0x3E28`, the 0x1C1D8 addend baked in the .o word)
     * and reads 0/4/8/0xC(v0). A plain `float *` folds every read to its own
     * `lui at; lwc1 %lo(D+0x1C1Dx)(at)`; a named `extern float D_0001C1D8[]`
     * gives the same 33 words but leaves lui/addiu blank (HI16/LO16 relocs)
     * in the .o, which the reloc-blind expected/ compare rejects. */
    volatile float *tbl = (volatile float *)(GL_DATA(0x1C1D8));
    float f;
    if (D_00000000_1c0ac == 15) {
        f = 1.0f;
        if (a0 >= 17) f = tbl[0];
        if (a1 >= 17) f = tbl[1];
        if (a0 < -16) f = tbl[2];
        if (a1 < -16) f = tbl[3];
        XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x04030F00, f);
    }
}

/* snd_StopAudioCmds: 14-insn 2-call setup. func(); D_a=1; func(0xF8000000, 0). */
extern int D_2DCF8_flag;
void snd_StopAudioCmds(KR_PARAM0(int kr_a0)) {
    CALL(AudioThread_ResetAudioHeap)(KR_ARG0(kr_a0));
    D_2DCF8_flag = 1;
    CALL(AudioThread_QueueCmdS32)(0xF8000000, 0);
}

/* snd_Stub_2DD30: 2-insn empty stub (jr ra; nop). */
void snd_Stub_2DD30(void) { }

/* snd_ScheduleSeqDefault: 8-insn 2-global setter. EXACT 2026-10-14
 * (agent-c), 85.0 -> 100. The "entry arg-home not C-reachable" cap (and the
 * `int *p = &a0` lever that only worked standalone) was a type decode error:
 * the param is an `unsigned char`. IDO homes the narrow param
 * (`sw a0,0(sp)`) and zero-extends it in place (`andi a0,a0,0xFF`) -- the
 * fourth application of docs/IDO_CODEGEN.md#char-param-home-copy-26c6c
 * (no copy register here since a0 is dead after the store). */
extern int D_2DD38_byte;
extern int D_2DD38_const;
void snd_ScheduleSeqDefault(unsigned char a0) {
    D_2DD38_byte = a0;
    D_2DD38_const = 0xD2;
}

/* snd_PlayPlayer3Seq: GBI-cmd emit, packs (a0 & 0xFF) << 8 into 0x82030000 and
 * calls the cross-module emitter with 1000. EXACT 2026-10-14 (agent-c), 92.5 ->
 * 100. The "dead `or a2,a0,zero` copy / a0-home-spill cap" (and the 2026-06-24
 * "a2 is a 3rd call arg" reading) was a type decode error: the param is a
 * `char`. IDO homes the narrow param (`sw a0,0x18(sp)`) and works on a copy
 * (`or a2,a0`; `andi a0,a2,0xFF`) exactly like AudioThread_QueueCmdS8
 * (docs/IDO_CODEGEN.md#char-param-home-copy-26c6c). Standalone cc hoists the
 * sll above `sw ra`; in-tree it schedules like the ROM. */
extern int gl_func_00000000();
void snd_PlayPlayer3Seq(char a0) {
    CALL(AudioThread_QueueCmdS32)(0x82030000 | ((a0 & 0xFF) << 8), 1000);
}

/* snd_ScheduleSeqAfter: 1-call wrapper. gl_func_00042428((u8)a0, a1, 0, 0x3F800000
 * /1.0f-as-int/). Byte-exact: gl_func_00042428 reloc resolves to 0x42428
 * (verified, false-100 gated). Successors DDBC/DDEC kept INCLUDE_ASM. */
extern int gl_func_00042428();
int snd_ScheduleSeqAfter(int a0, int a1) {
    return gl_func_00042428(a0 & 0xFF, a1, 0, 0x3F800000);
}
/* snd_ScheduleSeq: 12-insn 4-global setter. Stores (a0&0xFF, a1,
 * a2) to 3 int D-symbols + a3 (float bits via mtc1) to a 4th D-symbol.
 *
 * Byte-exact 2026-05-27 via sig-type-fix (a3 as float → mtc1 a3, $f12)
 * + arg-shadow-spill recipe (`int *p = &a0; a0 &= 0xFF;` mutates a0
 * in-place, IDO emits `sw a0, 0(sp)` at offset 0 using caller's arg
 * shadow space, no frame allocation). All 4 D-symbols are placeholder
 * externs resolving to 0x0 (4 distinct names break IDO's CSE on the
 * lui+sw pair — per feedback-ido-cse-bust-via-distinct-externs). */
extern char D_2DDBC_a, D_2DDBC_b, D_2DDBC_c, D_2DDBC_d;
/* PORT64_BITS (plan 21.10): every caller is K&R with the bits (snd_ScheduleSeqAfter's 0x3F800000, a tail call
 * abi-scan does not see; snd_dispatchEvent's 0x3F333333), so on x86-64 the definition reads them from the integer
 * register; a float there left D_2DDBC_d (= the player-1 volume D_2DE24_c) garbage after the race goal */
void snd_ScheduleSeq(int a0, int a1, int a2, PORT64_BITS(float) a3) {
    int *p = &a0;
    a0 &= 0xFF;
    *(int*)&D_2DDBC_a = a0;
    *(int*)&D_2DDBC_b = a1;
    *(int*)&D_2DDBC_c = a2;
    *(float*)&D_2DDBC_d = PORT64_BV(a3);
    (void)p;
}

/* snd_PlayPlayer1SeqDefault (0x38, 14 insns): store 1.0f to the Data float
 * @0x324 (bootup.uso Data sym1441, addend 0 -> its own zero extern
 * D_00000000_324), then call the next function snd_PlayPlayer1Seq (baked
 * intra-module jal: R_MIPS_26 vs the text-base sym3 with 0x42490 in the word ->
 * gl_ref_00042490 per MATCHING_WORKFLOW#feedback-nonzero-baked-jal-gl-ref-callside)
 * with (a0 & 0xFF, 0).
 *
 * bootup.uso Sym exports section offset 0x42458 = splat 0x2DDEC (ROM 0xE12EC4 -
 * 0xDD0A6C; jal'd from 6 TextReloc sites); 0x42460 = 0x2DDF4 is NOT exported.
 * The 2-word orphan `lui at,0x3F80; mtc1 at,$f4` was never a "default = 1.0f
 * alternate entry": it is IDO's hoisted 1.0f materialization scheduled above
 * `addiu sp` (the 11D0/1920/67AC4 shape). The old gl_func_0002DDF4 "dual entry,
 * caller pre-sets $f4" verdict and its `int fval_bits` stub are retired.
 * The dead `sw a0,0x18(sp)` home that blocked the 2026-05-30 merge attempt is
 * the &param lever (`int *p = &a0`, same as snd_ScheduleSeq above);
 * `unsigned char a0` gives the home but extends into a2 (+`or a0,a2`, 15 insns).
 * BYTE-EXACT 14/14 (agent-c 2026-09-06). */
extern int gl_ref_00042490();
extern float D_00000000_324;
void snd_PlayPlayer1SeqDefault(int a0) {
    int *p = &a0;
    D_00000000_324 = 1.0f;
    gl_ref_00042490(a0 & 0xFF, 0);
    (void)p;
}

/* snd_PlayPlayer1Seq (0x80, 30 insns): F3DEX2-style setter called (baked jal)
 * by snd_PlayPlayer1SeqDefault with (a0 & 0xFF, 0).
 *   G_a = (u8)a0;  G_b[3] = 0;
 *   gl_func(0x4D010000, 0x3F800000);  gl_func((a0 << 8) | 0x82010000, a1);
 *   gl_func(0x90010000, 0xFFFF);      gl_func(0x0101FF00, G_c);
 * EXACT 2026-10-16 (76.07 -> 100). lui-count sweep: target 8 luis vs 7, the
 * two stores and the final read were one &D_00000000 (CSE'd into v1); three
 * base-0 externs (D_2DE24_a/_b/_c) give one lui each. The `sw a0,24(sp);
 * lbu t6,27(sp)` home-and-byte-reload is an `unsigned char` param whose
 * address is taken (`unsigned char *p = &a0;`, the 2DDEC &param lever); a
 * plain u8 param emits `andi a2,a0,0xff` and a 32-byte frame instead. */
extern int D_2DE24_a, D_2DE24_b, D_2DE24_c;
void snd_PlayPlayer1Seq(unsigned char a0, int a1) {
    unsigned char *p = &a0;
    D_2DE24_a = a0;
    SND_TIMERS(D_2DE24_b).ramp = 0; /* D_2DE24_b: per-site base-0 alias of the SndTimers record (Data 0x1C080, Sym 1425) */
    CALL(AudioThread_QueueCmdF32)(0x4D010000, 0x3F800000);
    CALL(AudioThread_QueueCmdS32)((a0 << 8) | 0x82010000, a1);
    CALL(AudioThread_QueueCmdU16)(0x90010000, 0xFFFF);
    CALL(AudioThread_QueueCmdF32)(0x0101FF00, D_2DE24_c);
    (void)p;
}


/* snd_StopPlayer1Seq: sign-bit-gated call. The orphan snd_StopPlayer1Seq
 * (lui t6; lw t6,0x2E60(t6) = *(int*)(&D+0x2E60)) was the stolen prologue of
 * gl_func_0002DEA4 — it loads the global whose sign bit gates the call
 * (srl t7,t6,31). Merged FORWARD (one 0x34 symbol at 0x2DE9C, successor .s
 * deleted). Reading &D+0x2E60 inline at the `>> 31` test makes IDO hoist the
 * lui;lw above the prologue (same recipe as AudioThread_InitMesgQueuesImpl/00023070).
 * MATCHED 2026-05-30. */
extern int gl_func_00000000();
extern int D_00000000;
void snd_StopPlayer1Seq(void) {
    if (gAudioCtx.seqPlayers[1].enabled) {
        CALL(AudioThread_QueueCmdS32)(0x83010000, 0);
    }
}

/* snd_PlayPlayer0Seq0: single-call wrapper (0x24). LANDED fuzzy=100. The 3
 * trailing insns (sll/addu/addiu @0x2DEF4-0x2DEFC) are dead-code alt-entry
 * shared with the next function (snd_PlayPlayer2Seq, merged 2026-09-05); historically appended
 * via SUFFIX_BYTES recipe to bridge the C-emit/expected size mismatch.
 * Mechanism REMOVED 2026-05-23 as match-faking; alt-entry now belongs to
 * separate symbols. */
void snd_PlayPlayer0Seq0(void) {
    CALL(AudioThread_QueueCmdS32)((void*)0x82000000, 0);
}

/* snd_PlayPlayer2Seq (0x3C, 15 insns): bit-pack single-call wrapper,
 * sibling of snd_SetPlayer0ChannelFreqScale. Tag = 0x82020000, field = (a0*8 + a1 + 0x1A)
 * & 0xFF. bootup.uso's Sym table exports section offset 0x42560 (= splat
 * 0x2DEF4, ROM 0xE12FCC - 0xDD0A6C); 0x2DEF8 / 0x2DEFC / 0x2DF00 are NOT
 * exported, so the 3 "dead-code alt-entry" words (sll t6,a0,3; addu a0,t6,a1;
 * addiu a0,a0,0x1A) are this function's own index arithmetic, scheduled above
 * `addiu sp` by IDO 7.1 -O2. The former "gl_func_0002DF00(int a0)" exact was a
 * fake-param head-stolen split (same class as 67AC4 / h2hproc 04A4); retired
 * 2026-09-05. Ledger: docs/MATCHING_WORKFLOW.md
 * #orphan-sweep-agent-c-25th-h2hproc-timproc */
void snd_PlayPlayer2Seq(int a0, int a1) {
    CALL(AudioThread_QueueCmdS32)(0x82020000 | (((a0 * 8 + a1 + 0x1A) & 0xFF) << 8), 0);
}

/* gl_func_0002DF38: 11-insn (0x30) signed-test guard wrapper. Mid-chain in
 * the 0x2DF00 stolen-prologue chain:
 *   - PREDECESSOR (gl_func_0002DF00) tail sets $t6 = D[0x2D00] (already
 *     handled via DF00's SUFFIX_BYTES recipe)
 *   - This function reads $t6 implicitly, branches on sign, conditionally
 *     calls gl_func(0x83000000, 0)
 *   - SUCCESSOR (snd_SetPlayer0ChannelFreqScale) needs $f12 set up via mtc1; this
 *     function's trailing 4 bytes (mtc1 a1, $f12) are that setup.
 *
 * MATCHED 2026-05-31 via cross-TU orphan merge. The orphan snd_StopPlayer0Seq
 * (lui t6; lw t6,0x2D00 = D[0x2D00]) in game_libs.c was merged into this body .s
 * (one 0x34 symbol). Reading D[0x2D00] inline at the >>31 sign-bit test hoists the
 * lui;lw above the prologue (same recipe as snd_StopPlayer1Seq). The trailing
 * mtc1 a1,$f12 (0x2DF64, the next function's stolen prologue that splat lumped into
 * DF38's symbol) was split off as game_libs_func_0002DF64 (1 word). */
void snd_StopPlayer0Seq(void) {
    if (gAudioCtx.seqPlayers[0].enabled) {
        CALL(AudioThread_QueueCmdS32)(0x83000000, 0);
    }
}

/* MATCHED 2026-07-11 — the prior "o32 ABI cap" was MIS-DIAGNOSED. The float a2
 * arrives o32-correctly in $a1; entry homes it to $f12 (mtc1 a1,$f12 = the
 * re-homed game_libs_func_0002DF64 leading word), and passing it as the
 * callee's float 2nd arg reads it back with mfc1 a1,$f12. The only real blocker
 * was the shared gl_func_00000000 placeholder's K&R float->double promotion
 * (cvt.d.s -> a2/a3); resolved by calling the existing absolute-0 float alias
 * gl_func_00000000_f prototyped (int,float). 13/13 words exact. */
extern int gl_func_00000000_f(int, PORT64_BITS(float)); /* AudioThread_QueueCmdF32 takes the bits (plan 21.10) */
void snd_SetPlayer0ChannelFreqScale(int a0, float a2) {
    XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x04000000 | ((a0 & 0xFF) << 8), a2);
}

/* snd_SoundObjInit: 53-insn struct-init constructor. MATCHED 2026-07-11
 * (agent-f): the three 1.0f stores (0x54/0x58/0x5C) — target materializes
 * 1.0f into TWO fp regs ($f2 for 0x54/0x58, $f4 for 0x5C); IDO's natural emit
 * CSE-folds all three into $f2. FIX: spell the odd 0x5C store's constant as
 * `(float)1` (cast) while 0x54/0x58 use `1.0f` — differing literal FORM hashes
 * to a distinct FP pseudo → the fresh `mtc1 at,$f4` (same lever as the 0.0f
 * `(float)0` CSE-break, docs/IDO_CODEGEN "distinct-$f4 zero via cast"). The old
 * "FP-IMMEDIATE-constant CSE not bustable" verdict is RETRACTED for 1.0f too.
 * Sibling of gl_func_0002DF00 (10-insn bit-pack wrapper).
 *
 * Initializes a ~0x64-byte struct at a0 with default values:
 * - Many byte fields (a0[0x14..0x34] etc.) → 0 or 1 or 0x40
 * - 7 float fields zeroed: a0+0x0/4/8/0xC/0x10/0x44/0x50
 * - 3 float fields = 1.0f: a0+0x54/0x58/0x5C
 * - a0[0x21] = a1 (caller-supplied byte)
 * - a0[0x28] = 0x40, a0[0x20]/a0[0x14]/a0[0x15]/a0[0x23]/a0[0x2C] = 1
 * - if (*(int*)&D_0 != 0) gl_func(a1 & 0xFF) — log/notify if global set
 *
 * No prologue-stolen complications. Sibling of 0002DF00 in
 * sibling-chain context (source 2 of /decompile). */
extern int gl_func_00000000();
void snd_SoundObjInit(SoundObj *o, int a1) {
    o->kind = a1;
    o->unk14 = 1;
    o->unk15 = 1;
    o->flags = 0;
    o->unk1A = 0;
    o->unk17 = 0;
    o->reverbOn = 0;
    o->reverbOnSent = 0;
    o->unk1E = 0;
    o->fired = 1;
    o->unk26 = 0;
    o->unk23 = 1;
    o->unk2C = 1;
    o->unk48 = 0;
    o->unk38 = 0;
    o->lastLevel = 0;
    o->level = 0;
    o->unk18 = 0;
    o->unk28 = 0x40;
    o->scaleIdx = 0;
    o->unk33 = 0;
    o->unk1F = 0;
    o->voice.pan[0] = 0;
    o->voice.pan[1] = 0;
    o->voice.pan[2] = 0;
    o->speed = 0.0f;
    o->unk50 = 0.0f;
    o->unk04 = 0.0f;
    o->unk08 = 0.0f;
    o->unk0C = 0.0f;
    o->unk44 = 0.0f;
    o->unk10 = 0.0f;
    o->voice.volScale = 1.0f;
    o->voice.turnAtten = 1.0f;
    o->voice.angle = (float)1;
    if (*(int*)&D_00000000 != 0) {
        CALL(snd_soundObjChannelsOn)(a1 & 0xFF);
    }
}

// snd_SoundObjReset — STRUCTURAL PASS (0x154 / 85 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 6-jr USO bundle
// (named fn + 5 tiny trailing one-line setters) — deferred USO
// re-split. The named leading fn (~12 words) is a small object init.
//
//   void snd_SoundObjReset(O *o) {
//     o->b_20 = 0;                                      // clear flags
//     o->b_23 = 0;
//     o->f_0  = 0.0f;                                    // zero floats
//     o->f_4  = 0.0f;
//     (*sub)(o->b_21);                                   // jal 0 USO
//   }
//
// Struct-typing reference: a per-object reset/init leaf — zeroes the
//   object's two float fields at +0 / +4 and two flag/state bytes at
//   +0x20 / +0x23, then hands the byte selector o->0x21 to a
//   USO-relocated sub-init (`jal 0` slot). The 5 trailing bundled
//   bodies are compiler-emitted one-line field setters over the same
//   object — e.g. `o->b_32 = 0x0F` / `o->b_32 = 0x1F` (mode setters),
//   `o->h_1A = 1`, byte +0x16 latch tests, etc. — typical inline
//   accessor functions, left for the deferred USO re-split. A small
//   init/accessor cluster of the game_libs object subsystem.
// Caps (DEFERRED): raw-word USO + jal-0 USO-reloc sub-init —
//   byte-match needs USO mnemonic disasm + reloc-pad jal infra.
//   STALE 6-jr-bundle comment: grep -c 03E00008 = 1 (.s now single
//   fn). Real-C STRUCTURAL body below per the analysis. Byte-match
//   deferred. Name pre-checked: no extern reuse.
extern int gl_func_00000000();
void snd_SoundObjReset(SoundObj *o) {
    o->fired = 0;
    o->unk23 = 0;
    o->speed = 0.0f;
    o->unk04 = 0.0f;
    CALL(snd_soundObjChannelsOff)(o->kind);
}

void snd_SoundObjSetScaleIdx15(SoundObj *o) {
    o->scaleIdx = 0xF;
}

void snd_SoundObjSetScaleIdx31(SoundObj *o) {
    o->scaleIdx = 0x1F;
}

void snd_SoundObjSetFlag1A(SoundObj *o) {
    o->unk1A = 1;
}

#ifdef NON_MATCHING
#ifndef FW
#define FW(p, o) (*(int *)((char *)(p) + (o)))
#endif
typedef char *(*GP_0002E0C4)();
void snd_SoundObjTriggerEvent(SoundObj *arg0, s32 arg1, s32 arg2, s32 arg3) {
    f32 temp_f0;

    if (((arg0->unk48 == 0) && !(arg0->flags & 4)) || (((arg0->eventType != 1) || (arg0->level != 3)) && ((s32) arg0->level >= (s32) arg0->lastLevel))) {
        arg0->eventType = arg1;
        arg0->flags = arg0->flags | 4;
        if (arg1 != 1) {
            temp_f0 = arg0->speed;
            if (temp_f0 >= 50.0f) {
                arg2 = 3;
            } else if (temp_f0 >= 38.0f) {
                arg2 = 2;
            } else {
                arg2 = 0;
                if (temp_f0 >= 25.0f) {
                    arg2 = 1;
                }
            }
        }
        arg0->level = arg2;
        arg0->eventArg = arg3;
        arg0->lastLevel = arg2;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_SoundObjTriggerEvent);
#endif

void snd_SoundObjDisable(SoundObj *o) {
    o->flags |= 1;
    o->flags &= ~0x20;
}

// MATCHED 2026-05-30. Fire-once event trigger (counterpart to the
//   snd_SoundObjStop stop). Flag byte o->0x16: bit0 = disabled, bit5 =
//   already-fired latch (set here so the event emits once). After
//   latching, a 2nd gate on o->0x1C bit0 (NOT o->0x16 — the prior decode
//   had this wrong), then variant byte o->0x14 (==1 vs other) picks event
//   id 0x29 vs 0x2A. The submit call passes o IN a0 (unchanged), the event
//   id in a1, 0 in a2, 80.0f in a3, and o->0x28 as the 5th (stack sp+16)
//   arg — the prior decode mis-placed o->0x28 as a0. The jal 0x0C010EF9
//   resolves to 0x43BE4, which is the bare `jr ra` epilogue tail of
//   Mat_draw used as a no-op event stub (this build stubs the
//   submit). Named via undefined_syms_auto.txt gl_func_00043BE4 = 0x43BE4
//   so the reloc resolves — same intra-segment-jal recipe as gl_func_00037C50.
//   Float in a3 lands as raw 0x42A00000 thanks to the float-PROTOTYPED extern
//   (a0-a2 int, so arg4 float goes to the a3 GPR; K&R would double-promote it).
extern void gl_func_00043BE4(SoundObj *o, int event, int zero, float vol, int idx);
void snd_SoundObjStart(SoundObj *o) {
    unsigned char f = o->flags;
    if (f & 0x01) return;
    if (f & 0x20) return;
    o->flags = f | 0x20;
    if (o->flags1C & 0x01) return;
    if (o->unk14 == 1) {
        gl_func_00043BE4(o, 0x29, 0, 80.0f, o->unk28);
    } else {
        gl_func_00043BE4(o, 0x2A, 0, 80.0f, o->unk28);
    }
}

// snd_SoundObjStop — STRUCTURAL PASS (0x108 / 66 words, no episode).
// Raw-.word USO form (game_libs). BOUNDARY NOTE: 10-jr USO bundle
// (named fn + 9 tiny trailing accessors/dispatcher) — deferred USO
// re-split. The named leading fn (~16 words) is the "un-fire"
// counterpart to snd_SoundObjStart.
//
//   void snd_SoundObjStop(O *o) {
//     byte f = o->b_16;
//     if (!(f & 0x20)) return;                          // not fired
//     byte k = o->b_21;
//     o->b_16 = f & ~0x20;                               // clear latch
//     if (k == 2) return;
//     (*stop)(0x3D, …);                                  // jal 0 USO
//   }
//
// Struct-typing reference: the stop/cancel partner to the
//   snd_SoundObjStart one-shot trigger. It tests the same fired-latch
//   bit (bit5 of flag byte o->0x16); if the event is currently
//   active it clears that latch and invokes a USO-relocated stop
//   routine (`jal 0` slot) with event id 0x3D — i.e. "stop the
//   sound/event this object started". Byte o->0x21 selects a variant
//   (kind 2 = no-stop). The 9 trailing bundled bodies are this
//   subsystem's micro-accessors: byte getters (o->0x31, o->0x21), a
//   range-clamp, and a computed jump-table dispatch indexed by
//   o->0x21 through the table at &D_0+0x1660 (another entry in the
//   game_libs &D_0+0x16xx dispatch-table bank) — left for the
//   deferred USO re-split.
// MATCHED 2026-05-30. Stop/cancel counterpart to the snd_SoundObjStart
//   fire-once trigger: if the fired-latch bit5 of o->0x16 is set, clear it
//   and (unless variant o->0x21 == 2) invoke the USO-relocated stop routine
//   (gl_func_00000000 at jal-0) with event id 0x3D, passing the object.
//   Reg-alloc crack: inline the o->0x21 deref (k → throwaway $t8) + a SEPARATE
//   named local for the masked store value (→ $t7), leaving f in $v0.
extern int gl_func_00000000();
void snd_SoundObjStop(SoundObj *o) {
    unsigned char f = o->flags;
    unsigned char nf;
    if (!(f & 0x20)) return;
    nf = f & ~0x20;
    o->flags = nf;
    if (o->kind == 2) return;
    CALL(snd_SoundObjRequestCue)(o, 0x3D);
}


/* snd_SoundObjEventIndex: selector-byte lookup with a mask-narrowing retry
 * loop -- switch on o->0x31 (sel 2: o->0x14==1 ? (u8)(o->0x15+12) : 16;
 * sel 3/5/9/17/1/0x40 -> 0/2/4/6/8/10; anything else: mask <<= 1,
 * sel &= mask, retry until sel == 0 -> 0).
 * BOUNDARY FIX (2026-09-05, agent-g): ONE function that splat had split
 * into NINE symbols -- 2E290 (26-word `jr t6` jumptable dispatcher + the
 * case-2 body), 2E2F8/2E300/2E308/2E310/2E318/2E320/2E328 (seven 2-word
 * `jr ra; li v0,K` case arms that were "matched" as `return K;` stubs
 * WITH fake-exact episodes, now deleted) and 2E330 (the 9-word `default:`
 * mask/retry block + `return 0` exit, an INCLUDE_ASM "caller-set $v0/$a1
 * loop tail CAP"). The old SOURCE=2 AUDIT "boundary/codegen cap,
 * non-contiguous selector tail" verdict is RETIRED: the function IS
 * contiguous, 0x2E290..0x2E354 = 0xC4 / 49 words.
 * WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO
 * 7.1 -O2 donor unit game_libs_o2_2E290.c (49/49 word-exact); the splice
 * renames the switch's donor-local .rodata jumptable reloc to
 * snd_SoundObjEventIndex_rodata (pinned to the USO table at +0x1660).
 * Body below is a placeholder for the splice. */
int snd_SoundObjEventIndex(unsigned char *o) {
    volatile int ret = 0;
    if (o[0x31] != 0) {
        ret = 16;
    }
    return ret;
}

// snd_SoundObjUpdate — STRUCTURAL PASS (0xF34 / 973 words ≈ 3.9KB, no
// episode). Raw-.word USO form (game_libs). BOUNDARY NOTE: 4-jr USO
// bundle (named fn + 3 trailing helpers) — deferred USO re-split.
// The named leading fn is the LARGEST function in this file: the
// main per-object update + render orchestrator. Huge -0x80 frame.
//
//   void snd_SoundObjUpdate(O *o, int a1) {
//     int cfg = *(int*)(&D_xxx);                        // global mode
//     if (cfg == 0) { ... minimal/idle path ... return; }
//     if (cfg == 4) { ... }
//     int st = *(int*)(&D_yyy);                          // state mach
//     switch (st) { case 1: case 2: case 3: ... }
//     if (o->b_1C == 1) {
//       if (o->b_21 == 0) o->b_21 = 2;                    // sub-state
//     }
//     ... ~900 words: per-mode build of the object's transform /
//        animation / display state — FP matrix math, child traversal,
//        F3D/GBI emission, sound/event hooks — the full per-object
//        tick+draw; cleanup + return ...
//   }
//
// Struct-typing reference: the top-level per-object processor of the
//   game_libs object subsystem — it ties together everything decoded
//   in this file: the AudioSeq_SequenceChannelProcessScript / AudioSeq_SequencePlayerProcessSequence command
//   drivers, the Audio_GetVibratoFreqScale / AudioSeq_SeqLayerProcessScript keyframe
//   steppers, the Audio_InitSampleState / Audio_NoteInitAll matrix loaders
//   and the snd_SoundObjStart / snd_SoundObjStop event triggers. It is
//   gated on a global config word (`*&D_xxx`, 0 = idle, 4 = special)
//   and a global state machine word (`*&D_yyy` in 1..3); object
//   fields o->0x1C / o->0x21 carry the per-object sub-state advanced
//   each call. The remaining ~900 words are the per-mode transform/
//   animation/draw body. The single largest driver in this file's
//   object/animation subsystem.
// Caps (DEFERRED): raw-word USO + very large multi-mode per-object
//   tick+draw with heavy FP and many sub-calls (3.9KB / 973 words —
//   LARGEST function in this file) — byte-match needs USO mnemonic
//   disasm + reloc-pad jal infra. STALE 4-jr-bundle comment: grep
//   -c 03E00008 = 1 (.s now single fn). Real-C STRUCTURAL body
//   below per the analysis (top-level early-out + state-machine
//   sketch only — full per-mode body summarised in the comment
//   above). Byte-match deferred. Name pre-checked: no extern reuse.
// SOURCE=2 REFINEMENT (2026-06-01): early cfg==4 sub-state block now matches
//   the observed signed-byte gates (`lb o+0x1C`, `lb o+0x21`) and includes the
//   missing side effect `o->0x54 = 0.0f` when setting sub-state byte 0x21 to 2.
//   Remaining body is still only a prefix sketch; target has 0x80 frame, saved
//   s0, initialized float locals, and ~900 words of FP/update/draw logic.
#ifdef NON_MATCHING
/* PASS-3 2026-06-20 (big-swing, 65.36 -> 67.30%): TRUE jumptable case
 * orders extracted from the bootup.uso RoDataReloc records (module
 * 0xD9FE28, shim +0x1466C) via scripts/extract-uso-jumptable.py:
 *   jtbl_A @data+0x16E4 (idx byte[0x22]-1, 5 entries): byte 2,3 -> a1=0xC;
 *       byte 4,5 -> a1=8; default -> a1=0xC (idx0 is a float, unreachable).
 *   jtbl_B @data+0x16F8 (idx sp6B, 11 entries): 1,3 -> 0xC; 5,7 -> 0x10;
 *       9 -> 0x38; even/default -> byte[0x29] sub-dispatch.
 * Also fixed: the 0x1A/0x48 FP gate block (was M2C-unset placeholder),
 * field 0x33 (was 0x21) in the unk23 outer gate, byte[0x29]!=3 gate (was
 * M2C-unset), and several int-vs-float load typings (0x1C310 / 0x1C430 /
 * data+0x14 reader). RESIDUAL: IDO (s32)/(u32)float cfc1/ctc1/cvt.w.s
 * rounding idioms + the -0xF0-vs-0x80 frame inflation (m2c-graft spills)
 * = documented regalloc/frame cap; byte-match still deferred.
 *
 * PASS-4 2026-06-22 (big-swing, objdiff 54.5 -> 69.2% on this fn):
 *   (1) DISTINCT-EXTERN CSE-DEFEAT. The whole file collapsed every distinct
 *       global into one `&D_00000000`, letting IDO CSE the base address into a
 *       held register (a2) and reuse it across reads that the target re-emits
 *       as fresh lui/lw. The first region (cfg/stateB/stateC/stateD reads) now
 *       uses distinct externs D_cfg/D_stateB/D_stateC/D_stateD_E354 (+ D_stateF
 *       for the 0x28 sub-switch, D_stateE for the final 0x44C38 gate). This
 *       re-aligned the prologue + early state machine: the structural
 *       divergence point moved from word 0 to word 41 (early region now
 *       matches except for 3 local micro-scheduling diffs in the ||-chain).
 *   (2) FP-REDUCTION PRODUCT-FIRST. The o->0x44 update product
 *       (o->0x0 * o->0x4 * 100) is now computed into temp_f18 BEFORE the
 *       o->0x32 block (matching target 11a34/11a40) so temp_f14 (orig o->0x4)
 *       dies early instead of spilling across the block; o->0x4 is re-read
 *       after the block (matching target 11a90).
 *   REMAINING (still-deferred cap): the -0xF0-vs-0x80 frame inflation. The
 *   body still allocates 19 sp slots vs the target's 13 (~6 extra m2c spill
 *   temps), so every sp-relative offset in the 880-word main region is shifted
 *   by 0x70 and can't byte-align until the frame shrinks. Cracking it needs
 *   aggressive variable-economy coalescing of the var_f0_N / temp_v0_N temp
 *   families into the target's reused-register set + the ||-chain beql/li-at
 *   regalloc idiom. Byte-match deferred; NM wrap (no episode). */
/* PASS-5 2026-10-16 (agent-c, 70.78 -> 73.94 fuzzy): two call DECODE fixes
 * found by reading the call setups: (1) the first gl_func_00043824 call
 * takes 3 args (f12 = o->4 * 120, a1 = &table 0x1C250, a2 = 0x10); the old
 * extra `o->4, 1` args were invented and made the float vararg double-promote
 * into a2/a3. (2) the two tail emits take a SINGLE float 4th arg passed in a3
 * (target `lw a3,120(sp)`), so they go through a prototyped alias
 * gl_E354_emitf (s32, s32, s32, f32, s32, s32). Before, the K&R call promoted
 * sp78 to double at 16(sp) and pushed the two byte args to 24/28(sp).
 * Also: the 0x1C330 / 0x1C3B0 / 0x1C310 float tables are per-table arrays
 * (target lui %hi + addu idx + lwc1 %lo), `sp60 *= f` keeps the runtime
 * 1.0f multiply, and same-type m2c temps with provably disjoint live ranges
 * were merged when that did not lower the score. Residual: frame 0xA0 vs
 * 0x80 (the target has 13 register-only locals in the slot gaps; we still
 * declare ~16 words), the ||-chain constant reuse (li a0,1 / beql), and FP
 * colouring. */
/* PASS-6 2026-10-16 (agent-c, 73.94 -> 80.50 fuzzy): three more DECODE fixes.
 * (1) o->0x8 is an f32 (target lwc1/add.s/swc1 8(s0) and `lw a3,8(s0)` straight
 * into the float 4th arg); m2c had it as s32, adding cvt.s.w/trunc pairs.
 * (2) the 0x0102xxxx / 0x04010900 calls pass ONE float in a1 (target mfc1 a1,
 * no cvt.d.s): prototyped alias gl_E354_setf; the old `0x3F000000, 0x04010900,
 * f` call had an invented first arg. (3) both jump tables re-read from the
 * RoData relocs (scripts/extract-uso-jumptable.py --shim 0x1466C): o->0x22 is a
 * 1..5 switch (3,4 -> event 8, else 0xC; the old `v - 1 < 5` if + inner switch
 * emitted a compare chain), and the sp6B table is 0..10 with 0,2 -> 8, 4,6 ->
 * 0xC, 8 -> 0x10, 10 -> 0x38, odd -> the 0x29 chain (m2c's reading was shifted
 * by one entry). Frame/slot offsets do not affect objdiff's fuzzy score. */
/* PASS-7 run 109 (agent-c, 80.50 -> 81.78): (1) the 0x1C738 / 0x1C73C floats
 * are per-access scalar externs (target re-emits `lui at,2` + folded %lo at
 * each access; one symbol per site stops uopt holding a base); (2) the +0 /
 * +0x14 counters go through a char-array view D_E354_G (target holds &G in
 * v1); (3) the stateC 1/2/3 chain compares as unsigned so its 1 does not CSE
 * with the later `== 1` tests (kit VI unsigned-selector rule). Still open:
 * the 0x1C test (`== 1`) shares its constant with the stateB/stateD tests
 * (target: fresh `li at,1`, then a0 for stateB/D); u32 externs for stateB/D
 * fix that but re-merge the chain constant (-0.6). */
/* run 151 (agent-c, 84.95 -> 87.87): the two u8 -> float conversions are
 * `(f32)(u32)x` (target: ONE bgez + cvt.s.w + the 2^32 add.s); m2c's spelled-out
 * `f = (f32)x; if (x < 0) f += 4294967296.0f;` made IDO emit a second bgez /
 * mov.s pair at each site (length 3724 -> 3692, target 3684). */
/* run 151 later (87.87 -> 88.24, length 3692 -> 3684 = target): the side-B
 * negation temp is an int (target `negu a2` with no sll/sra 24 re-sign);
 * the 8 / 0x40 pick is an if/else (target `b join` with 0x40 in the slot);
 * the 0x7F / 0 / 0x40 pan pick nests `v = 0x40; if (== 3) v = 0;` in the else
 * (target bnel with the dead duplicate 0x40). Not kept: the odd-case chain as a
 * switch (88.79 but 3688). */
extern int gl_func_000428FC();
extern void gl_E354_emitf(s32, s32, s32, PORT64_BITS(f32), s32, s32);  /* 4th arg is a single float passed in a3 (target lw a3,120(sp)) */
extern int gl_func_00043824(float, ...);
extern int gl_func_000438F4();
extern int gl_func_00044C38();
/* Distinct global symbols (offset-0 reads). The target re-emits a fresh
 * lui/lw for each because they are SEPARATE globals; collapsing them into one
 * &D_00000000 lets IDO CSE the base into a held register (frame/regalloc
 * divergence). Distinct externs defeat that CSE. */
extern s32 D_cfg_E354;      /* config word (v0): 0=idle, 4=special */
extern s32 D_stateB_E354;   /* state word B (t9): ==1 -> clear o->0x23 */
extern s32 D_stateC_E354;   /* state word C (v1): 1/2/3 sub-state gate */
extern s32 D_stateD_E354;   /* state word D (t1): ==1 -> early return */
extern s32 D_stateF_E354;   /* state word F (t7): ==4 -> o->0x28 sub-switch */
extern s32 D_stateE_E354;   /* state word E (t6): ==1 -> final 0x44C38 gate */
extern s32 D_raceA_E354;    /* race-state word (t4 @123c4): ==1 gate of 0x23 block */
extern s32 D_raceB_E354;    /* race-mode word (v0 @123d4): 4|10 gate (distinct from raceA) */
extern s32 D_raceC_E354;    /* race word (t1 @125d8): ==0 -> increment 0x38 (switch6 case0) */
extern s32 D_raceD_E354;    /* race word (v1 @12618): !=0,!=1,!=8 gate (distinct fresh lui) */
extern f32 D_E354_1C330[], D_E354_1C3B0[], D_E354_1C310[];  /* per-table float arrays: target lui %hi(tbl)+addu idx+lwc1 %lo */
extern s32 gl_E354_setf(s32, PORT64_BITS(f32));  /* (cmd, single float in a1): target mfc1 a1 / lw a1, no cvt.d.s; blank jal (NM-only, like gl_E354_emitf) */
extern f32 D_E354_1C738_a, D_E354_1C738_b, D_E354_1C738_c, D_E354_1C73C_a, D_E354_1C73C_b, D_E354_1C73C_c;  /* scalar globals: target lui at,2 + folded %lo per access */
extern char D_E354_G[];  /* array view: target holds &G (lui/addiu v1) for the +0/+0x14 counters */
/* agent-g run 251: the same counters through function-typed symbols (cfe keeps a fn symbol's address as a
 * `lui; addiu` base and puts the field offset in the access, never in the %lo): the >= 7 arm's +0 / +0x14
 * accesses through E354_GA and the else arm's +0x14 counter through E354_GB give the target's
 * `lui v1; addiu v1; lw/sw 0x14(v1)` (else arm word-exact up to t-registers; the bc1fl slot store returns). */
extern void D_E354_GA(void);
/* agent-g run 270 DECODE: the bootup.uso TextRelocs name the bases -- GA = import_000202BC (sym 1439), GB =
 * the module's own D_01C084 (sym 1425), the same symbol for the >= 7 arm's 0x20 store and the else arm's counter.
 * As a typed s32 array the two arms' GB lda become ONE live range: uopt splits it at the GA register (v1) and
 * re-materialises it at the 0x1724 block like the target (lui v1; addiu v1; sw 0x14(v1)). */
extern s32 D_E354_GB[];
/* agent-g run 284: the switch-1 0x90000000 command call through a VOID prototype (its result is never read; blank jal,
 * NM-only like gl_E354_emitf). With an int result the call defines v0 inside the 8 / 0x40 pick's live range and uopt
 * forbids the pick v0 (zdbug:5 `forbidden: [1 ...]`); the target keeps the pick in v0 across these calls. */
extern void gl_E354_v(s32, s32);
void snd_SoundObjUpdate(SoundObj *arg0, s32 arg1) {
    /* agent-g run 224: declaration order and count from the target frame (0x80: saves end 0x28,
     * spill 0x2C, 20 home words 0x30..0x7F): sp7D at frame-3 behind two u8s, three words before
     * sp6B (frame-21) whose word holds three more u8s, var_v0's home at frame-40 (the target's
     * `sw v0, 0x58(sp)` across the 0x90000000 call; m2c's sp58 / sp2C names were that home and
     * the (s8) spill), sp50 at frame-48; unused temp_f14 / var_at / temp_t9_2 / temp_v1_6
     * dropped and var_a2_3 folded into var_t9 (disjoint ranges). Every home on the target. */
    u8 temp_v1_2;
    u8 temp_v1_3;
    u8 sp7D;
    u8 temp_v1_32; /* agent-g run 251: o->0x32 web in its own u8 (target v1, not a0); byte 0x7C below sp7D */
    f32 sp78; /* agent-g run 271: plain (not volatile); its own sum build keeps both target swc1 0x78 */
    f32 temp_f0;
    f32 temp_f10_2;
    f32 var_f4;
    u8 sp6B;
    u8 temp_v1_4;
    u8 temp_v1_5;
    u8 var_v0_2;
    f32 sp64;
    f32 sp60;
    f32 temp_f16;
    s32 var_v0;
    f32 temp_f18;
    u32 sp50;
    s32 temp_v0;
    s32 temp_v0_2;
    u32 temp_v0_7;
    s32 temp_v1;
    s32 var_t9;
    s32 var_v0_3;

    sp64 = 1.0f;
    temp_v0 = D_cfg_E354;
    sp60 = 1.0f;
    if (temp_v0 != 0) {
        if (temp_v0 == 4) {
            temp_v0_7 = D_stateC_E354; /* agent-g run 251: u32 web (keeps temp_v1 off v0 after the switch-5 move) */ if (1) {} /* agent-g run 271: BB split lengthens sp60's LR so the o->0*o->4*100 product (temp_f18) colours f18 first */
            if ((((u32)temp_v0_7 == 1) || ((u32)temp_v0_7 == 2) || ((u32)temp_v0_7 == 3)) && (arg0->flags1C == 1U) && (arg0->kind == 0)) {
                arg0->kind = 2U;
                arg0->voice.volScale = 0.0f;
            }
        }
        if (D_stateB_E354 == 1) {
            arg0->unk23 = 0U;
            return;
        }
        if ((D_stateD_E354 != 1) && (arg0->unk23 != 0)) {
            if (arg0->fired == 0) {
                func_00000000(arg0);
                return;
            }
            /* product-first: compute o->0x0 * o->0x4 * 100 BEFORE the o->0x32
             * block so temp_f14 (orig o->0x4) dies early and need not spill.
             * run 192: o->0x0 / o->0x4 / o->0x50 stay unnamed expressions (uopt
             * keeps them in f2 / f14 / f16 on the fall-through path and reloads
             * them in the 0x32 block after the o->0x4 store); the product is
             * spelled o4 * o0 (cfe swaps it to the target's lwc1 f2,0; f14,4). */
            temp_f18 = arg0->unk04 * arg0->speed * 100.0f;
            temp_v1_32 = arg0->scaleIdx;
            arg0->fired = 0U; if (1) {} /* agent-g run 250: BB split (bbsplit sweep) */
            if (temp_v1_32) { /* agent-g run 271: truth test (no colourable (s32) cvt web, frees a0 for the hoisted 1); dead temp_v0_2 = temp_v1_32 * 4 dropped */
                sp64 = D_E354_1C330[temp_v1_32];
                temp_f0 = D_E354_1C3B0[temp_v1_32];
                sp60 *= temp_f0;
                arg0->unk04 = (f32) (arg0->unk04 * temp_f0);
                /* agent-g run 281: no folded use here any more (run 209's `+ 0 * (int)(arg0)` only cost one ugen
                 * temp: ours used t5 for the decrement, target t4); the temp is spent at the (u8) narrowing of
                 * temp_v1 below instead */
                arg0->scaleIdx = (u8) (temp_v1_32 - 1);
            }
            temp_f0 = arg0->unk50 - arg0->speed;
            if (0.5f <= temp_f0) {
                temp_f0 = temp_f0 + 0.5f;
                if (2.0f <= temp_f0) {
                    temp_f0 = 2.0f;
                }
                sp60 *= temp_f0;
            }
            arg0->unk50 = (f32) ((arg0->speed + arg0->unk50) * 0.5f);
            arg0->unk44 = (f32) ((arg0->unk44 + temp_f18) * 0.5f);
            sp7D = gl_func_00043824(arg0->unk04 * 120.0f, (s32)((char *)&D_00000000 + 0x1C250), 0x10);
            /* run 152: arg0->0 is read AFTER the call (target lwc1 f2,0(s0) after the jal; reading it first spilled f2, 89.28 -> 89.49) */
            temp_v1 = (u8)((gl_func_00043824(arg0->unk44, (s32)((char *)&D_00000000 + 0x1C290), 0x20) * 4) & 0xFF); /* agent-g run 281: a value-preserving (u8) narrowing of the masked product: costs the one ugen temp the target spends between the o->0x32 decrement (t4) and the `sll t6 / andi t7` here (99.848 -> 99.859, same length) */
            /* agent-g run 271: the o->0 / 200 + D_16E0 sum is a ugen ring temp in the target (f4), not a
             * coloured variable: built in sp78 itself (plain memory home, two stores kept) instead of temp_f18;
             * temp_f16 assigned inside the division (target materialises 200.0f before the o->0 load).
             * agent-g run 280: the o->0 == 0 test below reads the field itself (a load expression ranks above
             * the literal: target `c.eq.s $f4,$f2`, zero first; through the named temp_f16 it was `$f2,$f4`), and
             * the sum is written K + o->0 / 200 in one statement (same value: one IEEE add, operands commuted);
             * with temp_f16 gone from this line its web no longer interferes with the o->0 load web (f2 kept):
             * 99.8263 -> 99.8371, same length */
            sp78 = *(f32 *)((char *)&D_00000000 + 0x16E0) + arg0->speed / 200.0f;
            temp_v0_2 = temp_v1;
            var_f4 = (f32) (u32) temp_v0_2;
            sp78 = sp78 * sp64;
            temp_f10_2 = var_f4 * sp60;
            var_t9 = (u32) temp_f10_2; /* recomposed (u32)float */
            arg0->unk26 = (u8) (((s32) arg0->unk26 / 2) + ((s32) (var_t9 & 0xFF) / 2));
            if (arg0->speed == 0.0f) {
                arg0->unk26 = 0U;
            }
            if (arg0->reverbOnSent != arg0->reverbOn) {
                if (arg0->reverbOn == 1) {
                    var_v0 = 0x40;
                } else {
                    var_v0 = 8;
                }
                /* agent-g run 284: the selector in the (otherwise unused) parameter arg1, not the u8 temp_v1_3: an
                 * s32 web has no u8 -> int cvt LR (the cvt phantom took v0 at adjsave 2.5), and the parameter adds no
                 * home word (a new local moved the (s8) spill 0x2C -> 0x28); temp_v1_3 stays declared for the frame */
                arg1 = arg0->kind; if (var_v0 != arg1) {} /* agent-g run 272: code-free compare (both set on every path): a use of var_v0 in the switch head block raises its priority */
                switch (arg1) {                     /* switch 1; irregular */
                case 0:                             /* switch 1 */
                    /* agent-g run 284: folded counted uses of the pick in each arm's first call (kit CCCXLVI adjsave):
                     * pick 1.25 -> 3.25, coloured ahead of the arg1 selector (2.5): pick v0 / selector v1 like the target */
                    gl_E354_v(0x90000000, 6 + 0 * (int)(var_v0 + var_v0 + var_v0));
                    func_00000000(0x0500FF00, (s8) var_v0);
                    func_00000000(0x05020000, (s8) var_v0);
                    break;
                case 1:                             /* switch 1 */
                case 2:                             /* switch 1 */
                    gl_E354_v(0x90000000, 0x60 + 0 * (int)(var_v0 + var_v0 + var_v0));
                    func_00000000(0x0500FF00, (s8) var_v0);
                    func_00000000(0x05020100, (s8) var_v0);
                    break;
                }
                arg0->reverbOnSent = arg0->reverbOn;
            }
            if (arg0->flags1C & 1) {
                temp_f0 = arg0->voice.volScale;
                /* agent-g run 250: the (u32) result goes straight into the store (target ugen temp t3);
                 * the colourable variable is the o->0x60 read (target lbu v0,0x60)
                 * agent-g run 271: the whole (f32)(u32) o->0x26 * temp_f0 chain inline (target ugen f10/f4) */
                arg0->unk26 = (u32) ((f32) (u32) arg0->unk26 * temp_f0);
                sp78 *= arg0->voice.turnAtten; /* agent-g run 271: compound form (now that sp78 is plain, target loads sp78 into f6 first) */
                temp_v0 = arg0->voice.pan[0]; /* not var_v0: that variable carries an a2 argument preference */
                arg0->unk28 = (u8) ((s32) (temp_v0 + arg0->unk28) >> 1);
                if (arg0->kind == 0) {
                    gl_E354_setf(0x01020000, temp_f0);
                    func_00000000(0x03020000, (s8) arg0->unk28);
                    func_00000000(0x90000000, 0x806);
                    func_00000000(0x0C00FF00, *(s8 *)((char *)(arg0) + 0x63));
                    temp_f10_2 = func_00000000(0x0D00FF00, 0x3000);
                } else {
                    gl_E354_setf(0x01020100, temp_f0);
                    func_00000000(0x03020100, (s8) arg0->unk28);
                    func_00000000(0x90000000, 0x1060);
                    func_00000000(0x0C00FF00, *(s8 *)((char *)(arg0) + 0x63));
                    temp_f10_2 = func_00000000(0x0D00FF00, 0x3000);
                }
            } else {
                if (D_stateF_E354 == 4) {
                    switch (arg0->kind) {            /* switch 2; irregular */
                    case 0:                         /* switch 2 */
                        arg0->unk28 = 0x10U;
                        break;
                    case 1:                         /* switch 2 */
                        arg0->unk28 = 0x70U;
                        break;
                    }
                } else {
                    arg0->unk28 = 0x40U;
                }
                if (arg0->kind == 0) {
                    func_00000000(0x01020000, 0x3F800000);
                    temp_f10_2 = func_00000000(0x03020000, (s8) arg0->unk28);
                } else {
                    func_00000000(0x01020100, 0x3F800000);
                    temp_f10_2 = func_00000000(0x03020100, (s8) arg0->unk28);
                }
            }
            if (arg0->flags & 1) {
                arg0->unk08 = (f32) (arg0->unk08 + 50.0f);
                gl_func_00043BE4(arg0, 0, arg0->unk2C - 1, arg0->unk08, (s32) arg0->unk28);
                temp_f10_2 = func_00000000(arg0, (*(u32 *)((char *)&D_00000000 + 0x2154) & 7) + 0x20);
                arg0->flags = (u8) (arg0->flags & ~1);
            }
            var_v0_2 = arg0->unk14;
            /* agent-g run 283 (zdbug:5 dump): the target's `or t0,v0` copy is the 0x14 SELECTOR variable of switch 6
             * (t0: its 0x23-block web forbids v0..a3), not a separate u8 temp: any plain copy was copy-propagated
             * into the zero test (the a0 register was the u8 -> int cvt LR); the value-preserving re-read of o->0x14
             * into var_v0_2 in the else arm (no store in between) kills the propagation, and the BB split after
             * the copy keeps var_v0_2 ahead of the copy's cvt for v0: 99.9294 -> 99.9403, same length */
            temp_v0_2 = var_v0_2; if (1) {}
            /* agent-g run 272: o->0x2C read in place at both tests (lever-sweep denaming; no store between them):
             * target `beql v0,v1` operand order, 99.767 -> 99.777 */
            if (var_v0_2 != arg0->unk2C) {
                if (arg0->unk2C == 0) {
                    temp_v0 = arg0->unk38;
                    arg0->unk08 = (f32) ((f32) temp_v0 * 3.0f);
                    if (temp_v0 < 0xA) {
                        arg0->unk08 = 0.0f;
                    }
                    var_v0_2 = 1;
                    if (arg0->unk14 == 1) {
                        /* agent-g run 282 (zdbug:5 dump): o->0x15 read into var_t9 itself and switched on without a
                         * cast (the s32 holds the u8 value; every arm then overwrites it). temp_v1 (v0 for the
                         * whole function) made its web live here and forbade v0 to the hoisted constant 1 (target
                         * `addiu v0,zero,1`, ours t0): 99.8969 -> 99.9077, same length. Was: agent-g run 269: s32
                         * temp_v1 + (u8) switch cast (target v1, no `or v1,v0` copy): 98.24 -> 98.41 */
                        /* agent-g run 284: o->0x15 held in arg1 (the switch-1 selector's variable, coloured v1 like the
                         * target's `lbu v1,21(s0)`; every arm below writes var_t9, so the pick stays alone in a2) */
                        arg1 = arg0->unk15;
                        switch (arg1) { /* agent-g run 224: a switch (target: beq 1 / beq 2 compare chain, `b; li 2` default fall-through, one `b` block per case) */
                        /* agent-g run 272: the 0..3 a2 pick in var_t9, not var_v0 (target: two variables -- the
                         * 8 / 0x40 pick keeps var_v0's home 0x58 and colours alone, this one is the a2 web) */
                        case 1: var_t9 = 0; break;
                        case 2: var_t9 = 1; break;
                        default: var_t9 = 2; break;
                        }
                    } else {
                        /* agent-g run 250: 3 as the else arm (uopt still hoists the li a2,3; the
                         * case-2 arm keeps its own `b; move a2,v0` block like the target) */
                        var_t9 = 3;
                    }
                    switch (arg0->surface) {
                    case 3: case 4:
                        gl_func_00043BE4(arg0, 8, var_t9, arg0->unk08, (s32) arg0->unk28);
                        break;
                    case 1: case 2: case 5:
                    default:
                        gl_func_00043BE4(arg0, 0xC, var_t9, arg0->unk08, (s32) arg0->unk28);
                        break;
                    }
                    /* agent-g run 250: own read + goto past block_81 (target: the case-3/4 arm's
                     * `b; nop` lands on this `b` instead of threading to the store) */
                    var_v0_2 = arg0->unk14;
                    goto block_2C;
                } else {
                /* case 3 (switch 3, flattened) */
                    var_v0_2 = arg0->unk14; if (temp_v0_2 == 0) {
                        arg0->unk38 = 0;
                        arg0->unk33 = 0U;
                        goto block_81;
                    }
                    goto block_2C;
block_81:
                        var_v0_2 = arg0->unk14;
block_2C:
                    arg0->unk2C = var_v0_2;
                    goto block_83;
                }
            } else {
block_83:
                if (*(u16 *)((char *)(arg0) + 0x1A) != 0) {
                    /* agent-g run 268 DECODE: sp6B IS the 0x11 / 0x12 / 0x13 pick (one v0 variable spilled to its
                     * home 0x6B), not a copy of var_v0_2: the target spills it after the pick (`sb v0,0x6b`), moves
                     * the a2 argument before the 25.0 test, re-spills it just before the jal and reloads it into v0
                     * on every path (incl. the 0x48 != 0 bnezl slot) for the 0x2A store; region now word-exact up to
                     * the t-ring. The 0x48 test reads the field directly (target ugen temp t2). 97.93 -> 98.05;
                     * length 3684 -> 3688: the old length was a coincidence (the missing re-spill offset the
                     * extra switch-6 selector copy `or v1,a0` that still steals the raceC lui's delay slot). */
                    if (arg0->unk48 == 0) {
                        temp_f16 = arg0->speed;
                        sp6B = 0x11;
                        if (75.0f <= temp_f16) {
                            sp6B = 0x13;
                        } else if (50.0f <= temp_f16) {
                            sp6B = 0x12;
                        }
                        if (25.0f <= temp_f16) {
                            gl_func_00043BE4(arg0, 0x10, sp6B, 127.0f, (s32) arg0->unk28);
                        }
                    }
                    arg0->unk2A = sp6B;
                    *(u16 *)((char *)(arg0) + 0x1A) = 0U;
                    arg0->unk48 = 5;
                }
                if (arg0->flags & 4) {
                    sp50 = 4;
                    { int rv = gl_func_000428FC(arg0); var_v0_2 = rv; /* run 138: int return (target slti v0,11) */
                    sp6B = rv;
                    temp_v1_2 = arg0->level;
                    temp_f10_2 = D_E354_1C310[temp_v1_2];
                    if (rv < 0xB) {
                        /* run 152 (agent-c): each arm re-truncates through the u8 copy (target re-emits
                         * `andi a2,v0,0xff` per arm instead of reusing the pre-switch value); the odd-case
                         * chain below is a 4-way switch (target `b .+8` arm for case 1). 88.24 -> 89.28;
                         * FLAG: 3684 -> 3696 bytes, away from the 3684 target. */
                        switch (temp_v1_2) {        /* switch 4; irregular */
                        default:                    /* switch 4 */
                            var_t9 = var_v0_2;
                            break;
                        case 0:                     /* switch 4 */
                        case 1:                     /* switch 4 */
                            var_t9 = var_v0_2 + 1;
                            break;
                        case 2:                     /* switch 4 */
                        case 3:                     /* switch 4 */
                            var_t9 = var_v0_2;
                            break;
                        }
                    } else {
                        /* agent-g run 250: the >= 11 value as an else arm, not a pre-switch
                         * assignment (uopt hoists it above the slti; the case-2/3 arm keeps
                         * its own `b; andi` block instead of folding into the pre-switch value) */
                        var_t9 = var_v0_2;
                    } }
                    if ((arg0->eventType != 1) || (temp_v1_2 != 3)) {
                        temp_v1_5 = arg0->surface; /* agent-g run 272: own u8 (the o->0x21 switch-1 web alone in temp_v1_3) */
                        if ((s32) temp_v1_5 >= 6) {
                            var_t9 = temp_v1_5 + 0xE;
                        }
                        if ((*(s32 *)(D_E354_G + 0) /* M2C unset $t4 */ == 4) || (arg0->flags1C & 1)) {
                            gl_func_00043BE4(arg0, 0x10, var_t9, temp_f10_2, (s32) arg0->unk28); var_v0_2 = 0; /* M2C: v0-after-void-call */
                        } else {
                            var_v0_3 = arg0->eventArg; /* run 192: selector and result share v0 */
                            if (var_v0_3 == 1) {
                                var_v0_3 = 0x7F;
                            } else if (var_v0_3 == 3) {
                                var_v0_3 = 0;
                            } else {
                                var_v0_3 = 0x40;
                            }
                            if (arg0->unk1E != 0) {
                                var_v0_3 = (0x7F - var_v0_3) & 0xFF;
                            }
                            gl_func_00043BE4(arg0, 0x10, var_t9, temp_f10_2, var_v0_3); var_v0_2 = 0; /* M2C: v0-after-void-call */
                        }
                    }
                    /* agent-g run 250: the event base in temp_v1 (target v0), not the shared var_v0_2 */
                    switch ((u8) sp6B) {            /* switch 5; jtbl @data+0x16F8 */
                    case 0:
                    case 2:
                        temp_v1 = 8;
                        break;
                    case 4:
                    case 6:
                        temp_v1 = 0xC;
                        break;
                    case 8:
                        temp_v1 = 0x10;
                        break;
                    case 10:
                        temp_v1 = 0x38;
                        break;
                    default:                        /* odd cases */
                        temp_v1 = 0x10;
                        temp_v0_7 = arg0->level; /* agent-g run 251: the selector in the u32 temp_v0_7 (target v1; the base takes v0) */
                        switch ((unsigned)temp_v0_7) {
                        case 0:
                            sp50 = 6;
                            break;
                        case 1:
                            temp_v1 = 0x18;
                            break;
                        case 2:
                            temp_v1 = 0x1C;
                            break;
                        default:
                            temp_v1 = 8;
                            break;
                        }
                        break;
                    }
                    /* agent-g run 280: remainder first, the base as the comma expression `(0, temp_v1)` (an expression
                     * operand ranks like the remainder, so the base stays first: target `addu a1,v0,t2`; plain
                     * `temp_v1 + rem` / `rem + temp_v1` both give `addu a1,t2,v0`): 99.8371 -> 99.8480 */
                    func_00000000(arg0, ((u32) *(s32 *)((char *)&D_00000000 + 0x2154) % sp50) + (0, temp_v1));
                    arg0->unk48 = 0xA;
                    arg0->level = 0U;
                    arg0->unk2B = sp6B;
                    arg0->flags = (u8) (arg0->flags & 0xFFFB);
                }
            }
            /* agent-g run 270: field test + pre-decrement in the test (target ugen temps v0 / t9, no
             * coloured variable; m2c's temp_v0 / temp_v0_2 pair took v0 / v1): 98.79 -> 99.01 */
            if (arg0->unk48 != 0) {
                if (--arg0->unk48 == 0) {
                    arg0->lastLevel = 0;
                }
            }
            if (arg0->unk23 != 0) {
                /* agent-g run 269: o->0x14 read into the u8 temp_v1_2 BEFORE the race test and re-read into the same
                 * variable at switch 6 (target t0 throughout; the old s32 temp_v1 selector took a0 and needed the
                 * `or v0,a0` copy that stole the raceC lui's delay slot): 98.15 -> 98.24, length 3688 -> 3684.
                 * Second pass: the selector lives in temp_v0_2 and is re-read right after each setf call instead
                 * of at switch 6 (target: no reload on the call-free D_E354_1C738 paths, `lbu t0,0x14` only
                 * after the calls); the GB counter read uses temp_v0. 98.41 -> 98.45 (with the GB store below).
                 * agent-g run 282 (zdbug:5 dump): the raceB word in temp_v0, not temp_v0_7 -- the target's stateC /
                 * 0x29 selector variable is v1 and raceB is v0, so they are two variables (one u32 variable could only
                 * take one colour; temp_v1, live across the 0x29 switch at v0, forbade it v0); compared as (u32) like
                 * the old u32 web (value-preserving: the word is compared with 4 / 10 only); the 0x14 selector moves
                 * into var_v0 (its 8 / 0x40 web is dead here; target t0, the constant 4 then takes v1):
                 * 99.8914 -> 99.8969, same length.
                 * Second pass: no variable at all -- the raceB word read in place at each compare (one CSE'd load
                 * web, no intervening store); a load expression ranks like a computed operand (kit CCCXXXIX), so
                 * the hoisted 4 goes first like the target's `beq v1,v0` / `bne v1,v0`: 99.9077 -> 99.9294 */
                /* agent-g run 283: the selector in temp_v0_2 (its earlier `temp_v0_2 = temp_v1` web is dead here),
                 * var_v0 keeps only the 8 / 0x40 pick */
                temp_v0_2 = arg0->unk14;
                if ((D_raceA_E354 == 1) && (((u32)D_raceB_E354 == 4) || ((u32)D_raceB_E354 == 0xA)) && (((u32)D_raceB_E354 != 4) || (arg0->kind != 2))) {
                    if (temp_v0_2 == 0) {
                        var_v0_3 = arg0->unk38; /* agent-g run 250: var_v0_3 (variable-split sweep) */
                        if (var_v0_3 == 0) {
                            temp_f16 = arg0->speed;
                            D_E354_1C738_a = temp_f16;
                            if (temp_f16 == 0.0f) {
                                temp_f16 = 1.0; /* agent-g run 250: target mtc1 f2 */
                                D_E354_1C738_b = temp_f16;
                            }
                        } else if (var_v0_3 >= 7) {
                            temp_f16 = D_E354_1C738_c; temp_f10_2 = arg0->speed / temp_f16; if (1) {} /* agent-g run 250: one bound variable (target f2) for divisor / 1.0 / 0x1724 */
                            if (temp_f10_2 <= 0.5f) { /* run 183: target c.le.s x,0.5 + bc1fl (not !(0.5 <= x)) */
                                temp_f10_2 = 0.5f;
                            }
                            temp_f16 = 1.0; /* agent-g run 250: double literal (1.0f is constant-propagated into a fresh mtc1) */
                            if (temp_f16 <= temp_f10_2) {
                                temp_f10_2 = temp_f16;
                            }
                            temp_v0 = *(s32 *)((char *)D_E354_GA + 0); /* agent-g run 250: temp_v0, not temp_v1 (variable-split sweep); run 270: no folded use of var_v0_3 (it held v1 into this arm; the target's o->0x38 is v0 and GA takes v1) */
                            if (temp_v0 != 0) {
                                temp_f16 = *(f32 *)((char *)(((temp_v0 & 0x1F) * 4)) + 0x1C430); /* agent-g run 250: through the f2 bound variable */
                                temp_f10_2 *= temp_f16;
                                *(s32 *)((char *)D_E354_GA + 0) = (s32) (temp_v0 - 1);
                            }
                            temp_f16 = *(f32 *)((char *)&D_00000000 + 0x1724);
                            if (temp_f16 <= temp_f10_2) {
                                temp_f10_2 = temp_f16;
                            }
                            /* agent-g run 269 decode: the 0x20 store is the GB fade counter that the else arm counts
                             * down ((1 - f) / n + f lerp), not a GA field (both bases are 0-placeholder lda's; the
                             * target recomputes the base for this store instead of reusing the GA register) */
                            D_E354_GB[5] = 0x20;
                            D_E354_1C73C_a = temp_f10_2; if (temp_v0_2) {} /* agent-g run 283: code-free read of the selector (set at the block head on every path) */
                            gl_E354_setf(0x04010900, temp_f10_2); temp_v0_2 = arg0->unk14;
                        }
                    } else {
                        temp_v0 = D_E354_GB[5];
                        if (temp_v0 != 0) {
                            temp_f0 = D_E354_1C73C_b;
                            temp_f16 = *(f32 *)((char *)&D_00000000 + 0x1728);
                            temp_f0 = ((1.0f - temp_f0) / (f32) temp_v0) + temp_f0;
                            if (temp_f16 <= temp_f0) {
                                temp_f0 = temp_f16;
                            }
                            temp_f16 = 0.5; /* agent-g run 250: bound variable reused after the 0x1728 clamp (target mtc1 f2 + mov.s) */
                            if (temp_f0 <= temp_f16) { /* run 183: target c.le.s x,0.5 + bc1fl */
                                temp_f0 = temp_f16;
                            }
                            D_E354_GB[5] = (s32) (temp_v0 - 1);
                            D_E354_1C73C_c = temp_f0;
                            gl_E354_setf(0x04010900, temp_f0); temp_v0_2 = arg0->unk14;
                        } else {
                            gl_E354_setf(0x04010900, 1.0f); temp_v0_2 = arg0->unk14;
                        }
                    }
                }
                switch ((unsigned)temp_v0_2) {              /* switch 6; irregular */
                case 0:                             /* switch 6 */
                    if (D_raceC_E354 == 0) {
                        arg0->unk38 = (s32) (arg0->unk38 + 1);
                    } if (1) {} /* agent-g run 271: BB split after the D_raceC arm (was leading inside it, run 270): the 0x38 load is a ugen temp (t3) again */
                    /* agent-g run 276 (kit CCCXXX): a volatile read of o->0x21 here -- the target loads it into the ugen
                     * temp t2 (bnezl slot + test), ours had it in the coloured a0 web, one ugen ring step short for the
                     * rest of switch 6 */
                    if ((*(volatile u8 *)((char *)(arg0) + 0x21) == 0) && (arg0->unk38 == 0x1E)) {
                        func_00000000(0x20, 0x12, 0);
                    }
                    if (D_raceD_E354) {} /* agent-g run 281: code-free test of the same global first (kit CCCXL creation order): the raceD load then colours v1 like the target (`lui v1; lw v1; beqzl v1`, was v0): 99.859 -> 99.891 */
                    var_v0_3 = D_raceD_E354; /* agent-g run 269: var_v0_3, not the selector temp_v0_2 (target v1) */
                    if ((var_v0_3 != 0) && (var_v0_3 != 1) && (var_v0_3 != 8)) {
                        temp_v1 = arg0->unk48;
                        if (temp_v1 != 0) {
                            arg0->unk33 = 0x1AU;
                        }
                        /* agent-g run 270: the 0x172C literal read in place (target ugen ft0, not the coloured temp_f0) */
                        if (*(f32 *)((char *)&D_00000000 + 0x172C) < arg0->unk0C) {
                            if (++arg0->unk33 == 0x19) { /* agent-g run 276: no & 0xFF (with the volatile o->0x21 read above, the inc / andi temps t8 / t9 like the target) */ /* agent-g run 269: pre-increment in the test (target ugen temps t7 / t8 / t9, no variable) */
                                func_00000000(arg0, 0x3C);
                            }
                        }
                    }
                    arg0->unk26 = 0U;
                    arg0->unk04 = 0.0f;
                    /* fallthrough */
                case 1:                             /* switch 6 */
                    if (arg0->unk04 > 0.5f) {
                        var_t9 = arg0->unk18;
                        if (arg0->unk1E == 0) {
                            var_t9 = -var_t9;
                        }
                        func_00000000(arg0->kind, arg0->unk15, var_t9);
                    } else {
                        func_00000000(arg0->kind);
                    }
                    gl_E354_emitf(arg0->kind, sp7D * 0x10, arg0->unk26, sp78, (s32) arg0->unk15, (s32) arg0->unk28);
                    break;
                default:                            /* switch 6 */
                    gl_E354_emitf(arg0->kind, sp7D * 0x10, arg0->unk26, sp78, temp_v0_2 + 2, (s32) arg0->unk28);
                    func_00000000(arg0->kind);
                    break;
                }
                gl_func_000438F4(arg0);
            }
            if ((D_stateE_E354 == 1) && (arg0->kind == 0)) {
                /* agent-g run 270: the o->0x10 + 1 sum in temp_f0 (target add.s into the coloured f0) */
                temp_f0 = arg0->unk10 + 1.0f;
                gl_func_00044C38((s32) (temp_f0 * 63.5f));
            }
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_SoundObjUpdate);
#endif

/* snd_FindNearestF32_2F1B8: 52-insn (0xD0) binary search over a sorted f32
 * array, returning the bracketing index nearest to key. BOUNDARY MERGED
 * 2026-06-02 (absorbed over-split 2F224 + 2F270). RISE 2026-07-08 agent-e:
 * m2c sketch -> 41/52 words, size-exact, structure-exact. Working form:
 * hand-rotated loop (`step >>= 1` duplicated at entry + at both descend
 * bottoms = target's b-delay `sra`), ONE step variable updated in place
 * (sra a0,a0,1 / addiu a0,a0,1 on the dead $a0 arg reg), shared
 * `goto retmid` for all return-mid paths, `d = -d` in-place neg.s,
 * float tests spelled `0.0f < d` (c.lt.s $f14,$fX + bc1f/bc1fl).
 * RESIDUAL (4+1 words, one mechanism): the four retmid-pred exit branches
 * build as LIKELY-with-copy (beql/bc1fl/beqzl carrying `move v0,v1`,
 * retargeted past the block head) where the target has PLAIN beq/bc1f/beqz
 * + nop into the [jr ra; move v0,v1] tail (+1 dead-move debris word).
 * Probe series (probe4-8, 2026-07-08): the plain+nop/jr-sink flavor IS
 * 7.1-reachable -- even for float loop-exit branches -- until an
 * interleaved OTHER return (`return nxt`) exists inside the loop; then
 * as1/uopt always steals the merge move into the exit delays (same-value
 * merge = coalescable copy; a real multi-value phi at the merge keeps
 * preds plain, but any second mid-def either emits a word or VN-folds).
 * Same family as docs/IDO_CODEGEN "as1 rule-3" / "move v0,v1 in final jr
 * delay" placement caps. Also: `&arr[mid]` addu operand order (t6,a1 vs
 * target a1,t6) resists array-IXA respelling here. NM wrap;
 * INCLUDE_ASM is the build path. */
#ifdef NON_MATCHING
s32 snd_FindNearestF32_2F1B8(f32 key, f32 *arr, s32 n) {
    s32 mid = n >> 1;
    s32 step = mid + 1;
    s32 nxt;
    f32 d, d2, d3;
    f32 *p;
    step = step >> 1;
loop:
    p = &arr[mid];
    nxt = mid + 1;
    d = key - p[0];
    if (0.0f < d) {
        if (n == nxt) {
            goto retmid;
        }
        d2 = p[1] - key;
        if (0.0f < d2) {
            if (!(d2 < d)) {
                goto retmid;
            }
            return nxt;
        }
        mid += step;
        step = step + 1;
        step = step >> 1;
        goto loop;
    }
    if (mid == 0) {
        goto retmid;
    }
    d = -d;
    d3 = key - p[-1];
    if (0.0f < d3) {
        if (!(d3 < d)) {
            goto retmid;
        }
        return mid - 1;
    }
    mid -= step;
    step = step + 1;
    step = step >> 1;
    goto loop;
retmid:
    return mid;
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_FindNearestF32_2F1B8);
#endif

// snd_SoundObjUpdateChannel — STRUCTURAL PASS (0x2FC / 191 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A heavily-FP per-object physics / value-ramp update.
//
//   void snd_SoundObjUpdateChannel(O *o) {
//     int mode = o->b_21;
//     float acc = o->f_0;
//     if (mode == 2) return;                            // skip mode
//     byte k = o->b_14;
//     if (o->b_1C != 0) return;                          // gated
//     S *g = &D_0;
//     int   t = g->w_4;
//     float s = *(float*)(&D_0 + 0x1730);                 // step const
//     float d = (float)t * s;
//     if (k == 0) acc += d;                                // accumulate
//     int   c = o->w_38;
//     if (c < 0x15) { ... }
//     // clamp acc against 0.25f / 0.5f / 127.0f, write back
//     o->f_0 = acc;
//   }
//
// Struct-typing reference: a per-object scalar integrator. Float
//   o->0 is the accumulator advanced each call by (g->4 converted to
//   float) * the global step constant at &D_0+0x1730; byte o->0x21 is
//   a mode (value 2 = inactive), byte o->0x14 a direction/kind, byte
//   o->0x1C a gate, word o->0x38 a frame counter checked against 0x15.
//   The result is saturated using the float literals 0.25f / 0.5f /
//   127.0f (0x3E80/0x3F00/0x42FE0000) before write-back to o->0. A
//   physics/easing leaf of the game_libs object subsystem (peer to
//   the Audio_SequencePlayerProcessSound ramp / Audio_GetVibratoFreqScale tween steppers,
//   driven by the snd_SoundObjUpdate orchestrator).
// Caps (DEFERRED): raw-word USO + heavy single-prec FP integrate/
//   clamp idiom — byte-match needs USO mnemonic disasm. Real-C
//   STRUCTURAL body below per the analysis. Byte-match deferred.
//   Name pre-checked: no extern reuse.
#ifdef NON_MATCHING



extern void gl_seti_2F288(int, int);
extern void gl_setf_2F288(int, float);
extern int D_2F288_g[];
extern char D_2F288_a[], D_2F288_b[], D_2F288_c[], D_2F288_d[], D_2F288_n[], D_2F288_m[], D_2F288_r[], D_2F288_e[];
extern float D_2F288_ta[], D_2F288_tb[]; /* file-static tables at D+0x1C330 / D+0x1C3B0 */
void snd_SoundObjUpdateChannel(SoundObj *o) {
    u8 mode = o->kind;
    float f = o->speed;
    int k = o->unk14;
    u8 c;
    u8 idx;
    u8 v;
    int t0;
    int t;
    float sc;
    float ff;
    int hi;
    int cmd;
    int n;

    if (mode != 2 && o->flags1C == 0) {
    if (mode == 0) t0 = 3; else t0 = 7;
    t = ((SndLevelRamp *)D_2F288_g)->current;
    f = *(float *)(D_2F288_a + 0x1730) * (float)t + f;
    if (k == 0 && o->unk38 >= 21) {
        switch (((SndLevelRamp *)D_2F288_g)->mode) {
        case 0:
        default:
            v = (int)(f * 0.5f);
            sc = 1.0f;
            break;
        case 1:
        case 2:
            v = (int)(f / 3.5f);
            sc = *(float *)(D_2F288_b + 0x1734);
            break;
        }
    } else {
        v = (int)(f * 0.25f);
        sc = *(float *)(D_2F288_c + 0x1738);
    }
    v += t;
    c = o->unk1F;
    if (c != 0) {
        n = *(int *)(D_2F288_n + 0x1C740) - 1;
        *(int *)(D_2F288_m + 0x1C740) = n;
        if (n == 0) {
            if (k == 0) {
                n = (int)c / 2;
                if (v >= n) v -= n;
            } else {
                v += c;
            }
            *(int *)(D_2F288_r + 0x1C740) = 3 - (*(int *)(D_2F288_e + 0x2154) & 1);
        } else if (k != 0 && v >= 10) {
            v -= 10;
        }
    }
    ff = f / 80.0f + *(float *)(D_2F288_d + 0x173C); if (1) {}
    idx = o->scaleIdx;
    if (idx != 0) {
        ff *= D_2F288_ta[idx];
        sc *= D_2F288_tb[idx];
    }
    if (k == 255) {
        hi = (t0 & 0xFF) << 8;
        cmd = hi | 0x06000000;
        gl_seti_2F288(cmd | 6, 1);
        ff = 1.0f;
    } else {
        hi = (t0 & 0xFF) << 8;
        cmd = hi | 0x06000000;
        gl_seti_2F288(cmd | 6, 0);
    }
    if (o->flags1C & 1) sc = 0.0f;
    gl_seti_2F288(cmd | 5, (s8)v);
    gl_setf_2F288(hi | 0x04000000, ff);
    gl_setf_2F288(hi | 0x01000000, sc);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_SoundObjUpdateChannel);
#endif


/* snd_SoundObjPlay: one ~46-insn (0xB8) FP value-quantize / clamp-to-byte
 * helper. BOUNDARY MERGED 2026-06-02: splat had split it into 0002F578 (3-insn
 * FP-const prologue: `mtc1 a3,$f12` (the input value, ARG-DERIVED) + `mtc1
 * zero,$f4`=0.0 + `lui 0x42fe`→$f6=127.0 — hoisted above the frame; the real
 * entry) + gl_func_0002F584 (the prologue+body that reads f12/f4/f6
 * uninitialized). SINGLE-entry per the dual-vs-single test (f12 is arg-derived
 * + used in FP OPS `c.lt.s/add.s`, NOT mfc1-back; no callers). Absorbed
 * 0002F584's 43 words into 0002F578 (0xC -> 0xB8); dropped the 0002F584 symbol.
 * Merging brings the input value (=a3) and the clamp bounds (0.0/127.0)
 * in-scope — CORRECTS the prior structural decode that mis-read v as o->0 and
 * the bound as 15.0. Maps the input float to a 7-bit byte (clamp [0,127]+1,
 * optional negate by o->0x1C bit0, scale by o->0x54, trunc, saturate [0,0x7F],
 * store to o->0x33/o->0x1C). EXACT: unwrapped 2026-10-16 (NM body word-identical). */
/* WHOLE-BODY REDECODE 2026-07-31 (34.6->NM): prior body mis-read the FP chain
 * (real: v=|v|+15.0 min-clamped to 127.0 — not [0,1,127] clamp), missed that
 * bit0 of o->0x1C gates BOTH the o->0x54 scale AND the o->0x60 byte capture
 * (b is the FIFTH PARAM — stack byte home 0x33(sp) = arg5 slot+3, overwritten
 * in the if-arm, forwarded otherwise), and missed the trailing 5-arg jal-0
 * dispatch (o->0x21 byte, a1/a2 forwarded untouched, (int)w clamped [0,127],
 * b). w = |v|+15.0 is a separate float local (fresh $f2 web, v stays $f12). */
void snd_SoundObjPlay(SoundObj *o, int a1, int a2, f32 v, unsigned char b) {
    int iv;
    float w;

    if (v < 0.0f) {
        v = -v;
    }
    w = v + 15.0f;
    if (127.0f < w) {
        w = 127.0f;
    }
    if (o->flags1C & 1) {
        w = o->voice.volScale * w;
        b = o->voice.pan[0];
    }
    iv = (int)w;
    if (iv >= 0x80) {
        iv = 0x7F;
    }
    if (iv < 0) {
        iv = 0;
    }
    CALL(snd_soundObjSendPlay)(o->kind, a1, a2, iv, b);
}

void snd_Stub_2F630(void) {
}

// snd_soundObjSendPlay — STRUCTURAL PASS (0xF4 / 61 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A command-word emitter / mode dispatcher leaf.
//
//   void snd_soundObjSendPlay(int a0, int sel, int arg3, int arg4,
//                         ... byte at sp+0x43 ...) {
//     int op = a0 ? 6 : 2;                  // opcode select from arg0
//     int sub = op & 0xFF;
//     int cmd3 = 0x03000000 | (sub << 8);   // 0x03 command bank
//     callback(cmd3, (signed char)stk_43);  // USO-relocated jal 0
//     if (sel == 0) { ... }
//     else if (sel == 8) { ... }
//     else if (sel == 0xC) {
//       int cmd6 = 0x06000000 | sub;
//       callback(cmd6 | 6, (signed char)arg4);   // sign-extended byte
//       callback(cmd6 | 1, (signed char)(sel + arg3));
//       ... FP-arg branch: mtc1 a1,f12 / mtc1 at,f4 ...
//     }
//   }
//
// Struct-typing reference: a graphics / command-stream builder. arg0
//   chooses the opcode (2 vs 6); the 8-bit subfield is packed into
//   command words from two banks — 0x03000000 (shifted <<8) and
//   0x06000000 (low bits ORed with 1/6 tags). A mode selector (2nd
//   arg, here `sel`) of {0, 8, 0xC} routes which command sequence is
//   emitted. Byte arguments (stack slot sp+0x43, arg4, sel+arg3) are
//   sign-extended (sll/sra 24) before being passed. One branch loads
//   FP args (mtc1 a1,f12 / mtc1 at,f4) ahead of its callback. The
//   callbacks are USO-relocated slots (jal 0 → resolved at load), the
//   command-submission entry of the game_libs object subsystem.
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks +
//   multi-way mode dispatch — byte-match needs USO mnemonic disasm
//   + reloc-pad jal infra. Real-C STRUCTURAL body below per the
//   analysis. Byte-match deferred. Name pre-checked: no extern reuse.
extern int gl_func_00000000();
/* Whole-body decode 2026-06-01 (prior dispatch was wrong). op = a0?6:2;
 * v1 = op<<8; cmd3 = 0x03000000|v1; cmd6 = 0x06000000|v1. Always emit
 * gl(cmd3, (s8)stk_43). Then sel in {0,8,12} → gl(cmd6|6,(s8)arg4),
 * gl(cmd6|1,(s8)(sel+arg3)); otherwise → gl(cmd6|5,(s8)arg4),
 * gl(cmd6,(s8)(sel+arg3)). */
void snd_soundObjSendPlay(int a0, int sel, int arg3, int arg4, int stk_43) {
    int v1 = (((a0 == 0) ? 2 : 6) & 0xFF) << 8;
    CALL(AudioThread_QueueCmdS8)(0x03000000 | v1, (signed char)stk_43);
    if (sel == 0 || sel == 8 || sel == 12) {
        CALL(AudioThread_QueueCmdS8)((0x06000000 | v1) | 6, (signed char)arg4);
        CALL(AudioThread_QueueCmdS8)((0x06000000 | v1) | 1, (signed char)(sel + arg3));
    } else {
        CALL(AudioThread_QueueCmdS8)((0x06000000 | v1) | 5, (signed char)arg4);
        CALL(AudioThread_QueueCmdS8)((0x06000000 | v1), (signed char)(sel + arg3));
    }
}


/* EXACT via an IDO 7.1 NCC (C++) donor: src/game_libs/game_libs_ncc_2F720.cpp,
 * REPLACE_FUNC_BODY-spliced over this placeholder (agent-c run 120). The cfe body was 84.68 (double store DSE'd / if(1)-split, operand order). */
void snd_SoundObjSetAngle(char *o, f32 in, signed char idxb) {
}


// snd_soundObjChannelsOn — STRUCTURAL PASS (0x94 / 37 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A small command-sequence selector by mode.
//
//   void snd_soundObjChannelsOn(int mode) {
//     switch (mode) {
//       case 0:
//         emit(0x06000100, 1);              // jal 0 (USO callback)
//         emit(0x06000300, 1);
//         break;
//       case 1:
//         emit(0x06000500, 1);
//         emit(0x06000700, 1);
//         break;
//       case 2:
//         emit(0x06000500, 1);
//         break;
//       default:                            // no-op
//         break;
//     }
//   }
//
// Struct-typing reference: a fixed command-stream selector. The mode
//   arg (0/1/2; any other value is a no-op) chooses a short, hard-
//   coded sequence of command words from the 0x06000000 bank — pairs
//   {0x0100,0x0300} / {0x0500,0x0700} or the single {0x0500} — each
//   submitted via a USO-relocated callback (jal 0 → resolved at load)
//   with the second arg fixed at 1. A canned-sequence emitter leaf of
//   the game_libs object subsystem (issues preset command groups; the
//   0x06000000 bank matches snd_soundObjSendPlay's command-word banks).
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks +
//   canned switch dispatch — byte-match needs USO mnemonic disasm
//   + reloc-pad jal infra. Real-C STRUCTURAL body below per the
//   analysis. Byte-match deferred. Name pre-checked: no extern reuse.
extern int gl_func_00000000();
void snd_soundObjChannelsOn(int mode) {
    switch (mode) {
        case 0:
            CALL(AudioThread_QueueCmdS8)(0x06000100, 1);
            CALL(AudioThread_QueueCmdS8)(0x06000300, 1);
            break;
        case 1:
            CALL(AudioThread_QueueCmdS8)(0x06000500, 1);
            CALL(AudioThread_QueueCmdS8)(0x06000700, 1);
            break;
        case 2:
            CALL(AudioThread_QueueCmdS8)(0x06000500, 1);
            break;
        default:
            break;
    }
}

/* snd_soundObjChannelsOff: canned command-sequence selector (0xA0 / 40 words),
 * sibling of snd_soundObjChannelsOn. mode 0 emits 0x06000100/0x06000101 (-1) and
 * 0x06000300 (0); modes 1 AND 2 share one body (0x06000700, 0;
 * 0x06000500, -1; 0x06000501, -1); anything else is a no-op.
 * The old wrap gave mode 2 only the last call: the target's `beql a0,2`
 * lands on case 1's `jal` with `lui a0,0x600` in its delay slot, and the
 * case-1 test's delay slot `move a1,zero` covers both modes, so the two
 * labels share the arm. */
extern int gl_func_00000000();
void snd_soundObjChannelsOff(int mode) {
    switch (mode) {
        case 0:
            CALL(AudioThread_QueueCmdS8)(0x06000100, -1);
            CALL(AudioThread_QueueCmdS8)(0x06000101, -1);
            CALL(AudioThread_QueueCmdS8)(0x06000300, 0);
            break;
        case 1:
        case 2:
            CALL(AudioThread_QueueCmdS8)(0x06000700, 0);
            CALL(AudioThread_QueueCmdS8)(0x06000500, -1);
            CALL(AudioThread_QueueCmdS8)(0x06000501, -1);
            break;
    }
}

// snd_SetPlayer0ChannelParams_2F9D4 — STRUCTURAL PASS (0xBC / 47 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A composite multi-bank command emitter.
//
//   void snd_SetPlayer0ChannelParams_2F9D4(int a0, int b, int arg3, int arg4,
//                         ... bytes at sp+0x43, sp+0x47 ...) {
//     int op  = a0 ? 5 : 1;                 // opcode select
//     int sub = (op & 0xFF) << 8;
//     emit(0x06000000 | sub | 5, (signed char)b);   // jal 0
//     float n = (float)arg3 / 127.0f;       // 0x42FE0000 = 127.0f
//     emit(0x01000000 | sub, n);
//     emit(0x04000000 | sub, arg4);
//     emit(0x06000000 | sub, (signed char)stk_43);
//     emit(0x03000000 | sub, (signed char)stk_47);
//   }
//
// Struct-typing reference: a composite command-stream builder. arg0
//   picks the opcode (1 vs 5), packed as an 8-bit subfield (<<8) into
//   command words spanning FOUR banks — 0x06000000, 0x01000000,
//   0x04000000, 0x03000000 — each submitted via a USO-relocated
//   callback (jal 0 → resolved at load). One submission converts an
//   integer arg to a normalized float `(float)arg / 127.0f` (the
//   recurring byte→[0,1] scalar idiom of this subsystem; 0x42FE0000
//   is 127.0f); the rest pass sign-extended byte args (the b arg and
//   stack bytes sp+0x43 / sp+0x47) plus arg4. A multi-attribute
//   command-submission leaf of the game_libs object subsystem
//   (richer sibling of snd_soundObjSendPlay — same 0x03/0x06 banks plus
//   the 0x01/0x04 attribute banks and the /127 normalization).
// 2026-07-11 (agent-g): the "/127.0f normalize" was NOT a cap — the residual
//   cvt.d.s was the K&R float->double promotion of the placeholder call (same
//   class as snd_SetPlayer0ChannelFreqScale). Fixed by routing the float-arg call through the
//   existing gl_func_00000000_f(int,float) alias (single-precision, swc1). Also
//   inverted the opcode ternary (bne form) and inlined the /127 to drop the
//   phantom slot: frame -56 -> -48 matches, cvt.d.s gone. 83.66 -> 89.55% fuzzy.
//   RESIDUAL (genuine regalloc cap): target coalesces param `b` into $a3 up
//   front (`or a3,a1,zero`, homing arg4 to 60(sp)); the sign-extend + v1 home
//   slot (32 vs 36) shift with it. (SUPERSEDED 2026-10-15: the a3 copy IS
//   reachable -- see the note in the wrap.) Name pre-checked: no extern reuse.
#ifdef NON_MATCHING
/* 2026-10-15 (agent-c): the first call takes FOUR args, (s8)b in a1 and b
 * itself in a3 (the entry `or a3,a1,zero` is b's web coloured a3; scanner
 * nm=jal/01 tgt=jal/013), with arg3 riding in a2. Only with a param's
 * address taken (varargs-style reads of arg4/the two stack bytes off
 * &arg3) does b stay in a register (sll/sra of a3, not `lb a1,55(sp)` from
 * its home). RESIDUAL: IDO still reloads arg3 (`lw a2,56(sp)` in the jal
 * delay; target has none there) and the 0x06000000|sub CSE temp spills to
 * 32(sp) vs 36(sp). Tried: register/char/short/u16 b, uninitialised 3rd
 * arg, named cmd/op locals (frame +8), pads (frame +8), &b/&arg4/&s43 as
 * the address-taken param -- all keep the a2 reload. */
extern int gl_func_00000000();
void snd_SetPlayer0ChannelParams_2F9D4(int a0, int b, int arg3, ...) {
    int sub = (((a0 == 0) ? 1 : 5) & 0xFF) << 8;
    gl_func_00000000(0x06000000 | sub | 5, (signed char)b, arg3, b);
    gl_func_00000000_f(0x01000000 | sub, (float)arg3 / 127.0f);
    gl_func_00000000(0x04000000 | sub, (&arg3)[1]);
    gl_func_00000000(0x06000000 | sub, ((signed char *)&arg3)[11]);
    gl_func_00000000(0x03000000 | sub, ((signed char *)&arg3)[15]);
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_SetPlayer0ChannelParams_2F9D4);
#endif

// snd_SetPlayer0ChannelIO12_2FA90 — STRUCTURAL PASS (0x80 / 32 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A small biased two-command emitter.
//
//   void snd_SetPlayer0ChannelIO12_2FA90(int a0, int arg1, int arg2) {
//     int op  = a0 ? 5 : 1;                 // opcode select
//     int idx = arg2 + 0x40;                // bias
//     if (idx >= 0x80) idx = 0x7F;          // clamp 7-bit
//     int cmd = 0x06000000 | ((op & 0xFF) << 8);
//     emit(cmd | 2, (signed char)idx);      // jal 0 (USO callback)
//     emit(cmd | 1, (signed char)(arg1 + 8));
//   }
//
// Struct-typing reference: a compact command-stream builder, a close
//   sibling of snd_soundObjSendPlay. arg0 selects the opcode (1 vs 5),
//   packed as an 8-bit subfield (<<8) into a 0x06000000-bank command
//   word. A byte index is formed as arg2 + 0x40 and saturated to
//   0x7F (the recurring bias-then-clamp idiom of this subsystem),
//   then both submissions go through USO-relocated callbacks
//   (jal 0 → resolved at load) with tag bits 2 then 1; the second
//   passes a sign-extended (arg1 + 8). A two-attribute command-submit
//   leaf of the game_libs object subsystem (same 0x06000000 bank and
//   sign-extend-byte-arg convention as snd_soundObjSendPlay /
//   snd_SetPlayer0ChannelParams_2F9D4).
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks +
//   bias/clamp index — byte-match needs USO mnemonic disasm +
//   reloc-pad jal infra. Real-C STRUCTURAL body below per the
//   analysis. Byte-match deferred. Name pre-checked: no extern reuse.
/* CRACKED 2026-05-27 (byte-exact): same remove-local-and-recompute-inline
 * lever as gfx_resetModelView_0004E180. The `int cmd;` local made IDO spill cmd to
 * sp+0x18 (lowest in-frame slot, pre-jal). Inlining the
 * `0x06000000|((op&0xFF)<<8)` recompute lets IDO CSE it AND schedule the
 * spill into the jal delay slot at sp+0x1C — matches target exactly.
 *
 * Verified byte-equal at .o level (32 instructions identical). Previous
 * "Genuine allocator cap" doc was wrong — the cap was the explicit local,
 * not the IDO allocator. See docs/IDO_CODEGEN.md "Remove an obvious
 * idiomatic local..." entry. */
extern int gl_func_00000000();
void snd_SetPlayer0ChannelIO12_2FA90(int a0, int arg1, int arg2) {
    int op = (a0 == 0) ? 1 : 5;
    int idx = arg2 + 0x40;
    if (idx >= 0x80) idx = 0x7F;
    CALL(AudioThread_QueueCmdS8)((0x06000000 | ((op & 0xFF) << 8)) | 2, (signed char)idx);
    CALL(AudioThread_QueueCmdS8)((0x06000000 | ((op & 0xFF) << 8)) | 1, (signed char)(arg1 + 8));
}

extern int gl_func_00000000();
void snd_ResetPlayer0ChannelIO1_2FB10(int a0) {
    int v = a0 == 0 ? 1 : 5;
    int x = (v & 0xFF) << 8;
    x |= 0x06000000;
    x |= 1;
    CALL(AudioThread_QueueCmdS8)(x, -1);
}

extern int gl_func_00000000();
int snd_PostEvent(int a0) {
    return CALL(snd_dispatchEvent)(a0, 0);
}

/* snd_dispatchEvent: event -> sound command dispatcher (0x990 / 612 words).
 * Gate switch on st.w10 (sel 19..39), then the main switch over sel (dense
 * 2..50 table + sparse 160/256/258/260/309/405/512/523/934/1190), each arm
 * issuing USO-relocated sound submits and ending cmd = D_2FB74_cmdsrc; the
 * tail remaps sel 14/21 -> 52 when cmd == 0 and calls snd_SetPlayer0Channel0IO_30504(sel).
 * WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1
 * -O2 donor unit game_libs_o2_2FB74.c (612/612 words); the splice renames the
 * two switches' donor-local .rodata jumptable reloc to
 * snd_dispatchEvent_rodata (pinned to the USO tables at +0x1750 / +0x17A4).
 * Body below is a placeholder for the splice. */
void snd_dispatchEvent(s32 sel, s32 v) {
    volatile int ret = sel;
}

extern int gl_func_00000000();

/* snd_SetPlayer0Channel0IO_30504: bias/clamp command emitter. key = (a0 >= 0x101) ? a0&0xFF : a0;
 * below 0x80 -> submit (0x06000000, (s8)key); at/above -> (0x06000001, (s8)(key-0x80)).
 * MATCH: modifying the parameter a0 IN PLACE (not a separate `key` local) makes IDO
 * keep the value in $a2 (the target's reg), not $v0 -- the reuse-param lever, see
 * docs/IDO_CODEGEN.md#feedback-ido-reuse-param-as-object-caller-slot-spill. Byte-exact. */
void snd_SetPlayer0Channel0IO_30504(int a0) {
    if (a0 >= 0x101) {
        a0 = a0 & 0xFF;
    }
    if (a0 >= 0x80) {
        CALL(AudioThread_QueueCmdS8)(0x06000001, (signed char)(a0 - 0x80));
    } else {
        CALL(AudioThread_QueueCmdS8)(0x06000000, (signed char)a0);
    }
}

/* snd_SetPlayer0Channel8IO1_30564: 1-call wrapper (0x28). LANDED fuzzy=100. The 12-byte
 * SUFFIX_BYTES recipe (`lui v0; addiu v0; lw t6,0x8(v0)` — stolen prologue
 * for SUCCESSOR snd_TriggerChannel8CueIfIdle) was REMOVED 2026-05-23 as match-faking.
 * Those bytes belong to separate symbols now. (Previously-documented 0x34
 * size is stale.) */
void snd_SetPlayer0Channel8IO1_30564(void) {
    CALL(AudioThread_QueueCmdS8)(0x06000801, 1);
}

/* snd_TriggerChannel8CueIfIdle: gate — calls gl_func_00000000 only if both D[2] and
 * D[3] (base-relative ints at &D+8 / &D+0xC) are zero. Reads the relocated
 * &D base directly (NOT a held pointer deref): the two `if (X) goto end`
 * arms each emit a `bnezl ...,end` likely-branch that hoists the epilogue's
 * `lw ra` into the delay slot. Byte-exact (16/16 words, reloc-filtered). */
void snd_TriggerChannel8CueIfIdle(KR_PARAM0(int kr_a0) KR_PARAM(int kr_a1) KR_PARAM(int kr_a2)) {
    if (SND_CUEQ(gSndCueQueues).fadeInFrames != 0) goto end;
    if (SND_CUEQ(gSndCueQueues).holdFrames != 0) goto end;
    CALL(snd_TriggerChannel8Cue)(KR_ARG0(kr_a0) KR_ARG(kr_a1) KR_ARG(kr_a2));
end:
    return;
}

/* snd_SetPlayer0Channel8Pan_305CC: 17-insn signed-clamp + 2-arg call wrapper.
 *
 * Promoted 2026-05-14 from 80% NM → byte-exact via:
 *   (a) 1-arg signature + named-int `a2` local (drops the unused-a1 spill
 *       caused by 3-arg signature).
 *   (b) 5-entry INSN_PATCH for $v0 → $a2 regalloc rename (target uses
 *       $a2 for the temp; IDO -O2 picks $v0). Same recipe as adjacent
 *       snd_SetPlayer0Channel0IO_30504 — file-wide pattern for game_libs G_DL helpers.
 *   (c) 3-word SUFFIX_BYTES (0x3c020000, 0x24420000, 0x8c4e0000) appending
 *       the next-function-prologue-steal (lui v0, 0; addiu v0, v0, 0;
 *       lw t6, 0(v0)) that splat absorbed into 305CC's 0x50 declared
 *       size. The trailing words are LITERAL — no relocations — so
 *       SUFFIX_BYTES alone works without paired PROLOGUE_STEALS on 3061C.
 *
 * Body: clamp a0 to signed [0..0x7F] then call func(0x03000800, (s8)t).
 *
 * 2026-05-27 retest: `register int a2 = a0;` does NOT flip the temp from
 * $v0 to $a2 — IDO ignores the hint at -O2 for this shape. Still 12/17.
 * The 5-insn $v0↔$a2 rename is allocator-weight-driven; permuter-class. */
extern int gl_func_00000000();
/* Clamp a0 to [0, 0x7F] then call gl_func_00000000(0x03000800, (s8)a0).
 * Lever: reuse `a0` (no fresh `int a2 = a0;` local) — IDO then picks $a2
 * as the working register instead of $v0, matching the target. */
void snd_SetPlayer0Channel8Pan_305CC(int a0) {
    if (a0 < 0) a0 = 0;
    if (a0 >= 0x80) a0 = 0x7F;
    CALL(AudioThread_QueueCmdS8)(0x03000800, (s8)a0);
}

// snd_TriggerChannel8Cue — STRUCTURAL PASS (0x194 / 101 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A state-transition / mode-mapper with conditional commit.
//
//   void snd_TriggerChannel8Cue(int lim, int val, int m, int kind) {
//     if (kind == 4) return;                 // early-out
//     int *rec = *(int**)&D_0;               // global record ptr
//     if (gstate != 2) { ... alt path ... }
//     // remap the incoming mode through a cascade:
//     if (m == 0) m = 8;
//     else if (m == 1) m = 0xA;
//     else if (m == 3) m = 0xB;
//     else if (kind == 5) m = 0xB; ...       // → canonical opcode
//     if (rec == 0) return;
//     if (rec < lim) return;                 // range guard
//     if (m == *(int*)(&D_0 + 4)) rec[3] = val;   // conditional store
//     float t = *(float*)(lim + 0x10);
//     ... FP work with 1.5f (0x3FC00000) ...
//   }
//
// Struct-typing reference: a mode-canonicalizing state helper. It
//   reads a global record pointer / state word based at &D_0, bails
//   on a 4-valued "kind" arg, then folds an incoming mode value
//   through an if/else cascade into a canonical opcode (8 / 0xA /
//   0xB) using nested equality + branch-likely (bnel) tests. After a
//   null + range guard on the record pointer it conditionally writes
//   a value into rec[0xC] when the canonical mode matches a global
//   selector at &D_0+4, then performs FP scaling against a 1.5f
//   constant (0x3FC00000). A control/state-bookkeeping node of the
//   game_libs object subsystem (the kind of mode-arbitration helper
//   the snd_dispatchEvent interpreter and the emitter family call to
//   resolve which command opcode applies).
// Caps (DEFERRED): raw-word USO + global-state &D_0 base + multi-
//   branch mode cascade + conditional commit — byte-match needs
//   USO mnemonic disasm. Real-C STRUCTURAL body below per the
//   analysis. Byte-match deferred. Name pre-checked: no extern reuse.
// BASE-PIN PROGRESS (agent-b 2026-06-21): full reconstruction via held base
//   pointer g = &D_0; m2c control flow + direct *(T*)(g+off) accesses. IDO
//   re-materializes the base per-use (target spreads it across v0/t0/t7/t8/
//   t9/t1/at, NOT one saved reg) — direct g-relative accesses reproduce that
//   exactly. Went 101 -> 26 raw-word diffs; ALL base materializations and
//   the full control flow now match through 0xb0. RESIDUAL (26 words): FP
//   register COLORING in the two scale blocks ($f8/$f0, $f10/$f6 swaps —
//   same insns, different fp regnums) + a tail constant-CSE (target keeps
//   a3=4 from entry alive as the call's 4th arg; IDO here reloads it,
//   +1 word, shifting tail branch offsets). Both are coloring/scheduling
//   residuals independent of the base-pin lever. gl_func_00000000 = USO
//   placeholder (final jal 0).
#ifdef NON_MATCHING
extern int gl_func_00000000();
void snd_TriggerChannel8Cue(s32 arg0, s32 arg1, s32 arg2) {
    SndCueQueues *g = &SND_CUEQ(gSndCueQueues);
    f32 temp_f8;
    s32 temp_v0;
    s32 var_v1;

    var_v1 = g->fadeInFrames;
    if (g->mode != 4) {
        temp_v0 = g->mode;
        if (temp_v0 == 2) {
            if (arg2 == 0) {
                arg2 = 8;
            }
            if (arg2 == 1) {
                arg2 = 0xA;
            }
            if (arg2 == 3) {
                arg2 = 0xB;
            }
            if (arg2 == 4) {
                arg2 = 0xB;
            }
            if (arg2 == 5) {
                arg2 = 0xB;
            }
        }
        if ((var_v1 != 0) && (var_v1 < arg0)) {
            if (arg2 == g->cue) {
                g->holdFrames = arg1;
            } else {
                temp_f8 = g->level / 1.5f;
                var_v1 = 0;
                g->level = temp_f8;
                g->fadeInFrames = arg0;
                if (arg0 != 0) {
                    f32 num = 1.0f - temp_f8;
                    g->upStep = num / (f32) g->fadeInFrames;
                }
                g->holdFrames = arg1;
            }
        } else {
            g->fadeInFrames = arg0;
            if (arg0 != 0) {
                f32 num = 1.0f - g->level;
                g->upStep = num / (f32) g->fadeInFrames;
            }
            g->holdFrames = arg1;
        }
        if ((temp_v0 != 0) && ((arg2 != g->cue) || (var_v1 == 0)) && (g->fadeInFrames != 0)) {
            g->cue = arg2;
            gl_func_00000000(0x06000800, (s8) arg2, arg2, 4);
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_TriggerChannel8Cue);
#endif


/* snd_TickChannel8Fade (0x104, 65 insns): per-frame fade timer tick on the
 * 8-word state record at bootup.uso Data sym1448 @0x338 (addend 0; every
 * access is its own `lui at` %hi macro -- no held base anywhere): +0 flag,
 * +8 fade-in count, +0xC hold count, +0x10 float level, +0x14 floor, +0x18
 * up-step, +0x1C down-step. Gate: when the flag is clear the mode word
 * (sym1429 @0x1C0A8, D_00000000_1c0a8) must be 5, then both counts are
 * zeroed. Then one of: count down +8 while ramping +0x10 up by +0x18 clamped
 * at 1.0f; count down +0xC; ramp +0x10 down by +0x1C floored at +0x14.
 * Finally the blank (int, float) callee (sym1374 = text 0x3B290 =
 * AudioThread_QueueCmdF32, the 2DC74 callee) gets (0x01000800, level) with the level
 * reloaded through `lwc1 $f0; mfc1 a1`.
 *
 * Boundary: 0x44E14 = splat 0x307A8 is NOT in the bootup.uso Sym export table
 * but it is the target of the baked jal 0x0C011385 in snd_UpdateTimers
 * (TU-local callee, section-relative); 0x44E1C = 0x307B0 has neither an
 * export nor a jal. So the 2-word orphan `lui t6; lw t6,0(t6)` is the hoisted
 * flag read of this function scheduled above `addiu sp` (the gl_func_000307B0
 * wrap's "reset arrives in caller-set t6" residual was this head: the function
 * takes NO parameter). Merged 2026-09-09 (agent-c); the 307B0 wrap (83.3 on
 * the 63-word symbol) + .s are retired.
 *
 * Spellings that are word-exact (per-site alias externs of sym1448, the 349E0
 * alias-budget rule; each `D_307A8_x` is the same symbol, the offsets bake as
 * %lo): the head/gate, `f = acc; f += step;` (lwc1 $f0 + add.s $f0,$f0,$f4),
 * the 1.0f clamp as a single store at the join, the down-ramp as
 * store-then-conditional-restore with the floor captured in a local before
 * the subtract (target loads floor into $f2 before the down-step $f6 and
 * stores the same $f2), the level re-read through the FP local for the
 * `lwc1/mfc1` arg, frame 0x18 with only ra, no branch-likely (the delay
 * slots after `beqz v0` / `bc1f` / `jal` / `jr` are nops in the target and
 * in the build).
 *
 * RESIDUAL, 68 words vs 65 (objdiff score in the commit): (1) the zeroing
 * pair `lui at; sw zero,0xC(at); sw zero,8(at)` and (2) the down-arm load
 * pair `lui at; lwc1 $f0,0x10(at); lwc1 $f2,0x14(at)` each share ONE `lui at`
 * in the target; any same-symbol spelling of a pair becomes a held base
 * (`lui v0; addiu v0`) and distinct aliases cost a second `lui at` (+1 word
 * each) -- IDO_CODEGEN#shared-at-absolute-store-cap-66a50 (exhaustive:
 * struct / int[] / (char*)+K / comma / long long / u64 / double / 8-byte
 * struct copy, 7.1 and 5.3, -O1/-O2/-O3, -g variants). (3) the hold-count
 * load is a ugen temp in the target (`lui t8` hoisted above `beqz v0` next to
 * the up-arm's `lui at`, `lw t8,0xC(t8)`, `addiu t9,t8,-1` in the beqz delay)
 * while the test+decrement of one alias CSEs into candidate v0 (`lui v0; lw
 * v0,0xC(v0)`, +1 word); two aliases re-load. IDO 5.3 -O2 emits .text
 * identical to 7.1 here; -O1 (either) homes c/f (frame 0x20/0x28). A named
 * `c = hold` local, `if (hold) hold--;` in place, and the 1.0f constant as a
 * named local all keep (3).
 * agent-c run 177: residuals (1)/(2) are gone under NCC with the 308AC
 * file-local static block for the two pairs (65 words = target, 96.38 -> 99.46).
 * EXACT (agent-g run 202) via the IDO 7.1 NCC (C++) donor
 * src/game_libs/game_libs_ncc_307A8.cpp, spliced over this empty placeholder:
 * (3) goes with the hold-count re-read spelled `(&gSndCueQueues_307A8_i.fC)[0] - 1` (uopt
 * keeps no candidate; ugen reuses the t8 load from the fall-through test). The
 * cfe C body (96.38) is in git history before this commit. */
void snd_TickChannel8Fade(void) {
}


/* snd_SetChannel8Mode -- EXACT (run 136) via an IDO 7.1 NCC (C++) donor:
 * src/game_libs/game_libs_ncc_308AC.cpp, REPLACE_FUNC_BODY-spliced over this
 * placeholder. Absorbs the old gl_func_000308C8 (the 7-word head + 55-word body
 * are one function; 0x308C8 is neither exported nor called). The state block is
 * module-local static data (see the donor's comment for the as1 `lui at` rule). */
void snd_SetChannel8Mode(int mode) {
}

void snd_Stub_309A4(void) {
}

/* snd_SetLevelRampTarget (0x74, 29 insns): mode selector -> record init.
 * bootup.uso Sym exports section offset 0x45018 = splat 0x309AC (ROM 0xE15A84 -
 * 0xDD0A6C; sym81, jal'd from TextReloc @0x1D4/@0x1E4/@0x45978); 0x45020 =
 * 0x309B4 is NOT exported. The 2-word orphan `lui t6; lw t6,0x10(t6)` was the
 * hoisted first statement (the `cur` read scheduled above `addiu sp`), not a
 * splat-missplit "base pointer for the successor". Merged; the gl_func_000309B4
 * wrap (73.7) + .s are retired.
 *
 * Record = Data sym1443 @0x1C0C0 (addend 0 on all three sites; the +0x10 is
 * baked in the lw/sw immediates -> own zero extern D_00000000_1c0c0). The head
 * read and the `&rec` call arg share one call-free stretch, so the read goes
 * through the per-site alias D_309AC_a (IDO_CODEGEN#alias-budget-call-free-
 * same-symbol-pair-349e0); the post-call store is call-separated and folds under
 * its own `lui at` by itself. Callee = text-base (sym3) R_MIPS_26 with 0x46314
 * baked = splat 0x31CA8 = snd_RampInit (rec[0] = p, rec[2] = 30,
 * rec[3] = 0) -> gl_ref_00046314 (call-side gl_ref rule); the third arg 30 is
 * the `li a2,30` hoisted into the beqz delay.
 *
 * Only lever: the selector is a `switch` with the arms in the order
 * 2 / 1 / 0+default -- that is the target's test chain (beqz a0 -> the LAST
 * arm, `beq a0,at` 1, `bnel a0,at` 2 with `a1 = 0` in the likely delay) and
 * arm layout (70, 30, 0). An if/else chain re-tests on the a3 copy and lays
 * the arms out in source order (+2 words); a `p = 0; switch` with two cases
 * gives beql. The `or a3,a0` copy + jal-delay `sw a3,0x18(sp)` spill to the
 * a0 home + `lw a3` reload come out of the plain shape (no do-while lever
 * needed at this size). BYTE-EXACT 29/29 standalone on the third variant
 * (agent-c 2026-09-09). */
extern int D_00000000_1c0c0;
extern int D_309AC_a;
extern int gl_ref_00046314();
#ifdef PORT /* one object for the bytes these tokens share, so gcc keeps the order (scripts/port-alias-audit.py, plan 18.7) */
extern char port_bootup_data[];
#define D_00000000_1c0c0 (*(__typeof__(D_00000000_1c0c0) *)(port_bootup_data + 0x1C0C0))
#define D_309AC_a (*(__typeof__(D_309AC_a) *)(port_bootup_data + 0x1C0C0))
#endif
void snd_SetLevelRampTarget(int sel) {
    int p;
    if (sel != ((SndLevelRamp *)&D_309AC_a)->mode) {
        switch (sel) {
            case 2:  p = 70; break;
            case 1:  p = 30; break;
            case 0:
            default: p = 0;  break;
        }
        gl_ref_00046314(&D_00000000_1c0c0, p, 30);
        ((SndLevelRamp *)&D_00000000_1c0c0)->mode = sel;
    }
}
#ifdef PORT
#undef D_00000000_1c0c0
#undef D_309AC_a
#endif

// snd_StartPlayer2Seq — STRUCTURAL PASS (0xD4 / 53 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A two-arg registration + state-conditional sequencer.
//
//   void snd_StartPlayer2Seq(int a, int b) {
//     callback0();                            // jal 0 (USO callback)
//     *(int*)&D_0_slotA = a;                  // register both args
//     callback(0xF);
//     *(int*)&D_0_slotB = b;
//     if (*(int*)&D_0_state != 4) return;     // state gate (bnel)
//     if (a < 5) {
//       callback(*ptr + 0x29);
//     } else {
//       callback(*ptr + 0x04);
//       callback(0xE);
//     }
//     if (b < 5) { ... callback(*(int*)&D_0_x) ... }
//     ...
//   }
//
// Struct-typing reference: a dual-argument registration + dispatch
//   leaf. It first runs a USO-relocated callback (jal 0 → resolved
//   at load), records both incoming args into global slots based at
//   &D_0, then reads a global STATE word and — only when that state
//   == 4 — performs threshold tests (each saved arg compared < 5 vs
//   >= 5, via branch-likely bnel) to choose which USO callbacks to
//   issue, with mode codes 0xF / 0xE and pointer-relative values
//   (*p + 0x29 / *p + 0x04). A state-gated registration/command-
//   submission node of the game_libs object subsystem (companion to
//   the gl_func_000309B4 selector-recorder; both stash into the
//   &D_0 global record and feed the snd_dispatchEvent interpreter).
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks + &D_0
//   global state gate + branch-likely thresholds — byte-match
//   needs USO mnemonic disasm + reloc-pad jal infra. Real-C
//   STRUCTURAL body below per the analysis. Byte-match deferred.
//   Name pre-checked: no extern reuse.
// BASE-PIN DIAGNOSED (agent-b 2026-06-21): base-pin lever reproduces the
//   structure (call;store-arg0;call(0xF)[store-arg1 in delay]; gate; two
//   threshold branches), but the byte-match is BLOCKED by SINGLE-SYMBOL
//   COLLAPSE, not coloring: the target references FOUR distinct module
//   globals (the two stored slots, the gate word, and the held `p` base in
//   v1) that ALL disassemble as D_0+0 because splat exposes only one extern
//   `D_00000000`. With one symbol IDO CSEs/dead-store-eliminates them into a
//   single base, so the two distinct stores and the separate v1 base can't
//   be reproduced. Needs the USO data symbols split out (infra), then the
//   held-pointer lever lands it. Faithful structural body below per m2c.
#ifdef NON_MATCHING
extern int gl_func_00000000();
void snd_StartPlayer2Seq(s32 arg0, s32 arg1) {
    char *g = (char *)&D_00000000;
    s32 temp_v0;

    gl_func_00000000();
    *(s32 *)(g + 0) = arg0;
    gl_func_00000000(0xF);
    *(s32 *)(g + 0) = arg1;
    temp_v0 = *(s32 *)(g + 0);
    if ((temp_v0 == 0) || (temp_v0 == 4)) {
        if (arg0 >= 5) {
            gl_func_00000000(*(s32 *)(g + 0) + 0x29);
        } else {
            gl_func_00000000(*(s32 *)(g + 0) + 4);
        }
        gl_func_00000000(0xE);
        if (arg1 >= 5) {
            gl_func_00000000(*(s32 *)(g + 0) + 0x29);
            return;
        }
        gl_func_00000000(*(s32 *)(g + 0) + 4);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_StartPlayer2Seq);
#endif

// snd_HandleSeqEvent_30AF4 — STRUCTURAL PASS (0x840 / 528 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr $ra)
// with one internal computed jump. A MAJOR SUBSYSTEM CONSTRUCTOR /
// top-level initializer — the biggest node decoded in this vein.
//
//   void snd_HandleSeqEvent_30AF4(void *a, void *b, void *c) {
//     if (*(int*)&D_0 != 1) fixed_init_0743(); // one-time guard
//     void *blk = alloc(0x45010);              // large arena
//                                              //  (lui 4; +0x5010)
//     *(void**)&D_0_arena = blk;
//     // zero a long run of fields: blk[0], blk[4], blk[8],
//     //   blk[0x14], blk[0x18], ... (many sw $zero stores)
//     // then fan out to ~60 FIXED intra-USO sub-initializers
//     //   (0x0C010743 / 0107B5 / 0107C3 / 0107D1 / 0108D9 /
//     //    0113C6 / 011834 ...) interleaved with ~43 USO-
//     //   relocated callbacks (jal 0), plus heavy FP setup
//     //   (74 lwc1 / 42 swc1) seeding default transforms.
//     // a computed jump dispatches a sub-mode during setup.
//   }
//
// Struct-typing reference: this is the TOP-LEVEL CONSTRUCTOR of the
//   game_libs object subsystem — the routine that builds every
//   structure the rest of this vein operates on. Observed:
//   - a one-time init guard on the global state word at &D_0
//     (== 1 ? skip the bootstrap : run fixed_init at 0x010743).
//   - a single large arena allocation of 0x45010 bytes (encoded
//     `lui $a1,4 ; addiu $a1,$a1,0x5010`), stored back into a
//     global slot based at &D_0; other size args seen
//     (0x...5F78, 0x...000A) feed secondary allocations.
//   - a long zero-init sweep of the freshly allocated record's
//     fields, then ~60 FIXED intra-USO sub-initializer calls
//     (many distinct targets) + ~43 USO-relocated callbacks
//     (jal 0 → resolved at load), with one computed jump
//     selecting a setup sub-mode.
//   - extensive FP field seeding (74 lwc1 / 42 swc1): default
//     matrices / ramps / thresholds for the object.
//   It is the producer for the consumers documented across this
//   vein: the snd_dispatchEvent command interpreter, the
//   gl_func_0002F584/0002F72C quantizer/table-apply leaves, the
//   canned-sequence and multi-bank emitters, and the
//   gl_func_000307B0 per-frame timer all run against the record
//   this function allocates and wires up.
// Caps (INFRA-BLOCKED, 2026-06-21 agent-e re-analysis from raw target
//   words): 0x840 / 528-word raw-word USO graphics-MODE setup routine.
//   CORRECTED FACTS vs the old header: this is NOT FP-heavy — only ONE
//   lwc1/swc1 pair (@0x60C/0x620); the bulk is integer command-word
//   emits (0xFB/0xF8/0x83010000/0x46010000/0x81000F00/0x81001300 RDP/RSP
//   command words) and base-0 global state traffic. Three computed jumps:
//   switch-1 (a0<14 @0xD8, jtbl 0x1874), switch-2 (a0copy<12 @0x64C,
//   jtbl 0x18B0), switch-3 (v0<8 @0x6CC, jtbl 0x18E0).
//   WHY BYTE-LANDING IS BLOCKED (two independent infra caps):
//   (1) BASE-PIN: the target recomputes a fresh base for ~61 distinct
//       base-0 globals (`lui REG,0x0 [; addiu REG,REG,0]` per access);
//       with one &D_00000000 placeholder IDO CSEs the base into a saved
//       reg, so neither the per-access lui count NOR the instruction
//       count can match. 8 of these are a command-buffer struct
//       (`sw id,0(cmd); emit(cmd.byte3)` @ 0x134/0x2D0/0x420/0x444/
//       0x4A0/0x4F0/0x568/0x588).
//   (2) FIXED INTRA-USO JALS: 0x41D0C/0x42364/0x460D0/0x41ED4/0x41F0C/
//       0x41F44/0x44F18 bake their absolute offset into the jal word
//       (non-reloc 0x0C0108D9-style), requiring symbols defined at those
//       exact USO offsets — no such named symbols exist to pin them.
//   The NM body below is a hand-traced STRUCTURAL reconstruction: correct
//   frame (-0x38), prologue, init-guard, arena alloc, zero-sweep, and all
//   three switches with correct selectors / case structure / call-arg
//   shapes. Decode progress = structure; bytes = infra-blocked.
//   Name pre-checked: no extern reuse.
#ifdef NON_MATCHING
/* PASS-4 2026-06-22 (agent-d): PROVEN-UNREPRODUCIBLE byte-land. The function
 * is NON_MATCHING permanently — not by laziness but by a structural IDO codegen
 * limit empirically demonstrated below.
 *
 * STRUCTURE (hand-traced from raw target words, region-by-region; frame -0x38):
 * a graphics-MODE setup routine. Prologue + one-time init guard on base-0 state
 * word; arena alloc; field zero-sweep; then THREE base-0 external jumptable
 * dispatches:
 *   switch1: `sltiu at,mode,14; lui at,0x0; addu at,at,mode<<2; lw t0,0x1874(at);
 *            jr t0`  (14 cases @ +0xC8)
 *   switch2: `sltiu at,sel,12;  ... lw t2,0x18B0(at); jr t2`  (12 cases @ +0x630)
 *   switch3: `sltiu at,v0,8;    ... lw t4,0x18E0(at); jr t4`  (8  cases @ +0x6BC)
 * Command words 0xFB000000/0xF8000000/0x83010000/0x46010000/0x81000F00/
 * 0x81001300 are RDP/RSP command words handed to the relocated emitter (jal 0).
 *
 * WHY BYTE-LANDING IS STRUCTURALLY IMPOSSIBLE (empirically proven 2026-06-22):
 * The expected .o has ZERO relocations AND ZERO .rodata section (verified:
 * `readelf -S expected/.../game_libs_post.c.o` shows no .rodata/.rel*). All
 * three dispatches read their jumptable from an EXTERNAL base-0 address at a
 * FIXED offset — `lui REG,0x0; addu REG,REG,idx<<2; lw REG,0x18xx(REG); jr REG`
 * — i.e. the case-target table lives in the USO's data segment (resolved at
 * load), NOT in this object. A compiled IDO `switch` ALWAYS emits the jumptable
 * into a LOCAL `.rodata` section and references it via R_MIPS_HI16/LO16 relocs
 * (confirmed with a minimal 8-case switch: IDO 7.1 -O2 emits a 0x20 .rodata
 * table + .rel.text + .rel.rodata, load = `lui at,%hi(.rodata); lw,%lo(.rodata)`).
 * No C construct makes IDO read switch targets from an external global array at
 * a literal offset, and asm-processor's reloc-blinding can zero a reloc but can
 * neither delete the emitted .rodata section nor turn a local-table reference
 * into an external base-0 read. => the three jr-table words can never match the
 * target's external-data form. Permanent INCLUDE_ASM cap (same class as the
 * sibling RaceProcess_handleInput switch2/switch4 note).
 *
 * (Note: the OLD "base-pin" / "fixed intra-USO jal" caps cited in prior passes
 * are NOT the blocker — distinct `D_xxx = 0` externs defeat IDO's base CSE, and
 * the fixed jals build literally from INCLUDE_ASM. The external-data jumptable
 * is the sole, structural blocker.)
 *
 * The body below is a faithful structural reconstruction (control flow, call-arg
 * shapes, field accesses) for decode-progress only; bytes are blocked above. */
/* PASS-5 2026-08-22 (agent-g): DECODE-CORRECTED REWORK exploiting the 3AC5C
 * reloc-free-expected finding (docs/IDO_CODEGEN.md#relocfree-external-jumptable-
 * switch-3ac5c). game_libs_post.c.o expected is ENTIRELY reloc-free, so every
 * lui 0x0 / addiu 0 / baked-offset / jal word sits at a reloc site in OUR build
 * and objdiff scores it matched — the "external USO jumptable" verdict above is
 * NOT a %-cap here. Bare switches regenerate all three sltiu+sll+jr dispatch
 * heads. Full instruction-level re-decode from expected .o @0x140e4 (0x840):
 * switch1 has TWELVE distinct case bodies (prior body had 5, with an invented
 * shared 4..13 tail) laid out in stream order as cases 0..11 (+12/13 labels for
 * the sltiu-14 bound; case->body mapping lives only in the runtime-relocated
 * table, .text-invariant); switch2 cases 0/9/10/11 with 1..8 defaulted (bound
 * 12); switch3 = 8 emit codes 1F/1B/1D/19/1E/1C/1A/18. Distinct D_30AF4_* externs
 * defeat base-CSE (one per base-0 global); gl_cmd_30AF4 is the shared command
 * word whose byte 3 feeds the emitter (sw 0(a2) / lbu 3(a2) pairs); gl_state_
 * 30AF4 is the 7-word state struct (prev=f0 swap, zero sweep, fC=256, f14
 * float seed from D_30AF4_flt). K&R def homes all three args (a2 homed though
 * unused). */
/* PASS-6 2026-10-15 (agent-c run 66): 84.8 -> 91.5. (1) switch2 had compiled
 * to a compare ladder (only 4 real labels): explicit `case 1..8: break;` labels
 * restore the sltiu-12 jump table (+2.3). (2) case-6 sub dispatch is a
 * `switch (sub)` with `case 3: default:` sharing one body (target: beq 3 and the
 * fall-out b both go to +0x394), case 11 likewise a 2-label switch (not if/else).
 * (3) case 5 through a block-local `s32 *cp = &gl_cmd_30AF4` holds the a2 base
 * for load+stores+lbu 3. (4) `if ((D_30AF4_s = sub) == 2)` = single sub load.
 * Residual: case 5 constants 13/14/16 sit in a0/v1 webs in the target (beql
 * a0,v0 / bnel v1,v0 with the 16 reassign in the likely slot); every spelling
 * (named c13/c14 at block or fn scope, decl order, operand order) is const-
 * propagated to `at` immediates here; same for the case-6 a0=13 hoisted into
 * the sub-switch beq delay slots. Case 4 loads sub once (t9, copy v0) where ours
 * reloads it per use; making sv a real register (volatile read) makes uopt
 * rewrite sv==6 / sv==0 as (sv+4)==10 / ==4 (-1.5). Pre-switch `lui v0;addiu
 * v0` (&gl_state for case-6 `sw 256,12(v0)`) still sinks into the case. */
extern int gl_func_00041D0C();
extern int gl_func_00042364();
extern int gl_func_000460D0();
extern int gl_func_00041ED4();
extern int gl_func_00041F0C();
extern int gl_func_00041F44();
extern int gl_func_00044F18();
extern int gl_func_emit();     /* the `jal 0x0` relocated command emitter */

typedef struct {
    s32 f0, f4, f8, fC, f10, f14, f18;
} GlState30AF4;

extern GlState30AF4 gl_state_30AF4;
/* agent-g run 226: gl_cmd / D_l / D_r are u32 -- the case-5 14 and the 16 (cases 5/8) are
 * unsigned constant webs coloured into v1 (target beq v1 / bnel v1 / sw v1); 97.0 -> 97.8,
 * 2116 -> 2112 bytes = target length. */
extern u32 gl_cmd_30AF4;
extern s32 D_30AF4_b, D_30AF4_c, D_30AF4_d, D_30AF4_e;
extern s32 D_30AF4_f, D_30AF4_g, D_30AF4_h, D_30AF4_i, D_30AF4_j, D_30AF4_k;
extern u32 D_30AF4_l;
extern s32 D_30AF4_m, D_30AF4_n, D_30AF4_o, D_30AF4_p, D_30AF4_q;
extern u32 D_30AF4_r;
extern s32 D_30AF4_s, D_30AF4_t, D_30AF4_v, D_30AF4_w, D_30AF4_x;
extern f32 D_30AF4_flt;
extern char gl_data_30AF4_45010, gl_data_30AF4_45F78;  /* baked arena addresses (lui/addiu absolute) */

#ifdef PORT
/* the command word's low byte: byte 3 on the cartridge (big-endian), byte 0 on the host.  The
 * word (bootup Data 0x1C0AC) is typed u32 in port/gen/blob_types.tsv (plan 18.1). */
#define CMD_B3 ((u8)gl_cmd_30AF4)
#else
#define CMD_B3 (((u8 *)&gl_cmd_30AF4)[3])
#endif

extern void gl_func_emit_30AF4v();
extern void gl_func_00030AF4_44F18v(); /* void-result alias of gl_func_00044F18 for 30AF4's never-read calls */
extern void gl_func_00030AF4_42364v(); /* void-result alias of gl_func_00042364 (case-9 call, result never read) */
extern void gl_func_00030AF4_460D0v(); /* void-result alias of gl_func_000460D0 (result never read; an int result defines v0 in the hoist's block) */
void snd_HandleSeqEvent_30AF4(mode, sub, arg2)
s32 mode; /* agent-g run 288: s32 (stored to the s32 gl_state.f0; only == / != tests and the two switches read it):
           * the switch-1 jump index then takes a fresh ugen temp (target `sll t0,t9,2`) -> 100.0 */
u32 sub;
s32 arg2;
{
    s32 flag;        /* sp+52 */
    s32 wv;          /* a3, spill sp+48 : trailing emit arg (523/21/20/22/256) */
    s32 prev;        /* sp+44 : old value of gl_state_30AF4.f0 */
    s32 w;           /* sp+40 : emit-arg value carried across calls (35/60) */
    s32 sv;          /* sp+36 : int-cast &gl_state base (case 9), then the case-4 h / case-10 sub copies */
    /* agent-g run 225: the target's sp+28 is a SPILL slot (mode loaded once into t9, `sw t9,28(sp)`
     * across the calls, three reloads for the second switch). A function that spills keeps every cfe
     * local's home, so the target has only these five locals: the old volatile modeSel / pads and the
     * g / m / c / sv / c13 / c14 / cp scratch locals are gone (direct global reads; sub forwarded
     * through the D_30AF4_h store). Frame 0x38, spill and all homes on target. */

    flag = 0;
    if (gl_state_30AF4.f0 == 1) {
        gl_func_00041D0C();
    }
    gl_func_emit_30AF4v(0xFB000000, &gl_data_30AF4_45010);
    prev = gl_state_30AF4.f0;
    gl_state_30AF4.f0 = mode;
    gl_func_emit(0);
    gl_func_emit_30AF4v(1);
    D_30AF4_b = 0;
    D_30AF4_c = 0;
    D_30AF4_d = 0;
    D_30AF4_e = 0;
    gl_state_30AF4.f4 = 0;
    gl_state_30AF4.f8 = 0;
    gl_state_30AF4.f14 = 0;
    gl_state_30AF4.f0 = 0;
    gl_state_30AF4.f18 = 0;
    gl_func_emit();
    gl_func_00030AF4_460D0v(); /* agent-g run 287: void alias (result never read): the int result forbade v0 to the pre-switch hoist */

    sv = (s32)&gl_state_30AF4 + 0 * (int)(flag); /* agent-g run 286: folded use of flag (0 here) makes the cast a
                                                  * uadd CSE, not the bare ucvt with its reserved spill word: the
                                                  * mode-selector spill moves 24 -> 28 like the target (98.790 -> 98.797) */
    if (sv) {} /* agent-g run 287: code-free use keeps the base a variable LR: the target's pre-switch `lui; addiu` hoist */
    switch (mode) {                     /* switch 1 @0xC0: sltiu 14, jtbl +0x1874 */
    case 1:                             /* body A @0xE0 */
        gl_func_00042364(1);
        flag = 1;
        break;
    case 0:                             /* body B @0xF4 */
        D_30AF4_f = 0;
        gl_func_00042364(0);
        gl_func_emit(2);
        flag = 1;
        break;
    case 2:                             /* body C @0x118 */
        gl_func_00042364(2);
        gl_cmd_30AF4 = 16; /* agent-g run 288: plain constant (the run-207 `+ 0 * prev` fold kept 16 inside a uadd,
                            * a ugen ring temp; plain, it joins the coloured {16} constant LR of cases 5 / 8: target v1) */
        gl_func_emit(CMD_B3);
        flag = 1;
        break;
    case 3:                             /* body D @0x144 */
        if (prev != 0) {
            gl_func_00042364(5);
            flag = 1;
        }
        gl_func_emit(3);
        break;
    case 4:                             /* body E @0x170 */
        if (prev == 0) {
            D_30AF4_g = 12;
            break;
        }
        if (prev == 3) {
            for (;;) {
                if (gl_func_emit(2, 14, 0) < 100) {
                    break;
                }
                gl_func_emit();
            }
        }
        /* agent-g run 285: folded counted uses in case 4 (zdbug:5 led): `+ 0 * (int)(flag)` on the D_h store
         * drops the &D_h address LR (target `lui at; sw t9,%lo`), six folded sv uses at the `sv == 0` test lift
         * sv's case-4 LR (adjsave 0.67 -> 2.67) over the promoted D_h load LR so it takes v0 (`or v0,t9`), two
         * folded D_30AF4_i uses lift the D_i LR back to v1 */
        D_30AF4_h = sub + 0 * (int)(flag);
        sv = D_30AF4_h; /* agent-g run 259: the case-4 copy held in sv (written before the switch, read only in case 9 / here / case 10) instead of a sixth local hv: 97.862 -> 97.869 */
        gl_cmd_30AF4 = D_30AF4_h + 4; if (1) {}
        if (D_30AF4_i != 0 && D_30AF4_h == 6) {
            gl_cmd_30AF4 = 7 + 0 * (int)(D_30AF4_i + D_30AF4_i);
        }
        if (D_30AF4_i == 4) {
            gl_func_00042364(4);
            gl_cmd_30AF4 = D_30AF4_j + 18; if (1) {}
        } else if (sv + 0 * (int)(sv + sv + sv + sv + sv + sv) == 0) {
            gl_func_00042364(6);
        } else {
            gl_func_00042364(3);
        }
        flag = 1;
        D_30AF4_k = 14;
        break;
    case 7:                             /* body F @0x268 */
        if (gl_cmd_30AF4 == 13) {
            break;
        }
        if (gl_cmd_30AF4 == 15) {
            break;
        }
        if (gl_cmd_30AF4 == 14) {
            break;
        }
        if (prev == 8) {
            break;
        }
        if (D_30AF4_l == 14) {
            gl_cmd_30AF4 = 14;
        } else if (D_30AF4_l == 16) { /* agent-g run 285: == 16 arm first (target `bnel v1,v0` to the 13 store, fall-through 16; was `!= 16` -> beql): 98.648 -> 98.790 */
            gl_cmd_30AF4 = 16;
        } else {
            gl_cmd_30AF4 = 13;
        }
        gl_func_emit(CMD_B3);
        break;
    case 5:                             /* body G @0x2DC */
        {
        w = 35;
        if (sv) {} /* agent-g run 287: two counted code-free uses of the hoist LR lift it over the D_30AF4_m load LR: hoist takes v0, D_m v1 */
        if (D_30AF4_m == 4) {
            gl_cmd_30AF4 = 13; /* agent-g run 286: the run-259 `+ 0 * (int)(sub)` fold dropped (it only compensated the case-9 ring; with case 9 fixed the 13 sits in a0 like the target) */
            wv = 523 + 0 * (int)(sub); /* agent-g run 259: second pass: 98.021 -> 98.078 */
        } else {
            switch (sub) {
            case 0:
                wv = 21;
                if (D_30AF4_m != 0) {
                    *(s32 *)&gl_cmd_30AF4 = 14;
                }
                break;
            case 1:
                gl_cmd_30AF4 = 13;
                wv = 20;
                break;
            case 2:
                gl_cmd_30AF4 = 13;
                wv = 22;
                w = 60;
                break;
            case 3:
            default:
                *(s32 *)&gl_cmd_30AF4 = 14; /* agent-g run 226: int-typed 14 (temp per store) vs the case-5 u32 14 web (v1) */
                wv = 256;
                break;
            }
        }
        D_30AF4_n = gl_cmd_30AF4 + 0 * (int)(sv); /* agent-g run 285: folded use of sv (still &gl_state on this path); agent-g run 288: back to one fold (the run-287 second fold only compensated the case-9 ring; with one fold the hoist takes v0, D_m v1, 13 a0 like the target) */
        if (sv) {}
        if (D_30AF4_m == 0 && sub == 0) {
            ((GlState30AF4 *)sv)->fC = 256; /* agent-g run 285: through sv (== &gl_state here: set before the switch, reassigned only in cases 4 / 10): with the four folds above 98.485 -> 98.648, same length.
             * agent-g run 287: the target's pre-switch `lui v0` hoist is now present (pre-switch `if (sv) {}`) and coloured v0
             * (void 460D0 alias + the two case-6 `if (sv) {}`) */
            gl_func_emit(0x83010000, 2000);
            D_30AF4_o = 14;
        } else if (D_30AF4_p == 1) {
            gl_func_emit(0x46010000, 0);
            gl_func_emit(CMD_B3, w + 10);
        } else {
            gl_func_emit(0x83010000, 80);
            gl_func_emit(CMD_B3, w);
        }
        gl_func_emit(wv);
        }
        break;
    case 6:                             /* body H @0x464 */
        D_30AF4_q = 14;
        break;
    case 8:                             /* body I @0x474 */
        if (gl_cmd_30AF4 != 15) {
            gl_cmd_30AF4 = 16;
            D_30AF4_r = 16;
            gl_func_emit(CMD_B3);
        }
        break;
    case 10:                             /* body J @0x4AC */
        gl_func_00030AF4_42364v(3); /* agent-g run 286: void alias of gl_func_00042364 (result never read): frees v0 for sv */
        /* agent-g run 286: sv re-set to &gl_state and kept a variable by the code-free test (target `lui v0; addiu v0`
         * after the call = this def, coloured v0); the store and the == 1 test go through the global (the test reads
         * back the value just stored = sub), so sub stays a ugen temp like the target's t9 */
        sv = (u32)&gl_state_30AF4;
        if (sv) {}
        *(s32 *)sv = sub; /* agent-g run 287: store + read-back through sv (with the pre-switch hoist the global
                           * spelling above loses the v0 base) */
        if (*(u32 *)sv == 1) { /* agent-g run 288: the read-back as u32 (same word, well-defined) is a no-code cvt
                                * of the forwarded sub: sub stays a ugen ring temp (target t9) and the cvt takes
                                * the second ring slot (t0), so cases 9-11 + the tail realign: 99.555 -> 99.905 */
            gl_cmd_30AF4 = 5;
        } else {
            gl_cmd_30AF4 = 17;
        }
        gl_func_emit(CMD_B3, 35);
        flag = 1;
        break;
    case 11:                            /* body K @0x508 */
        gl_func_00042364(7);
        gl_cmd_30AF4 = 18;
        gl_func_emit(0x81000F00, 0);
        sv = sub; /* agent-g run 225: through the named copy (target lui at; sw %lo direct store, then bne on the same t5) */
        D_30AF4_s = sv;
        if (sv == 2) {
            gl_func_emit(0x81001300, 0);
        }
        gl_func_emit(CMD_B3);
        flag = 1;
        break;
    case 13:                            /* body L @0x578 */
        gl_cmd_30AF4 = 19;
        gl_func_emit(CMD_B3, 80);
        break;
    case 9:
    case 12:
        break;
    }

    if (flag == 1) {
        gl_func_00041ED4();
        gl_func_emit();
        gl_func_00041F0C();
        gl_func_00041F44();
        if (mode != 4) {
            gl_func_emit(0, 0);
        }
    }

    sv = (u32)&gl_state_30AF4; /* agent-g run 287: target materialises &gl_state before the D_t test (lui; beq; addiu) */
    if (D_30AF4_t != 5) {
        gl_func_00030AF4_44F18v(0); /* agent-g run 285: void alias of gl_func_00044F18 (result never read) */
    } else {
        *(f32 *)&((GlState30AF4 *)sv)->f14 = 0.1f; /* agent-g run 288: a literal, not the extern D_30AF4_flt: bootup.uso
                                                    * RoData 0x18AC (ROM 0xD9FE44 + 0x18AC) = 0x3DCCCCCD = 0.1f sits between
                                                    * the switch-1 (0x1874) and switch-2 (0x18B0) jump tables = IDO's in-order
                                                    * literal + jtbl emission */
        gl_func_emit(0, 100, ((GlState30AF4 *)sv)->f4);
        D_30AF4_v = 4;
    }

    switch (mode) {                  /* switch 2 @0x634: sltiu 12, jtbl +0x18B0 */
    case 4:                             /* @0x654 */
        if (prev == 0) {
            break;
        }
        if (D_30AF4_w == 1) {
            gl_func_00030AF4_44F18v(1);
        } else if (D_30AF4_w == 0) { /* agent-g run 205 decode: the == 1 arm branches past this test (`b +0x6a0` after the reload) */
            gl_func_00030AF4_44F18v(2);
        }
        if (D_30AF4_x == 1 || D_30AF4_x == 3) {
            /* agent-g run 285 (kit CCCXLVII lever a): the eight switch-3 emits never read their
             * result, so they call through the void alias gl_func_emit_30AF4v (an int result
             * defines v0 inside the D_30AF4_w range); with the void 44F18 sites: 98.078 -> 98.485 */
            switch (D_30AF4_w) {                /* switch 3 @0x6BC: sltiu 8, jtbl +0x18E0 */
            case 0:
                gl_func_emit_30AF4v(0x1F);
                break;
            case 1:
                gl_func_emit_30AF4v(0x1B);
                break;
            case 2:
                gl_func_emit_30AF4v(0x1D);
                break;
            case 3:
                gl_func_emit_30AF4v(0x19);
                break;
            case 4:
                gl_func_emit_30AF4v(0x1E);
                break;
            case 5:
                gl_func_emit_30AF4v(0x1C);
                break;
            case 6:
                gl_func_emit_30AF4v(0x1A);
                break;
            case 7:
                gl_func_emit_30AF4v(0x18);
                break;
            }
        }
        if (D_30AF4_w == 8) {
            gl_func_emit(0xBC);
        }
        break;
    case 0: case 2: case 5: case 7: case 8: case 9: case 10: case 11:
        break;
    case 1:                             /* @0x790 */
        gl_func_emit(0xF8000000, 0);
        gl_func_emit(0xA3);
        break;
    case 3:                            /* @0x7AC */
        gl_func_emit(0xF8000000, 0);
        gl_func_emit(0, 0x3E99999A, 0);
        break;
    case 6:                            /* @0x7D4 */
        switch (sub) {
        case 0:
            gl_func_emit(14);
            break;
        case 1:
            gl_func_emit(15);
            break;
        }
        break;
    }

    gl_func_emit(0xFB000000, 0);
    gl_func_emit(0);
    gl_func_emit(0xFB000000, &gl_data_30AF4_45F78);
}
#undef CMD_B3
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_HandleSeqEvent_30AF4);
#endif

/* snd_HandleSeqEnd: stepped cue driver (0x1EC / 123 words). Clears/sets up
 * via cross-USO calls, then switch (step word) over -1..13 (arms 0, 3, 4, 5,
 * 7, 10-12 issue 0x83010000-bank cue calls / the baked jal 0x44F18) and
 * switch (a) over -1..9 (a == 6 sets *(&D + 0xC) = 256).
 * WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO 7.1
 * -O2 donor unit game_libs_o2_31334.c (123/123 word-exact); the splice
 * renames the two switches' donor-local .rodata jumptable reloc to
 * snd_HandleSeqEnd_rodata (pinned to the USO tables at +0x1900 / +0x193C).
 * The old wrap's "a+1 switch" / two-arg (0xFF, 0) call were decode errors
 * (see the donor header). Body below is a placeholder for the splice. */
void snd_HandleSeqEnd(int a, int b, int c) {
    volatile int ret = a;
}

extern int gl_func_00000000();
#ifdef PORT /* K&R pass-through parameters (plan 18.9) */
int snd_AddSoundHeap(int kr_a0, int kr_a1) {
#else
int snd_AddSoundHeap() {
#endif
    return CALL(AudioThread_InitExternalPool)(KR_ARG0(kr_a0) KR_ARG(kr_a1));
}

extern int gl_func_00000000();
int snd_RemoveSoundHeap() {
    return CALL(AudioThread_ResetExternalPool)();
}

/* snd_PreNMI: 8-insn (0x20) bare wrapper — calls gl_func_0() with
 * no args and no return-value use. Original splat bundle was 0x68 with
 * 2 jr-ras + R-type stolen-prologue tail; split-fragments separated
 * snd_InitCueQueues (0x44 array-init loop, NM-wrapped below). */
void snd_PreNMI(void) {
    CALL(AudioThread_PreNMIInternal)();
}

/* snd_InitCueQueues: 15-insn (0x3C) array-init loop. Sets per-record
 * fields in &D+0x368[0..1] (2 records of 0x64 stride). LANDED fuzzy=100.
 * The 2-insn stolen-prologue tail at 0x315BC-0x315C0 (R-type donation to
 * successor gl_func_000315C4: sll/subu = a0*3) was historically absorbed
 * via SUFFIX_BYTES recipe — REMOVED 2026-05-23 as match-faking. Those
 * 2 insns are now tracked as separate symbols (function size 0x3C, not
 * the previously-documented 0x44). */
void snd_InitCueQueues(void) {
    int i;
    SndCueQueue *base = SND_CUEQ_AT_BASE(D_00000000).queue;
    for (i = 0; i != 2; i++) {
        SndCueQueue *q = &base[i];
        q->cue = i;
        q->wr = 0;
        q->rd = 0;
        q->timer = 0;
        q->unk4C = 0;
        q->pending = 0;
    }
}

/* snd_RequestCue: array-element-call helper. Indexes &gl_ref_00000368
 * by a0 * 100 (record stride) and calls helper at 0x045DC0 with (ptr, 1, a1, 0x7F). */
extern int gl_ref_00045DC0();
extern char gl_ref_00000368;

/* snd_RequestCue (cross-TU orphan merge, MATCHED 2026-05-31): the orphan
 * (sll t7,a0,2; subu t7,t7,a0 = a0*3) was in game_libs.c; merged into the body .s.
 * Cracked the "hoist-breaks-reuse" cap by writing the stride as `a0 * 100` and letting
 * IDO strength-reduce it — that emits the single-$t7 reuse chain (a0*3->24->25->100)
 * hoisted above the prologue. Hand-expanded shift chains (`t<<=2; t-=a0; ...`) break
 * to fresh $t8/$t9 pseudos (96.8%). See docs/IDO_CODEGEN.md#strength-reduce-multiply. */
void snd_RequestCue(int a0, int a1) {
    gl_ref_00045DC0((SndCueQueue *)&gl_ref_00000368 + a0, 1, a1, 0x7F); /* queue[a0] */
}

/* snd_SoundObjRequestCue: full decode 2026-05-31 (was 33.8% stub). Gated on D[0]==4,
 * dispatches on b21/b22 to compute `val`, then writes *(short*)(ptr+0x62)=val and
 * calls gl_ref_00045DC0(ptr, 1, (val<<6)+a1, 0x7F) where ptr=&gl_ref_00000368 +
 * b21*100 (same strength-reduced index as sibling snd_RequestCue). The
 * inner g-recheck (D[0]==1/2/3/5) is logically dead after the ==4 gate but the
 * target reloads g from memory so IDO can't fold it (cf. edd_EditorsProcess_ctor_0000025C). */
/* RUN 107 (agent-c, unsorted-chain scan): 78.3 -> 87.7. The two reads of the
 * zero-page word are separate externs (separate lui/lw, no CSE, no volatile)
 * and the index reuses b21 (`b21 = 1`). Residual: the target loads b22 into
 * v0 before b21 and keeps b21 in v1 through the g-check block; the build
 * holds b21 in a2 and copies it to v1 at the merge. */
#ifdef NON_MATCHING
extern char gl_ref_00000368;
extern int D_31608_g0, D_31608_g1;
void snd_SoundObjRequestCue(char *a0, int a1) {
    unsigned char b22 = *(unsigned char *)(a0 + 0x22);
    unsigned char b21 = *(unsigned char *)(a0 + 0x21);
    int idx;
    int val;
    if (D_31608_g0 != 4) {
        return;
    }
    val = b22 - 1;
    if (b22 >= 6) {
        if (b22 != 8) {
            return;
        }
        val = 5;
    }
    if (b21 == 2) {
        int g = D_31608_g1;
        if (g == 1) return;
        if (g == 2) return;
        if (g == 3) return;
        if (g == 5) return;
    }
    if (b21 == 2) {
        b21 = 1;
    }
    idx = b21;
    *(short *)(&gl_ref_00000368 + idx * 100 + 0x62) = val;
    gl_ref_00045DC0(&gl_ref_00000368 + idx * 100, 1, (val << 6) + a1, 0x7F);
}
#else
INCLUDE_ASM("asm/nonmatchings/game_libs/game_libs", snd_SoundObjRequestCue);
#endif

extern int gl_ref_00045DC0();
extern int gl_ref_00045DF0();
void snd_RequestCue2Prio(int a0) {
    gl_ref_00045DC0(&SND_CUEQ_AT_BASE(D_00000000).queue[2], 1, a0 + 0x17F, 0x7F);
    gl_ref_00045DF0(&SND_CUEQ_AT_BASE(D_00000000).queue[2]);
}

// snd_RequestCue2 — STRUCTURAL PASS + BUNDLE BOUNDARY NOTE
// (0x188 / 98 words, no episode). Raw-.word USO form (game_libs).
//
// MULTI-FUNCTION USO BUNDLE: this .s has SEVEN jr $ra sequences —
// splat could not separate ~7 distinct functions in this relocatable
// USO segment. Only the NAMED LEADING function is decoded here; the
// trailing ~6 tiny leaves are flagged as a DEFERRED USO RE-SPLIT
// (tracked with the other game_libs_post.c multi-jr boundary notes;
// NOT fixable with the mnemonic split-fragments.py / merge-fragments
// tooling — raw-.word relocatable USO needs the spimdisasm-USO
// migration to re-derive the boundaries).
//
// Leading fn snd_RequestCue2 (0x31710..0x3174C, ~16 words):
//   void snd_RequestCue2(int arg) {
//     helper_011770(&D_0_table_0430, 0, arg + 0x17F, 0x7F);
//     helper_01177C(&D_0_table_0430);
//   }
// i.e. a small two-call range-init wrapper: it hands a table base
// (&D_0 + 0x430), a zero start, a computed end offset (arg + 0x17F)
// and a 0x7F limit to a FIXED intra-USO helper at 0x011770, then
// calls a second fixed helper at 0x01177C on the same table base.
// (Both 0x011770 / 0x01177C targets are the very leaves bundled into
// the tail of THIS .s — index / accessor helpers for the 0x430-based
// table: computing a table index via shift+add, loading/storing the
// 0x54/0x58/0x5C cursor fields, and bumping it.)
//
// Struct-typing reference: the named function is the public
//   range-clear / cursor-reset entry for a 0x7F-element table based
//   at &D_0+0x430; the bundled leaves are its private accessors
//   (index = shift/add of the arg; the table record carries cursor
//   words at +0x54/+0x58/+0x5C and a count at +0x40/+0x44/+0x48/
//   +0x4C). A table-management cluster of the game_libs object
//   subsystem (the storage the emitter / interpreter families read
//   and write through this 0x430 table).
// Caps (DEFERRED): raw-word USO + fixed intra-USO calls into its own
//   bundled leaves at 0x011770 / 0x01177C — byte-match needs USO
//   mnemonic disasm + boundary re-split. STALE 7-jr bundle comment:
//   grep -c 03E00008 = 1 (.s now single fn). Real-C STRUCTURAL body
//   below per the analysis. Byte-match deferred. Name pre-checked:
//   no extern reuse.
extern int gl_ref_00045DC0();
extern int gl_ref_00045DF0();
void snd_RequestCue2(int arg) {
    gl_ref_00045DC0(&SND_CUEQ_AT_BASE(D_00000000).queue[2], 0, arg + 0x17F, 0x7F);
    gl_ref_00045DF0(&SND_CUEQ_AT_BASE(D_00000000).queue[2]);
}

// Read u16 v = D[a2] from the segment-base table, store args to a0->0x54/0x58,
// and store &D + (v & ~1) (rounded-down even index back into the table) to
// a0->0x5C. Single segment-base ref (one &D_00000000), real index logic →
// builds byte-exact as plain C (moves %). No episode (reloc-blind base).
void snd_CueQueueSet(int *a0, int a1, int a2, int a3) {
    unsigned short v = *(unsigned short *)((char *)&D_00000000 + a2 * 2);
    a0[0x58 / 4] = a3;
    a0[0x54 / 4] = a1;
    a0[0x5C / 4] = (int)((char *)&D_00000000 + (((int)v >> 1) << 1));
}

/* snd_CueQueuePush — EXACT MATCH, 27/27 words, verified in-tree
 * (build/non_matching/src/game_libs/game_libs_post.c.o) 2026-07-02 agent-e.
 *
 * PROMOTION-READY: function is RELOC-FREE (no relocs in [fn, fn+0x6C) in the
 * built .o; the D_00000000 HI16/LO16 pair nearby belongs to 31754). Replace
 * (and the stale "RESIDUAL (2 words)" doc comment above it) with the plain
 * definition below.
 *
 * What cracked it: drop the whole `(long long)1` / volatile-store / double-mask
 * lever kit and write the tail as the NATURAL two read-modify-write statements
 * on the field itself:
 *     a0[0x40/4] = a0[0x40/4] + 1;
 *     a0[0x40/4] = a0[0x40/4] & 0xF;
 * The second statement's reload of unk40 keeps the first store live (both sw
 * emitted) and then CSE-folds onto t3 — the folded reload candidate burns the
 * t4 rotation slot, so the andi result colors to t5 (was t9-reuse). This also
 * naturally yields the fresh t2/t3 load/incr pair the old (long long)1 hack
 * was forcing. The dead `v0 = 0x10;` cursor trick is unnecessary.
 */

/* ring-buffer write-index advance (mask-wrap by 0xF) */
void snd_CueQueuePush(int *a0) {
    int v0 = a0[0x54 / 4];

    if (v0 != 0) {
        if (v0 != 1) {
            goto end;
        }
        if (a0[0x58 / 4] < a0[0x4C / 4]) {
            goto end;
        }
        a0[0x4C / 4] = a0[0x58 / 4];
        a0[0x48 / 4] = 0;
        a0[0x40 / 4] = a0[0x44 / 4];
    }
    a0[a0[0x40 / 4]] = a0[0x5C / 4];
    a0[0x40 / 4] = a0[0x40 / 4] + 1;
    a0[0x40 / 4] = a0[0x40 / 4] & 0xF;
end:
    a0[0x5C / 4] = 0;
}

/* Timer/script-step interpreter: decrement the a0->0x48 countdown; while it
 * hasn't reached 0, return 0. On expiry, read a command halfword from the
 * a0->0x50 cursor (advance by 2), store it to a0->0x60, and if non-zero read a
 * following arg halfword (advance) into the countdown a0->0x48; return 1.
 * BYTE-EXACT 19/19 (2026-07-08): the former "func_00031834" (jr ra; nop) was a
 * split-fragments mis-split — it is this function's own out-of-line `return 0`
 * epilogue (bnez forward-target). Absorbed here; no external refs to 31834.
 * Levers: ret-variable + inverted guard (`if (--c == 0) {...; return ret;}
 * return ret;`) puts return-0 out of line with `move v0,zero` hoisted and
 * `jr ra; nop` tail; cursor reload inside the if (store-to-load forwarding)
 * re-bases the arg block on t9 with 0-offsets AND fills the beqz delay with
 * `li v0,1` (kills beqzl-dup); no `arg` intermediate + counter-store-first
 * gives *q=t0 / q+1=t1 temp numbering with scheduler store order. */
int snd_CueQueueStep(int *a0) {
    int ret = 0;
    unsigned short *p;
    unsigned short *q;
    int cmd;

    a0[0x48 / 4] -= 1;
    if (a0[0x48 / 4] == 0) {
        p = *(unsigned short **)&a0[0x50 / 4];
        cmd = *p;
        *(unsigned short **)&a0[0x50 / 4] = p + 1;
        ret = 1;
        if (cmd != 0) {
            q = *(unsigned short **)&a0[0x50 / 4];
            a0[0x48 / 4] = *q;
            *(unsigned short **)&a0[0x50 / 4] = q + 1;
        }
        ((SndCueQueue *)a0)->cmd = cmd; /* a0: a SndCueQueue (audio.h; +0x48 timer, +0x50 script) */
        return ret;
    }
    return ret;
}

/* snd_CueQueuePop: 23-insn (0x5C) ring-buffer dequeue scan (16-entry
 * inline ring at +0, write idx 0x40, read idx 0x44; clears 0x4C, stores each
 * entry to 0x50, sets 0x48=1 and returns on the first nonzero entry).
 * BOUNDARY MERGED 2026-06-02 (absorbed loop-tail 00031880).
 * EXACT 2026-09-06 agent-g -- the "DSE-defeat/candidate-promotion coupling cap"
 * was a source-shape artifact. Recipe: (1) plain `while (r->wr != r->rd)` with
 * the invariant `r->f4c = 0` INSIDE the loop (uopt hoists the store; the
 * inverted loop's pre-test load becomes the shared $v0 candidate, the tail
 * reload is the same web); (2) `r->rd++; r->rd &= 0xF;` -- the RMW keeps both
 * stores and its forwarded reload is the $t1 phantom (a local `r->rd = rd + 1`
 * gets DSE'd); (3) store-then-test `r->out = r->buf[r->rd]; ... if (r->out)`
 * keeps the entry value a scheduler temp ($t9, forwarded reload = $t3
 * phantom) instead of a candidate; (4) `wr != rd` operand order for
 * `beq v0,t6` / `bnel v0,t5`. See docs/IDO_CODEGEN.md
 * #while-hoisted-invariant-store-rmw-double-store-3183c. */
typedef struct {
    int buf[16];   /* 0x00 */
    int wr;        /* 0x40 */
    int rd;        /* 0x44 */
    int flag;      /* 0x48 */
    int f4c;       /* 0x4C */
    int out;       /* 0x50 */
} Ring3183C;

void snd_CueQueuePop(Ring3183C *r) {
    while (r->wr != r->rd) {
        r->f4c = 0;
        r->out = r->buf[r->rd];
        r->rd++;
        r->rd &= 0xF;
        if (r->out != 0) {
            r->flag = 1;
            return;
        }
    }
}

extern int gl_ref_00045DF0();
extern int gl_ref_00045E5C();
extern int gl_ref_00045EA8();

/* snd_CueQueueUpdate: 29-insn (0x74) tri-call dispatcher.
 *   - if a0->field_5C != 0: call gl_ref_00045DF0(a0)
 *   - if a0->field_48 != 0: ret_val = gl_ref_00045E5C(a0)
 *   - if a0->field_48 == 0: call gl_ref_00045EA8(a0)
 *   - return ret_val
 * The previously-documented "branch-likely cap" was a misread: the third
 * call passes the struct pointer (a0), NOT ret_val — that arg fix makes
 * IDO emit the bnezl with lw-ra hoisted into the annulled delay (exact). */
int snd_CueQueueUpdate(int *a0) {
    int ret_val = 0;
    if (a0[23] != 0) {
        gl_ref_00045DF0(a0);
    }
    if (a0[18] != 0) {
        ret_val = gl_ref_00045E5C(a0);
    }
    if (a0[18] == 0) {
        gl_ref_00045EA8(a0);
    }
    return ret_val;
}

// snd_SetPlayer2ChannelIO_3190C — STRUCTURAL PASS (0x158 / 86 words, no episode).
// permuter resists: verify-fails every batch (x5+, 2026-06-19) — factory skip.
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, no
// bundle). A dual state-block conditional command emitter.
//
//   void snd_SetPlayer2ChannelIO_3190C(void) {
//     // block A: state record at &D_0 + 0x368
//     if (query_0117C1(&D_0 + 0x368)) {
//       u16 s = *(u16*)(&D_0 + 0x3C8);
//       if (s != 0) {
//         emit(0x06020004, -1);              // jal 0 (USO callback)
//         emit(0x06020004, 0);
//       } else {
//         emit(..., (signed char)*(s8*)(&D_0 + 0x3CB));
//         emit(0x06020000, ...);
//       }
//     }
//     // block B: parallel record at &D_0 + 0x3CC (state at +0x42C)
//     if (query_0117C1(&D_0 + 0x3CC)) {
//       u16 s = *(u16*)(&D_0 + 0x42C);
//       if (s != 0) { emit(0x06020104, -1); ... }
//       else        { emit(0x06020100, ...); }
//     }
//   }
//
// Struct-typing reference: a paired state-driven command flusher.
//   For each of TWO parallel state records (table bases &D_0+0x368
//   and &D_0+0x3CC) it calls a FIXED intra-USO query helper at
//   0x0117C1 (encoded jal 0x0117C1, a real resolved target) passing
//   the record base; only if that returns nonzero does it read the
//   record's state halfword (&D_0+0x3C8 / +0x42C) and a signed byte
//   (&D_0+0x3CB) and emit 0x06020000-bank command words via
//   USO-relocated callbacks (jal 0 → resolved at load) — choosing a
//   "nonzero state" variant (subfield 0x04/0x104, a1 = -1 then 0)
//   vs a "zero state" variant (subfield 0x00/0x100, a1 = the
//   sign-extended state byte). A per-frame two-channel command
//   flush leaf of the game_libs object subsystem (the 0x06020000
//   bank is the snd_soundObjSendPlay / 0002F9D4 emitter family with a
//   0x02xx sub-bank; the query helper 0x0117C1 is shared with the
//   snd_RequestCue2 table cluster).
// 2026-05-31 FULL DECODE 45.0->95.66%: it is THREE identical blocks (not
//   two), bases 0x06020004/0x104/0x204, checks &D+0x368/0x3CC/0x430,
//   state halfwords &D+0x3C8/0x42C/0x490, sign bytes &D+0x3CB/0x42F/0x493.
//   The branch polarity was inverted in the old draft: `if (s == 0)` (the
//   FALL-THROUGH, emits `bne s,0,else`) does { func(A,-1); func(A2,0) };
//   `else` (s != 0) does { func(A,(s8)s); func(A,(s8)byte) }. Writing it
//   `if(s!=0)` emits `beq` and mis-aligns the whole block — match the
//   target's fall-through. Residual ~4%: the check jal is a CONCRETE
//   alt-entry at 0x45f04 (Animator_ctor+0x64) but C emits the generic
//   gl_func_00000000 reloc (alt-entry-jal cap, cf. func_00039194) + s in
//   v1-vs-v0 renumber + last-block beql. INCLUDE_ASM stays the build path.
/* EXACT (agent-c run 122): the query callee is a baked in-unit jal (gl_ref_00045F04); each else arm's second command is 0x0602x000 (the NM had x004); s as int reuses v0; the function is int with no return, so v0 is live at the exit and the last guard's beqzl takes lw ra instead of the lui. */
extern int gl_ref_00045F04();
#ifdef PORT
/* SndCueQueue.cue (s16 at +0x62) as the N64's byte read of +0x63: its low byte. The cue is a host-order s16
 * on the port (snd_SoundObjRequestCue / snd_InitCueQueues store it), so +0x63 is its high byte there: the
 * player-2 cue channels got IO 0 for every cue (found against the real game's audio command stream, plan 15.14) */
#define PORT_CUE_LOW_BYTE(off) ((signed char)*(short *)(GL_BSS((off) - 1)))
#else
#define PORT_CUE_LOW_BYTE(off) (*(signed char *)(GL_BSS(off)))
#endif
int snd_SetPlayer2ChannelIO_3190C(void) {
    if (gl_ref_00045F04(GL_BSS(0x368))) {
        int s = *(unsigned short *)(GL_BSS(0x3C8));
        if (s == 0) {
            CALL(AudioThread_QueueCmdS8)(0x06020004, -1);
            CALL(AudioThread_QueueCmdS8)(0x06020000, 0);
        } else {
            CALL(AudioThread_QueueCmdS8)(0x06020004, (signed char)s);
            CALL(AudioThread_QueueCmdS8)(0x06020000,
                             PORT_CUE_LOW_BYTE(0x3CB));
        }
    }
    if (gl_ref_00045F04(GL_BSS(0x3CC))) {
        int s = *(unsigned short *)(GL_BSS(0x42C));
        if (s == 0) {
            CALL(AudioThread_QueueCmdS8)(0x06020104, -1);
            CALL(AudioThread_QueueCmdS8)(0x06020100, 0);
        } else {
            CALL(AudioThread_QueueCmdS8)(0x06020104, (signed char)s);
            CALL(AudioThread_QueueCmdS8)(0x06020100,
                             PORT_CUE_LOW_BYTE(0x42F));
        }
    }
    if (gl_ref_00045F04(&SND_CUEQ_AT_BASE(D_00000000).queue[2])) {
        int s = *(unsigned short *)(GL_BSS(0x490));
        if (s == 0) {
            CALL(AudioThread_QueueCmdS8)(0x06020204, -1);
            CALL(AudioThread_QueueCmdS8)(0x06020200, 0);
        } else {
            CALL(AudioThread_QueueCmdS8)(0x06020204, (signed char)s);
            CALL(AudioThread_QueueCmdS8)(0x06020200,
                             PORT_CUE_LOW_BYTE(0x493));
        }
    }
}

/* Split off from snd_SetPlayer2ChannelIO_3190C bundle 2026-05-08: 4-insn setter.
 * Clears the global at &D_00000000 + 0x1CAA8 to -1. */
void snd_ResetChannel10Mode(void) {
    *(int*)(GL_DATA(0x1CAA8)) = -1;
}

// snd_UpdateChannel10Emitter — full hand re-derivation from ground truth (2026-09-04
// agent-g). Audio/ramp level driver: (mode, f32 v, s8 sel) prototyped (v in
// a1 -> mtc1 f12; sel char-homed at 32(sp)+3).
//   mode==1: st=G_st; if st not in {4,11}: acc=D+0x1CAC0; acc = (pool[1968]<acc)
//     ? acc*pool[196C] : 0; store; cb(0x1000A00, acc); return.  st==4 && G2: return.
//   if (G3!=4 && mode==3) return.  cur=D+0x1CAA8: if (mode!=cur) {cur=mode;
//     cb(0x6000A00,(s8)mode)}.  mode==255: cb(0x6000A02,(s8)mode); return.
//   sel += 63 (char); dv = v - pool[1970]; r = dv<0 ? 1 : (dv<tbl[mode] ?
//     (tbl-dv)/tbl : 0); r *= pool[1974]; clamp r to [0,1]; clamp sel to
//     [0,127]; D+0x1CAC0 = r; cb(0x1000A00, r); cb(0x3000A00, sel).
// Levers: v reassigned in place (v -= pool) = f12 candidate w/ 28(sp) spill;
//   per-site ACC aliases (fused lui at/lwc1 -13632); compound `*=` = dest-first
//   mul operand order; inline D_st derefs = const-first beq; hoisted
//   `lp = &tbl[mode]` = lui at/addu at above the bc1f.
// RESIDUAL (15.8 -> 86.3): cur word is a real USO symbol at 0x1CAA8 (target
//   lui 2/addiu -13656 exact base, +0 offsets) — base-0 alias + 0x1CAA8 cast
//   CSEs as the 32K-aligned base 0x18000 (+0x4AA8 offsets); a 0x1CAA8-valued
//   alias fuses (lui/lw) and its inline addend can't be scored by objdiff.
//   mfc1 a1 duplicated into both arms (join-block first insn) vs ours after
//   the join; `addiu a2,63` delay-slot fill vs `lui a0`; tail reload `lb a2`
//   + sll/sra re-extension vs our folded `lb a1` (dead-if on sel = no-op).
// agent-c run 324: EXACT. The mode-1 store is the body of a one-pass `for` whose
//   STEP holds the call: the call's source line (the for header) is then lower than
//   the store's, so as1 schedules the call's `mfc1 a1` ahead of the store's `lui at`
//   (join-block first insn -> copied into the `b` delay slot), while the tail keeps
//   agent-c run 300's if(1)-split goto block. `mode = 1` is value-preserving (mode
//   == 1 here), `mode = 0` is a dead store before the return.
extern int gl_func_00000000_f(int, PORT64_BITS(float)); /* AudioThread_QueueCmdF32 takes the bits (plan 21.10) */
extern int gl_func_00000000_c(int, s8);
extern int D_31A74_st, D_31A74_g2, D_31A74_g3, D_31A74_accl, D_31A74_accs1, D_31A74_accs2, D_31A74_cur;
extern f32 kRo_snd_UpdateChannel10Emitter_1968[], kRo_snd_UpdateChannel10Emitter_196C[], kRo_snd_UpdateChannel10Emitter_1970[], kRo_snd_UpdateChannel10Emitter_1974[];   /* per-site pool aliases (fresh lui at) */
extern f32 D_31A74_tbl[];   /* base-0 f32 table indexed by mode (lui at; addu at,idx; lwc1 0(at)) */
#define ACCL_31A74 (*(f32 *)((char *)&D_31A74_accl + 0x1CAC0))
#define ACCS1_31A74 (*(f32 *)((char *)&D_31A74_accs1 + 0x1CAC0))
#define ACCS2_31A74 (*(f32 *)((char *)&D_31A74_accs2 + 0x1CAC0))
extern int D_31A74_curv;   /* agent-c run 183: pinned at 0x1CAA8 itself (target addiu v0,%lo + lw/sw 0(v0)) */
#define CUR_31A74 D_31A74_curv
#ifdef PORT /* one object for the bytes these tokens share, so gcc keeps the order (scripts/port-alias-audit.py, plan 18.7) */
extern char port_bootup_data[];
#define D_31A74_accl (*(__typeof__(D_31A74_accl) *)(port_bootup_data + 0x0))
#define D_31A74_accs1 (*(__typeof__(D_31A74_accs1) *)(port_bootup_data + 0x0))
#define D_31A74_accs2 (*(__typeof__(D_31A74_accs2) *)(port_bootup_data + 0x0))
#endif
void snd_UpdateChannel10Emitter(int mode, f32 v, s8 sel) {
    f32 acc;
    f32 r;
    f32 lim;
    f32 *lp;

    if (mode == 1) {
        if (D_31A74_st != 4 && D_31A74_st != 11) {
            acc = ACCL_31A74;
            if (kRo_snd_UpdateChannel10Emitter_1968[0x1968 / 4] < acc) {
                acc *= kRo_snd_UpdateChannel10Emitter_196C[0x196C / 4];
            } else {
                acc = 0.0f;
            }
            for (mode = 1; mode; XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x1000A00, acc), mode = 0) {
            ACCS1_31A74 = acc;
            }
            return;
        }
        if (D_31A74_st == 4) {
            if (D_31A74_g2 != 0) {
                return;
            }
        }
    }
    if (D_31A74_g3 != 4 && mode == 3) {
        return;
    }
    if (mode != CUR_31A74) {
        CUR_31A74 = mode;
        CALL(AudioThread_QueueCmdS8)(0x6000A00, (s8)mode);
    }
    if (mode == 255) {
        CALL(AudioThread_QueueCmdS8)(0x6000A02, (s8)mode);
        return;
    }
    v = v - kRo_snd_UpdateChannel10Emitter_1970[0x1970 / 4];
    lp = &D_31A74_tbl[mode];
    if (v < 0.0f) {
        r = 1.0f;
    } else {
        lim = *lp;
        if (v < lim) {
            r = (lim - v) / lim;
        } else {
            r = 0.0f;
        }
    }
    r *= kRo_snd_UpdateChannel10Emitter_1974[0x1974 / 4];
    if (r < 0.0f) {
        r = 0.0f;
    }
    if (1.0f < r) {
        r = 1.0f;
    }
    sel += 63; /* agent-g run 225: next to its first use (target: addiu a2,63 hoisted into the 255-test bne delay slot, sll/sra in the v block) */
    if (sel >= 127) {
        sel = 127;
    }
    if (sel < 0) {
        sel = 0;
    }
    /* agent-g run 211: char-prototyped callee (target lb a2 + sll/sra a1 re-extension at the call)
     * and no trailing `if (r) {}` (it kept r live across the call: 0x20 frame vs target 0x18).
     * 90.73 -> 91.55, 560 -> 564 bytes = target length.
     * agent-c run 300: the 0x1CAC0 store in a goto block written AFTER the calls, with an
     * `if (1) {}` first so the merged block keeps the store's own (higher) source line: as1 then
     * schedules the sel spill sb before it and the swc1 fills the jal delay slot (97.73 -> 98.12).
     * Only ONE such if(1)-split goto block merges per function, so mode 1's has no split. */
    goto z31t;
c31t:
    XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x1000A00, r), XCALL(gl_func_00000000_c, AudioThread_QueueCmdS8)(0x3000A00, sel);
    return;
z31t:
    if (1) {} ACCS2_31A74 = r; goto c31t;
}
#ifdef PORT
#undef D_31A74_accl
#undef D_31A74_accs1
#undef D_31A74_accs2
#endif

void snd_RampInit(SndLevelRamp *a0, int a1, int a2) { a0->target = a1; a0->count = a2; a0->frac = 0; }

/* snd_RampTick: fixed-point value stepper (8.8): while count
 * (p[2]) is nonzero, accumulate |(target-current)<<8 / count| into the
 * fraction accumulator p[3], and for every 0x100 of accumulated fraction
 * step current (p[1]) by +/-1 toward target (p[0]); then decrement count.
 * Matched 46/46 (2026-07-17): goto-loop (not while — keeps the top-test
 * unrotated reload shape), num = (diff << 8) as un-named CSE expression
 * (naming it flips a1/a2 for step/num), ternaries spelled else-first
 * ((x >= 0) ? pos : neg), and arg0[1] += dir BEFORE arg0[3] -= 0x100
 * (provably non-aliasing stores; scheduler re-orders, but the temp ring
 * t0/t1/t2 follows source statement order). */
void snd_RampTick(s32 *arg0) {
    s32 diff;
    s32 step;
    s32 dir;

    if (arg0[2] != 0) {
        diff = arg0[0] - arg0[1];
        step = (diff << 8) / arg0[2];
        arg0[3] += (step >= 0) ? step : -step;
    loop:
        if (arg0[3] >= 0x100) {
            dir = ((diff << 8) >= 0) ? 1 : -1;
            arg0[1] += dir;
            arg0[3] -= 0x100;
            goto loop;
        }
        arg0[2]--;
    }
}

/* snd_Init (0x34, 13 insns): store the three args to three
 * consecutive Data words (bootup.uso Data 0x498 / 0x49C / 0x4A0, separate
 * relocs) and call the exported text callee at 0x389E4 (blank jal). The Sym
 * table exports section offset 0x463DC = splat 0x31D70 (ROM 0xE16E48 -
 * 0xDD0A6C), called from TextReloc @0xE86C; 0x31D78 is not exported. IDO 7.1
 * -O2 schedules the first store (`lui at; sw a0,0(at)`) ABOVE `addiu sp`, so
 * the old 2-word "alias" orphan was this function's own head and the former
 * "exact" gl_func_00031D78(a0, a1, a2) { D = a1; D2 = a2; f(a0); } was a
 * fake-param head-stolen split (docs/MATCHING_WORKFLOW.md
 * #game-libs-fake-param-exact-sweep-agent-c); retired 2026-09-05. */
extern int gl_data_00000000;
extern int D_00000000_c;

void snd_Init(int a0, int a1, int a2) {
    D_00000000 = a0;
    gl_data_00000000 = a1;
    D_00000000_c = a2;
    CALL(AudioLoad_Init)();
}

int snd_AudioUpdate(void) {
    int v = CALL(AudioThread_Update)();
    if (v == 0) return 0;
    return v;
}

// snd_FrameUpdate — STRUCTURAL PASS + BOUNDARY / DATA-MISID NOTE
// (0xF9C / 999 words, no episode). Raw-.word USO form (game_libs).
//
// The NAMED leading function is TINY — a one-call trampoline
// (0x31DD8..0x31DF0, 6 instructions):
//   void snd_FrameUpdate(void) {
//     callback0();                            // jal 0 (USO callback)
//   }
// i.e. save ra, call a single USO-relocated callback (jal 0 →
// resolved at load), restore, return. Nothing else.
//
// EVERYTHING AFTER 0x31DF0 IS NOT THIS FUNCTION and is NOT standard
// o32 MIPS. After the trampoline's return there is a run of
// .word 0 padding (also split out into the trailing _pad.s
// GLOBAL_ASM below), then ~990 words whose encodings are NOT
// IDO/MIPS-II integer code:
//   - 0x0D000430 / 0x0D0006B4  — opcode 0x0D (jalx-style) targets
//   - 0x40055800 / 0x40045800  — opcode 0x10/0x40 COP0 (mfc0-form)
//   - 0x20010000 / 0x201802E0  — opcode 0x08 addi-immediate forms
//   - 0x1C80FFFD               — opcode 0x07 branch-likely-style
// This is RSP microcode / a vector-ucode or non-code DATA blob that
// splat MISIDENTIFIED as code and bundled into this symbol (see the
// RSP-ucode / splat data-misID notes in docs/N64_FORENSICS.md). The
// extra realjr=5 count is an artifact of 0x03E00008 byte patterns
// occurring inside that ucode/data, NOT real function returns.
//
// Caps (DEFERRED): the named fn is a TINY 6-insn one-call USO-reloc
//   trampoline; the rest of the .s is .word data / RSP ucode that
//   splat misidentified as code (NOT C past the trampoline). Real-C
//   STRUCTURAL body below for the named trampoline only. Byte-match
//   deferred (USO boundary re-split + data/ucode reclassification
//   needs spimdisasm-USO migration). Name pre-checked: no extern
//   reuse.
void snd_FrameUpdate(void) {
    CALL(snd_UpdateTimers)();
}

/* [0x31DF8..0x32D74) = RSP MICROCODE, not CPU code (reclassified
 * 2026-08-22): the IMEM text of the AUDIO ucode, aspMain (1998). The blob
 * starts with 3 zero words; aspMainTextStart = 0x31E04 (ROM 0xE16EDC, 0xF70
 * bytes, loaded at IMEM 0x1000; AudioThread_UpdateImpl passes it as both
 * ucode_boot and ucode). Its data image (jump table at DMEM 0x10, resample
 * LUT at 0xE0) is bootup.uso Data +0x1D340 = aspMainDataStart (ROM 0xDBF730,
 * 0x2E0 bytes); 24 dispatch entries, ops 0-23 (PC port plan 15.2 / 15.3).
 * splat mis-split it into five
 * fake CPU "functions" (31DF8 / 31F20 / 31F4C / 32884 / 32934). Evidence:
 * jal/j targets in SP IMEM (0x04001xxx), RSP COP0 moves (SP status /
 * semaphore / DP regs — the old notes read these 0x40xxxxxx words as CPU
 * CP0), COP2 vector ops (0x4A......: vmudn/vmadh family), and ldv/sqv
 * (lwc2 0xC8.. / swc2 0xE8..) vector loads/stores. Never C-decompilable;
 * emitted as one local data blob so it stays out of the function
 * denominator. Bytes unchanged — see
 * asm/nonmatchings/game_libs/game_libs/game_libs_rsp_ucode_31DF8.s */
#pragma GLOBAL_ASM("asm/nonmatchings/game_libs/game_libs/game_libs_rsp_ucode_31DF8.s")
#pragma GLOBAL_ASM("asm/nonmatchings/game_libs/game_libs/gl_func_00031DD8_pad.s")

extern int gl_func_00000000();
void fs_gdlReadInt_00032D84(int *dst) {
    int pad, scratch;
    CALL(fs_gdlReadFile)(&gSysLib, &scratch, 4); /* gSysLib = ROM HI/LO Bss+0x3C740 (sym73) */
#ifdef PORT
    PORT_BE_SWAP32S(&scratch, 4);
#endif
    *dst = scratch;
}

extern int gl_func_00000000();
void fs_gdlReadQuad_00032DC0(Quad4 *dst) {
    Quad4 scratch;
    CALL(fs_gdlReadFile)(&gSysLib, &scratch, 16); /* gSysLib = ROM HI/LO Bss+0x3C740 (sym73) */
#ifdef PORT
    PORT_BE_SWAP32S(&scratch, 16);
#endif
    *dst = scratch;
}

// MCamera_ctor — STRUCTURAL PASS (0x27C / 159 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue — large 0x60 frame). An OBJECT CONSTRUCTOR.
//
//   O *MCamera_ctor(int a, int b, int c, int d) {
//     if (a == 0) { alloc(0x150); ... }      // jal 0 allocator
//     O *o = (O*)v0;
//     if (o == 0) return 0;                   // alloc-fail guard
//     S *s = (S*)alloc(0xB4);                 // sub-record
//     if (s == 0) return 0;
//     memcpy(s, (void*)0x0001E178, ...);      // default template
//     s->p_28 = &D_0_base;                    // wire global base
//     if (s != SENTINEL) sub_init(&s->f_2C);  // (-0x2C compare)
//     ... further alloc(4) / sub-inits ...
//     return o;
//   }
//
// Struct-typing reference: a constructor for one of the subsystem's
//   objects. It allocates a main record of 0x150 bytes (via a
//   USO-relocated allocator callback, jal 0 → resolved at load) on
//   the a==0 path, bails cleanly on allocation failure, allocates a
//   0xB4-byte sub-record, then COPIES a default/template block from
//   a FIXED data-segment source at 0x0001E178 into it, stores the
//   global base pointer (&D_0) into the sub-record at offset 0x28,
//   and performs further small sub-allocations (size 4) / field
//   inits before returning the constructed object. The args
//   (a/b/c/d, spilled to sp+0x64..0x6C) select the construction
//   variant. A producer leaf of the game_libs object subsystem —
//   it manufactures the records the snd_dispatchEvent interpreter,
//   the emitter family and the snd_HandleSeqEvent_30AF4 top-level
//   constructor operate on (0x0001E178 is the deferred-symbolization
//   template-data site; the 0x150 / 0xB4 sizes are the struct sizes
//   to type when this object family is formalized).
// Caps (DEFERRED): raw-word USO + USO-reloc allocator callbacks +
//   fixed data-segment template copy (0x0001E178 unsymbolized) —
//   byte-match needs USO mnemonic disasm + template data symbolized
//   + 0x150/0xB4 structs typed. Real-C STRUCTURAL body below per
//   the analysis. Byte-match deferred. Name pre-checked: no extern
//   reuse.
// MCamera_ctor — re-decoded 2026-10-17 agent-c run 105 (77.1 -> 94.0): the m2c body
// used s32* arithmetic (every member offset x4) and an int for a float temp. Real shape:
// placement-new constructor chain, (self, int, float x, float y, float z). Open: zv
// slot +4, -1/0x8000 materialization order, a second zero for +0xFC.
/* EXACT (run 144, agent-c): `o += 0x30;` between the zv.x and zv.y stores (the
 * call then takes o) gives the target schedule x, a0, y, z-in-delay with the homes kept. */


#ifndef FW
#define FW(p, o) (*(int *)((char *)(p) + (o)))
#endif
/* Run 129 (agent-c) NM 17 -> 4 raw, length 158 -> 159 = target. LEFT: the
 * zv Vec3 sits at sp+64 (target 68) with x/y/z stored before the a0 setup
 * (target: x, a0, y, z in the jal delay = the comma-argument form, which
 * moves the homes: with it zv 64 / v 36 vs target 68 / 32). */
typedef char *(*GP_00032E18)();
extern int gl_32e18_blank();  /* blank jal 0 (gl_func_0001CA10 was renamed AudioSynth_InitNextRingBuf) */
#define gl_func_0001CA10 gl_32e18_blank
#define MCAM ((MCamera *)self) /* agent-c run 535: game/camera.h MCamera, gdl/node.h Node */
char *MCamera_ctor(char *self, int arg1, float x, float y, float z) {
    char *o;
    char *b;
    int *p;
    int *q;
    Vec3 zv; /* run 139: declared above r = the target slot sp+68 */
    int *r;
    int pad[5];
    Vec3 v;

    if (self == 0 && (self = (char *)XCALL(gl_32e18_blank, mem_new)(0x150)) == 0) {
        goto end;
    }
    o = self;
    if (o != 0 || (o = (char *)XCALL(gl_32e18_blank, mem_new)(0xB4)) != 0) {
        XCALL(gl_32e18_blank, Node_ctor)(o, GL_DATA_STR(0x1E178, "<MNode>"));
        NODE(o)->vptr = (char *)&XDATA(MNode_vtbl, port_bootup_data, 0x1EAA8); /* the inlined MNode base ctor */
        r = (int *)(o + 0x2C);
        if (r != 0 || (r = (int *)XCALL(gl_32e18_blank, mem_new)(4)) != 0) {
            q = r;
            if (q != 0 || (q = (int *)XCALL(gl_32e18_blank, mem_new)(4)) != 0) {
                *q = 0;
            }
        }
        XCALL(gl_32e18_blank, MNode_initMatrices)(o);
        zv.x = 0.0f;
        o += 0x30;
        zv.y = 0.0f;
        zv.z = 0.0f;
        XCALL(gl_32e18_blank, math_mtxAddTranslation)(o, &zv);
    }
    NODE(self)->vptr = (char *)&XDATA(MCamera_vtbl, port_bootup_data, 0x1E0E8);
    o = self + 0x110;
    if (o != 0 || (o = (char *)XCALL(gl_32e18_blank, mem_new)(0x20)) != 0) {
        b = o;
        if (b != 0 || (b = (char *)XCALL(gl_32e18_blank, mem_new)(0x18)) != 0) {
            p = (int *)b;
            if (p != 0 || (p = (int *)XCALL(gl_32e18_blank, mem_new)(0x10)) != 0) {
                /* run 129: p[2] evaluated first (comma) = the target ori-before-addiu temps, stores still 0 then 8 */
                p[0] = (p[2] = 0x8000, -1);
                p[1] = 0;
            }
            q = (int *)(b + 0x10);
            if (q != 0 || (q = (int *)XCALL(gl_32e18_blank, mem_new)(4)) != 0) {
                *q = 0;
            }
            NODE(b)->name = GL_DATA_STR(0x1E180, "<Unknown>");
            NODE(b)->parent = 0;
        }
        q = (int *)(o + 0x18);
        if (q != 0 || (q = (int *)XCALL(gl_32e18_blank, mem_new)(8)) != 0) {
            q[0] = 0;
            q[1] = 0;
        }
    }
    v.x = x;
    v.y = y;
    v.z = z;
    XCALL(gl_32e18_blank, math_mtxAddTranslation)(self + 0x30, &v);
    NODE(self)->name = (const char *)GL_DATA_STR(0x1E18C, "camera");
    NODE(self)->flags |= 0x40;
    MCAM->target = (CamMNode *)arg1; if (1) {}
    MCAM->lookDir.x = 0.0f;
    MCAM->lookDir.y = 0.0f;
    MCAM->unkFC = 0; /* run 129: int 0, not 0.0f -- its own mtc1 zero,$f10 as in the target (+1 word, length 159 = target) */
    MCAM->lookDir.z = 1.0f;
    XCALL(gl_32e18_blank, math_mtx4Identity)(MCAM->view);
    MCAM->rotEnable = 0;
    MCAM->pitch = 0.0f;
    MCAM->yaw = 0.0f;
    MCAM->unk13C = 0.0f;
    MCAM->up.x = 0.0f;
    MCAM->up.z = 0.0f;
    MCAM->up.y = 1.0f;
    MCAM->fov = 85.0f;
end:
    return self;
}
#undef MCAM
#undef gl_func_0001CA10

// MCamera_updateLookAt — STRUCTURAL PASS (0x194 / 101 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue — large 0x90 FP-heavy frame). An FP vector / transform
// composition routine.
//
//   void MCamera_updateLookAt(O *o) {
//     Vec3 base = { o->f_A0, o->f_A4, o->f_A8 };   // primary Vec3
//     O *child = o->p_F4;
//     Vec3 off;
//     if (child != 0) {
//       off = (Vec3){ child->f_A0, child->f_A4, child->f_A8 };
//     } else {
//       // build off from o->0x104 / 0x108 / 0x10C (+ const 0x4120)
//       off = (Vec3){ o->f_104, o->f_108, o->f_10C };
//     }
//     // FP composition: scale a vector by a scalar (f12) and add
//     //   the offset Vec3 — position / transform update
//     result.x = base.x * s + off.x;
//     result.y = base.y * s + off.y;
//     result.z = base.z * s + off.z;
//     ... store result back into o / a child record ...
//   }
//
// Struct-typing reference: an FP transform-composition leaf. It
//   reads a primary Vec3 from the object at offsets 0xA0/0xA4/0xA8,
//   then either pulls a second Vec3 from a child object pointed to
//   by o->0xF4 (when non-null, selected via branch-likely beql) or
//   synthesizes one from the scalar fields o->0x104/0x108/0x10C
//   (with an injected constant 0x41200000 = 10.0f), and performs a
//   per-component multiply-add (scale-by-scalar + offset) — the
//   classic position / velocity / transform update shape. Uses a
//   large 0x90 stack frame purely as FP scratch (Vec3 spills at
//   sp+0x54..0x8C). A geometry/kinematics leaf of the game_libs
//   object subsystem (the per-object math the snd_dispatchEvent
//   interpreter and the integrator family (0002F288 / 0002F584 /
//   00031A74) drive each frame; o->0xF4 is the child/parent link
//   also touched by the MCamera_ctor constructor's sub-record).
// Caps (DEFERRED): raw-word USO + FP Vec3 mul-add + conditional
//   child-deref — byte-match needs USO mnemonic disasm + object's
//   Vec3/child layout typed. Real-C STRUCTURAL body below per the
//   analysis. Byte-match deferred. Name pre-checked: no extern reuse.
/* EXACT via an IDO 7.1 NCC (C++) donor: src/game_libs/game_libs_ncc_33094.cpp, REPLACE_FUNC_BODY-spliced over this
 * placeholder in both build trees (agent-g run 289). The structural notes above predate the decode: the routine is
 * the camera look-at update (eye = o->pos; target = parent pos or o->pos + o->v104 * 10; both scaled by the
 * module vector gGfxLib_33094_k at 0x128; emitted with the up vector o->v140). */
int MCamera_updateLookAt(char *o) {
    return 0;
}

// cam_createDefault_00033228 — STRUCTURAL PASS (0x8C / 35 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue). An object allocate-and-enlist helper.
//
//   void cam_createDefault_00033228(O *o) {
//     callback0();                            // jal 0 (USO factory)
//     // build a sub-object: a1=0, a2=0.0f, a3=0.0f, sp+0x10=0.0f
//     N *n = make(0, 0, 0.0f, 0.0f);          // 2nd USO callback
//     o->p_28 = n;
//     o->p_0C = n;
//     o->p_10 = n;
//     T *t = o->p_3C;
//     L *lst = *(L**)(t + 0x10);
//     list_insert(&lst[0x10/..], n);          // 3rd USO callback
//     if (lst->p_14 != 0) { ... } else {
//       lst->w_04 = 1;                         // branch-likely guard
//     }
//     lst->p_14 = n;                           // list head/anchor
//   }
//
// Struct-typing reference: a construct-and-link leaf. It runs a
//   USO-relocated factory callback (jal 0 → resolved at load),
//   builds a sub-object via a second callback passing zeroed float
//   args (0, 0, 0.0f, 0.0f incl. a stack float at sp+0x10), and
//   publishes the resulting pointer into the parent object at three
//   offsets (0x28, 0x0C, 0x10 — primary handle + two aliases). It
//   then reaches a container via o->0x3C, loads a list anchor at
//   +0x10, calls a third USO callback to splice the new node in,
//   and updates the list head field (lst->0x14 = node) plus a flag
//   (lst->0x04 = 1) under a branch-likely empty-list guard. An
//   object-lifecycle / registration leaf of the game_libs object
//   subsystem (the per-instance counterpart to the MCamera_ctor
//   constructor and the snd_StartPlayer2Seq registration node; the
//   list it enlists into is the collection the snd_dispatchEvent
//   interpreter iterates).
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 factory/insert
//   callbacks + intrusive-list splice — byte-match needs USO
//   mnemonic disasm + object/list structs typed. Real-C STRUCTURAL
//   body below per the analysis. Byte-match deferred. Name pre-
//   checked: no extern reuse.
/* cam_createDefault_00033228: 33/35 words exact — cvt.d.s float-promote cap CRACKED,
 * one residual (frame-size pad). Route the 5-arg (int,int,float,float,float)
 * factory callback through a typed absolute-0 alias gl_func_00000000_f228 →
 * single mfc1/swc1, no cvt.d.s/sdc1. Structural fixes vs the old body:
 * (a) parent `o` homed into $s0 (used across all three calls) + passed to
 * call1; (b) the intrusive-list splice tests/writes the NEW node `n`
 * (n->0x14 / n->0x04), not `lst`, storing `lst` into n->0x14; the empty-list
 * guard's common tail (n->0x14 = lst) IDO folds into a beqzl likely-delay.
 * Register allocation is now byte-identical (t6/a2/t7/t8, all sp offsets
 * 16/32/36/40/44 match). ONLY residual: frame -48 vs target -64 (16-byte
 * phantom top-pad = 4 dead M-var home slots at sp+0x30..0x3F IDO pre-reserved
 * ABOVE the n/lst spills (0x2C/0x28), never loaded/stored). uoptlist confirms
 * the build has exactly 2 M-vars ({1008}=n@-4, {944}=lst@-8); the target needs
 * 6. Not source-triggerable without perturbing the now-perfect coloring. FULL
 * frame-pad trigger sweep (2026-07-11, word-exact differ vs target .s):
 *   (1) volatile char pad[16]        -> DCE'd by IDO (unlike GCC), no growth
 *   (2) int pad[4] + if(0) sink(&pad)-> if(0) DCE, no growth
 *   (3) single/aliasing block temp   -> copy-propagated, no growth
 *   (4) named single-use fn-scope temp (container t) -> folds, no growth
 *   (5) 4 named fn-scope temps (cont/guard/one/nn) -> no growth, coloring
 *        drifts to 13 word-diffs (cont->a2 not t6, spill offsets shift)
 *   (6) 4 FRESH distinct block-scope locals in a do{}while(0) (the 4B620
 *        macro-slot lever) -> DID grow frame +8 (-56), but only 2 of 4
 *        reserved and coloring cascaded: n->a1 (spill 0x34 not 0x2C),
 *        container->v0 not t6, li t6 not t8 = 13 word-diffs, STRICTLY WORSE.
 * Root cause: the 4 dead slots are named locals whose cross-call live ranges
 * make them real uopt candidates; every reconstruction that survives copy-prop
 * (grows the frame) also becomes a candidate that STEALS a register from
 * n/lst/container and cascades the whole allocation off the byte-perfect
 * baseline. Any zero-instruction growth (dead/volatile locals) is DCE'd by
 * IDO. GENUINE CAP: byte-perfect coloring (33/35) and target frame size are
 * mutually exclusive from C under IDO 7.1 -O2. Left NM at 99.94% (2 imm
 * diffs). Landable-clean callee (all jal 0).
 * re-audited 2026-10-15 with lever kit: EXACT. The 16-byte top pad is a
 * plain NON-volatile `char pad[16];` declared FIRST (before n/lst): IDO
 * reserves an unreferenced array's slot (frame -48 -> -64) without making it
 * a uopt candidate, so the colouring is untouched. Declared after n/lst (or
 * as `volatile char pad[16]` after) it does not grow the frame; `volatile int
 * pad[4]` / four volatile ints FIRST also work (docs/IDO_CODEGEN.md
 * #unreferenced-array-first-decl-frame-pad-33228). */
extern void *gl_func_00000000_f228(int, int, float, float, float);
void cam_createDefault_00033228(NodeListState *o) {
    char pad[16];
    char *n;
    char *lst;
    CALL(nodelist_checkPrevNode)(o);
    n = (char *)XCALL(gl_func_00000000_f228, MCamera_ctor)(0, 0, 0.0f, 0.0f, 0.0f);
    o->obj = n;
    o->mnode = n;
    o->node = n;
    lst = o->parent->node; /* the calling list's Node (Node_def's linkNodes walk) */
    /* the Node child-attach idiom: append to lst's children, mark a re-parented node */
    CALL(list_append)(&NODE(lst)->children, n);
    if (NODE(n)->parent != 0) {
        NODE(n)->unk04 = 1;
    }
    NODE(n)->parent = (Node *)lst;
}

// MCamera_doCommand — command-stream handler step (0x84 / 33 words).
// CLEAN SINGLE FUNCTION (1 jr, one prologue).
//
// CORRECTED logic 2026-06-22 (prior comment had the if/else inverted).
// Verified vs expected/.o disasm — the in-range path does NOT call the
// callback; the table store happens on BOTH the in-range and out-of-range
// paths (they reconverge), and the o-callback is the shared tail for the
// tag-mismatch case only:
//
//   void MCamera_doCommand(O *o, Cmd *c) {
//     if (c->tag_0 == 0x69) {
//       int *sp = (int*)c->cur_4;
//       c->cur_4 = (int)(sp + 1);              // advance cursor +4
//       int idx = *sp;                         // stream param
//       if ((u32)idx >= 0x28)                  // OUT of range (>=40)
//         callback(&D_0 + 0x1E194, idx);       // jal 0 (USO cb)
//       o->p_F4 = D_0_table[idx];              // ALWAYS: &D_0 + idx*4
//       return;
//     }
//     callback0(o);                            // shared else (tag mismatch)
//   }
//
// EXACT 2026-07-15. The old "$v0-vs-$a2 coloring cap" fell to a 3-lever
//   combo: (1) tag load spelled through the EXISTING `val` local (val's
//   later table-load web already colors $v0; same-name reuse gives the tag
//   web $v0 WITHOUT adding a 4th named local — a separate `tag` var costs
//   +8 frame, doc 57 named-local-count rule); (2) zero-emission dead
//   `if (c) { }` after `idx = *sp` extends param c's ($a1) live range past
//   idx's def, forbidding the idx->a1 coalesce that the plain two-var split
//   suffered (idx anchors $a2, restoring the `move a1,a2` arg copy);
//   (3) prior fixes retained (reloc-form &D+0x1E194 arg, corrected control
//   flow). Frame 32, spills 24/32(sp) match (a3 shares a0's dead arg home).
void MCamera_doCommand(char *o, char *c) {
    int *sp;
    int idx;
    int val;
    val = *(int *)c;
    if (val == 0x69) {
        sp = (int *)((NodeMsg *)c)->arg.payload; /* the command stream cursor */
        ((NodeMsg *)c)->arg.payload = (char *)(sp + 1);
        idx = *sp;
        if (c) { }
        if ((u32)idx >= 0x28) {
            CALL(sys_fatal)(GL_DATA_STR(0x1E194, "Global out of range %d"), idx);
        }
        val = *(int *)((char *)&gNodeGlobals + idx * 4);
        *(int *)&((MCamera *)o)->target = val;
        return;
    }
    CALL(Node_doCommand)(o KR_ARG(c)); /* $a1 = c: the default path branches straight to the jal */
}

/* MCamera_hostioParms: 27-insn 3-call wrapper. The float-promote "cap" was
 * mis-diagnosed: route the 6-arg float call through a typed absolute-0 alias
 * gl_func_00000000_33338(void *,const char *,f32 *,float,float,int) → single swc1, no
 * cvt.d.s (same fix as snd_SetPlayer0ChannelFreqScale). arg4 = 0.0f (float bit pattern in
 * a3 → addiu a3,zero,0, the li form) not int 0; call1 takes a 3rd arg 0
 * (a2=0 in the jal delay). Byte-exact. */
extern int gl_func_00000000_33338(void *, const char *, f32 *, float, float, int);
void MCamera_hostioParms(MCamera *a0) {
    const char *arg1 = NODE(a0)->name;
    CALL(hostio_beginGroup)(&gHostio, arg1, 0);
    XCALL(gl_func_00000000_33338, hostio_addFloat)(&gHostio, GL_DATA_STR(0x1E1AC, "FOV"), &a0->fov, 0.0f, 180.0f, 0);
    CALL(hostio_endGroup)(&gHostio);
}

void MCamera_command(int a0, int a1, int a2) {
}

extern int gl_ref_000473F0();
extern int gl_ref_0004742C();
void hostio_readQuadParm_000333B4(char *a0) {
    int scratch;
    gl_ref_000473F0(&scratch);
    gl_ref_0004742C(a0 + 0x10);
}
#pragma GLOBAL_ASM("asm/nonmatchings/game_libs/game_libs/gl_func_000333B4_pad.s")

/* heap_tempAllocDefault_000333F4: ONE-LINE DEFINITION IS LOAD-BEARING -- do not re-wrap.
 * Target prologue is `addiu sp; or a1,a0; lui a0; sw ra` (lui BEFORE sw ra).
 * IDO 7.1 -O2 tie-breaks the independent `sw ra,0x14(sp)` (function-entry
 * line) vs `lui a0,%hi(SYM)` (call line) by SOURCE LINE: with the call on its
 * own line the entry-line store stays first (the old "unflippable scheduler
 * cap"); with the call on the SAME line as the `{` the lui schedules first.
 * See docs/IDO_CODEGEN.md#same-line-brace-return-sinks-arg-home-c3e8. */
int heap_tempAllocDefault_000333F4(int a0) { return CALL(heap_tempAlloc)(&gSysLib, a0); }

/* heap_tempFreeDefault_0003341C: ONE-LINE DEFINITION IS LOAD-BEARING -- do not re-wrap.
 * Same shape and same source-line tie-break as heap_tempAllocDefault_000333F4 above
 * (target prologue `addiu sp; or a1,a0; lui a0; sw ra`); the call must
 * share the `{` line so `lui a0` schedules ahead of `sw ra,0x14(sp)`.
 * See docs/IDO_CODEGEN.md#same-line-brace-call-wrapper-lui-a0-sw-ra. */
void heap_tempFreeDefault_0003341C(int a0) { CALL(heap_tempFree)(&gSysLib, a0); }

/* sys_timeInFrames_00033444 -- ratio of a callback's u32 result to the u32
 * counter at &D+0x20C (0x6C / 27 words, EXACT).
 *
 * Boundary: the 8-byte "head fragment" sys_timeInFrames_00033444 (`lui t6;
 * lw t6,0x20C(t6)`, no prologue, no jr ra -- filed 2026-05 as a "deferred
 * USO boundary re-split") was the first load of its successor
 * gl_func_0003344C (18% NM wrap, "byte-match deferred"), hoisted above
 * `addiu sp` by the -O2 scheduler.  Forward-merged under the orphan's
 * (earlier-address) name: .s = 0x8 + 0x64 = 0x6C; the successor .s + wrap
 * are gone (nothing referenced gl_func_0003344C).  Twenty-first hoisted-
 * orphan case; see
 * docs/MATCHING_WORKFLOW.md#feedback-callerset-t6-orphan-head-is-hoisted-prologue.
 *
 * Codegen: both `mtc1; bgez; cvt.s.w; lui at,0x4F80; mtc1; nop; add.s`
 * blocks are IDO's u32 -> float conversion (sign-bit-gated +2^31), so the
 * counter and the callback result are plain `(float)(unsigned)` casts; the
 * converted counter is spilled to 0x1C(sp) across the call and the div.s
 * lands in the jr delay.  The head load must be FOLDED (`lui t6; lw
 * t6,0x20C(t6)`) while the call arg `&D_00000000` is built as `lui a0` /
 * `addiu a0` (delay slot): spelling both off &D_00000000 CSEs the address
 * into a held `lui a0; addiu a0; lw t6,0x20C(a0)` (+1 word, 18 diffs), so
 * the counter reads through the per-site alias gGfxLib_33444_a (= 0x0 in
 * undefined_syms_auto.txt; the ROM word bakes the 0x20C addend either way). */
extern int gGfxLib_33444_a;
float sys_timeInFrames_00033444(void) {
    float a = (float)((GfxLib *)&gGfxLib_33444_a)->frameTime;
    return (float)(unsigned int)CALL(sys_getTime)(&gSysLib) / a;
}

extern int gl_func_00000000();
void sys_assertFail(int a0, int a1, int a2) {
    CALL(sys_fatal)(GL_DATA_STR(0x1E250, "Assertion failed: '%s' in file '%s' line %d\n"), a0, a1, a2);
}

// fs_bufWrite_334E8 — STRUCTURAL PASS (0x2C4 / 177 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue — large 0x68 frame, saves s0-s5). A region / block
// allocator-management routine.
//
//   void fs_bufWrite_334E8(void *a) {
//     Desc d;                                 // local at sp+0x60
//     callback(a, (void*)0x0001E280);         // jal 0 (USO cb)
//     B *base = &D_0_base;
//     callback(base);                          // 2nd USO cb
//     int TAG = 0x12340002;                    // block sentinel
//     int gran = 8;
//     int used = *(int*)(&D_0 + 0x2C) - *(int*)(&D_0 + 8);
//     if (used < gran) { ... }
//     int misalign = (int)&d & 7;              // 8-byte align math
//     if (misalign) { ptr = (char*)&d - misalign; ... }
//     ... walk / fit blocks tagged with 0x12340002 ...
//   }
//
// Struct-typing reference: a heap/region block manager. It builds a
//   local descriptor on the stack (s0 = sp+0x60), runs two
//   USO-relocated callbacks (jal 0 → resolved at load) — one with a
//   fixed data-segment template at 0x0001E280, one with the global
//   region base at &D_0 — computes a used/free span from a pair of
//   global cursors (&D_0+0x08 = start, &D_0+0x2C = current), and
//   manages 8-byte-granule aligned blocks each carrying the magic
//   header sentinel 0x12340002 (a classic allocator block-tag /
//   version marker — `lui 0x1234; ori 0x0002`). Performs the usual
//   pointer alignment fix-ups (`& 7`, subtract misalignment). A
//   memory/region-management leaf of the game_libs object subsystem
//   (the allocator behind the snd_HandleSeqEvent_30AF4 constructor's
//   0x45010 arena and the MCamera_ctor / cam_createDefault_00033228
//   sub-record allocations — 0x12340002 is the heap block magic to
//   key on when that allocator is formalized).
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks + global
//   region cursors + 0x12340002 block-magic + alignment math —
//   byte-match needs USO mnemonic disasm + allocator structs typed.
//   Real-C STRUCTURAL body below per the analysis. Byte-match
//   deferred. Name pre-checked: no extern reuse.
// fs_bufWrite_334E8 — FULL m2c DECODE (53.45% -> 60.08% NM, no episode). game_libs non-jumptable via scripts/decomp-uso-cf.py.
// WIDTH-BLOAT SWEEP 2026-07-11: the ring/DMA globals at +8/+0x24/+0x28/+0x2C
//   are WORD fields (target lw/sw from a struct base), not byte absolutes —
//   m2c mis-decoded them as *(char *)N (lbu/sb). Retyped to *(s32 *)N (drops
//   ~17 spurious lbu, restores the target's lw:14->26). The inner copy loop is
//   a BYTE copy (target lbu 0(v1) / sb -1(a0)); its *(int*)var_v1 + FW word
//   ops retyped to *(u8 *). Still NON_MATCHING: the struct base is a stripped
//   reloc (lui 0x0), so absolute-vs-based addressing + exact bytes stay deferred.
/* 2026-10-24 agent-c run 147: SIBLING PORT of fs_bufWrite_33BE4 (scan ratio 0.94).
 * 334E8 is 33BE4 with the source fixed to an 8-byte stack buffer (filled by the
 * first callback, template 0x1E280), length 8 and no flag gate. buf declared
 * first (target home sp+96); one result temp shared (avail) gives frame 104.
 * agent-c run 175 (74.48 -> 92.21): DECODE fixes -- the outer loop is a do-while
 * (target back edge `bnez s4,top`, no rotated head) and the window min is an
 * if / else (target `beqz at; nop; b; move s2,v0`, the else copy coalesced
 * into the earlier chunk = rem); then ONE pointer variable p carries the buf
 * address into src and every 0x28 ring-register read (`p = G->p28`): its
 * single s0 web is the target's `lui s0; lw s0,40(s0)` / `lw a1,40(s0)` and
 * frees s1 for base. Length 712 -> 704 (target 708). Residual: frame 112 vs
 * 104 (buf at sp+104) and the first `move a0,s1` schedule.
 * Then (33EB8 rule) every ring word through the g base pointer (same-base
 * accesses keep source order) and rem = 8 after the second call: 92.21 -> 96.20,
 * length 704 -> 708 = target.
 * agent-c run 176: EXACT (96.20 -> 100). Decode fixes, the 33BE4 set: mis is
 * computed inside `if (chunk != 0)` and reused for 8 - mis; the copy loop inits
 * cpsrc first on ONE line with cpdst and bumps cpsrc first; the +8 bump is `+=`
 * with the call re-reading it; the segment-end test compares two fresh reads
 * before `cur` is named. base is NOT a variable but one address constant
 * (uopt hoists it into s1), and the block magic is a literal: two fewer named
 * locals give the target frame 104; `src = (s32)p; rem = 8; call(base);` on
 * one line gives the entry order. */
extern int gl_func_00000000();
extern u8 gFsStream0_334e8_dst;
extern u8 sStr_arse_1E280;
extern u8 sStr_Write_not_at_end_1E29C;
extern u8 sStr_Write_ve_len_1E2B0;
#define base ((u8 *)&D_00000000)   /* one hoisted address constant, not a variable (frame + entry order) */
/* agent-c run 535: the stream words are FsStream members (include/gdl/dma.h), in all three
 * fs_buf* bodies. Byte lever: the end tests are spelled cursor first (`g->wrPos == g->end`);
 * as members, end-first loads +0x2C before the cursor, the reverse of the target. */
void fs_bufWrite_334E8(void) {
    u8 buf[8];
    s32 src;
    u32 chunk;
    s32 rem;
    s32 mis;
    u32 avail;
    s32 cur;
    u32 cnt;
    s32 cpsrc;
    u8 *cpdst;
    FsStream *g = (FsStream *)&gFsStream0_334e8_dst;
    u8 *p;

    p = buf;
    CALL(str_copyEnd)(p, &sStr_arse_1E280);
    src = (s32)p; rem = 8; CALL(fs_stub_00066200)(base);
    do {
        chunk = rem;
        avail = g->end - g->wrPos;
        if (avail < (u32)rem) {
            chunk = avail;
        } else {
            chunk = rem;
        }
        if (chunk != 0) {
            mis = src & 7;
            if (mis != 0) {
                mis = 8 - mis;
                if ((u32)mis < chunk) {
                    chunk = mis;
                }
                cnt = 0;
                if (chunk != 0) {
                    cpsrc = src; cpdst = &gFsStream0_334e8_dst;
                    do {
                        *cpdst = *(u8 *)cpsrc;
                        cnt += 1;
                        cpsrc += 1;
                        cpdst += 1;
                    } while (cnt < chunk);
                }
                CALL(fs_writeBytes_00066330)(base, g->wrPos, base, chunk);
            } else {
                CALL(fs_writeBytes_00066330)(base, g->wrPos, src, chunk);
            }
            g->wrPos += chunk;
            p = (u8 *)g->hdr, CALL(fs_piWriteWord_000662E8)(base, p, g->wrPos);
        }
        if (g->wrPos == g->end) {    /* hit segment end */
            cur = g->wrPos;
            g->committed = cur;
            CALL(fs_piWriteWord_000662E8)(base, g->hdr + 12, cur);
            if (g->wrPos != g->end) {
                CALL(fs_fatal_000661D8)(base, &sStr_Write_not_at_end_1E29C);
            }
            p = (u8 *)g->hdr, CALL(fs_piWriteWord_000662E8)(base, p + 8, 0x12340001);   /* kick DMA */
            if (p = (u8 *)g->hdr, CALL(fs_piReadWord_00066210)(base, p + 8) == 0x12340002) {
                goto spun1;
            }
        spin1:
            CALL(fs_yield_00066364)(base);
            if (p = (u8 *)g->hdr, CALL(fs_piReadWord_00066210)(base, p + 8) != 0x12340002) {
                goto spin1;
            }
        spun1:
            cur = g->data;                 /* rebase to saved start */
            g->wrPos = cur;
            p = (u8 *)g->hdr, CALL(fs_piWriteWord_000662E8)(base, p, cur);
            p = (u8 *)g->hdr, CALL(fs_piWriteWord_000662E8)(base, p + 8, 0x12340003);   /* kick second DMA */
            if (p = (u8 *)g->hdr, CALL(fs_piReadWord_00066210)(base, p + 8) == 0x12340002) {
                goto spun2;
            }
        spin2:
            CALL(fs_yield_00066364)(base);
            if (p = (u8 *)g->hdr, CALL(fs_piReadWord_00066210)(base, p + 8) != 0x12340002) {
                goto spin2;
            }
        spun2:;
        }
        rem -= chunk;
        src += chunk;
        if (rem < 0) {
            CALL(fs_fatal_000661D8)(base, &sStr_Write_ve_len_1E2B0);   /* underflow diag */
        }
        if (rem != 0) {
            CALL(fs_yield_00066364)(base);
        }
    } while (rem != 0);
    CALL(fs_stub_00066208)(base);
}
#undef base

// dma_startRead — STRUCTURAL PASS (0xD4 / 53 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue). A flag-gated record register-and-init routine.
//
//   void dma_startRead(int id, unsigned flags, int b, int c) {
//     if (flags & 7) {
//       callback((void*)0x0001E2C0, id);      // jal 0 (USO cb)
//     }
//     if (flags & 1) {
//       callback((void*)0x0001E2D8, c);       // 2nd USO cb
//     }
//     R *rec = (R*)(&D_0 + id * 0x44);         // id*0x44 record
//     rec->w_3C = 1;                            // mark active
//     callback3(flags, c);                      // 3rd USO cb
//     init(&rec->f_18, 0, 0, ...);              // init sub-block
//   }
//
// Struct-typing reference: a flag-driven registration / slot-init
//   leaf. The flags arg's low bits select optional setup callbacks
//   — `flags & 7` runs a USO-relocated callback (jal 0 → resolved
//   at load) with the fixed data-segment template 0x0001E2C0, and
//   `flags & 1` runs another with template 0x0001E2D8. It then
//   indexes a record array based at &D_0 with stride 0x44 (the
//   index computed as id*16 + id then *4 = id*0x44, the classic
//   shift/add multiply for a non-power-of-two struct size), sets
//   the per-record active flag at +0x3C, and runs a third callback
//   to initialize the record's sub-block at +0x18. A table-slot
//   register/activate node of the game_libs object subsystem (the
//   0x44-stride array is a sibling of the registry/record tables
//   mapped earlier in this vein; 0x0001E2C0 / 0x0001E2D8 are
//   deferred data-segment template-symbolization sites).
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks + &D_0
//   record-array (0x44 stride) + fixed data-seg templates
//   (0x0001E2C0/0x0001E2D8 unsymbolized).
// 2026-05-31: 59.02% -> 79.0% by fixing: (1) 2nd guard is `c & 1` not `flags & 1`;
//   (2) the 4th call is gl_func(rec, 0, 0, c, flags, c, rec+0x18) [7 args] not
//   (rec+0x18, 0, 0); (3) trailing stores rec->0x34=flags, rec->0x38=c, rec->0x40=1;
//   (4) templates via &D+0x1E2C0/0x1E2D8 (lui+addiu) not literal (lui+ori).
//   Remaining ~21% = USO reloc + register alloc. Name pre-checked: no extern reuse.
// EXACT 2026-10-15 (agent-c; was NM 76.4): the first callback takes flags as
//   a THIRD arg (target `or a2,s1,zero` in the jal delay; flags then lives in
//   s1 and is never homed) and the 7-arg call's 4th arg is the otherwise
//   unused param b (`lw a3,64(sp)`), not c: gl_func(rec, 0, 0, b, flags, c,
//   rec+0x18). Both fixes are the call-shape scan's missing-arg class.
/* Field view (run 448; the notes above predate the names): flags = dram, b = devAddr,
 * c = len. The 7-arg call is osPiStartDma(&rec->ioMesg, 0, OS_READ, devAddr, dram,
 * len, &rec->mq); the two checks are "read not aligned" / "bad read len".
 * DmaSlot: include/gdl/dma.h. */
void dma_startRead(int id, unsigned dram, int devAddr, int len) {
    DmaSlot *rec;
    if (dram & 7) {
        CALL(sys_fatal)(sDmaReadNotAligned, id, dram);
    }
    if (len & 1) {
        CALL(sys_fatal)(sDmaBadReadLen, len);
    }
    rec = &gDmaSlots[id];
    rec->busy = 1;
    CALL(dma_writebackCache)(dram, len);
    CALL(gl_osPiStartDma)(rec, 0, 0, devAddr, dram, len, rec->mq);
    rec->dram = dram;
    rec->len = len;
    rec->invalidate = 1;
}

// dma_startWrite — STRUCTURAL PASS (0xDC / 55 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue). The direct SIBLING / variant of dma_startRead
// (immediately above) — same flag-gated record register-and-init
// shape, different arg slots + template set.
//
//   void dma_startWrite(int id, int a1, unsigned flags, int d) {
//     if (flags & 7) {
//       callback((void*)0x0001E2EC, d);       // jal 0 (USO cb)
//     }
//     if (d & 1) {
//       callback((void*)0x0001E308, d);       // 2nd USO cb
//     }
//     R *rec = (R*)(&D_0 + id * 0x44);         // id*0x44 record
//     rec->w_3C = 1;                            // mark active
//     callback3(flags, d);                      // 3rd USO cb
//     init(&rec->f_18, 0, 1, a1);               // init sub-block
//   }
//
// Struct-typing reference: a flag-driven registration / slot-init
//   leaf, the sibling of dma_startRead. Identical structure:
//   low flag bits gate optional USO-relocated setup callbacks
//   (jal 0 → resolved at load) carrying fixed data-segment
//   templates — here `flags & 7` → 0x0001E2EC and `d & 1` →
//   0x0001E308 (vs dma_startRead's 0x0001E2C0 / 0x0001E2D8) —
//   then indexes the SAME &D_0 record array with stride 0x44
//   (id*16 + id then *4 = id*0x44 shift/add multiply), sets the
//   per-record active flag at +0x3C, and runs a third callback to
//   initialize the record's sub-block at +0x18. The only deltas vs
//   dma_startRead are the argument positions (flags arrives in
//   a2, the secondary gate keys off arg d) and the template pair.
//   The two together form a register/activate pair over the same
//   0x44-stride registry table of the game_libs object subsystem
//   (likely "register kind A" vs "register kind B"; 0x0001E2EC /
//   0x0001E308 are deferred data-segment template-symbolization
//   sites).
// EXACT (2026-07-11, un-wrapped from NM): the STRUCTURAL body below IS
//   byte-identical (48/48 words, %hi/%lo templates 0x1E2EC/0x1E308 +
//   id*0x44 record stride + jal-0 callbacks all resolve). The old
//   "byte-match deferred" note was wrong — the near-exact scan
//   under-counted it (jr's delay slot is `addiu sp`, not `nop`, so a
//   jr;nop-terminated word extractor bled into the successor and
//   reported phantom trailing diffs). make + cmp tenshoe==baserom clean.
/* Field view (run 448): a1 = devAddr, flags = dram, d = len.
 * osPiStartDma(&rec->ioMesg, 0, OS_WRITE, devAddr, dram, len, &rec->mq). */
void dma_startWrite(int id, int devAddr, unsigned dram, int len) {
    DmaSlot *rec;
    if (dram & 7) {
        CALL(sys_fatal)(sDmaWriteNotAligned, len);
    }
    if (len & 1) {
        CALL(sys_fatal)(sDmaBadWriteLen, len);
    }
    rec = &gDmaSlots[id];
    rec->busy = 1;
    CALL(dma_writebackCache)(dram, len);
    CALL(gl_osPiStartDma)(rec, 0, 1, devAddr, dram, len, rec->mq);
    rec->invalidate = 0;
}


/* dma_wait: deactivate/stop the id*0x44 registry record (sibling
 * closer of the dma_startWrite register/activate pair above). EXACT
 * 29/29 (2026-07-30) at unit default 7.1 -O2 -mips2 once the mis-split
 * is healed: the former 7-word orphan game_libs_func_00033940 (v0 =
 * &D + a0*68; t8 = v0->[0x3C]) was this function's stolen prologue —
 * true entry 0x33940, folded into the .s. The old "call-result respill
 * to sp+0x1C" cap-note misread the delay slots: `sw v0,0x1C(sp)` spills
 * BASE before each jal and `lw v0,0x1C(sp)` restores it (call results
 * are discarded) — plain IDO -O2 spill-slot coloring, reproduced
 * as-is. Residual &local slot (sp+0x24 vs 0x20) fixed by the decl-order
 * lever: declare `local` BEFORE `rec`.
 *   rec = &D + id*0x44;
 *   if (rec->[0x3C]) { cb(rec+0x18, &local, 1);
 *     if (rec->[0x40]) cb(rec->[0x34], rec->[0x38]);
 *     rec->[0x3C] = 0; }   (beqzl merges the common tail store) */
void dma_wait(int idx) {
    int local;
    DmaSlot *rec;
    rec = &gDmaSlots[idx];
    if (rec->busy != 0) {
        CALL(gl_osRecvMesg)(rec->mq, &local, 1);
        if (rec->invalidate != 0) {
            CALL(dma_invalCache)(rec->dram, rec->len);
        }
        rec->busy = 0;
    }
}

/* dma_read: 27-insn busy-wait + 2-call. */
void dma_read(int a0, int a1, int a2) {
    while (gDmaSlots[0].busy != 0) {
        FCALL(gl_osYieldThread)();
    }
    FCALL(dma_startRead)(0, a0, a1, a2);
    FCALL(dma_wait)(0);
}

/* dma_write: 27-insn busy-wait + 2-call wrapper. */
void dma_write(int a0, int a1, int a2) {
    while (gDmaSlots[0].busy != 0) {
        FCALL(gl_osYieldThread)();
    }
    FCALL(dma_startWrite)(0, a0, a1, a2);
    FCALL(dma_wait)(0);
}

/* dma_allocSlot: 22-insn table-scan helper. Walks 9 records at
 * &D_0 + 0x44 (stride 0x44); returns index of first record where
 * field_0x3C == 0; if none, calls gl_func(&D_0 + 0x1E31C) and returns 0. */
int dma_allocSlot(void) {
    DmaSlot *p = gDmaSlots + 1;
    int i;
    for (i = 1; i != DMA_NUM_SLOTS; i++) {
        if (p->busy == 0) return i;
        p++;
    }
    CALL(sys_fatal)(sDmaOutOfSlots);
    return 0;
}

extern int gl_func_00000000();
int dma_readAsync(int a0, int a1, int a2) {{
    int r = CALL(dma_allocSlot)(a0, a1, a2);
    CALL(dma_startRead)(r, a0, a1, a2);
    return r;
}}

extern int gl_func_00000000();
int dma_writeAsync(int a0, int a1, int a2) {{
    int r = CALL(dma_allocSlot)(a0, a1, a2);
    CALL(dma_startWrite)(r, a0, a1, a2);
    return r;
}}

// dma_init — STRUCTURAL PASS (0x78 / 30 words, no episode).
// 2026-05-27 lever pass: decl-order swap (f30 first) brought 24/30→26/30.
// Reverse-decl (end first) regressed to 22/30. Remaining 4 diffs are
// addiu-scheduling within the lui+addiu sequence (target schedules the 4
// loop-invariant pointer-setup addiu in reverse-reg order s3,s2,s1,s0; mine
// in s0,s1,s2,s3). 2026-05-29: PERMUTER CONFIRMED RESISTANT (ran -j4, 28k
// iters, floored at base score 85, never below) AND manual decl/advance/
// body reorderings don't flip it — the preheader address-setup ordering is a
// deterministic IDO scheduler choice, not C-reachable. Permanent 98.67% cap.
// 2026-07-15 re-probe: split decls + reverse init order moves the LUI group,
// the ADDIU group AND the coloring together (coloring = first-occurrence
// order) — the target's lui-ascend/addiu-descend split cannot be decoupled
// from C; as1 group-scheduling tie. Cap reconfirmed.
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue). A sweep / reset-all over the &D_0 registry table —
// the teardown counterpart to dma_startRead / dma_startWrite.
//
//   void dma_init(void) {
//     R   *rec = (R*)(&D_0 + 0x00);
//     u8  *f18 = (u8*)(&D_0 + 0x18);
//     u8  *f30 = (u8*)(&D_0 + 0x30);
//     u8  *end = (u8*)(&D_0 + 0x2D8);          // loop limit
//     do {
//       rec->w_3C = 0;                          // clear active flag
//       callback(f18, f30, 1);                  // jal 0 per record
//       rec  = (R*) ((char*)rec + 0x44);
//       f18 += 0x44;  f30 += 0x44;
//     } while (f30 != end);                      // ~10 records
//   }
//
// Struct-typing reference: a bulk reset over the SAME 0x44-stride
//   record array (based at &D_0) that dma_startRead and
//   dma_startWrite register individual slots into. It iterates
//   every record from &D_0 up to the limit &D_0+0x2D8 — with the
//   0x44 stride that is ((0x2D8-0x30)/0x44) = 0x0A ≈ 10 records —
//   zeroing each record's active flag at +0x3C (the very field the
//   register-one pair sets to 1) and invoking a USO-relocated
//   callback (jal 0 → resolved at load) per record, passing the
//   record's +0x18 and +0x30 sub-regions and a constant 1. The
//   register-one functions (000337AC / 00033880) + this reset-all
//   form the lifecycle trio for the registry table of the
//   game_libs object subsystem (per-frame or per-state-change
//   teardown before re-registration; the table is the collection
//   the snd_dispatchEvent interpreter iterates).
// BYTE-EXACT 30/30 2026-09-11 (agent-c): the 98.67% wrap's residual (the four
//   preheader `addiu sN,sN,K` cursor inits emitted s0..s3 where the target has
//   s3..s0, colours already right) was the eliminated-induction-variable shape of
//   docs/IDO_CODEGEN.md#basic-iv-elimination-leaves-dead-init-a670: the three
//   hand-stepped `+= 0x44` cursors are uopt-derived IVs of one counter k. Written
//   as `for (k = 0; k < 10; k++)` with every cursor derived inline (`D + k*0x44`
//   for the +0x3C flag store, `D + 0x18 + k*0x44` / `D + 0x30 + k*0x44` as the
//   call args), uopt emits the IV inits in ITS order (end s3, f18 s2, rec s1,
//   f30 s0), retargets the trip test onto the f30 IV vs the folded end D+0x2D8
//   (s3) and leaves no k corpse (k has only linear uses). Hand-stepped cursors
//   in any decl order stay at 4 swapped words. Ten records of 0x44 bytes.
//   Callee = the gl_func_00000000 blank (USO-reloc jal). Name pre-checked.
void dma_init(void) {
    int k;

    for (k = 0; k < 10; k++) {
        gDmaSlots[k].busy = 0;
        CALL(gl_osCreateMesgQueue)((char *)gDmaSlots + 0x18 + k * 0x44, (char *)gDmaSlots + 0x30 + k * 0x44, 1);
    }
}

// fs_bufWrite_33BE4 — STRUCTURAL PASS (0x2D4 / 181 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue). The SIBLING / variant of fs_bufWrite_334E8 — the same
// region/block allocator-management routine, flag-gated entry +
// different data-segment template.
//
//   void fs_bufWrite_33BE4(void *a, unsigned flags) {
//     if (flags & 1) {
//       callback(a, (void*)0x0001E330);       // jal 0 (USO cb)
//     }
//     B *base = &D_0_base;
//     callback(base);                          // 2nd USO cb
//     if (flags == 0) return;                  // gate
//     int TAG  = 0x12340002;                   // block sentinel
//     int used = *(int*)(&D_0 + 0x2C) - *(int*)(&D_0 + 0x08);
//     int mis  = (int)a & 7;                    // 8-byte align
//     if (used < flags) { ... }
//     ... walk / fit 0x12340002-tagged blocks (as in 000334E8) ...
//   }
//
// Struct-typing reference: a heap/region block manager, the direct
//   sibling of fs_bufWrite_334E8. Same core machinery: the magic
//   block-header sentinel 0x12340002 (`lui 0x1234; ori 0x0002`),
//   the used/free span from the global cursor pair (&D_0+0x08 start,
//   &D_0+0x2C current), and 8-byte-granule pointer alignment. The
//   deltas vs fs_bufWrite_334E8: this variant is FLAG-GATED on entry
//   (`flags & 1` selects whether the first USO-relocated setup
//   callback runs, jal 0 → resolved at load), uses the data-segment
//   template 0x0001E330 (vs 000334E8's 0x0001E280), takes a
//   zero-flags early-out, and is slightly larger (0x2D4 vs 0x2C4) —
//   consistent with this being the "allocate/grow with options"
//   entry vs 000334E8's "init/setup" entry of the SAME allocator.
//   Together with fs_bufWrite_334E8 these form the alloc front-end
//   for the snd_HandleSeqEvent_30AF4 0x45010 arena and the
//   MCamera_ctor / cam_createDefault_00033228 sub-record allocations
//   (0x12340002 is the shared heap block magic; 0x0001E280 /
//   0x0001E330 are the deferred template-symbolization sites).
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks + global
//   region cursors + 0x12340002 block-magic + flag gate / alignment
//   math — byte-match needs USO mnemonic disasm + allocator structs
//   typed. Real-C STRUCTURAL body below per the analysis (sibling
//   of fs_bufWrite_334E8). Byte-match deferred. Name pre-checked:
//   no extern reuse.
// fs_bufWrite_33BE4 — CORRECT-C RECONSTRUCTION (NM, no episode). PERMANENT CAP for byte-land.
//
// WHY THIS CANNOT BYTE-LAND (raw-.word USO form):
//   asm/nonmatchings/.../fs_bufWrite_33BE4.s is a flat `.word` dump and the
//   expected/.o (game_libs_post.c.o) carries ZERO relocations. Every call is
//   baked `0x0C000000` (jal 0) and every global ref is baked `lui 0 / addiu 0`
//   (or `lui 0 / lw N(.)`). These are USO-relocated sites patched at load time;
//   the resolved target is *not* in the object. A genuine C body calling real
//   functions / referencing real globals compiles to `jal <target>` + R_MIPS_26
//   and `lui hi / addiu lo` + R_MIPS_HI16/LO16 — i.e. NONZERO bytes that differ
//   from the expected unrelocated `0x0C000000` / `lui 0`. So the ONLY byte-exact
//   form is INCLUDE_ASM (the #else path, which bakes the raw words). A real C
//   definition would CHANGE the ROM. No episode — honest NON_MATCHING cap.
//   (Same family as fs_bufWrite_334E8 / 00033EB8 / 00030AF4; none have landed.)
//
// The body below is a faithful semantic reconstruction (correct-C decode
// progress), not a match. Decoded from objdump of expected game_libs_post.c.o:
//   * `cb`  = the USO-relocated dispatch callee (jal 0); takes the module
//             context `gCtx` as first arg, returns int (compared to sentinel).
//   * `gA`  = allocator-state struct: .cur(+8), .mark(+0x14), .save(+0x24),
//             .end(+0x2C)  [lw/sw at those offsets off a `lui 0` global].
//   * `gB`  = struct holding a register/DMA block ptr at +0x28; the pointed-to
//             block has fields at +0, +8 (status word, polled vs sentinel),
//             +0xC (length).  [lw 40(.) then +0/+8/+0xC].
//   * `gDst`= the USO-relocated destination buffer (`lui 0 / addiu 0`) the
//             unaligned head bytes are copied into.
//   * SENT  = 0x12340002 (lui 0x1234; ori 2) — block/DMA completion sentinel.
//   * a1 templates 0x0001E330 / 0x0001E344 / 0x0001E358 are deferred-symbol
//             rodata error/diag strings (lui 0x2; addiu -0x1Cxx).
// AUDIT REWRITE 2026-07 agent-h: 33EB8 recipe applied (per-SITE base-0 aliases,
// baked gl_ref_* USO data syms, goto spin loops, base dead-assign first call,
// unsigned sltu compares, de-named copy-loop cursors). Target reg map: s5=src
// (arg0), s4=rem, s0=flags gate copy, s3=sent 0x12340002 held, s2=chunk,
// s1=base pin. Direction is the WRITE/upload twin of 33EB8 (copy dest = base+0,
// copy src = arg); kick values 0x12340001/0x12340003 literal per site, polls
// compare against held sent.
// agent-c run 175 (80.70 -> 93.54, the 334E8 fixes): do-while outer loop and
// if / else window min (DECODE), and the flags PARAMETER is the one variable
// that later carries every 0x28 ring-register read (`flags = G->p28`): the
// target's s0 (flags gate copy, then `lui s0; lw s0,40(s0)`). The 0x28 reads
// go through a local base pointer g so no loop-invariant &G+0x28 is hoisted.
// Length 728 -> 720 (target 724, same distance).
// Then every ring word (+8 / +0x14 / +0x24 / +0x2C) through g as well: 93.54 -> 96.66,
// length 720 -> 724 = target.
// agent-c run 176 (96.66 -> 99.89): mis is reused for 8 - mis (the target keeps
// both in a0 / v1 like the copy cursors) and is computed inside `if (chunk != 0)`;
// the copy loop inits cpsrc first, on ONE line with cpdst, and bumps cpsrc first
// (colour tie-break + as1 order); the +8 bump is `*(g + 8) += chunk` with the
// call re-reading it, and the segment-end test compares two fresh reads before
// `cur` is named (no a2-coalesced cur web); src is a LOCAL copy of the parameter
// made after `rem = flags` (target moves s4 then s5 at entry).
// EXACT (same run): the first arm's a0 / a1 order around its jal is source LINE
// layout -- `if (flags & 1) { base = ...; call(base, fmt);` on ONE line gives
// the target's la a1 first / `addiu a0,s1,0` in the delay slot. C on the build path.
extern int gl_func_00000000();          /* jal 0x0 USO placeholder (all call sites) */
/* (the old per-site gl_d_33be4_8a.. aliases were retired in run 177: the heap
 * words are read through the local base pointer g below) */
extern u8 gFsStream1_33be4_dst;               /* base-0 alias: copy-loop dest (fresh lui/addiu into a0) */
extern u8 sStr_Write_bad_length_1E330;              /* baked USO data sym (lui 2 / addiu -0x1CD0) */
extern u8 sStr_Write_not_at_end_1E344;              /* baked USO data sym */
extern u8 sStr_Write_ve_len_1E358;              /* baked USO data sym */
void fs_bufWrite_33BE4(s32 src0, u32 flags) {
    s32 src;
    u8 *base;
    u32 chunk;
    s32 rem;
    s32 mis;
    u32 avail;
    s32 cur;
    u32 cnt;
    s32 cpsrc;
    u8 *cpdst;
    s32 sent;
    FsStream *g = (FsStream *)&gFsStream1_33be4_dst;

    rem = flags; src = src0;
    if (flags & 1) { base = (u8 *)&gFsStream1; CALL(fs_fatal_000661D8)(base, &sStr_Write_bad_length_1E330);
    }
    base = (u8 *)&gFsStream1;
    CALL(fs_stub_00066200)(base);
    if (flags != 0) {
        sent = 0x12340002;
        do {
        chunk = rem;
        avail = g->end - g->wrPos;
        if (avail < (u32)rem) {
            chunk = avail;
        } else {
            chunk = rem;
        }
        if (chunk != 0) {
            mis = src & 7;
            if (mis != 0) {
                mis = 8 - mis;
                if ((u32)mis < chunk) {
                    chunk = mis;
                }
                cnt = 0;
                if (chunk != 0) {
                    cpsrc = src; cpdst = &gFsStream1_33be4_dst;
                    do {
                        *cpdst = *(u8 *)cpsrc;
                        cnt += 1;
                        cpsrc += 1;
                        cpdst += 1;
                    } while (cnt < chunk);
                }
                CALL(fs_writeBytes_00066330)(base, g->wrPos, base, chunk);
            } else {
                CALL(fs_writeBytes_00066330)(base, g->wrPos, src, chunk);
            }
            g->wrPos += chunk;
            flags = g->hdr, CALL(fs_piWriteWord_000662E8)(base, flags, g->wrPos);
        }
        if (g->wrPos == g->end) {    /* hit segment end */
            cur = g->wrPos;
            g->committed = cur;
            CALL(fs_piWriteWord_000662E8)(base, g->hdr + 12, cur);
            if (g->wrPos != g->end) {
                CALL(fs_fatal_000661D8)(base, &sStr_Write_not_at_end_1E344);
            }
            flags = g->hdr, CALL(fs_piWriteWord_000662E8)(base, flags + 8, 0x12340001);   /* kick DMA */
            if (flags = g->hdr, CALL(fs_piReadWord_00066210)(base, flags + 8) == sent) {
                goto spun1;
            }
        spin1:
            CALL(fs_yield_00066364)(base);
            if (flags = g->hdr, CALL(fs_piReadWord_00066210)(base, flags + 8) != sent) {
                goto spin1;
            }
        spun1:
            cur = g->data;                 /* rebase to saved start */
            g->wrPos = cur;
            flags = g->hdr, CALL(fs_piWriteWord_000662E8)(base, flags, cur);
            flags = g->hdr, CALL(fs_piWriteWord_000662E8)(base, flags + 8, 0x12340003);   /* kick second DMA */
            if (flags = g->hdr, CALL(fs_piReadWord_00066210)(base, flags + 8) == sent) {
                goto spun2;
            }
        spin2:
            CALL(fs_yield_00066364)(base);
            if (flags = g->hdr, CALL(fs_piReadWord_00066210)(base, flags + 8) != sent) {
                goto spin2;
            }
        spun2:;
        }
        rem -= chunk;
        src += chunk;
        if (rem < 0) {
            CALL(fs_fatal_000661D8)(base, &sStr_Write_ve_len_1E358);   /* underflow diag */
        }
        if (rem != 0) {
            CALL(fs_yield_00066364)(base);
        }
        } while (rem != 0);
    }
    CALL(fs_stub_00066208)(base);
}

// fs_bufRead_33EB8 — STRUCTURAL PASS (0x2D0 / 180 words, no episode).
// Raw-.word USO form (game_libs). CLEAN SINGLE FUNCTION (1 jr, one
// prologue). The THIRD member of the fs_bufWrite_334E8 /
// fs_bufWrite_33BE4 allocator family — the heap RESET / RE-BASE entry.
//
//   void fs_bufRead_33EB8(void *a, unsigned flags) {
//     if (flags & 1) {
//       callback(a, (void*)0x0001E368);       // jal 0 (USO cb)
//     }
//     B *base = &D_0_base;
//     callback(base);                          // 2nd USO cb
//     if (flags == 0) return;                  // gate
//     int TAG2 = 0x12340002, TAG3 = 0x12340003;  // two block tags
//     int hdr  = *(int*)(&D_0 + 0x28);
//     int nv   = callback(base, hdr);          // 3rd USO cb
//     *(int*)(&D_0 + 0x08) = nv;               // RE-BASE start cursor
//     if (*(int*)(&D_0 + 0x2C) != *(int*)(&D_0 + 0x0C)) { ... }
//     ... walk blocks tagged 0x12340002 / 0x12340003 ...
//   }
//
// Struct-typing reference: the third entry of the region/block
//   allocator family (with fs_bufWrite_334E8 = init/setup,
//   fs_bufWrite_33BE4 = alloc/grow). Same flag-gated prologue
//   (`flags & 1` selects the first USO-relocated setup callback,
//   jal 0 → resolved at load) and a data-segment template, here
//   0x0001E368. The distinguishing behavior: it handles BOTH block
//   header magics — 0x12340002 AND 0x12340003 (two `lui 0x1234;
//   ori` pairs) — and, crucially, RE-WRITES the global heap START
//   cursor at &D_0+0x08 from a callback's return value (a heap
//   reset / re-base / compaction step), then compares the
//   &D_0+0x0C and &D_0+0x2C cursors. This is the allocator's
//   "reset / reclaim" front-end — the lifecycle complement to
//   000334E8 (init) and 00033BE4 (allocate). The trio is the heap
//   manager behind the snd_HandleSeqEvent_30AF4 0x45010 arena and the
//   MCamera_ctor / cam_createDefault_00033228 sub-record allocations
//   (block magics 0x12340002 / 0x12340003; templates 0x0001E280 /
//   0x0001E330 / 0x0001E368 are deferred symbolization sites).
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks + global
//   heap cursors (re-based) + dual 0x1234000{2,3} block-magic —
//   byte-match needs USO mnemonic disasm + allocator structs typed.
//   Real-C STRUCTURAL body below per the analysis (reset/reclaim
//   front-end completing the allocator trio with 000334E8 init +
//   00033BE4 alloc). Byte-match deferred. Name pre-checked: no
//   extern reuse.
// fs_bufRead_33EB8 — AUDIT REWRITE EXECUTED 2026-07-17 agent-h: 70.0 -> 90.3 NM.
// All 6 audit items applied: 16x gl_func_00000000 (jal 0), &sStr_Read_bad_length_1E368/37C/
// 394/3AC baked syms, per-SITE gl_d_33eb8_* base-0 aliases (one extern per access
// site — per-WORD aliases got their addresses CSE'd into s-regs, and volatile
// unfolds the %lo into a separate addiu, both wrong), unsigned sltu size compares,
// de-named copy-loop byte temp (t7 + sb -1(v0) cursor respell), de-named chunk,
// src-before-cpdst decl order (v1/v0 map), goto-mid inner flush loop (splits the
// two condition emissions onto 28d/28e), first-call arg0 = `base=(u8*)&D_00000000`
// dead-assign (copy-propagates to `lui s1; addiu a0,s1,0` — probe-verified).
// RESIDUAL CAPS (why not 100):
//   (a) the inner flush-loop condition's symbol address (28e) is single-use inside
//       an INNERMOST loop -> uopt invariant-hoists it into s3 (lui;addiu preamble +
//       lw 0(s3)) where target rematerializes lui;lw in-loop. goto form, volatile
//       cast, and -g3 all fail to suppress the hoist; the s3 occupancy renumbers
//       rem/dst/0x12340002 to s4/s5/s6 (target s3/s4/s5) through the whole body.
//   (b) scheduler: our loads reorder above the gl_d_33eb8_8a store after the
//       loop-head call (target keeps store-first source order + pre-branch lui a1
//       with nop delay). -O1 + single-struct probe reproduces the target's access
//       shapes/order EXACTLY but stack-allocates locals — the target pairs -O1-like
//       unhoisted per-site global access with -O2 regalloc; not reachable at any
//       single flag setting tried (-O2, -O2 -g3, -O1, volatile variants).
// agent-c run 175 (90.83 -> 98.70, length = target): BOTH caps above were one
// cause -- the heap-control words are fields of ONE struct reached through a
// local base pointer g (`*(s32 *)(g + off)`), not per-site globals: same-base
// accesses may alias, so uopt keeps the source store-before-load order (cap b,
// incl. the missing delay nop), and the g-relative 0x28 read is not hoisted out
// of the flush loop (cap a). The flags parameter is reused as the chunk length
// (target s0: flags copy, then len). An unused `s32 pad[4]` declared FIRST
// gives the target frame 80 (98.70 -> 98.71; declared last it is dropped).
// agent-c run 176 (98.71 -> 99.89): dst is a LOCAL copy of the parameter made
// after `rem = flags` (the 33BE4 fix: target moves rem to s3, then dst to s4 in
// the beqz delay); the new local takes one pad word (pad[3], frame 80 = target).
// EXACT (same run): the first arm's a0 / a1 order around its jal is source LINE
// layout -- `if (flags & 1) { base = ...; call(base, fmt);` on ONE line (the
// 33BE4 fix). C on the build path.


extern int gl_func_00000000();          /* jal 0x0 USO placeholder (all 16 call sites) */
/* (the old per-site gl_d_33eb8_8a.. aliases were retired in run 177: the heap
 * words are read through the local base pointer g below) */
extern u8 gFsStream2_33eb8_src;               /* base-0 alias: copy-loop src (fresh lui/addiu into v1) */
extern u8 sStr_Read_bad_length_1E368;              /* baked USO data sym (lui 2 / addiu -0x1C98) */
extern u8 sStr_Read_read_not_at_end_1E37C;              /* baked USO data sym */
extern u8 sStr_Read_write_not_at_end_1E394;              /* baked USO data sym */
extern u8 sStr_Read_ve_len_1E3AC;              /* baked USO data sym */
void fs_bufRead_33EB8(s32 dst0, u32 flags) {
    s32 pad[3];
    s32 dst;
    u8 *base;
    s32 rem;
    s32 tmp;
    u32 cnt;
    u8 *src;
    s32 cpdst;
    FsStream *g = (FsStream *)&gFsStream2_33eb8_src;

    rem = flags; dst = dst0;
    if (flags & 1) { base = (u8 *)&gFsStream2; CALL(fs_fatal_000661D8)(base, &sStr_Read_bad_length_1E368);
    }
    base = (u8 *)&gFsStream2;
    CALL(fs_stub_00066200)(base);
    if (flags != 0) {
        do {
            g->wrPos = CALL(fs_piReadWord_00066210)(base, g->hdr);
            if (g->rdPos == g->end) {
                tmp = CALL(fs_piReadWord_00066210)(base, g->hdr + 8);
                g->handshake = tmp;
                if (tmp == 0x12340001) {
                    if (g->rdPos != g->end) {
                        CALL(fs_fatal_000661D8)(base, &sStr_Read_read_not_at_end_1E37C);
                    }
                    if (g->wrPos != g->end) {
                        CALL(fs_fatal_000661D8)(base, &sStr_Read_write_not_at_end_1E394);
                    }
                    CALL(fs_piWriteWord_000662E8)(base, g->hdr + 8, 0x12340002); if (1) {}
                    tmp = g->data;
                    g->rdPos = tmp;
                    g->wrPos = tmp;
                    if (CALL(fs_piReadWord_00066210)(base, g->hdr + 8) == 0x12340003) {
                        goto flushed;
                    }
                flush:
                    CALL(fs_yield_00066364)(base);
                    if (CALL(fs_piReadWord_00066210)(base, g->hdr + 8) != 0x12340003) {
                        goto flush;
                    }
                flushed:
                    CALL(fs_piWriteWord_000662E8)(base, g->hdr + 8, 0x12340002);
                }
            }
            flags = g->wrPos - g->rdPos;
            if ((u32)rem < flags) {
                flags = rem;
            }
            if (flags != 0) {
                if ((dst & 7) != 0) {
                    if ((u32)(8 - (dst & 7)) < flags) {
                        flags = 8 - (dst & 7); if (flags) {}
                    }
                    cnt = 0;
                    CALL(fs_readBytes_00066264)(base, g->rdPos, base, flags);
                    if (flags != 0) {
                        src = (cpdst = dst, &gFsStream2_33eb8_src);
                        do {
                            *(u8 *)cpdst = *src;
                            cnt += 1;
                            cpdst += 1;
                            src += 1;
                        } while (cnt < flags);
                    }
                } else {
                    CALL(fs_readBytes_00066264)(base, g->rdPos, dst, flags);
                }
                g->rdPos = g->rdPos + flags;
            }
            rem -= flags;
            dst += flags;
            if (rem < 0) {
                CALL(fs_fatal_000661D8)(base, &sStr_Read_ve_len_1E3AC);
            }
            if (rem != 0) {
                CALL(fs_yield_00066364)(base);
            }
        } while (rem != 0);
    }
    CALL(fs_stub_00066208)(base);
}


/* sys_fatalSwapBuffer_00034180: device-object tick.  BYTE-EXACT 2026-09-05
 * (agent-g) as ONE 48-word function [0x34180,0x34240).
 *
 * BOUNDARY FIX: the former 8-byte orphan symbol sys_fatalSwapBuffer_00034180
 * (`lui v1,0; lw v1,0(v1)`, no jr ra, no prologue) was NOT a head fragment
 * to defer on -- it is this function's own first load, HOISTED ABOVE the
 * `addiu sp` prologue by the -O2 scheduler; splat cut the symbol at the sp
 * adjust and named the remainder gl_func_00034188 (78.15% NM wrap, "byte-
 * match deferred").  Forward-merged under the orphan's (earlier) address;
 * plain -O2 reproduces the hoist from pure C.  See docs/MATCHING_WORKFLOW.md
 * #feedback-callerset-t6-orphan-head-is-hoisted-prologue.
 *
 * The hoisted load has lo16 field 0 in the ROM words (game_libs bakes
 * addends: cf. 21D2C's `lw v1,0x2534`), so it is a DISTINCT symbol from the
 * later `&D_00000000 + 0x240` device loads -> base-0 alias gConsoleNode_3EF04_34180_dev
 * (undefined_syms_auto.txt).
 *
 * Coloring keys (all v0/v1 + held-base residuals, 33 -> 0 diffs):
 *  - fn-ptr calls INLINED as expressions -> `jalr t9` (a named `f` local
 *    colors a1);
 *  - `vt` NAMED, the device pointer an inline CSE temp -> vt claims v0 and
 *    the device temp v1 (docs/IDO_CODEGEN.md#feedback-ido-named-deref-web-claims-v0);
 *  - `&D_00000000` passed as the 2nd arg of the second vtable call -> the
 *    pre-call region has two &D uses, so IDO HOLDS the base in a1
 *    (`lui a1; addiu a1; lw v1,0x240(a1)`) instead of folding it;
 *  - `dev->f144 = (D->f204 ^= 1)` as ONE compound expression -> t8/t0/t2
 *    temps (a named `flag` colors a0);
 *  - `if (1) {}` BB barrier before the 2,000,000-iteration delay loop flips
 *    counter/bound v1/v0 -> v0/v1 (IDO unrolls the empty i++ loop x4 ->
 *    `addiu 4; bnel`).  Standalone 48/48, in-tree 48/48. */
extern char *gConsoleNode_3EF04_34180_dev;
void sys_fatalSwapBuffer_00034180(void) {
    char *vt;
    int i;

    vt = NODE(gConsoleNode_3EF04_34180_dev)->vptr;
    VT_SLOT(vt, 2).fn(gConsoleNode_3EF04_34180_dev + VT_SLOT(vt, 2).delta);
    CALL(sys_writebackDCacheAll)();
    while ((u32)CALL(osViGetCurrentLine)() < 0x1E0) {}
    vt = NODE(*(char **)((char *)&D_00000000 + 0x240))->vptr;
    CALL(osViSwapBuffer)(VT_SLOT(vt, 11).fn(*(char **)((char *)&D_00000000 + 0x240) + VT_SLOT(vt, 11).delta, &gGfxLib));
    *(int *)(*(char **)((char *)&D_00000000 + 0x240) + 0x144) = (*(int *)((char *)&D_00000000 + 0x204) ^= 1);
    if (1) {}
    for (i = 0; i < 2000000; i++) {}
}

// sys_fatalHaltLoop — STRUCTURAL PASS + BUNDLE BOUNDARY NOTE
// (0x218 / 134 words, no episode). Raw-.word USO form (game_libs).
//
// MULTI-FUNCTION USO BUNDLE. The .s has SEVEN jr $ra but only ONE
// stack-frame prologue (the 27BDFF40 at the very top). The other
// six jr's cluster densely in the tail (0x343D8 / 0x343EC / 0x3441C
// / 0x34428 / 0x34434 / 0x34440 / 0x34450 — note the repeated
// 3-word spacing) and have NO addiu $sp before them: they are tiny
// LEAF accessor functions that don't allocate a stack frame, which
// is why the "one prologue ⇒ one function" heuristic FALSELY reads
// this as a single function. Splat could not separate them in this
// relocatable USO segment. Only the NAMED LEADING function is
// decoded; the ~6 trailing no-frame leaves are a DEFERRED USO
// RE-SPLIT (tracked with the other game_libs_post.c multi-jr
// boundary notes; NOT fixable with mnemonic split-fragments.py /
// merge-fragments — raw-.word relocatable USO needs the
// spimdisasm-USO migration).
//
// Leading fn sys_fatalHaltLoop (0x34240..~0x343D8):
//   void sys_fatalHaltLoop(int a2) {
//     R *r = *(R**)&D_0;
//     Desc d;                                  // local at sp+0x40
//     callback(&d, -1);                         // jal 0 (USO cb)
//     r->w_38 = 1;                              // mark initialized
//     callback(&D_0, *(int*)(r + 0x34), 1);     // 2nd USO cb
//     if (*(int*)0x0001E21C != 0) {             // data-seg template
//       callback(&D_0); callback(&d); ...
//     }
//   }
// i.e. a subsystem / object INITIALIZER: builds a local descriptor
// on the stack (sp+0x40), runs setup USO-relocated callbacks
// (jal 0 → resolved at load) keyed off a data-segment template at
// 0x0001E21C, sets the initialized flag in the &D_0-rooted record
// (r->0x38 = 1), and fans out further callbacks. The bundled tail
// leaves are its companion no-frame accessors (getters into the
// record this fn initializes).
//
// Struct-typing reference: the constructor/init entry of the
//   device/object family whose per-frame tick is gl_func_00034188
//   (same &D_0-rooted record, vtable-style indirection); 0x0001E21C
//   is a deferred data-segment template-symbolization site.
// Caps (DEFERRED): raw-word USO + USO-reloc jal-0 callbacks +
//   data-seg template — byte-match needs USO mnemonic disasm +
//   boundary re-split (the 6 no-frame trailing leaves need
//   spimdisasm-USO migration). Real-C STRUCTURAL body below for the
//   NAMED leading function only — bundled tail leaves untouched.
//   Byte-match deferred. Name pre-checked: no extern reuse.
// EXACT 2026-10-16 (87.4 -> 100): the record pointer, the poll arg, the two
//   cb args and the config table were all one &D_00000000 placeholder. Target
//   has distinct symbols: gConsoleNode_3EF04_34240_G (record ptr, address hoisted to s4),
//   gGfxLib_34240_X / gGfxLib_34240_Y (cb args, fresh lui/addiu each), gSysDevBlock_3A4E8_34240_P (poll
//   arg, s3, rematerialized per loop) and the table gl_fatalHaltExitCombo (pinned to its
//   real address; `&D_00000000 + 0x1E21C` folds the first test into
//   `lui; lw -7652`, a zero-offset symbol keeps `lw 0(s2)`). No param (the
//   old `a2` homed a0). d[0x80] + saved34 declared before the named pointers
//   = frame 0xC0; `dp = d` assigned in the first call's arg; the empty
//   `if (gConsoleNode_3EF04_34240_G) {}` after the first store keeps `addiu s1,sp,64` next to
//   its use instead of right after `sw s1`.
extern int D_00000000;
extern char *gConsoleNode_3EF04_34240_G;
extern char gl_fatalHaltExitCombo, gGfxLib_34240_X, gSysDevBlock_3A4E8_34240_P, gGfxLib_34240_Y;
#define CONMGR ((ConsoleMgr *)gConsoleNode_3EF04_34240_G) /* agent-c run 535: gdl/console.h; d is the PadCtl pad_open fills */
void sys_fatalHaltLoop(void) {
    char d[0x80];
    int saved34;
    char *cfg;
    char *s0;
    char *dp;

    CONMGR->unk38 = 1;
    if (gConsoleNode_3EF04_34240_G) {}
    CALL(pad_open)(dp = d, -1);
    saved34 = CONMGR->input;
    CALL(gfx_viBlack)(&gGfxLib_34240_X, 1);

    cfg = &gl_fatalHaltExitCombo;
    s0 = cfg;
    if (*(int *)s0 != 0) {
        do {
            CALL(pad_sync_0006719C)(&gSysDevBlock_3A4E8_34240_P);
            CALL(pad_update)(dp);
            if (PADCTL(dp)->pressed != 0) {
                if (PADCTL(dp)->pressed == *(int *)s0) {
                    s0 += 4;
                } else {
                    s0 = cfg;
                }
            }
        } while (*(int *)s0 != 0);
    }

    CALL(gfx_setVideoMode)(0);
    CALL(gfx_viBlack)(&gGfxLib_34240_Y, 0);

    VT_SLOT(CONMGR->node.vptr, 2).fn(gConsoleNode_3EF04_34240_G + VT_SLOT(CONMGR->node.vptr, 2).delta);
    CALL(sys_fatalSwapBuffer_00034180)();
    CALL(sys_fatalSwapBuffer_00034180)();

    for (;;) {
        CONMGR->input = (int)dp;
        if (PADCTL(dp)->held != 0) {
            CALL(sys_fatalSwapBuffer_00034180)();
        }
        if (PADCTL(dp)->released & 0x40000) {
            break;
        }
        if (PADCTL(dp)->pressed & 0x100) {
            CALL(heap_printStats)();
            CALL(dbg_printThreads)();
        }
        CALL(pad_sync_0006719C)(&gSysDevBlock_3A4E8_34240_P);
        CALL(pad_update)(dp);
    }
    CALL(gfx_setVideoMode)(0x202);
    CONMGR->unk38 = 0;
    CONMGR->input = saved34;
}
#undef CONMGR

// Indexed read from the segment-base int table: return D[a0]. Builds byte-exact
// as plain C (single &D_00000000 segment-base ref, resolves to addr 0). No
// episode (reloc-blind base) but the C body is the build path (moves %).
int dbg_threadName(int a0) {
    return *(int *)((char *)&D_00000000 + a0 * 4);
}

/* dbg_threadStateName: selector -> address of a 0xC-stride table entry
 * (segment data +0x1E3BC + 0xC*k): a0 == 2 -> k=0, 3 -> 1, 5 -> 2, 1 -> 3,
 * anything else (incl. 4/6/7/8) -> 4.
 * BOUNDARY FIX (2026-09-05, agent-g): ONE function that splat had split
 * into FIVE symbols -- 343F4 (9-word `jr t6` jumptable dispatcher + the
 * case-2 arm), 34424 / 34430 / 3443C (three 3-word `lui v0,2; jr ra; addiu`
 * arms "matched" as `return (int)(&D_00000000 + K);` stubs WITH fake-exact
 * episodes, now deleted) and 34448 (the 4-word `lui; addiu; jr ra; nop`
 * default block, formerly its own -O2 -g3 TRUNCATE_TEXT carve-out unit
 * game_libs_g3_34448.c, retired -- plain -O2 emits the unfilled jr delay
 * of a switch fn's final return block). The old "leaf-branch-past-end CAP"
 * note is RETIRED: the beqz lands on the fn's own default block. The fn IS
 * contiguous, 0x343F4..0x34458 = 0x64 / 25 words; this unit's
 * TRUNCATE_TEXT grew 0x17a38 -> 0x17a48 to cover the absorbed block.
 * WIRED via REPLACE_FUNC_BODY donor splice: the real C lives in the IDO
 * 7.1 -O2 donor unit game_libs_o2_343F4.c (25/25 word-exact); the splice
 * renames the switch's donor-local .rodata jumptable reloc to
 * dbg_threadStateName_rodata (pinned to the USO table at +0x19B8).
 * Body below is a placeholder for the splice. (The NM bodies in this file
 * that call a `game_libs_func_0003443C` are placeholder decodes of a
 * TextReloc jal to symIdx 3, not calls into this fn's case arm.) */
int dbg_threadStateName(int a0) {
    volatile int ret = 0x1E3EC;
    if (a0 == 2) {
        ret = 0x1E3BC;
    }
    return ret;
}
