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

static uint8_t splash_npal; /* palettes of the running splash (1..6, see splash.h) */

/* DMG has no colour: rank the 4 colours by brightness (lightest = shade 0),
 * then darken each shade by `level`.  */
static uint8_t dmg_palette(const palette_color_t *pal, uint8_t level) {
    uint8_t lum[4];
    uint8_t reg = 0u;
    uint8_t i, j;
    for (i = 0u; i < 4u; i++) {
        palette_color_t c = pal[i];
        lum[i] = (uint8_t)(((c & 31u) << 1) + (((c >> 5) & 31u) * 5u >> 1) + ((c >> 10) & 31u));
    }
    for (i = 0u; i < 4u; i++) {
        uint8_t shade = level;
        for (j = 0u; j < 4u; j++) {
            if (lum[j] > lum[i]) shade++;
        }
        if (shade > 3u) shade = 3u;
        reg |= (uint8_t)(shade << (i << 1));
    }
    return reg;
}

/* Sprite ramp for DMG (particles: transparent, outline, body, highlight), so the
 * highlight stays light whatever the background palette ranks. */
static const palette_color_t particle_ramp[4] = {
    RGB8(0,0,0), RGB8(73,68,89), RGB8(140,146,158), RGB8(232,240,236)
};

/* pal = 4 colours per palette. Palette 0 goes to BG slot 0, palette i >= 1 to
 * slot i + 1 (slot 1 is the menu highlight). */
void splash_palette(const palette_color_t *pal, uint8_t level) BANKED {
    if (_cpu == CGB_TYPE) {
        palette_color_t scaled[4];
        for (uint8_t p = 0u; p < splash_npal; p++) {
            for (uint8_t i = 0u; i < 4u; i++) {
                scaled[i] = color_darken(pal[(uint8_t)(p * 4u + i)], level);
            }
            set_bkg_palette(p ? (uint8_t)(p + 1u) : 0u, 1u, scaled);
        }
    } else {
        BGP_REG = dmg_palette(pal, level);
        OBP0_REG = dmg_palette(particle_ramp, level);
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

void splash_begin(const palette_color_t *pal, uint8_t npal) BANKED {
    splash_npal = npal;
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
    splash_fade(pal, SPLASH_FADE_OUT);
    hide_sprites_range(0u, 40u);
    cls();
    clear_attr_map();
    object_palettes_load();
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
    splash_begin(pal, 1u);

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
