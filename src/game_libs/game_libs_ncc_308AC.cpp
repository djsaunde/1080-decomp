#include "../../include/uso_call.h"  /* NCC donors build without -I include */
/* IDO 7.1 NCC (C++) donor for snd_SetChannel8Mode (0xF8 / 62 words = the old
 * 7-word head snd_SetChannel8Mode + gl_func_000308C8, one function; neither
 * 0x308AC's successor 0x308C8 is exported nor called). Mode setter for a
 * module-local state block: mode / f8 / fC / f1C in the head, per-mode f4 / f14 /
 * f1C, then f10 = f14 and two blank-import emits ((s8)f4 as `lb a1,7(a1)`, the
 * float f10 in a1 as `lw a1,16(a1)`).
 * The block is FILE-LOCAL data (static): as1 reuses one `lui at` for the tail
 * f14 load + f10 store only for the same local symbol, and keeps the store ahead
 * of the jal (lb in the delay) only when the lb hits that same symbol. Per-site
 * C++ references stop uopt from CSE-ing &A308 into v0 outside the head (the head's
 * four stores are the only v0 CSE in the target). The donor's .bss reloc is
 * renamed snd_SetChannel8Mode_bss by the splice and pinned to 0 (the USO
 * relocs bake section-relative offsets 0x0..0x1C); D_308AC_k* are the second
 * data block (offsets 0x1868..0x1870), pinned to 0.
 * Spliced into game_libs_post.c.o via REPLACE_FUNC_BODY (agent-c run 136). */
typedef float f32;
typedef signed char s8;
typedef struct { int mode; int f4; int f8; int fC; f32 f10; f32 f14; f32 f18; f32 f1C; } St308;
#ifdef PORT /* the block is SndCueQueues at bootup bss +0x338 (the splice pins this .bss there; snd_TriggerChannel8Cue
             * and the tick's gSndCueQueues_307A8_* tokens use it): a file-local static here was a private copy per
             * donor, so snd_SetChannel8Mode's mode / level / floor never reached the tick (trick attack: the
             * channel-8 level sat at 0.0 where the N64 holds the 0.1 floor; plan 15.14, against the real game) */
extern "C" char port_bootup_bss[];
#define A308 (*(St308 *)(port_bootup_bss + 0x338))
#else
static St308 A308;
#endif
extern "C" int gl_func_00000000(...);
extern "C" void gl_func_00000000_f(int, f32);
extern "C" char kRo_snd_SetChannel8Mode_1868[], kRo_snd_SetChannel8Mode_186C[], kRo_snd_SetChannel8Mode_1870[];
/* the kRo_snd_SetChannel8Mode pool (gl_data.h), named section offsets: each per-site token above is
 * relocated against the RoData base, so token + K reads RoData+K (edg cannot include audio.h) */
#define kRoF_0p01_1868  0x1868 /* RoData+0x1868: f32 0.01 (head: f1C) */
#define kRoF_0p1_186C   0x186C /* RoData+0x186C: f32 0.1 (mode 0: f14) */
#define kRoF_0p004_1870 0x1870 /* RoData+0x1870: f32 0.004 (mode 2: f1C) */
extern "C" void snd_SetChannel8Mode(int mode) {
    A308.mode = mode;
    A308.f8 = 0;
    A308.fC = 0;
    A308.f1C = *(f32 *)(kRo_snd_SetChannel8Mode_1868 + kRoF_0p01_1868);
    switch (mode) {
    case 0:
        { f32 &r = A308.f14; r = *(f32 *)(kRo_snd_SetChannel8Mode_186C + kRoF_0p1_186C); }
        XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x01000800, 0.0f);
        return;
    case 1:
        { int &r = A308.f4; r = 0; }
        { f32 &r = A308.f14; r = 0.5f; }
        break;
    case 2:
        { int &r = A308.f4; r = 8; }
        { f32 &r = A308.f14; r = 0.5f; }
        { f32 &r = A308.f1C; r = *(f32 *)(kRo_snd_SetChannel8Mode_1870 + kRoF_0p004_1870); }
        break;
    }
    { f32 &r = A308.f10; f32 &q = A308.f14; r = q; }
    { int &r = A308.f4; CALL(AudioThread_QueueCmdS8)(0x06000800, (s8)r); }
    { f32 &r = A308.f10; XCALL(gl_func_00000000_f, AudioThread_QueueCmdF32)(0x01000800, PORT_IBITS(r)); }
}
