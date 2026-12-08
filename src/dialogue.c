#pragma bank 255

#include <gb/gb.h>
#include <gbdk/platform.h>

#include <stdint.h>
#include <string.h>

#include <gb/cgb.h>

#include "dialogue.h"
#include "lang.h"
#include "palette.h"
#include "vram_layout.h"

#define DIALOG_BOX_WIDTH          20u
#define DIALOG_BOX_HEIGHT         5u
#define INNER_DIALOGUE_BOX_WIDTH  (DIALOG_BOX_WIDTH - 2u)
#define INNER_DIALOGUE_BOX_HEIGHT (DIALOG_BOX_HEIGHT - 2u)

#define DIALOGUE_WIN_X            7u
#define DIALOGUE_WIN_ONSCREEN_Y   ((DEVICE_SCREEN_HEIGHT * 8u) - (DIALOG_BOX_HEIGHT * 8u))
#define DIALOGUE_WIN_OFFSCREEN_Y  (DEVICE_SCREEN_HEIGHT * 8u)

#define DIALOGUE_TEXT_BUFFER (LANG_DLG_PAGE_COUNT * LANG_DLG_MAX_LINES_PER_PAGE * (INNER_DIALOGUE_BOX_WIDTH + 4u))

static int16_t window_y_position = DIALOGUE_WIN_OFFSCREEN_Y;
static uint8_t window_tile_base = 0u;

void dialogue_set_window_base_tile(uint8_t base_tile) BANKED {
    window_tile_base = base_tile;
}

static uint8_t char_to_tile(char c) {
    if ((c >= 'a') && (c <= 'z')) {
        c = (char)(c - ('a' - 'A'));
    }
    if ((uint8_t)c < ' ' || (uint8_t)c > '~') {
        c = ' ';
    }
    return (uint8_t)((uint8_t)c - ' ');
}

static void set_win_char(uint8_t x, uint8_t y, char c) {
    uint8_t tile = char_to_tile(c);
    set_win_based_tiles(x, y, 1u, 1u, &tile, window_tile_base);
}

static void vsync_frames(uint8_t count) {
    while (count--) {
        wait_vbl_done();
    }
}

static void wait_for_advance(void) {
    uint8_t state;
    do {
        state = joypad();
        wait_vbl_done();
    } while (state & (J_A | J_START));
    do {
        state = joypad();
        wait_vbl_done();
    } while ((state & (J_A | J_START)) == 0u);
    do {
        state = joypad();
        wait_vbl_done();
    } while (state & (J_A | J_START));
}

static uint8_t is_alpha_numeric(char c) {
    if ((c >= 'a') && (c <= 'z')) return 1u;
    if ((c >= 'A') && (c <= 'Z')) return 1u;
    if ((c >= '0') && (c <= '9')) return 1u;
    return 0u;
}

static uint8_t should_break_line(const char *text, uint16_t index, uint8_t row_size) {
    if (row_size >= INNER_DIALOGUE_BOX_WIDTH) return 1u;
    char c = text[index];
    if ((c == '\0') || (c == '\n')) return 0u;
    if (is_alpha_numeric(c)) return 0u;

    uint8_t distance = (uint8_t)(row_size + 1u);
    while ((c = text[++index]) != '\0') {
        if (!is_alpha_numeric(c)) break;
        distance++;
    }
    return (uint8_t)(distance > INNER_DIALOGUE_BOX_WIDTH);
}

/* The IBM font has no box-drawing glyphs, so the frame uses 8 dedicated tiles. */
enum { B_TL, B_T, B_TR, B_L, B_R, B_BL, B_B, B_BR, B_COUNT };

/* Row bitmasks (bit 7 = leftmost pixel); a 2 px line drawn in colour index 3. */
static const uint8_t border_rows[B_COUNT][8] = {
    {0x00, 0x00, 0x3F, 0x3F, 0x30, 0x30, 0x30, 0x30},  /* TL */
    {0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00},  /* T  */
    {0x00, 0x00, 0xFC, 0xFC, 0x0C, 0x0C, 0x0C, 0x0C},  /* TR */
    {0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30},  /* L  */
    {0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C},  /* R  */
    {0x30, 0x30, 0x30, 0x30, 0x3F, 0x3F, 0x00, 0x00},  /* BL */
    {0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00},  /* B  */
    {0x0C, 0x0C, 0x0C, 0x0C, 0xFC, 0xFC, 0x00, 0x00},  /* BR */
};

