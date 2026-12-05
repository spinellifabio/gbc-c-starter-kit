#include <gb/gb.h>
#include <gb/cgb.h>
#include <gb/metasprites.h>
#include <gbdk/console.h>

#include <stdint.h>
#include <stdio.h>

#include "player_idle.h"
#include "player_run.h"
#include "woman.h"
#include "cat_idle.h"
#include "intro_bg.h"
#include "game_objects.h"
#include "dialogue.h"
#include "input.h"
#include "intro.h"
#include "lang.h"
#include "utils.h"
#include "vram_layout.h"

/* Cast: lead = Alex (player_idle/player_run, OBJ palettes 0-2), buddy =
 * woman (OBJ palettes 6-7), cat = cat_idle (OBJ palette 5). Uploaded in
 * game_system.c. The woman sheet is: frame 0 idle front, 1-6 run right. */
#define CAT_PALETTE 5u
#define WOMAN_PALETTE 6u

/* Background art lives in the boot scratch tiles; BG palette slots 0-1 are
 * the dialogue text and the menu highlight, so the scenery starts at 2. */
#define INTRO_BG_FIRST_PALETTE 2u
#if intro_bg_TILE_ORIGIN < SPLASH_TILE_FIRST || intro_bg_TILE_ORIGIN + intro_bg_TILE_COUNT > 256
#error "intro_bg tiles must stay inside the boot scratch range (vram_layout.h)"
#endif
#if INTRO_BG_FIRST_PALETTE + intro_bg_PALETTE_COUNT > 8
#error "intro_bg needs more than the 6 free BG palette slots"
#endif

#define RUN_FRAMES_PER_DIR 6u
#define DIR_RIGHT 0u
#define DIR_FRONT 3u

#define CUTSCENE_ANIM_DELAY 6u
#define CUTSCENE_SPEED 1u
#define CUTSCENE_IDLE_HOLD_FRAMES 60u

#define LEAD_START_X 16u
#define BUDDY_START_X 32u
#define LEAD_TARGET_X 84u
#define BUDDY_TARGET_X 100u
#define LEAD_Y 92u
#define BUDDY_Y 100u
/* Start x is off screen (> 167): the scroll brings the cat in from the right
 * and it ends (CAT_X - 68) clear of the buddy's target. */
#define CAT_X 190u
#define CAT_Y 102u
#define CAT_OAM 8u
#define CAT_ANIM_FRAMES 30u

/* Slow right-to-left drift: SCX +1 every SCROLL_FRAMES_PER_PX frames, capped so
 * the view (SCX/8 + 20 cols) never leaves the 32-col map. The 20-col picture is
 * repeated into cols 20-31 (tile + attribute) to fill the strip scrolled in. */
#define SCROLL_FRAMES_PER_PX 2u
#define SCROLL_MAX_PX 96u
#define MAP_COLS 32u

/* Breeze: a few grass tufts bend 1 px (top 4 rows) and back. Each swaying tile
 * gets a right and a left variant in free scratch tiles; the sway only rewrites
 * single map cells (no per-frame tile uploads). Cost: 6 VRAM tiles, 0 WRAM
 * beyond the locals. */
#define SWAY_TILE_FIRST 243u
#define SWAY_KINDS 3u
#define SWAY_STEP_FRAMES 16u
#define SWAY_CELLS 10u
#if intro_bg_TILE_ORIGIN + intro_bg_TILE_COUNT > SWAY_TILE_FIRST \
    || SWAY_TILE_FIRST + SWAY_KINDS * 2u > SPLASH_SPRITE_TILE
#error "intro sway tiles must sit between intro_bg and the splash particle tiles"
#endif

/* Base tiles of the swaying tufts (intro_bg map values, see res/tiles/intro_bg.c). */
static const uint8_t sway_base[SWAY_KINDS] = {169u, 171u, 232u};

typedef struct {
    uint8_t col;
    uint8_t row;
    uint8_t kind;   /* index into sway_base */
    uint8_t phase;  /* offset in sway steps, makes the breeze travel */
} SwayCell;

static const SwayCell sway_cells[SWAY_CELLS] = {
    {  6u,  0u, 0u, 0u }, { 12u,  0u, 0u, 1u }, {  2u,  1u, 1u, 3u },
    { 12u,  1u, 1u, 2u }, {  7u, 12u, 0u, 0u }, { 11u, 12u, 1u, 1u },
    { 14u, 12u, 0u, 2u }, {  8u, 12u, 2u, 3u }, { 13u, 12u, 2u, 1u },
    {  6u, 14u, 2u, 2u },
};

