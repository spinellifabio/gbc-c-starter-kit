#pragma bank 255

#include <gb/gb.h>
#include <stdio.h>
#include "game_over.h"
#include "bgm.h"
#include "game_settings.h"
#include "utils.h"
#include "lang.h"

/* Indexed by GameOverReason. */
static const LangStringId REASON_STR[GAME_OVER_COUNT] = {
    STR_GAMEOVER_TITLE,     /* GAME_OVER_DEFAULT */
    STR_GAMEOVER_TIME_UP,   /* GAME_OVER_TIME_UP */
    STR_GAMEOVER_LIVES,     /* GAME_OVER_LIFE_LOST */
    STR_GAMEOVER_CAUGHT     /* GAME_OVER_CAUGHT */
};

void show_game_over_screen(GameOverReason reason, uint16_t score) BANKED {
    /* Initialize clean scene (disable LCD, hide sprites, clear VRAM, reset palettes) */
    scene_init_clean();
    set_solid_bkg(BKG_COLOR_GAMEOVER);
    fade_to_black(1u); /* draw unseen, fade in below */

    /* Display game over title centered vertically at row 8 */
    print_centered(lang_str(REASON_STR[reason]), 8u);

    /* Display score if not zero */
    if (score > 0u) {
        char score_str[6];  /* Up to 5 digits + null terminator */
        int_to_str(score, score_str, 5u);

        /* Display score label at row 10 */
        print_centered(lang_str(STR_SCORE_LABEL), 10u);

        /* Display score value next to label */
        gotoxy(13u, 10u);
        for (uint8_t i = 0u; i < 5u; i++) {
            printf("%c", score_str[i]);
        }
    }

    /* Fade in from black */
    bgm_play(BGM_GAMEOVER_STING);
    fade_from_black(12u);

    /* Wait a moment before allowing input (180 frames = ~3 seconds at 60 FPS) */
    uint8_t wait_frames = 180u;
    while (wait_frames--) {
        wait_vbl_done();
    }

    /* Show continue prompt at row 16 (near bottom) */
    print_centered(lang_str(STR_PRESS_START), 16u);

    /* Wait for any key */
    wait_any_key();
}
