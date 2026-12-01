#include <gb/gb.h>
#include <gb/cgb.h>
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
#include "tileset.h"
#include "world_defs.h"
#include "sprite.h"
#include "background.h"
#include "palette.h"
#include "effects.h"
#include "utils.h"
#include "logo.h"
#include "vram_layout.h"

#if VRAM_BG_LOGO + LOGO_TILE_COUNT > VRAM_BG_WORLD
#error "title logo overflows into the world tileset"
#endif
#if VRAM_BG_WORLD + tileset_TILE_COUNT > VRAM_SHARED_FIRST
#error "world tileset reaches the shared BG/sprite VRAM"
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

/* Object OBJ palettes — slots 2/3 (data-model.md E4). Distinct from the
 * player's slots 0/1 so treasure/hazard no longer alias the player's colors. */
static const palette_color_t treasure_palette[4] = {
    RGB8(  0,  0,  0), RGB8(255,215,  0), RGB8(139, 69, 19), RGB8(255,255,255)
};
static const palette_color_t hazard_palette[4] = {
    RGB8(  0,  0,  0), RGB8(255,220,  0), RGB8(200, 40,  0), RGB8(255,255,255)
};

/* BG palette slot 1 — cursor-row highlight for menu screens (options/slot
 * select). Slot 0 is claimed per-scene by set_solid_bkg(); this is the
 * project's first use of a second BG slot. */
static const palette_color_t highlight_bkg_palette[4] = {
    RGB8(255,215, 80), RGB8(200,150, 40), RGB8( 90, 60, 10), RGB8(255,255,255)
};

/* Raster wobble state (4 B WRAM). */
static volatile uint8_t wobble_on;
static uint8_t wobble_top;
static uint8_t wobble_bottom;
static uint8_t wobble_phase;

/* One period of a +/-3 px sine, as SCX values. */
static const uint8_t wobble_lut[16] = {
    0u, 1u, 2u, 3u, 3u, 3u, 2u, 1u,
    0u, 255u, 254u, 253u, 253u, 253u, 254u, 255u
};

/* Per-scanline work. See examples/hblank_copy for the ISR setup. */
static void LCD_ISR(void) {
    if (wobble_on) {
        /* HBlank of line LY: the write takes effect on the next line. */
        uint8_t line = (uint8_t)(LY_REG + 1u);
        SCX_REG = (line >= wobble_top && line <= wobble_bottom)
                      ? wobble_lut[(uint8_t)(line + wobble_phase) & 15u]
                      : 0u;
    }
}

void lcd_wobble_start(uint8_t top, uint8_t bottom) {
    CRITICAL {
        wobble_top = top;
        wobble_bottom = bottom;
        wobble_phase = 0u;
        wobble_on = 1u;
        STAT_REG |= STATF_MODE00;
    }
}

void lcd_wobble_tick(void) {
    wobble_phase++;
}

void lcd_wobble_stop(void) {
    if (!wobble_on) return;
    CRITICAL {
        STAT_REG &= (uint8_t)~STATF_MODE00;
        wobble_on = 0u;
        SCX_REG = 0u;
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

    /* World tileset: tiles and palettes only, gameplay draws its own map. */
    set_bkg_data(VRAM_BG_WORLD, tileset_TILE_COUNT, tileset_tiles);

    set_bkg_data(LOGO_TILE_BASE, LOGO_TILE_COUNT, logo_tiles);

    if (_cpu == CGB_TYPE) {
        set_bkg_palette(0u, tileset_PALETTE_COUNT, tileset_palettes);
    }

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
    SWITCH_ROM(BANK(treasure_tiles));       /* hazard_tiles lives in the same file */
    set_sprite_data(TREASURE_TILE,          4u,                        treasure_tiles);
    set_sprite_data(HAZARD_TILE,            4u,                        hazard_tiles);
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
        palette_set_obj(3u, treasure_palette);
        palette_set_obj(4u, hazard_palette);
        palette_set_bkg(1u, highlight_bkg_palette);
    }

    add_VBL(bgm_vbl_update);
    add_VBL(effects_vbl_tick);

    CRITICAL {
        LYC_REG  = 0u;
        STAT_REG |= STATF_LYC;
        add_LCD(LCD_ISR);
    }
    set_interrupts(IE_REG | VBL_IFLAG | LCD_IFLAG);

    SPRITES_8x16;
    SHOW_SPRITES;
    SHOW_BKG;
    DISPLAY_ON;

    lang_init(g_settings.language);
    save_init();
    audio_init();
    if (!g_settings.sound_on) audio_set_enabled(0u);
}
