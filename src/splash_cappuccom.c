/* "CAPPUCCOM" parody splash. Shows: raster effect, the LCD ISR changes SCX per
 * scanline so only the steam rows wave. Background only. */
#pragma bank 255

#include "splash.h"

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

#include "audio.h"
#include "game_system.h"
#include "utils.h"

#include "splash_cappuccom_cup.h"
#include "splash_cappuccom_logo.h"

#define LOGO_X      2u
#define LOGO_Y      4u
#define CUP_X       8u
#define CUP_Y       7u
/* Steam: the top 24 pixel rows of the cup image. */
#define STEAM_TOP    (CUP_Y * 8u)
#define STEAM_BOTTOM (STEAM_TOP + 23u)

static void animate(const palette_color_t *pal) {
    splash_fade(pal, SPLASH_FADE_IN);

    lcd_wobble_start(STEAM_TOP, STEAM_BOTTOM);
    for (uint8_t f = 0u; f < 96u; f++) {
        if ((f & 3u) == 0u) lcd_wobble_tick();
        if (splash_wait(1u)) return;
    }

    sfx_play(SFX_DING);
    for (uint8_t f = 0u; f < 48u; f++) {
        if ((f & 3u) == 0u) lcd_wobble_tick();
        if (splash_wait(1u)) return;
    }
}

void splash_cappuccom(void) BANKED {
    /* index 0 background, 1 steam, 2 shadow, 3 lettering and cup */
    palette_color_t pal[4] = {
        RGB8(  0, 40,140), RGB8(200,220,255), RGB8( 0, 10, 60), RGB8(255,210,  0)
    };

    splash_begin(pal);
    load_banked_bkg(BANK(splash_cappuccom_logo), SPLASH_TILE_FIRST,
                    splash_cappuccom_logo_TILE_COUNT, splash_cappuccom_logo_tiles);
    load_banked_bkg(BANK(splash_cappuccom_cup), splash_cappuccom_cup_TILE_ORIGIN,
                    splash_cappuccom_cup_TILE_COUNT, splash_cappuccom_cup_tiles);
    set_banked_map(BANK(splash_cappuccom_logo), LOGO_X, LOGO_Y,
                   splash_cappuccom_logo_WIDTH / 8u, splash_cappuccom_logo_HEIGHT / 8u,
                   splash_cappuccom_logo_map);
    set_banked_map(BANK(splash_cappuccom_cup), CUP_X, CUP_Y,
                   splash_cappuccom_cup_WIDTH / 8u, splash_cappuccom_cup_HEIGHT / 8u,
                   splash_cappuccom_cup_map);

    animate(pal);
    splash_end(pal);
}