/* Neutral dark panel: slot 1 is borrowed from the menu highlight and restored on close. */
static const palette_color_t dialogue_palette[4] = {
    RGB8(16, 16, 16), RGB8(140, 140, 140), RGB8(200, 200, 200), RGB8(255, 255, 255)
};

#define DIALOGUE_PALETTE_SLOT 1u

static void set_win_border(uint8_t x, uint8_t y, uint8_t piece) {
    set_win_tile_xy(x, y, (uint8_t)(VRAM_BG_BORDER + piece));
}

static void upload_border_tiles(void) {
    uint8_t buf[B_COUNT * 16u];
    for (uint8_t i = 0u; i < B_COUNT; i++) {
        for (uint8_t r = 0u; r < 8u; r++) {
            uint8_t m = border_rows[i][r];
            buf[i * 16u + r * 2u] = m;
            buf[i * 16u + r * 2u + 1u] = m;
        }
    }
    set_bkg_data(VRAM_BG_BORDER, B_COUNT, buf);
}

static void draw_dialogue_box(void) {
    const uint8_t last_x = (uint8_t)(DIALOG_BOX_WIDTH - 1u);
    const uint8_t last_y = (uint8_t)(DIALOG_BOX_HEIGHT - 1u);

    upload_border_tiles();
    if (_cpu == CGB_TYPE) {
        set_bkg_palette(DIALOGUE_PALETTE_SLOT, 1u, dialogue_palette);
        VBK_REG = 1u;
        fill_win_rect(0u, 0u, DIALOG_BOX_WIDTH, DIALOG_BOX_HEIGHT, DIALOGUE_PALETTE_SLOT);
        VBK_REG = 0u;
    }

    set_win_border(0u, 0u, B_TL);
    set_win_border(last_x, 0u, B_TR);
    set_win_border(0u, last_y, B_BL);
    set_win_border(last_x, last_y, B_BR);
    for (uint8_t x = 1u; x < last_x; x++) {
        set_win_border(x, 0u, B_T);
        set_win_border(x, last_y, B_B);
    }
    for (uint8_t y = 1u; y < last_y; y++) {
        set_win_border(0u, y, B_L);
        set_win_border(last_x, y, B_R);
    }
}

static void clear_dialogue_text(void) {
    for (uint8_t y = 1u; y <= INNER_DIALOGUE_BOX_HEIGHT; y++) {
        for (uint8_t x = 1u; x <= INNER_DIALOGUE_BOX_WIDTH; x++) {
            set_win_char(x, y, ' ');
        }
    }
}

static void slide_dialogue_box_on_screen(void) {
    window_y_position = DIALOGUE_WIN_OFFSCREEN_Y;
    move_win(DIALOGUE_WIN_X, (uint8_t)window_y_position);
    SHOW_WIN;
    while (window_y_position > DIALOGUE_WIN_ONSCREEN_Y) {
        window_y_position -= 8;
        move_win(DIALOGUE_WIN_X, (uint8_t)window_y_position);
        wait_vbl_done();
    }
}

static void slide_dialogue_box_off_screen(void) {
    while (window_y_position < DIALOGUE_WIN_OFFSCREEN_Y) {
        window_y_position += 8;
        move_win(DIALOGUE_WIN_X, (uint8_t)window_y_position);
        wait_vbl_done();
    }
    HIDE_WIN;
    if (_cpu == CGB_TYPE) {
        set_bkg_palette(DIALOGUE_PALETTE_SLOT, 1u, g_highlight_bkg_palette);
    }
}

static void show_continue_arrow(void) {
    set_win_char((uint8_t)(DIALOG_BOX_WIDTH - 2u), (uint8_t)(DIALOG_BOX_HEIGHT - 2u), '>');
}

static void hide_continue_arrow(void) {
    set_win_char((uint8_t)(DIALOG_BOX_WIDTH - 2u), (uint8_t)(DIALOG_BOX_HEIGHT - 2u), ' ');
}

static void prompt_continue(void) {
    show_continue_arrow();
    wait_for_advance();
    hide_continue_arrow();
    clear_dialogue_text();
}

static void put_win_str(uint8_t x, uint8_t y, const char *s) {
    while (*s) {
        set_win_char(x++, y, *s++);
    }
}

