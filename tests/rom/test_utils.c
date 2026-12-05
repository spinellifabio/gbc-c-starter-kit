/* Headless utils.c checks (see tests/test_rom.py). */
#include <gb/cgb.h>
#include <string.h>

#include "harness.h"
#include "utils.h"

static uint8_t str_eq(uint16_t v, uint8_t min_digits, const char *want) {
    char buf[8];
    int_to_str(v, buf, min_digits);
    return (uint8_t)(strcmp(buf, want) == 0);
}

static palette_color_t read_bkg_color(uint8_t palette, uint8_t color) {
    uint8_t index = (uint8_t)((palette << 3) | (color << 1));
    uint8_t low, high;
    wait_vbl_done();
    BCPS_REG = index;
    low = BCPD_REG;
    BCPS_REG = (uint8_t)(index + 1u);
    high = BCPD_REG;
    return (palette_color_t)(low | ((uint16_t)high << 8));
}

void main(void) {
    CHECK(str_eq(0u, 1u, "0"));
    CHECK(str_eq(65535u, 1u, "65535"));
    CHECK(str_eq(7u, 3u, "007"));
    CHECK(str_eq(1234u, 2u, "1234"));      /* min_digits below actual digits */
    CHECK(str_eq(100u, 1u, "100"));        /* inner zeros kept */

    text_set_font_base(10u);
    CHECK(text_char_tile(' ') == 10u);
    CHECK(text_char_tile('A') == (uint8_t)(10u + 33u));
    CHECK(text_char_tile('~') == (uint8_t)(10u + 94u));
    CHECK(text_char_tile('\x1F') == 10u);  /* below ' ' -> space */
    CHECK(text_char_tile('') == 10u);     /* DEL, just above '~' -> space */
    CHECK(text_char_tile((char)0x80) == 10u); /* high bit -> space */

    /* CGB fades work on palette RAM: black after fade out, colours back after. */
    palette_color_t colors[4] = { RGB8(255,0,0), RGB8(0,255,0), RGB8(0,0,255), RGB8(255,255,255) };
    set_bkg_palette(3u, 1u, colors);
    fade_to_black(4u);
    CHECK(read_bkg_color(3u, 1u) == 0u);
    fade_to_black(4u);                     /* twice must not snapshot black */
    fade_from_black(4u);
    CHECK(read_bkg_color(3u, 1u) == colors[1]);
    fade_to_black(4u);
    fade_reset();
    CHECK(read_bkg_color(3u, 3u) == colors[3]);

    test_finish();
}
