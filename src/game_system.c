#include <gb/gb.h>
#include <gb/cgb.h>
#include <gb/metasprites.h>
#include <gbdk/font.h>

#include <stdint.h>

#include "player_idle.h"
#include "player_run.h"
#include "cat_idle.h"
#include "woman.h"
#include "dialogue.h"
#include "audio.h"
#include "bgm.h"
#include "game_objects.h"
#include "game_settings.h"
#include "game_system.h"
#include "lang.h"
#include "save.h"
#include "treasure.h"
#include "hazard.h"
#include "sprite.h"
#include "background.h"
#include "palette.h"
#include "effects.h"
#include "utils.h"
#include "logo.h"
#include "vram_layout.h"

#if VRAM_BG_LOGO + LOGO_TILE_COUNT > VRAM_SHARED_FIRST
#error "title logo overflows into the shared BG/sprite VRAM"
#endif
#if treasure_TILE_COUNT != 4 || hazard_TILE_COUNT != 4
#error "game_objects.c draws objects as two 8x16 columns (tile base and base+2)"
#endif
#if HAZARD_TILE + hazard_TILE_COUNT > CAT_IDLE_TILE
#error "hazard overflows into the cat"
#endif
#if CAT_IDLE_TILE + cat_idle_TILE_COUNT > VRAM_SHARED_FIRST
#error "cat_idle overflows into the shared block"
#endif
#if cat_idle_TILE_COUNT != 8
#error "npc.c draws the cat as two 4-tile frames (tile base and base+4)"
#endif
#if WOMAN_TILE + woman_TILE_COUNT > VRAM_SPR_DYNAMIC
#error "woman overflows into the boot scratch range"
#endif
#if woman_PALETTE_COUNT != 2
#error "woman palettes live in OBJ slots 6-7"
#endif

/* BG palette slot 1 — cursor-row highlight for menu screens (options/slot
 * select). Slot 0 is claimed per-scene by set_solid_bkg(); this is the
 * project's first use of a second BG slot. */
static const palette_color_t highlight_bkg_palette[4] = {
    RGB8(255,215, 80), RGB8(200,150, 40), RGB8( 90, 60, 10), RGB8(255,255,255)
};

#define PLAYER_OAM 20u

void player_draw(uint8_t dir, uint8_t run_idx, uint8_t oam_x, uint8_t oam_y) {
    uint8_t previous = CURRENT_BANK;
    if (run_idx == 0xFFu) {
        SWITCH_ROM(BANK(player_idle));
        move_metasprite_ex(player_idle_metasprites[dir], 0u, 0u, PLAYER_OAM, oam_x, oam_y);
    } else {
        SWITCH_ROM(BANK(player_run));
        move_metasprite_ex(player_run_metasprites[run_idx], player_idle_TILE_COUNT,
                           player_idle_PALETTE_COUNT, PLAYER_OAM, oam_x, oam_y);
    }
    SWITCH_ROM(previous);
}

void object_palettes_load(void) {
    uint8_t previous = CURRENT_BANK;
    if (_cpu == CGB_TYPE) {
        SWITCH_ROM(BANK(treasure));
        palette_set_obj(3u, treasure_palettes);
        SWITCH_ROM(BANK(hazard));
        palette_set_obj(4u, hazard_palettes);
        SWITCH_ROM(previous);
    }
}

void game_system_init(void) {
    cgb_compatibility();

    DISPLAY_OFF;

    /* Visual content layer — init data structures before any VRAM work. */
    sprite_init();
    bg_init();
    palette_init();
    effects_init();

    VBK_REG = 0u;

    font_init();
    font_t ibm_font = font_load(font_ibm);
    dialogue_set_window_base_tile(((pmfont_handle)ibm_font)->first_tile);
    text_set_font_base(((pmfont_handle)ibm_font)->first_tile);
    font_set(ibm_font);

    /* World tiles and palettes are loaded by gameplay at every entry (boot scratch range). */
    set_bkg_data(LOGO_TILE_BASE, LOGO_TILE_COUNT, logo_tiles);

    /* Sprite art is banked: switch before each upload (this file stays in bank 0). */
    SWITCH_ROM(BANK(player_idle));
    set_sprite_data(0u,                     player_idle_TILE_COUNT,    player_idle_tiles);
    if (_cpu == CGB_TYPE) {
        set_sprite_palette(0u, player_idle_PALETTE_COUNT, player_idle_palettes);
    }
    SWITCH_ROM(BANK(player_run));
    set_sprite_data(player_idle_TILE_COUNT, player_run_TILE_COUNT,     player_run_tiles);
    if (_cpu == CGB_TYPE) {
        set_sprite_palette(player_idle_PALETTE_COUNT, player_run_PALETTE_COUNT, player_run_palettes);
    }
    SWITCH_ROM(BANK(treasure));
    set_sprite_data(TREASURE_TILE,          treasure_TILE_COUNT,       treasure_tiles);
    SWITCH_ROM(BANK(hazard));
    set_sprite_data(HAZARD_TILE,            hazard_TILE_COUNT,         hazard_tiles);
    SWITCH_ROM(BANK(cat_idle));
    set_sprite_data(CAT_IDLE_TILE,          cat_idle_TILE_COUNT,       cat_idle_tiles);
    if (_cpu == CGB_TYPE) {
        palette_set_obj(5u, cat_idle_palettes);
    }
    SWITCH_ROM(BANK(woman));
    set_sprite_data(WOMAN_TILE,             woman_TILE_COUNT,           woman_tiles);
    if (_cpu == CGB_TYPE) {
        palette_set_obj(6u, &woman_palettes[0]);   /* head: hair, skin  */
        palette_set_obj(7u, &woman_palettes[4]);   /* body: shirt, skin */
    }

    if (_cpu == CGB_TYPE) {
        /* Slots 3-7: object/actor palettes. Slots 0-2 are taken by the
         * player (player_idle: slot 0; player_run: slots 1-2,
         * PALETTE_COUNT=2) — routed through the tracked allocator
         * (palette.c) so occupancy bookkeeping stays accurate. Previously
         * treasure/hazard used no palette of their own and aliased the
         * player's slots (palette bleed); cat/cutscene actors were never
         * given a palette at all. */
        object_palettes_load();
        palette_set_bkg(1u, highlight_bkg_palette);
    }

    add_VBL(bgm_vbl_update);
    add_VBL(effects_vbl_tick);

    set_interrupts(IE_REG | VBL_IFLAG);

    SPRITES_8x16;
    SHOW_SPRITES;
    SHOW_BKG;
    DISPLAY_ON;

    lang_init(g_settings.language);
    save_init();
    audio_init();
    if (!g_settings.sound_on) audio_set_enabled(0u);
}
