#include "utils.h"

#include <gb/gb.h>
#include <gb/cgb.h>
#include <gb/metasprites.h>
#include <stdint.h>

static uint8_t font_first_tile;

void text_set_font_base(uint8_t first_tile) {
    font_first_tile = first_tile;
}

uint8_t text_font_base(void) {
    return font_first_tile;
}

uint8_t text_char_tile(char c) {
    if ((uint8_t)c < ' ' || (uint8_t)c > '~') {
        c = ' ';
    }
    return (uint8_t)(font_first_tile + (uint8_t)((uint8_t)c - ' '));
}

void wait_any_key(void) {
    waitpad(J_START | J_A | J_B | J_UP | J_DOWN | J_LEFT | J_RIGHT);
    waitpadup();
}

/* CGB is never defined by the build (only -O2 in GBDK_CFLAGS); this project's
 * convention is runtime detection via _cpu (see game_system.c), which is
 * what this uses instead of the old always-false #ifdef CGB. */
void clear_attr_map(void) {
    if (_cpu == CGB_TYPE) {
        uint8_t old_vbk = VBK_REG;
        VBK_REG = 1u;
        fill_bkg_rect(0u, 0u, 20u, 18u, 0u);
        VBK_REG = old_vbk;
    }
}

void clear_screen(void) {
    fill_bkg_rect(0u, 0u, 20u, 18u, text_char_tile(' '));
    clear_attr_map();
}

void int_to_str(uint16_t value, char *buffer, uint8_t min_digits) {
    uint8_t i = 0;
    uint8_t digits = 1;
    uint16_t temp = value / 10;

    while (temp > 0) {
        temp /= 10;
        digits++;
    }

    while (digits < min_digits) {
        buffer[i++] = '0';
        min_digits--;
    }

    uint16_t divisor = 1;
    for (uint8_t j = 1; j < digits; j++) {
        divisor *= 10;
    }

    while (divisor > 0) {
        buffer[i++] = '0' + (value / divisor) % 10;
        divisor /= 10;
    }
    buffer[i] = '\0';
}

void print_centered(const char *text, uint8_t row) {
    uint8_t len = 0;
    const char *p = text;
    while (*p++) len++;

    uint8_t x = (20 - len) / 2;
    gotoxy(x, row);
    while (*text) {
        printf("%c", *text++);
    }
}

void load_banked_bkg(uint8_t bank, uint8_t first_tile, uint8_t count, const uint8_t *tiles) {
    uint8_t previous = CURRENT_BANK;
    SWITCH_ROM(bank);
    set_bkg_data(first_tile, count, tiles);
    SWITCH_ROM(previous);
}

void load_banked_sprite(uint8_t bank, uint8_t first_tile, uint8_t count, const uint8_t *tiles) {
    uint8_t previous = CURRENT_BANK;
    SWITCH_ROM(bank);
    set_sprite_data(first_tile, count, tiles);
    SWITCH_ROM(previous);
}

void set_banked_map(uint8_t bank, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *map) {
    uint8_t previous = CURRENT_BANK;
    SWITCH_ROM(bank);
    set_bkg_tiles(x, y, w, h, map);
    SWITCH_ROM(previous);
}

/**
 * @brief Initializes a clean scene by disabling LCD, clearing OAM, clearing VRAM,
 * resetting display layers, and restoring default palettes.
 * 
 * Call this at the start of any scene transition to prevent glitching.
 */
void set_solid_bkg(palette_color_t color) {
    if (_cpu == CGB_TYPE) {
        palette_color_t pal[4] = {
            color,               /* color 0: background fill */
            RGB8(140,140,140),   /* color 1: medium gray */
            RGB8(200,200,200),   /* color 2: light gray */
            RGB8(255,255,255),   /* color 3: white — GBDK font ink pixels use index 3 */
        };
        set_bkg_palette(0u, 1u, pal);
    }
}

void scene_init_clean(void) {
    DISPLAY_OFF;

    /* Reset background scroll — gameplay sets camera offsets that persist otherwise */
    SCX_REG = 0u;
    SCY_REG = 0u;

    /* Move window off-screen and hide it — dialogue may have left it visible */
    WX_REG = 7u;
    WY_REG = 144u;
    HIDE_WIN;

    /* Clear background tiles and attribute map */
    clear_screen();

    SHOW_BKG;

    /* Undo a previous fade_to_black() and restore default DMG palettes */
    fade_reset();

    DISPLAY_ON;

    /* Clear the GBDK shadow OAM buffer. Direct writes to hardware OAM (0xFE00) are
     * overwritten by the VBlank DMA transfer, so hide_sprites_range() — which updates
     * the shadow buffer — is the correct way to prevent old sprites from persisting. */
    hide_sprites_range(0u, 40u);
    SHOW_SPRITES;

    wait_vbl_done();  /* Trigger DMA so cleared shadow OAM reaches hardware */
}

