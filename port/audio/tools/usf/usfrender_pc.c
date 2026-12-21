/* usfrender's window into lazyusf2's internals: the CPU's PC (its --watchdog).  Compiled with lazyusf2's
 * own defines (-DDYNAREC on x86-64): usf_state_t's layout depends on them. */
#include "usf/usf.h"
#include "usf/usf_internal.h"
uint32_t usfrender_pc(void *state) {
    return USF_STATE->PC != NULL ? USF_STATE->PC->addr : 0;
}
uint32_t usfrender_gpr(void *state, int r) { return (uint32_t)USF_STATE->reg[r]; }
const void *usfrender_rdram(void *state) { return USF_STATE->g_rdram; }
