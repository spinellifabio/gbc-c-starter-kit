/* Headless audio checks (see tests/test_rom.py). No add_VBL(): the player is
 * ticked by hand, so timing is exact. */
#include <gb/gb.h>
#include <stdint.h>

#include "audio.h"
#include "bgm.h"
#include "harness.h"

static void tick(uint16_t frames) {
    while (frames--) bgm_vbl_update();
}

void main(void) {
    uint8_t bank;

    audio_set_enabled(0u);
    bgm_play(BGM_TITLE);
    sfx_play(SFX_PICKUP);
    tick(4u);
    CHECK(!g_sfx_ticks && g_bgm_cur == BGM_TITLE && !(NR52_REG & 0x80u));

    bgm_pause();                /* sound enabled from the options screen */
    audio_set_enabled(1u);
    tick(2u);
    CHECK(NR12_REG == 0u);
    bgm_resume();
    bank = CURRENT_BANK;
    tick(40u);
    CHECK(NR12_REG == 0xF0u);
    CHECK(CURRENT_BANK == bank);

    tick(500u);
    CHECK(g_bgm_cur == BGM_TITLE);          /* loops */
    bgm_play(BGM_SPLASH_JINGLE);
    tick(200u);
    CHECK(g_bgm_cur == BGM_NONE && NR12_REG == 0u);  /* one-shot */

    bgm_play(BGM_TITLE);
    tick(2u);
    sfx_play(SFX_STEP);
    CHECK(NR42_REG == 0x51u && NR12_REG == 0xF0u && NR51_REG == 0xFFu);
    sfx_play(SFX_PICKUP);                   /* higher priority preempts */
    CHECK(g_sfx_prio == 3u && NR22_REG == 0xA1u);
    sfx_play(SFX_UI_MOVE);                  /* lower priority is dropped */
    CHECK(g_sfx_prio == 3u && NR22_REG == 0xA1u);
    tick(1u);
    CHECK(NR12_REG == 0xA0u);               /* ducked */
    tick(20u);
    CHECK(NR12_REG == 0xF0u);               /* restored */

    bgm_fade_out(16u);                      /* one step every 2 frames */
    tick(8u);
    CHECK(NR50_REG == 0x33u);
    tick(8u);
    CHECK(g_bgm_cur == BGM_NONE && NR12_REG == 0u && NR50_REG == 0x77u);

    bgm_play(BGM_GAMEPLAY);
    bgm_fade_in(16u);
    CHECK(NR50_REG == 0u);
    tick(14u);
    bank = NR50_REG;                        /* full volume after 7 steps */
    tick(2u);                               /* the next step ends the fade */
    CHECK(bank == 0x77u && NR50_REG == 0x77u && g_fade_dir == BGM_FADE_NONE);

    bgm_fade_out(16u);                      /* fast slot pick: new song mid-fade */
    tick(10u);
    bgm_play(BGM_TITLE);
    tick(10u);
    CHECK(g_bgm_cur == BGM_TITLE && NR50_REG == 0x77u);

    bgm_fade_in(16u);
    NR50_REG = 0x77u;                       /* as if a fade-out ended in between */
    tick(4u);
    CHECK(NR50_REG == 0x77u && g_fade_dir == BGM_FADE_NONE);

    bgm_play(BGM_CAPPUCCOM_JINGLE);
    tick(96u);                              /* over before the splash's ding */
    CHECK(g_bgm_cur == BGM_NONE);
    bgm_play(BGM_TREASURE_FANFARE);
    tick(200u);
    CHECK(g_bgm_cur == BGM_NONE);
    bgm_play(BGM_INTRO);
    tick(500u);
    CHECK(g_bgm_cur == BGM_INTRO);          /* loops */

    test_finish();
}
