#ifndef GAME_SYSTEM_H
#define GAME_SYSTEM_H

#include <stdint.h>

void game_system_init(void);

/* Raster wobble: SCX waves on scanlines top..bottom (inclusive) until stopped.
 * Costs one HBlank interrupt per line while active. */
void lcd_wobble_start(uint8_t top, uint8_t bottom);
void lcd_wobble_tick(void);   /* advance the wave one step */
void lcd_wobble_stop(void);   /* safe to call when not active */

#endif /* GAME_SYSTEM_H */
