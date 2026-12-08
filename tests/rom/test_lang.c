/* Headless string-table checks (see tests/test_rom.py). Results are aggregated
 * per language to stay under MAX_CHECKS. */
#include <string.h>

#include "harness.h"

#include "dialogue.h"
#include "lang.h"

/* Longest allowed UI string: some are tighter than the screen. */
static uint8_t ui_max(uint8_t id) {
    if (id >= STR_VAL_ON && id <= STR_VAL_LANG_IT) return 9u;           /* value[10], options_screen.c */
    if (id == STR_SLOT_EMPTY || id == STR_SLOT_CORRUPTED) return 15u;   /* status_buf[16], slot_menu.c */
    if (id == STR_SLOT_CONTINUE || id == STR_SLOT_OVERWRITE ||
        id == STR_SLOT_ERASE) return 14u;                               /* indented "> %s" actions */
    if (id == STR_YES) return 4u;                                       /* col 5, cursor at col 9 */
    if (id == STR_NO) return 8u;                                        /* col 10, box edge */
    if (id == STR_TITLE_HINT_START_PLAY ||
        id == STR_TITLE_HINT_SELECT_OPT) return 16u;                    /* col 4, blinks */
    if (id == STR_OPTIONS_TITLE) return 14u;                            /* col 6 */
    return DEVICE_SCREEN_WIDTH;
}

/* Shown through dialogue_show_text(), which word-wraps them. */
static uint8_t is_dialogue(uint8_t id) {
    return (uint8_t)(id == STR_INTRO_HURRY || id == STR_NPC_GREETING || id == STR_NPC_CAT_MEOW ||
                     (id >= STR_GAMEPLAY_HINT && id <= STR_HAZARD_HIT));
}

/* Longest run of characters not containing '\n' (nor ' ' when words != 0). */
static uint8_t longest_run(const char *s, uint8_t words) {
    uint8_t run = 0u;
    uint8_t best = 0u;
    while (*s) {
        char c = *s++;
        if (c == '\n' || (words && c == ' ')) run = 0u;
        else if (++run > best) best = run;
    }
    return best;
}

static void check_language(Language lang) {
    uint8_t id, p, l;
    uint8_t filled = 1u, ui_fits = 1u, words_fit = 1u, lines_fit = 1u;
    uint16_t total = 0u;

    lang_set(lang);
    for (id = 0u; id < STR__COUNT; id++) {
        const char *s = lang_str((LangStringId)id);
        if (!s || !s[0]) { filled = 0u; continue; }   /* missing initializer = NULL */
        if (is_dialogue(id)) {
            if (longest_run(s, 1u) > DIALOGUE_TEXT_COLS) words_fit = 0u;
        } else if (longest_run(s, 0u) > ui_max(id)) {
            ui_fits = 0u;
        }
    }

    /* Intro pages are joined with spaces and word-wrapped (play_dialogue_sequence). */
    for (p = 0u; p < lang_dialog_page_count(); p++) {
        for (l = 0u; l < lang_dialog_line_count(p); l++) {
            const char *s = lang_dialog_line(p, l);
            if (longest_run(s, 1u) > DIALOGUE_TEXT_COLS) lines_fit = 0u;
            total += (uint16_t)(strlen(s) + 1u);  /* separator, or the final NUL */
        }
    }

    CHECK(filled);
    CHECK(ui_fits);
    CHECK(words_fit);
    CHECK(lines_fit);
    CHECK(total && total <= DIALOGUE_TEXT_BUFFER); /* else silently truncated */
}

void main(void) {
    check_language(LANG_EN);
    check_language(LANG_IT);
    CHECK(lang_str(STR__COUNT)[0] == '\0');

    test_finish();
}
