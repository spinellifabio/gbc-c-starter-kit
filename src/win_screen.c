#pragma bank 255

#include <gb/gb.h>
#include <stdio.h>

#include "utils.h"
#include "win_screen.h"
#include "lang.h"

void show_win_screen(uint16_t score, WinReason reason) BANKED {
    (void)reason;  /* Currently only one win reason, but extensible for future */

    /* Initialize clean scene (disable LCD, hide sprites, clear VRAM, reset palettes) */
    scene_init_clean();
    set_solid_bkg(BKG_COLOR_WIN);
    fade_to_black(1u); /* draw unseen, fade in below */

    /* Display win title centered vertically at row 8 */
    print_centered(lang_str(STR_WIN_TITLE), 8u);

    /* Display treasure message centered at row 10 */
    print_centered(lang_str(STR_WIN_TREASURE), 10u);

    print_score(score, 12u);

    /* Fade in from black */
    fade_from_black(12u);

    /* Brief pause so accidental button mashing does not skip the screen */
    wait_frames(180u);  /* ~3 seconds at 60 FPS */

    /* Show continue prompt at row 16 (near bottom) */
    print_centered(lang_str(STR_PRESS_START), 16u);
    wait_any_key();
}
