#ifndef UTILS_H
#define UTILS_H

#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
/* Fixed: ensure fixed-width integer types are available for prototypes */
#include <stdint.h>
#include <gb/cgb.h>

// Scene transition utilities
void scene_init_clean(void);

/* Font base-tile derivation (Constitution III — no ad-hoc char->tile writes).
 * font_load() picks the tile the font actually loads at; callers that turn a
 * character into a BG tile index MUST go through text_char_tile() instead of
 * assuming ASCII == tile index. Storage lives in utils.c (single instance);
 * text_font_base() is the only way to read it, so every translation unit
 * observes the same value. */
void text_set_font_base(uint8_t first_tile);
uint8_t text_font_base(void);
uint8_t text_char_tile(char c);

/* Sets CGB background palette 0 to a solid color (no-op on DMG).
 * Call before clear_screen() in scenes without custom BG art. */
void set_solid_bkg(palette_color_t color);

/* Per-scene solid background colors */
#define BKG_COLOR_SPLASH    RGB8(  0,  0, 80)   /* dark blue   — cinematic */
#define BKG_COLOR_TITLE     RGB8( 24,  0, 64)   /* dark purple — title */
#define BKG_COLOR_OPTIONS   RGB8(  0, 48, 16)   /* dark green  — menu */
#define BKG_COLOR_GAMEOVER  RGB8( 64,  0,  0)   /* dark red    — danger */
#define BKG_COLOR_WIN       RGB8( 48, 40,  0)   /* dark gold   — victory */
#define BKG_COLOR_CREDITS   RGB8(  0, 32, 48)   /* dark teal   — end roll */
/* Blocking fades, DMG and CGB. After fade_to_black() the palettes stay black
 * until fade_from_black() or fade_reset(). */
void fade_to_black(uint8_t frames);
void fade_from_black(uint8_t frames);
void fade_reset(void);
/* level 0 = unchanged .. 3 = black. */
palette_color_t color_darken(palette_color_t color, uint8_t level);

/**
 * @brief Waits for any button to be pressed and then released
 */
void wait_any_key(void) BANKED;

/**
 * @brief Waits `count` VBlanks
 */
void wait_frames(uint8_t count);

/**
 * @brief Clears the background attribute map (CGB palettes/tiles) to prevent bleed between scenes.
 * No-op on DMG.
 */
void clear_attr_map(void);

/**
 * @brief Fills the whole 32x32 BG map with spaces, clears the visible 20x18
 * attributes and homes the cursor.
 */
void clear_screen(void);

/**
 * @brief Converts a number to a string
 *
 * @param value The number to convert
 * @param buffer Buffer to store the result (must be large enough)
 * @param min_digits Minimum number of digits (will be padded with zeros)
 */
void int_to_str(uint16_t value, char *buffer, uint8_t min_digits) BANKED;

/**
 * @brief Prints at most max_len characters at the cursor
 *
 * @return Number of characters printed
 */
uint8_t print_clipped(const char *s, uint8_t max_len);

/**
 * @brief Prints text centered on a specific row, truncated to 20 columns
 *
 * @param text The text to print
 * @param row The row to print on (0-17)
 */
void print_centered(const char *text, uint8_t row);

/**
 * @brief Prints the centered score label and the 5-digit score on `row`.
 * Prints nothing when score is 0.
 */
void print_score(uint16_t score, uint8_t row) BANKED;

/**
 * @brief Sets the BG attribute-map palette index for a row span (CGB only;
 * no-op on DMG). Used to highlight the cursor's row on menu screens.
 */
void bg_row_highlight(uint8_t row, uint8_t x, uint8_t width, uint8_t palette_idx);

/* VRAM uploads from autobanked art: they live in bank 0, switch to `bank`
 * (BANK(sym)) and restore it, so banked code can call them. */
void load_banked_bkg(uint8_t bank, uint8_t first_tile, uint8_t count, const uint8_t *tiles);
void load_banked_sprite(uint8_t bank, uint8_t first_tile, uint8_t count, const uint8_t *tiles);
void set_banked_map(uint8_t bank, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *map);

#endif // UTILS_H
