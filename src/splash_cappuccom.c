/* "CAPPUCCOM" parody splash. Shows: three BG palettes picked per tile row through
 * the CGB attribute map (blue bevel, gold, brown with white specks) and a steam
 * animation done by swapping two map tiles. The O is a mug. Background only. */
#pragma bank 255

#include "splash.h"

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

#include "audio.h"
#include "bgm.h"
#include "utils.h"

#include "splash_cappuccom_logo.h"
#include "splash_cappuccom_steam.h"

#define MAP_COL      1u                       /* picture is 18x5 tiles, centred */
#define MAP_ROW      6u
#define STEAM_COL    (MAP_COL + 13u)          /* 2 tiles over the mug, top tile row */
#define STEAM_TILES  2u
#define STEAM_FRAMES 3u
#define STEAM_STEP   8u                       /* frames per steam frame */
#define SLOT_MID     2u                       /* BG slots of palettes 1 and 2 (splash.h) */
#define SLOT_LOW     3u

#if splash_cappuccom_logo_TILE_ORIGIN + splash_cappuccom_logo_TILE_COUNT > splash_cappuccom_steam_TILE_ORIGIN
#error "cappuccom picture overlaps the steam tiles"
#endif
#if splash_cappuccom_steam_TILE_ORIGIN + splash_cappuccom_steam_TILE_COUNT > SPLASH_SPRITE_TILE
#error "cappuccom steam overflows the splash scratch tiles"
#endif

static void steam_frame(uint8_t n) {
    set_banked_map(BANK(splash_cappuccom_steam), STEAM_COL, MAP_ROW, STEAM_TILES, 1u,
                   splash_cappuccom_steam_map + n * STEAM_TILES);
}

static void animate(const palette_color_t *pal) {
    uint8_t f;

    splash_fade(pal, SPLASH_FADE_IN);
    bgm_play(BGM_CAPPUCCOM_JINGLE);

    for (f = 0u; f < 96u; f++) {
        if (splash_wait(1u)) return;
        if (f % STEAM_STEP == 0u) steam_frame((uint8_t)((f / STEAM_STEP) % STEAM_FRAMES));
    }

    sfx_play(SFX_DING);
    for (f = 0u; f < 48u; f++) {
        if (splash_wait(1u)) return;
        if (f % STEAM_STEP == 0u) steam_frame((uint8_t)((f / STEAM_STEP) % STEAM_FRAMES));
    }
}

void splash_cappuccom(void) BANKED {
    /* The picture keeps fixed indexes; the palette of each tile row gives them
     * their meaning:
     *   rows 0-2 : black, blue, light blue (bevel), yellow (idx 3 = same brightness rank
     *             on every row, so DMG, which only has palette 0, stays consistent)
     *   row 3    : black, blue, brown, yellow
     *   row 4    : black, blue, brown, white (specks); also the steam tiles. */
    palette_color_t pal[12] = {
        RGB8(  0,  0,  0), RGB8( 24, 56,230), RGB8(110,170,255), RGB8(255,214,  0),
        RGB8(  0,  0,  0), RGB8( 24, 56,230), RGB8(168, 88,  8), RGB8(255,214,  0),
        RGB8(  0,  0,  0), RGB8( 24, 56,230), RGB8(168, 88,  8), RGB8(255,255,255)
    };

    splash_begin(pal, 3u);
    load_banked_bkg(BANK(splash_cappuccom_logo), splash_cappuccom_logo_TILE_ORIGIN,
                    splash_cappuccom_logo_TILE_COUNT, splash_cappuccom_logo_tiles);
    load_banked_bkg(BANK(splash_cappuccom_steam), splash_cappuccom_steam_TILE_ORIGIN,
                    splash_cappuccom_steam_TILE_COUNT, splash_cappuccom_steam_tiles);
    set_banked_map(BANK(splash_cappuccom_logo), MAP_COL, MAP_ROW,
                   splash_cappuccom_logo_WIDTH / 8u, splash_cappuccom_logo_HEIGHT / 8u,
                   splash_cappuccom_logo_map);
    steam_frame(0u);
    if (_cpu == CGB_TYPE) {
        VBK_REG = 1u;
        fill_bkg_rect(MAP_COL, (uint8_t)(MAP_ROW + 3u), 18u, 1u, SLOT_MID);
        fill_bkg_rect(MAP_COL, (uint8_t)(MAP_ROW + 4u), 18u, 1u, SLOT_LOW);
        fill_bkg_rect(STEAM_COL, MAP_ROW, STEAM_TILES, 1u, SLOT_LOW);
        VBK_REG = 0u;
    }

    animate(pal);
    splash_end(pal);
}
