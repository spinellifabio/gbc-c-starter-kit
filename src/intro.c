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
#define CAT_X 136u
#define CAT_Y 102u
#define CAT_OAM 8u
#define CAT_ANIM_FRAMES 30u

static void draw_intro_background(void) {
    uint8_t row_buf[20u];

    DISPLAY_OFF;
    VBK_REG = 0u;
    load_banked_bkg(BANK(intro_bg), intro_bg_TILE_ORIGIN, intro_bg_TILE_COUNT, intro_bg_tiles);
    set_banked_map(BANK(intro_bg), 0u, 0u, 20u, 18u, intro_bg_map);
    if (_cpu == CGB_TYPE) {
        SWITCH_ROM(BANK(intro_bg));
        set_bkg_palette(INTRO_BG_FIRST_PALETTE, intro_bg_PALETTE_COUNT, intro_bg_palettes);
        for (uint8_t row = 0u; row < 18u; row++) {
            for (uint8_t col = 0u; col < 20u; col++) {
                row_buf[col] = (uint8_t)(intro_bg_map_attributes[(uint16_t)row * 20u + col]
                                         + INTRO_BG_FIRST_PALETTE);
            }
            VBK_REG = 1u;
            set_bkg_tiles(0u, row, 20u, 1u, row_buf);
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

    while (1) {
        uint8_t keys = joypad();
        if (keys & J_START) {
            hurry = 1u;
            break;
        }

        uint8_t walking = 0u;

        if (lead_x < LEAD_TARGET_X) {
            uint16_t remaining = (uint16_t)(LEAD_TARGET_X - lead_x);
            uint16_t step = (CUTSCENE_SPEED < remaining) ? CUTSCENE_SPEED : remaining;
            lead_x = (uint16_t)(lead_x + step);
            walking = 1u;
        }
        if (buddy_x < BUDDY_TARGET_X) {
            uint16_t remaining = (uint16_t)(BUDDY_TARGET_X - buddy_x);
            uint16_t step = (CUTSCENE_SPEED < remaining) ? CUTSCENE_SPEED : remaining;
            buddy_x = (uint16_t)(buddy_x + step);
            walking = 1u;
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
        SWITCH_ROM(BANK(cat_idle));
        move_metasprite_ex(cat_idle_metasprites[cat_frame], CAT_IDLE_TILE, CAT_PALETTE,
                           CAT_OAM, CAT_X, CAT_Y);

        wait_vbl_done();
    }

    if (!hurry) {
        play_dialogue_sequence();
    } else {
        hide_actors();
        const char *hurry_text = lang_str(STR_INTRO_HURRY);
        dialogue_show_text(hurry_text);
    }

    hide_actors();

    flush_input();
    cls();
    clear_attr_map();
}