/* CGB-only BG attribute write (VRAM bank 1) — same technique as clear_attr_map. */
void bg_row_highlight(uint8_t row, uint8_t x, uint8_t width, uint8_t palette_idx) {
    if (_cpu != CGB_TYPE) return;
    uint8_t old_vbk = VBK_REG;
    VBK_REG = 1u;
    fill_bkg_rect(x, row, width, 1u, palette_idx);
    VBK_REG = old_vbk;
}

/* DMG fades step BGP/OBP. CGB ignores those registers, so there the 8 BG and
 * 8 OBJ palettes are scaled in palette RAM from a snapshot (128 B WRAM). */
static const uint8_t dmg_fade_steps[4] = { 0xE4u, 0xE9u, 0xFAu, 0xFFu };
static palette_color_t fade_pal[64]; /* 0-31 BG, 32-63 OBJ */
static uint8_t faded;                /* 1 = screen is black, fade_pal is valid */

palette_color_t color_darken(palette_color_t color, uint8_t level) {
    /* Halve/quarter the three 5-bit channels at once. */
    if (level == 0u) return color;
    if (level == 1u) return (color >> 1) & 0x3DEFu;
    if (level == 2u) return (color >> 2) & 0x1CE7u;
    return 0u;
}

/* Palette RAM is readable only outside PPU mode 3. */
static uint8_t read_palette_byte(uint8_t is_obj, uint8_t index) {
    uint8_t value;
    CRITICAL {
        if (is_obj) OCPS_REG = index; else BCPS_REG = index;
        while (STAT_REG & STATF_BUSY) {}
        value = is_obj ? OCPD_REG : BCPD_REG;
    }
    return value;
}

static void snapshot_palettes(void) {
    if (_cpu != CGB_TYPE) return;
    for (uint8_t i = 0u; i < 64u; i++) {
        uint8_t is_obj = (i >= 32u);
        uint8_t index = (uint8_t)((i & 31u) << 1);
        uint8_t low = read_palette_byte(is_obj, index);
        uint8_t high = read_palette_byte(is_obj, (uint8_t)(index + 1u));
        fade_pal[i] = (palette_color_t)(low | ((uint16_t)high << 8));
    }
}

static void apply_fade_level(uint8_t level) {
    BGP_REG = dmg_fade_steps[level];
    OBP0_REG = dmg_fade_steps[level];
    OBP1_REG = dmg_fade_steps[level];
    if (_cpu != CGB_TYPE) return;

    palette_color_t scaled[32];
    uint8_t i;
    for (i = 0u; i < 32u; i++) scaled[i] = color_darken(fade_pal[i], level);
    set_bkg_palette(0u, 8u, scaled);
    for (i = 0u; i < 32u; i++) scaled[i] = color_darken(fade_pal[32u + i], level);
    set_sprite_palette(0u, 8u, scaled);
}

void fade_to_black(uint8_t frames) {
    if (frames == 0u) return;
    if (!faded) snapshot_palettes();

    for (uint8_t frame = 0u; frame < frames; frame++) {
        apply_fade_level((uint8_t)((frame * 4u) / frames));
        wait_vbl_done();
    }

    /* Ensure fully black at the end */
    apply_fade_level(3u);
    faded = 1u;
    wait_vbl_done();
}

void fade_from_black(uint8_t frames) {
    if (frames == 0u) return;
    if (!faded) snapshot_palettes(); /* fade up to the colours set now */

    for (uint8_t frame = 0u; frame < frames; frame++) {
        apply_fade_level((uint8_t)(3u - (frame * 4u) / frames));
        wait_vbl_done();
    }

    /* Ensure fully restored at the end */
    apply_fade_level(0u);
    faded = 0u;
    wait_vbl_done();
}

void fade_reset(void) {
    if (faded) {
        apply_fade_level(0u);
        faded = 0u;
    }
    BGP_REG  = 0xE4u;
    OBP0_REG = 0xE4u;
    OBP1_REG = 0xE4u;
}
