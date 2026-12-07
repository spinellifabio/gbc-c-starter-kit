#pragma bank 255

#include "audio.h"

#include <gb/gb.h>
#include <stdint.h>

#include "bgm.h"

#define SFX_CH_PULSE2 0x22u  /* NR51 bits of the channel */
#define SFX_CH_NOISE  0x88u
#define PAN_CENTER    0xFFu  /* NR51 mask: 0x0F = right only, 0xF0 = left only */

typedef struct {
    uint8_t ch;      /* SFX_CH_* */
    uint8_t prio;    /* higher wins */
    uint8_t frames;  /* how long it holds its priority, ~ envelope length */
    uint8_t pan;
    uint8_t r1;      /* NR21 / NR41: duty + length */
    uint8_t r2;      /* NR22 / NR42: volume envelope */
    uint8_t r3;      /* NR23 / NR43: freq low / noise polynomial */
    uint8_t r4;      /* NR24 / NR44: trigger (+ freq high) */
} SfxPreset;

uint8_t g_sfx_ticks;
uint8_t g_sfx_prio;

/* Frequencies from examples/sound/sound.c LUT (GB freq register values) */
static const SfxPreset sfx_table[SFX_COUNT] = {
    /* SFX_UI_MOVE:   C4, 50% duty, vol 8, fast decay (1 envelope step) */
    { SFX_CH_PULSE2, 1u,  8u, PAN_CENTER, 0x80u, 0x81u, 0x83u, 0x87u },
    /* SFX_UI_SELECT: A4, 75% duty, vol 12, fast decay */
    { SFX_CH_PULSE2, 2u, 11u, PAN_CENTER, 0xC0u, 0xC1u, 0xBAu, 0x87u },
    /* SFX_UI_BACK:   F3, 25% duty, vol 6, fast decay */
    { SFX_CH_PULSE2, 2u,  6u, PAN_CENTER, 0x40u, 0x61u, 0x44u, 0x87u },
    /* SFX_STEP:      noise, vol 5, fast decay — soft low thud */
    { SFX_CH_NOISE,  0u,  5u, PAN_CENTER, 0x00u, 0x51u, 0x61u, 0x80u },
    /* SFX_PICKUP:    A5, 75% duty, vol 10, fast decay — bright chirp */
    { SFX_CH_PULSE2, 3u, 10u, PAN_CENTER, 0xC0u, 0xA1u, 0xDDu, 0x87u },
    /* SFX_ERROR:     G2, 50% duty, vol 8, slow decay (7 steps) — low buzz */
    { SFX_CH_PULSE2, 3u, 52u, PAN_CENTER, 0x80u, 0x87u, 0x9Eu, 0x86u },
    /* SFX_STAR:      A5, 12.5% duty, vol 9, long shimmer */
    { SFX_CH_PULSE2, 3u, 59u, PAN_CENTER, 0x00u, 0x97u, 0xDDu, 0x87u },
    /* SFX_CRACK:     noise, vol 15, fast decay — sharp snap */
    { SFX_CH_NOISE,  3u, 14u, PAN_CENTER, 0x00u, 0xF1u, 0x33u, 0x80u },
    /* SFX_DING:      A5, 50% duty, vol 12, slow decay — cup ding */
    { SFX_CH_PULSE2, 3u, 45u, PAN_CENTER, 0x80u, 0xC4u, 0xDDu, 0x87u },
};

void audio_init(void) BANKED {
    NR52_REG = 0x80u;  /* APU on */
    NR50_REG = 0x77u;  /* max volume both speakers */
    NR51_REG = 0xFFu;  /* route all channels to both outputs */
}

/* Replay the requested song after APU power-on */
static void bgm_restart(void) {
    if (g_bgm_cur != BGM_NONE) bgm_play((BgmSongId)g_bgm_cur);
}

void audio_set_enabled(uint8_t enabled) BANKED {
    if (enabled) {
        audio_init();
        bgm_restart();     /* a song requested while off starts now */
    } else {
        NR52_REG = 0x00u;  /* APU power off; all channel registers reset to 0 */
        g_sfx_ticks = 0u;
    }
}

/* Silence the channel too — otherwise a note with no length/envelope decay
 * keeps sounding indefinitely while paused, producing a stuck drone on any
 * screen that pauses BGM (e.g. options). */
void bgm_pause(void) BANKED {
    g_bgm_paused = 1u;
    NR12_REG = 0x00u;
    NR14_REG = 0x80u;
}

void bgm_resume(void) BANKED { g_bgm_paused = 0u; }

/* NR50 has 8 levels: one step every frames/8 VBLs */
static void fade_start(uint8_t dir, uint8_t frames) {
    g_fade_dir = BGM_FADE_NONE;
    g_fade_period = (uint8_t)(frames >> 3u);
    if (!g_fade_period) g_fade_period = 1u;
    g_fade_cnt = g_fade_period;
    g_fade_dir = dir;
}

void bgm_fade_in(uint8_t frames) BANKED {
    if (!(NR52_REG & 0x80u)) return;
    NR50_REG = 0x00u;
    fade_start(BGM_FADE_IN, frames);
}

void bgm_fade_out(uint8_t frames) BANKED {
    if (!(NR52_REG & 0x80u)) {
        bgm_stop();  /* drop the request */
        return;
    }
    fade_start(BGM_FADE_OUT, frames);
}

void sfx_play(SfxId id) BANKED {
    const SfxPreset *p = &sfx_table[id];

    if (!(NR52_REG & 0x80u)) return;
    if (g_sfx_ticks && p->prio < g_sfx_prio) return;
    g_sfx_prio = p->prio;
    g_sfx_ticks = p->frames;

    NR51_REG = (uint8_t)((NR51_REG & (uint8_t)~p->ch) | (p->pan & p->ch));
    if (p->ch == SFX_CH_NOISE) {
        NR41_REG = p->r1;
        NR42_REG = p->r2;
        NR43_REG = p->r3;
        NR44_REG = p->r4;
    } else {
        NR21_REG = p->r1;
        NR22_REG = p->r2;
        NR23_REG = p->r3;
        NR24_REG = p->r4;
    }
}
