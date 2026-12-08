/* "GAME FREEZE" parody splash. Shows: OAM sprites driven by a ROM path table,
 * CGB palette swap, SFX. The screen is white: palette colour 0 is the background
 * and clear_screen() already fills the screen with it. */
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
#define OBJ_PALETTE   3u /* borrowed from the treasure; splash_end() restores it */
#define PARTICLES     8u
#define STAR_STEPS    32u
#define FALL_STEPS    21u /* fall = step / 2: 0..10 px */
#define LOGO_COL      2u /* picture is 16x6 tiles, centred */
#define LOGO_ROW      6u

#if splash_freeze_logo_TILE_ORIGIN + splash_freeze_logo_TILE_COUNT > SPLASH_SPRITE_TILE
#error "freeze logo overflows the splash scratch tiles"
#endif

/* Star path (OAM coordinates), top right to bottom left across the picture. */
static const uint8_t star_x[STAR_STEPS] = {
    168, 163, 158, 153, 148, 143, 138, 133, 128, 123, 118, 113, 108, 103, 98, 93,
     88,  83,  78,  73,  68,  63,  58,  53,  48,  43,  38,  33,  28,  23, 18,  0
};
static const uint8_t star_y[STAR_STEPS] = {
     46,  48,  50,  53,  55,  57,  59,  61,  64,  66,  68,  70,  73,  75,  77,  79,
     82,  84,  86,  88,  90,  93,  95,  97,  99, 102, 104, 106, 108, 111, 113,   0
};

/* Sparkles under the icicles (picture ends at screen y 96), staggered so they
 * stay far from 10 per scanline. */
static const uint8_t spark_x[PARTICLES] = { 28, 46, 62, 78, 94, 112, 130, 146 };
static const uint8_t spark_y[PARTICLES] = { 110, 115, 112, 117, 111, 116, 113, 114 };

static void show_particles(uint8_t tile, uint8_t fall) {
    for (uint8_t i = 0u; i < PARTICLES; i++) {
        set_sprite_tile(i, tile);
        move_sprite(i, spark_x[i], (uint8_t)(spark_y[i] + fall));
    }
}

static void set_particle_colours(uint8_t frozen) {
    if (_cpu == CGB_TYPE) {
        /* index 0 transparent, 1 outline, 2 body, 3 highlight. The sparkle body
         * must stay darker than the white background. */
        palette_color_t grey[4] = {
            RGB8(  0,  0,  0), RGB8( 73, 68, 89), RGB8(140,146,158), RGB8(232,240,236)
        };
        palette_color_t ice[4] = {
            RGB8(  0,  0,  0), RGB8( 62,119,121), RGB8( 96,161,154), RGB8(232,240,236)
        };
        set_sprite_palette(OBJ_PALETTE, 1u, frozen ? ice : grey);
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

    /* 2. Sparkles fall... */
    sfx_play(SFX_DING);
    for (i = 0u; i < PARTICLES; i++) {
        set_sprite_prop(i, OBJ_PALETTE);
    }
    for (i = 0u; i < FALL_STEPS; i++) {
        show_particles(TILE_SPARKLE, (uint8_t)(i >> 1));
        if (splash_wait(3u)) return;
    }

    /* 3. ...and everything freezes: snowflakes stop in mid-air, silence. */
    show_particles(TILE_FLAKE, 10u);
    set_particle_colours(1u);
    if (_cpu == CGB_TYPE) {
        palette_color_t ice[4] = {
            RGB8(205,232,236), RGB8( 62,119,121), RGB8( 96,161,154), RGB8( 20, 50, 80)
        };
        splash_palette(ice, 0u);
    } else {
        splash_palette(pal, 1u); /* DMG: one shade darker */
    }
    if (splash_wait(48u)) return;

    /* 4. Crack, thaw. */
    sfx_play(SFX_CRACK);
    splash_palette(pal, 0u);
    set_particle_colours(0u);
    show_particles(TILE_SPARKLE, 10u);
    splash_wait(36u);
}

void splash_game_freeze(void) BANKED {
    /* index 0 background, 1 shading, 2 icicles, 3 lettering */
    palette_color_t pal[4] = {
        RGB8(255,255,255), RGB8( 95,102,111), RGB8( 96,161,154), RGB8(  0,  0,  0)
    };

    splash_begin(pal, 1u);
    load_banked_bkg(BANK(splash_freeze_logo), splash_freeze_logo_TILE_ORIGIN,
                    splash_freeze_logo_TILE_COUNT, splash_freeze_logo_tiles);
    load_banked_sprite(BANK(splash_particles), SPLASH_SPRITE_TILE,
                       splash_particles_TILE_COUNT, splash_particles_tiles);
    set_particle_colours(0u);
    set_sprite_prop(0u, OBJ_PALETTE);

    set_banked_map(BANK(splash_freeze_logo), LOGO_COL, LOGO_ROW,
                   splash_freeze_logo_WIDTH / 8u, splash_freeze_logo_HEIGHT / 8u,
                   splash_freeze_logo_map);

    animate(pal);
    splash_end(pal);
}
