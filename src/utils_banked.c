/* Helpers used only by banked screens: kept out of bank 0. Nothing here may
 * take a pointer to the caller's ROM data (see utils.c for those). */
#pragma bank 255

#include "utils.h"

#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdint.h>

#include "input.h"
#include "lang.h"

void int_to_str(uint16_t value, char *buffer, uint8_t min_digits) BANKED {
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

void print_score(uint16_t score, uint8_t row) BANKED {
    if (score == 0u) return;

    char score_str[6];  /* up to 5 digits + null terminator */
    int_to_str(score, score_str, 5u);

    print_centered(lang_str(STR_SCORE_LABEL), row);
    gotoxy(13u, row);
    print_clipped(score_str, 5u);
}

void wait_any_key(void) BANKED {
    while (!(joypad() & (uint8_t)~J_SELECT)) {  /* SELECT does not dismiss */
        wait_vbl_done();
    }
    flush_input();
}