/* Builds the bent copies of each sway tile: top 4 rows shifted 1 px, vacated
 * pixel filled with colour 1 (the grass base). Planar 2bpp: 2 bytes per row. */
static void upload_sway_tiles(void) {
    uint8_t buf[16u];

    SWITCH_ROM(BANK(intro_bg));
    for (uint8_t k = 0u; k < SWAY_KINDS; k++) {
        const uint8_t *src = &intro_bg_tiles[(uint16_t)(sway_base[k] - intro_bg_TILE_ORIGIN) * 16u];
        for (uint8_t dir = 0u; dir < 2u; dir++) {
            for (uint8_t i = 0u; i < 16u; i += 2u) {
                uint8_t lo = src[i];
                uint8_t hi = src[i + 1u];
                if (i < 8u) {
                    if (dir == 0u) {
                        lo = (uint8_t)((lo >> 1) | 0x80u);
                        hi = (uint8_t)(hi >> 1);
                    } else {
                        lo = (uint8_t)((lo << 1) | 1u);
                        hi = (uint8_t)(hi << 1);
                    }
                }
                buf[i] = lo;
                buf[i + 1u] = hi;
            }
            set_bkg_data((uint8_t)(SWAY_TILE_FIRST + k * 2u + dir), 1u, buf);
        }
    }
}

/* Refreshes one tuft: frames 0/2 upright, 1 bent right, 3 bent left. */
static void sway_update_cell(uint8_t idx, uint8_t step) {
    const SwayCell *c = &sway_cells[idx];
    uint8_t f = (uint8_t)((step + c->phase) & 3u);
    uint8_t tile = sway_base[c->kind];
    if (f & 1u) {
        tile = (uint8_t)(SWAY_TILE_FIRST + c->kind * 2u + (f >> 1));
    }
    VBK_REG = 0u;
    set_bkg_tile_xy(c->col, c->row, tile);
    if (c->col < MAP_COLS - 20u) {
        set_bkg_tile_xy((uint8_t)(c->col + 20u), c->row, tile);
    }
}

static void draw_intro_background(void) {
    uint8_t row_buf[MAP_COLS];

    DISPLAY_OFF;
    VBK_REG = 0u;
    load_banked_bkg(BANK(intro_bg), intro_bg_TILE_ORIGIN, intro_bg_TILE_COUNT, intro_bg_tiles);
    SWITCH_ROM(BANK(intro_bg));
    upload_sway_tiles();
    if (_cpu == CGB_TYPE) {
        set_bkg_palette(INTRO_BG_FIRST_PALETTE, intro_bg_PALETTE_COUNT, intro_bg_palettes);
    }
    for (uint8_t row = 0u; row < 18u; row++) {
        const uint16_t base = (uint16_t)row * 20u;
        for (uint8_t col = 0u; col < MAP_COLS; col++) {
            row_buf[col] = intro_bg_map[base + (col < 20u ? col : (uint8_t)(col - 20u))];
        }
        VBK_REG = 0u;
        set_bkg_tiles(0u, row, MAP_COLS, 1u, row_buf);
        if (_cpu == CGB_TYPE) {
            for (uint8_t col = 0u; col < MAP_COLS; col++) {
                row_buf[col] = (uint8_t)(intro_bg_map_attributes[base + (col < 20u ? col : (uint8_t)(col - 20u))]
                                         + INTRO_BG_FIRST_PALETTE);
            }
            VBK_REG = 1u;
            set_bkg_tiles(0u, row, MAP_COLS, 1u, row_buf);
            VBK_REG = 0u;
        }
    }
    SCX_REG = 0u;
    SCY_REG = 0u;
    DISPLAY_ON;
}

/* Moves all actors off screen. Sprite data is banked: this file stays in bank 0. */
static void hide_actors(void) {
    SWITCH_ROM(BANK(player_idle));
    move_metasprite_ex(player_idle_metasprites[DIR_FRONT], 0u, 0u, 0u, 0u, 160u);
    move_metasprite_ex(player_idle_metasprites[DIR_FRONT], 0u, 0u, 4u, 0u, 160u);
    SWITCH_ROM(BANK(cat_idle));
    move_metasprite_ex(cat_idle_metasprites[0], 0u, 0u, CAT_OAM, 0u, 160u);
}