uint8_t dialogue_show_yes_no(const char *question) BANKED {
    uint8_t selected = 0; // 0 = Yes, 1 = No
    uint8_t blink_timer = 0;

    // Show the question
    dialogue_show_text(question);

    // Prepare the yes/no prompt
    draw_dialogue_box();
    clear_dialogue_text();

    // Position the yes/no prompt at the bottom of the dialogue box
    put_win_str(5u, 3u, lang_str(STR_YES));
    put_win_str(10u, 3u, lang_str(STR_NO));

    // Initial cursor position
    set_win_char(4, 3, '>');

    slide_dialogue_box_on_screen();

    // Input loop for yes/no selection
    uint8_t done = 0;
    while (!done) {
        vsync_frames(1);
        blink_timer++;

        // Blink the cursor
        if ((blink_timer & 0x10) == 0) {
            set_win_char(4, 3, ' ');
            set_win_char(9, 3, ' ');
        } else {
            set_win_char(4 + (selected * 5), 3, '>');
            set_win_char(9 - (selected * 5), 3, ' ');
        }

        // Handle input
        uint8_t joy = joypad();
        if (joy & J_LEFT) {
            selected = 0;
            waitpadup();
        } else if (joy & J_RIGHT) {
            selected = 1;
            waitpadup();
        } else if (joy & J_A) {
            done = 1;
            waitpadup();
        } else if (joy & J_B) {
            selected = 1; /* Treat B as choosing No */
            set_win_char(9, 3, '>');
            set_win_char(4, 3, ' ');
            vsync_frames(1); /* show the arrow snap before closing */
            done = 1;
            waitpadup();
        } else if (joy & J_START) {
            done = 1;
            waitpadup();
        }
    }

    slide_dialogue_box_off_screen();
    clear_dialogue_text();

    return selected ? DIALOGUE_RESULT_NO : DIALOGUE_RESULT_YES;
}

void dialogue_show_text(const char *text) BANKED {
    uint16_t index = 0u;
    uint8_t row = 0u;
    uint8_t column = 0u;
    uint8_t has_pending = 0u;

    draw_dialogue_box();
    clear_dialogue_text();
    hide_continue_arrow();
    slide_dialogue_box_on_screen();

    while (text[index] != '\0') {
        char c = text[index];
        index++;

        if (c == '\n') {
            column = 0u;
            row++;
        } else {
            set_win_char((uint8_t)(1u + column), (uint8_t)(1u + row), c);
            column++;
            has_pending = 1u;

            if (!should_break_line(text, index, column)) {
                uint8_t delay = (joypad() & J_A) ? 1u : 3u;
                vsync_frames(delay);
                continue;
            }

            column = 0u;
            row++;
        }

        while (text[index] == ' ') {
            index++;
        }

        if (row >= INNER_DIALOGUE_BOX_HEIGHT) {
            prompt_continue();
            row = 0u;
            column = 0u;
            has_pending = 0u;
        }
    }

    if (has_pending) {
        prompt_continue();
    } else {
        show_continue_arrow();
        wait_for_advance();
        hide_continue_arrow();
    }

    slide_dialogue_box_off_screen();
    clear_dialogue_text();
}

static void append_text(char *dest, size_t capacity, const char *src) {
    size_t len = strlen(dest);
    size_t room = (capacity > len) ? (capacity - len - 1u) : 0u;
    size_t i = 0u;
    while ((src[i] != '\0') && room) {
        char c = src[i++];
        dest[len++] = c;
        room--;
    }
    dest[len] = '\0';
}

void play_dialogue_sequence(void) BANKED {
    char dialogue_text[DIALOGUE_TEXT_BUFFER];
    dialogue_text[0] = '\0';

    const uint8_t page_count = lang_dialog_page_count();
    for (uint8_t p = 0u; p < page_count; p++) {
        const uint8_t line_count = lang_dialog_line_count(p);
        for (uint8_t l = 0u; l < line_count; l++) {
            append_text(dialogue_text, sizeof(dialogue_text), lang_dialog_line(p, l));
            if ((l + 1u) < line_count) {
                append_text(dialogue_text, sizeof(dialogue_text), " ");
            }
        }
        if ((p + 1u) < page_count) {
            append_text(dialogue_text, sizeof(dialogue_text), " ");
        }
    }

    dialogue_show_text(dialogue_text);
}
