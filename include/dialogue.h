#ifndef DIALOGUE_H
#define DIALOGUE_H

#include <gb/gb.h>
#include <stdint.h>

#include "lang.h"

/* Text columns inside the box, and the RAM buffer for the joined intro pages. */
#define DIALOGUE_TEXT_COLS    18u
#define DIALOGUE_TEXT_BUFFER  (LANG_DLG_PAGE_COUNT * LANG_DLG_MAX_LINES_PER_PAGE * (DIALOGUE_TEXT_COLS + 4u))

// Dialogue result codes
#define DIALOGUE_RESULT_NONE   0
#define DIALOGUE_RESULT_YES    1
#define DIALOGUE_RESULT_NO     2

/* Banked: text must live in bank 0 or RAM (lang_str()), never a string literal
 * of a banked caller. */
void dialogue_set_window_base_tile(uint8_t base_tile) BANKED;
void dialogue_show_text(const char *text) BANKED;
uint8_t dialogue_show_yes_no(const char *question) BANKED;
void play_dialogue_sequence(void) BANKED;

#endif /* DIALOGUE_H */
