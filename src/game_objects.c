#pragma bank 255

#include "audio.h"
#include "bgm.h"
#include "game_objects.h"
#include "game_state.h"
#include "dialogue.h"
#include "lang.h"
#include "gameplay.h"
#include "world_map.h"
#include <string.h>

#define MAX_OBJECTS 10

static GameObject objects[MAX_OBJECTS];

// Initialize game objects — always resets so each game run starts fresh
void init_game_objects(void) BANKED {
    memset(objects, 0, sizeof(objects));

    // Add treasure chest
    objects[0].x = WORLD_TREASURE_X;
    objects[0].y = WORLD_TREASURE_Y;
    objects[0].width = 16;
    objects[0].height = 16;
    objects[0].sprite_tile = TREASURE_TILE;
    objects[0].palette = 3;  /* OBJ palette slot 3 (treasure_palette, game_system.c) */
    objects[0].type = OBJECT_TREASURE;
    objects[0].active = 1;

    // Add hazard
    objects[1].x = WORLD_HAZARD_X;
    objects[1].y = WORLD_HAZARD_Y;
    objects[1].width = 16;
    objects[1].height = 16;
    objects[1].sprite_tile = HAZARD_TILE;
    objects[1].palette = 4;  /* OBJ palette slot 4 (hazard_palette, game_system.c) */
    objects[1].type = OBJECT_HAZARD;
    objects[1].active = 1;

    /* Sprite tile data is loaded once at game_system_init; no need to reload here */
}

// Update game objects
void update_game_objects(void) BANKED {
    // For now, no updates needed
}

// Draw game objects
void draw_game_objects(uint16_t cam_x, uint16_t cam_y) BANKED {
    for (uint8_t i = 0; i < MAX_OBJECTS; i++) {
        if (objects[i].active) {
            // Compute screen position relative to camera; hide if off-screen
            int16_t screen_x = (int16_t)objects[i].x - (int16_t)cam_x;
            int16_t screen_y = (int16_t)objects[i].y - (int16_t)cam_y;

            if ((screen_x < -16) || (screen_x > SCREENWIDTH) ||
                (screen_y < -16) || (screen_y > SCREENHEIGHT)) {
                move_sprite(i * 2, 0u, 0u);
                move_sprite(i * 2 + 1, 0u, 0u);
                continue;
            }

            /* 8x16 OAM mode ignores bit 0 of the tile index (the hardware
             * always shows the pair [index & 0xFE, index | 0x01]), so the
             * second OAM entry must start 2 tiles after the first to reach
             * the next pair, not 1. */
            set_sprite_tile(i * 2, objects[i].sprite_tile);
            set_sprite_tile(i * 2 + 1, objects[i].sprite_tile + 2);

            // OAM coordinates are screen position + (8, 16)
            uint8_t draw_x = (uint8_t)(screen_x + 8);
            uint8_t draw_y = (uint8_t)(screen_y + 16);
            move_sprite(i * 2, draw_x, draw_y);
            move_sprite(i * 2 + 1, (uint8_t)(draw_x + 8u), draw_y);

            // Set palette (objects[i].palette holds the actual OBJ slot; 0 = unset)
            if (objects[i].palette) {
                set_sprite_prop(i * 2, objects[i].palette);
                set_sprite_prop(i * 2 + 1, objects[i].palette);
            }
        }
    }
}

// Check collision with game objects
GameObject* check_object_collision(uint16_t x, uint16_t y, uint8_t width, uint8_t height) BANKED {
    for (uint8_t i = 0; i < MAX_OBJECTS; i++) {
        if (objects[i].active) {
            if (x + width > objects[i].x &&
                x < objects[i].x + objects[i].width &&
                y + height > objects[i].y &&
                y < objects[i].y + objects[i].height) {
                return &objects[i];
            }
        }
    }
    return NULL;
}

// Handle losing a life
uint8_t game_lose_life(void) BANKED {
    if (game_state.lives > 0) {
        game_state.lives--;
        sfx_play(SFX_ERROR);
        if (game_state.lives == 0) {
            gameplay_signal_game_over();
        }
    }
    return game_state.lives;
}

// Handle object interaction
void handle_object_interaction(GameObject* obj) BANKED {
    if (!obj || !obj->active) return;

    switch (obj->type) {
        case OBJECT_TREASURE:
            if (!game_state.has_treasure) {
                uint8_t choice = dialogue_show_yes_no(lang_str(STR_TREASURE_ASK));
                if (choice == DIALOGUE_RESULT_YES) {
                    game_state.has_treasure = 1;
                    obj->active = 0;
                    bgm_play(BGM_TREASURE_FANFARE);
                    dialogue_show_text(lang_str(STR_TREASURE_GOT));
                    bgm_play(BGM_GAMEPLAY);
                }
            }
            break;

        case OBJECT_HAZARD:
            if (!game_state.encountered_hazard) {
                uint8_t choice = dialogue_show_yes_no(lang_str(STR_HAZARD_ASK));
                if (choice == DIALOGUE_RESULT_YES) {
                    game_state.encountered_hazard = 1;
                    if (game_lose_life() == 0) {
                        // Game over: gameplay loop will exit and screen will show
                    } else {
                        dialogue_show_text(lang_str(STR_HAZARD_HIT));
                    }
                }
            }
            break;

        default:
            break;
    }
}
