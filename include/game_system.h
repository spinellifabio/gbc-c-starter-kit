#ifndef GAME_SYSTEM_H
#define GAME_SYSTEM_H

#include <stdint.h>

void game_system_init(void);

/* OBJ palettes 3-4 (treasure, hazard). Splashes borrow slot 3; call to restore.
 * Bank 0; preserves the current ROM bank. */
void object_palettes_load(void);

/* Draws Alex (OAM 20-23). run_idx = dir * 6 + frame for the run cycle, 0xFF = idle.
 * oam_x/oam_y = OAM coordinates of the sprite pivot (feet centre + (8, 16)).
 * Lives here because it switches the sprite banks (bank 0 code only). */
void player_draw(uint8_t dir, uint8_t run_idx, uint8_t oam_x, uint8_t oam_y);

#endif /* GAME_SYSTEM_H */
