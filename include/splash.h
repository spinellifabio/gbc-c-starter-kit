#ifndef SPLASH_H
#define SPLASH_H

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

#include "lang.h"
#include "vram_layout.h"

/*
 * Boot splash screens, played in the order listed by splash_sequence().
 *
 * Add one:    new src/splash_xxx.c (#pragma bank 255, one BANKED function),
 *             prototype below, line in CMakeLists.txt, call in splash_sequence().
 * Remove one: the reverse.
 *
 * Contract for every splash:
 * - tiles SPLASH_TILE_FIRST..255 are scratch (see vram_layout.h). Art
 *   origins are set with -tile_origin in assets/assets.json;
 * - start with splash_begin(), end with splash_end(), wait only with
 *   splash_wait(); when it returns 1 go straight to splash_end();
 * - palettes are arrays on the stack (WRAM), never banked const data: the
 *   helpers live in another bank. 4 colours per palette, npal (1..6) given to
 *   splash_begin(). Palette 0 -> BG slot 0, palette i -> BG slot i + 1 (slot 1
 *   is the menu highlight). Colour 0 of palette 0 is the screen background;
 * - OBJ palette 3 may be overwritten: splash_end() restores it.
 */
#define SPLASH_FADE_IN      0u
#define SPLASH_FADE_OUT     1u

void splash_sequence(void) BANKED;

/* Clean, blacked-out screen ready for drawing. */
void splash_begin(const palette_color_t *pal, uint8_t npal) BANKED;
/* level 0 = full colour .. 3 = black. */
void splash_palette(const palette_color_t *pal, uint8_t level) BANKED;
void splash_fade(const palette_color_t *pal, uint8_t direction) BANKED;
/* Returns 1 if the player skipped with START or A. */
uint8_t splash_wait(uint8_t frames) BANKED;
/* Fades out and leaves no sprite, raster effect or palette behind. */
void splash_end(const palette_color_t *pal) BANKED;

/* Ready-made splashes. */
void splash_text(LangStringId id_text, uint8_t frames) BANKED;
void splash_game_freeze(void) BANKED;
void splash_cappuccom(void) BANKED;

#endif /* SPLASH_H */
