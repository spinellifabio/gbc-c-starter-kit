#pragma bank 255

#include "splash.h"

#include <gb/gb.h>
#include <gb/cgb.h>
#include <gb/metasprites.h>
#include <gbdk/console.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "game_system.h"
#include "input.h"
#include "lang.h"
#include "utils.h"

#define FADE_STEP_FRAMES 4u

/* BGP per fade level (DMG ignores CGB palettes). */
static const uint8_t dmg_levels[4] = { 0xE4u, 0xF9u, 0xFEu, 0xFFu };

void splash_palette(const palette_color_t *pal, uint8_t level) BANKED {
    if (_cpu == CGB_TYPE) {
        palette_color_t scaled[4];
        for (uint8_t i = 0u; i < 4u; i++) {
            scaled[i] = color_darken(pal[i], level);
        }
        set_bkg_palette(0u, 1u, scaled);
    } else {
        BGP_REG = dmg_levels[level];
        OBP0_REG = dmg_levels[level];
    }
}

void splash_fade(const palette_color_t *pal, uint8_t direction) BANKED {
    for (uint8_t step = 0u; step < 4u; step++) {
        splash_palette(pal, (direction == SPLASH_FADE_OUT) ? step : (uint8_t)(3u - step));
        for (uint8_t f = 0u; f < FADE_STEP_FRAMES; f++) {
            wait_vbl_done();
        }
    }
}

void splash_begin(const palette_color_t *pal) BANKED {
    WY_REG = 144u;
    HIDE_WIN;
    SCX_REG = 0u;
    SCY_REG = 0u;
    splash_palette(pal, 3u);
    cls();
    clear_attr_map();

    /* Hide any sprite left over from a prior scene (e.g. a reset from
     * gameplay); hide_sprites_range() updates the GBDK shadow OAM, and
     * wait_vbl_done() lets the VBlank DMA transfer flush it to hardware. */
    hide_sprites_range(0u, 40u);
    wait_vbl_done();
}

uint8_t splash_wait(uint8_t frames) BANKED {
    while (frames--) {
        wait_vbl_done();
        if (get_pressed() & (J_START | J_A)) {
            flush_input();
            return 1u;
        }
    }
    return 0u;
}

void splash_end(const palette_color_t *pal) BANKED {
    lcd_wobble_stop();
    splash_fade(pal, SPLASH_FADE_OUT);
    hide_sprites_range(0u, 40u);
    cls();
    clear_attr_map();
    /* Scenes after the splashes (intro) rely on this background colour. */
    set_solid_bkg(BKG_COLOR_SPLASH);
    BGP_REG = 0xE4u;
    OBP0_REG = 0xE4u;
    wait_vbl_done();
}

void splash_text(LangStringId id_text, uint8_t frames) BANKED {
    palette_color_t pal[4] = {
        BKG_COLOR_SPLASH, RGB8(140,140,140), RGB8(200,200,200), RGB8(255,255,255)
    };
    splash_begin(pal);

    const char *text = lang_str(id_text);
    gotoxy((uint8_t)((20u - strlen(text)) / 2u), 9u);
    printf("%s", text);

    splash_fade(pal, SPLASH_FADE_IN);
    splash_wait(frames);
    splash_end(pal);
}

/* The boot splashes, in order: one line each. */
void splash_sequence(void) BANKED {
    splash_game_freeze();
    splash_cappuccom();
    /* splash_text(STR_SPLASH_PRESENTS, 120u); */
}
