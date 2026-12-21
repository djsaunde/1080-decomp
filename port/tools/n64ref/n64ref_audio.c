/* n64ref_audio: a mupen64plus audio plugin that writes the game's AI output to a WAV (plan 15.14).
 *
 * Every AiLenChanged (the game's osAiSetNextBuffer: AI_DRAM_ADDR / AI_LEN) appends that buffer, 16-bit
 * stereo, to $N64REF_AUDIO_OUT (default n64ref_audio.wav), and its length in frames to the same path +
 * ".len" (one per line), so the buffer sizes the game picked can be compared with the port's. The WAV's
 * rate is the AI's (VI clock / (DACRATE + 1)). The core emulates AI timing itself; nothing is played.
 * Built by build.sh next to n64ref; n64ref loads it when --audio-out is given. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define M64P_PLUGIN_PROTOTYPES 1
#include "m64p_types.h"
#include "m64p_plugin.h"

static AUDIO_INFO sAi;
static FILE *sWav, *sLen;
static uint32_t sFrames, sRate = 32000;

static void put32(FILE *f, uint32_t v) {
    uint8_t b[4] = {v, v >> 8, v >> 16, v >> 24};
    fwrite(b, 1, 4, f);
}
static void header(void) {
    fseek(sWav, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, sWav);
    put32(sWav, 36 + sFrames * 4);
    fwrite("WAVEfmt ", 1, 8, sWav);
    put32(sWav, 16);
    put32(sWav, 1 | (2 << 16));
    put32(sWav, sRate);
    put32(sWav, sRate * 4);
    put32(sWav, 4 | (16 << 16));
    fwrite("data", 1, 4, sWav);
    put32(sWav, sFrames * 4);
    fseek(sWav, 0, SEEK_END);
}

EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle core, void *ctx, void (*debug)(void *, int, const char *)) {
    const char *out = getenv("N64REF_AUDIO_OUT");
    char len[4096];
    (void)core, (void)ctx, (void)debug;
    if (out == NULL) out = "n64ref_audio.wav";
    sWav = fopen(out, "wb");
    snprintf(len, sizeof len, "%s.len", out);
    sLen = fopen(len, "w");
    if (sWav == NULL || sLen == NULL) {
        fprintf(stderr, "n64ref_audio: cannot write %s\n", out);
        return M64ERR_FILES;
    }
    header();
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginShutdown(void) {
    if (sWav) {
        header();
        fclose(sWav);
        sWav = NULL;
    }
    if (sLen) {
        fclose(sLen);
        sLen = NULL;
    }
    return M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *type, int *version, int *api, const char **name, int *caps) {
    if (type) *type = M64PLUGIN_AUDIO;
    if (version) *version = 0x010000;
    if (api) *api = 0x020000;
    if (name) *name = "n64ref audio capture";
    if (caps) *caps = 0;
    return M64ERR_SUCCESS;
}
EXPORT void CALL AiDacrateChanged(int system) {
    uint32_t clock = system == SYSTEM_PAL ? 49656530 : system == SYSTEM_MPAL ? 48628316 : 48681812;
    sRate = clock / (*sAi.AI_DACRATE_REG + 1);
    if (sWav) header();
}
EXPORT void CALL AiLenChanged(void) {
    uint32_t addr = *sAi.AI_DRAM_ADDR_REG & 0xFFFFFF, len = *sAi.AI_LEN_REG & 0x3FFF8, i;
    if (sWav == NULL) return;
    for (i = 0; i < len; i += 4) { /* RDRAM is host-order u32 words: L in the high half */
        uint32_t w;
        int16_t s[2];
        memcpy(&w, sAi.RDRAM + ((addr + i) & 0x7FFFFC), 4);
        s[0] = (int16_t)(w >> 16);
        s[1] = (int16_t)w;
        fwrite(s, 2, 2, sWav); /* little-endian host */
    }
    sFrames += len / 4;
    fprintf(sLen, "%u\n", len / 4);
}
EXPORT int CALL InitiateAudio(AUDIO_INFO info) {
    sAi = info;
    return 1;
}
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL ProcessAList(void) {}
EXPORT void CALL SetSpeedFactor(int percent) { (void)percent; }
EXPORT void CALL VolumeUp(void) {}
EXPORT void CALL VolumeDown(void) {}
EXPORT int CALL VolumeGetLevel(void) { return 100; }
EXPORT void CALL VolumeSetLevel(int level) { (void)level; }
EXPORT void CALL VolumeMute(void) {}
EXPORT const char *CALL VolumeGetString(void) { return "100%"; }
