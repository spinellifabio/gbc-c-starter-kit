#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include <gb/gb.h>

#include <stdint.h>
#include "win_screen.h"

typedef enum {
    GAME_RESULT_WIN = 0u,
    GAME_RESULT_GAME_OVER
} GameplayResult;

GameplayResult gameplay_screen(void) BANKED;
void gameplay_signal_game_over(void) BANKED;

/* 1 if the world pixel is solid terrain (deep water, trees, rocks, off map). */
uint8_t gameplay_cell_solid(uint16_t x, uint16_t y) BANKED;

/**
 * @brief Retrieves the reason for the win condition
 * @return WinReason enum value indicating why the player won
 */
WinReason gameplay_get_win_reason(void) BANKED;

#endif /* GAMEPLAY_H */