void intro_cut_scene(void) {
    flush_input();
    cls();
    clear_attr_map();
    HIDE_WIN;
    draw_intro_background();

    uint16_t lead_x = LEAD_START_X;
    uint16_t buddy_x = BUDDY_START_X;
    uint8_t run_frame = 0u;
    uint8_t anim_tick = 0u;
    uint8_t idle_hold = 0u;
    uint8_t hurry = 0u;
    uint8_t cat_tick = 0u;
    uint8_t cat_frame = 0u;
    uint8_t scroll_tick = 0u;
    uint8_t scroll_px = 0u;
    uint8_t sway_tick = 0u;
    uint8_t sway_step = 0u;
    uint8_t sway_cell = 0u;

    while (1) {
        uint8_t keys = joypad();
        if (keys & J_START) {
            hurry = 1u;
            break;
        }

        uint8_t walking = (lead_x < LEAD_TARGET_X || buddy_x < BUDDY_TARGET_X);

        /* Ground speed = actor screen speed + background speed = 1 px/frame, the
         * pace the run cycle was drawn for (no foot slide). Actors and background
         * both advance 1 px every SCROLL_FRAMES_PER_PX frames, only while walking. */
        if (walking && ++scroll_tick >= SCROLL_FRAMES_PER_PX) {
            scroll_tick = 0u;
            if (lead_x < LEAD_TARGET_X) {
                lead_x++;
            }
            if (buddy_x < BUDDY_TARGET_X) {
                buddy_x++;
            }
            if (scroll_px < SCROLL_MAX_PX) {
                scroll_px++;
            }
        }

        if (walking) {
            if (++anim_tick >= CUTSCENE_ANIM_DELAY) {
                anim_tick = 0u;
                run_frame = (uint8_t)((run_frame + 1u) % RUN_FRAMES_PER_DIR);
            }
            uint8_t run_idx = (uint8_t)(DIR_RIGHT * RUN_FRAMES_PER_DIR + run_frame);
            SWITCH_ROM(BANK(player_run));
            move_metasprite_ex(player_run_metasprites[run_idx],
                               player_idle_TILE_COUNT, player_idle_PALETTE_COUNT, 0u,
                               lead_x, LEAD_Y);
            SWITCH_ROM(BANK(woman));
            move_metasprite_ex(woman_metasprites[1u + run_frame],
                               WOMAN_TILE, WOMAN_PALETTE, 4u,
                               buddy_x, BUDDY_Y);
            idle_hold = 0u;
        } else {
            SWITCH_ROM(BANK(player_idle));
            move_metasprite_ex(player_idle_metasprites[DIR_FRONT],
                               0u, 0u, 0u, lead_x, LEAD_Y);
            SWITCH_ROM(BANK(woman));
            move_metasprite_ex(woman_metasprites[0],
                               WOMAN_TILE, WOMAN_PALETTE, 4u,
                               buddy_x, BUDDY_Y);
            if (idle_hold >= CUTSCENE_IDLE_HOLD_FRAMES) {
                break;
            }
            idle_hold++;
        }

        /* Cat sits on the path and flicks its tail (same 2-frame toggle as npc.c). */
        if (++cat_tick >= CAT_ANIM_FRAMES) {
            cat_tick = 0u;
            cat_frame ^= 1u;
        }
        /* The cat is part of the scenery: it moves with the background (scroll_px). */
        SWITCH_ROM(BANK(cat_idle));
        move_metasprite_ex(cat_idle_metasprites[cat_frame], CAT_IDLE_TILE, CAT_PALETTE,
                           CAT_OAM, (uint8_t)(CAT_X - scroll_px), CAT_Y);

        wait_vbl_done();

        /* After VBlank start: scroll register and single-cell map writes. */
        SCX_REG = scroll_px;
        if (++sway_tick >= SWAY_STEP_FRAMES) {
            sway_tick = 0u;
            sway_step++;
        }
        sway_update_cell(sway_cell, sway_step);
        if (++sway_cell >= SWAY_CELLS) {
            sway_cell = 0u;
        }
    }

    if (!hurry) {
        play_dialogue_sequence();
    } else {
        hide_actors();
        const char *hurry_text = lang_str(STR_INTRO_HURRY);
        dialogue_show_text(hurry_text);
    }

    hide_actors();

    /* Undo the scroll and wipe the repeated strip (cols 20-31) before the next screen. */
    SCX_REG = 0u;
    fill_bkg_rect(20u, 0u, MAP_COLS - 20u, 18u, text_char_tile(' '));
    if (_cpu == CGB_TYPE) {
        VBK_REG = 1u;
        fill_bkg_rect(20u, 0u, MAP_COLS - 20u, 18u, 0u);
        VBK_REG = 0u;
    }

    flush_input();
    cls();
    clear_attr_map();
}
