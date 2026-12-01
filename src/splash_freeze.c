/* "GAME FREEZE" parody splash. Shows: OAM sprites driven by a ROM path table,
 * CGB palette swap, SFX. */
#pragma bank 255

#include "splash.h"

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

#include "audio.h"
#include "utils.h"

#include "splash_freeze_logo.h"
#include "splash_particles.h"

#define TILE_STAR     SPLASH_SPRITE_TILE
#define TILE_SPARKLE  (SPLASH_SPRITE_TILE + 2u)
#define TILE_FLAKE    (SPLASH_SPRITE_TILE + 4u)
#define OBJ_PALETTE   3u /* treasure palette: gold, brown, white */
#define PARTICLES     8u
#define STAR_STEPS    32u

/* Star path (OAM coordinates), top right to bottom left across the logo. */
static const uint8_t star_x[STAR_STEPS] = {
    168, 163, 158, 153, 148, 143, 138, 133, 128, 123, 118, 113, 108, 103, 98, 93,
     88,  83,  78,  73,  68,  63,  58,  53,  48,  43,  38,  33,  28,  23, 18,  0
};
static const uint8_t star_y[STAR_STEPS] = {
     24,  26,  29,  32,  35,  38,  41,  44,  47,  50,  54,  58,  62,  66,  70,  74,
     78,  82,  86,  90,  94,  98, 102, 106, 110, 114, 118, 122, 126, 130, 134,  0
};

/* Sparkles under the logo, staggered so they stay far from 10 per scanline. */
static const uint8_t spark_x[PARTICLES] = { 28, 46, 62, 78, 94, 112, 130, 146 };
static const uint8_t spark_y[PARTICLES] = { 96, 108, 100, 116, 98, 112, 102, 118 };

static void show_particles(uint8_t tile, uint8_t fall) {
    for (uint8_t i = 0u; i < PARTICLES; i++) {
        set_sprite_tile(i, tile);
        move_sprite(i, spark_x[i], (uint8_t)(spark_y[i] + fall));
    }
}

static void animate(const palette_color_t *pal) {
    uint8_t i;

    splash_fade(pal, SPLASH_FADE_IN);

    /* 1. Shooting star. The last table entry parks it off screen. */
    sfx_play(SFX_STAR);
    set_sprite_tile(0u, TILE_STAR);
    for (i = 0u; i < STAR_STEPS; i++) {
        move_sprite(0u, star_x[i], star_y[i]);
        if (splash_wait(2u)) return;
    }

    /* 2. Logo. */
    set_banked_map(BANK(splash_freeze_logo), 2u, 7u,
                   splash_freeze_logo_WIDTH / 8u, splash_freeze_logo_HEIGHT / 8u,
                   splash_freeze_logo_map);
    sfx_play(SFX_DING);
    if (splash_wait(20u)) return;

    /* 3. Sparkles fall... */
    for (i = 0u; i < PARTICLES; i++) {
        set_sprite_prop(i, OBJ_PALETTE);
    }
    for (i = 0u; i < 24u; i++) {
        show_particles(TILE_SPARKLE, i);
        if (splash_wait(2u)) return;
    }

    /* 4. ...and everything freezes: snowflakes stop in mid-air, silence. */
    show_particles(TILE_FLAKE, 23u);
    if (_cpu == CGB_TYPE) {
        palette_color_t ice[4] = {
            RGB8(150,200,240), RGB8(255,255,255), RGB8( 80,140,200), RGB8( 20, 50,120)
        };
        splash_palette(ice, 0u);
    } else {
        BGP_REG = 0x90u; /* DMG: washed out */
    }
    if (splash_wait(48u)) return;

    /* 5. Crack, thaw. */
    sfx_play(SFX_CRACK);
    splash_palette(pal, 0u);
    show_particles(TILE_SPARKLE, 23u);
    splash_wait(36u);
}

void splash_game_freeze(void) BANKED {
    /* index 0 background, 1 icicles, 2 shadow, 3 lettering */
    palette_color_t pal[4] = {
        RGB8(  0,  0, 40), RGB8(120,200,255), RGB8(150, 90,  0), RGB8(255,215, 60)
    };

    splash_begin(pal);
    load_banked_bkg(BANK(splash_freeze_logo), SPLASH_TILE_FIRST,
                    splash_freeze_logo_TILE_COUNT, splash_freeze_logo_tiles);
    load_banked_sprite(BANK(splash_particles), SPLASH_SPRITE_TILE,
                       splash_particles_TILE_COUNT, splash_particles_tiles);
    set_sprite_prop(0u, OBJ_PALETTE);

    animate(pal);
    splash_end(pal);
}
