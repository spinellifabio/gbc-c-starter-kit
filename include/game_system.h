#ifndef GAME_SYSTEM_H
#define GAME_SYSTEM_H

#include <stdint.h>

void game_system_init(void);

/* Raster wobble: SCX waves on scanlines top..bottom (inclusive) until stopped.
 * Costs one HBlank interrupt per line while active. */
void lcd_wobble_start(uint8_t top, uint8_t bottom);
void lcd_wobble_tick(void);   /* advance the wave one step */
void lcd_wobble_stop(void);   /* safe to call when not active */

/* Draws Alex (OAM 20-23). run_idx = dir * 6 + frame for the run cycle, 0xFF = idle.
 * oam_x/oam_y = OAM coordinates of the sprite pivot (feet centre + (8, 16)).
 * Lives here because it switches the sprite banks (bank 0 code only). */
void player_draw(uint8_t dir, uint8_t run_idx, uint8_t oam_x, uint8_t oam_y);

#endif /* GAME_SYSTEM_H */
