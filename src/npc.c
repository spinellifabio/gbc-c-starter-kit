#pragma bank 255

#include "npc.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "dialogue.h"
#include "lang.h"
#include "game_objects.h"
#include "gameplay.h"
#include "world_map.h"

static Npc npcs[MAX_NPCS];

/* Initialize one NPC slot. Returns 1 on success, 0 if index out of range. */
uint8_t npc_init(uint8_t idx, uint16_t x, uint16_t y,
                 uint8_t sprite_tile_base, uint8_t palette, uint8_t dialogue_id) BANKED {
    if (idx >= MAX_NPCS) return 0u;
    npcs[idx].x                = x;
    npcs[idx].y                = y;
    npcs[idx].active           = 1u;
    npcs[idx].anim_timer       = 0u;
    npcs[idx].sprite_tile      = sprite_tile_base;
    npcs[idx].sprite_tile_base = sprite_tile_base;
    npcs[idx].palette          = palette;
    npcs[idx].dialogue_id      = dialogue_id;
    return 1u;
}

/* Zero array then seed world NPCs. Call once from reset_gameplay(). */
void npc_init_all(void) BANKED {
    uint8_t i;
    for (i = 0u; i < MAX_NPCS; i++) {
        npcs[i].active = 0u;
    }
    /* World NPC definitions. tile_base 0u intentionally reuses player_idle's
     * own tiles, so it also uses player_idle's own OBJ palette slot 0 — not
     * a bug: matching graphic, matching palette. (All 8 OBJ slots are
     * otherwise assigned; see data-model.md E4.) */
    npc_init(0u, WORLD_NPC_X, WORLD_NPC_Y, 0u, 0u, (uint8_t)STR_NPC_GREETING);

    /* Slot 1: cat NPC — OBJ palette slot 5 (cat_idle_palettes, game_system.c) */
    npc_init(1u, WORLD_CAT_X, WORLD_CAT_Y, CAT_IDLE_TILE, 5u, (uint8_t)STR_NPC_CAT_MEOW);
    npcs[1].npc_type = NPC_TYPE_CAT;
}

/* Cat footprint (feet and lower body corners) must stay on non-solid terrain. */
static uint8_t cat_blocked(uint16_t x, uint16_t y) {
    return gameplay_cell_solid(x + 1u, y + 9u) || gameplay_cell_solid(x + 14u, y + 9u) ||
           gameplay_cell_solid(x + 1u, y + 15u) || gameplay_cell_solid(x + 14u, y + 15u);
}

/* 2-frame idle toggle every 30 frames (~0.5 s at 60 Hz) */
void npc_update(uint8_t idx) BANKED {
    if (idx >= MAX_NPCS || !npcs[idx].active) return;
    npcs[idx].anim_timer++;
    if (npcs[idx].anim_timer >= 30u) {
        npcs[idx].anim_timer = 0u;
        npcs[idx].sprite_tile =
            (npcs[idx].sprite_tile == npcs[idx].sprite_tile_base)
            ? npcs[idx].sprite_tile_base + 4u
            : npcs[idx].sprite_tile_base;
    }

    /* Cat AI: rest 90f then sprint 1px/frame for 20f, cycling direction */
    if (npcs[idx].npc_type == NPC_TYPE_CAT) {
        npcs[idx].ai_timer++;
        if (npcs[idx].ai_state == NPC_STATE_REST) {
            if (npcs[idx].ai_timer >= 90u) {
                npcs[idx].ai_timer = 0u;
                npcs[idx].ai_state = NPC_STATE_SPRINT;
                npcs[idx].ai_dir   = (npcs[idx].ai_dir + 1u) & 3u;
            }
        } else {
            uint16_t nx = npcs[idx].x;
            uint16_t ny = npcs[idx].y;
            if      (npcs[idx].ai_dir == 0u) nx++;
            else if (npcs[idx].ai_dir == 1u) nx--;
            else if (npcs[idx].ai_dir == 2u) ny--;
            else                             ny++;
            if (cat_blocked(nx, ny)) {
                nx = npcs[idx].x;
                ny = npcs[idx].y;
            }
            npcs[idx].x = nx;
            npcs[idx].y = ny;
            if (npcs[idx].ai_timer >= 20u) {
                npcs[idx].ai_timer = 0u;
                npcs[idx].ai_state = NPC_STATE_REST;
            }
        }
    }
}

/* Full 16x16 render. OAM base = NPC_OAM_BASE + (idx * 2). */
void npc_draw(uint8_t idx, uint16_t cam_x, uint16_t cam_y) BANKED {
    uint8_t oam;
    int16_t sx, sy;
    uint8_t dx, dy, t, p;

    if (idx >= MAX_NPCS) return;
    oam = (uint8_t)(NPC_OAM_BASE + (idx * 2u));

    if (!npcs[idx].active) {
        move_sprite(oam + 0u, 0u, 0u);
        move_sprite(oam + 1u, 0u, 0u);
        return;
    }

    sx = (int16_t)npcs[idx].x - (int16_t)cam_x;
    sy = (int16_t)npcs[idx].y - (int16_t)cam_y;

    if (sx < -16 || sx > SCREENWIDTH ||
        sy < -16 || sy > SCREENHEIGHT) {
        move_sprite(oam + 0u, 0u, 0u);
        move_sprite(oam + 1u, 0u, 0u);
        return;
    }

    dx = (uint8_t)(sx + 8);   /* OAM coordinates are screen position + (8, 16) */
    dy = (uint8_t)(sy + 16);
    t  = npcs[idx].sprite_tile;
    p  = npcs[idx].palette;

    /* SPRITES_8x16: hardware ignores bit 0 of the tile index and always
     * shows the pair [index & 0xFE, index | 0x01], so the left column
     * addresses t (pair t, t+1) and the right column addresses t+2
     * (pair t+2, t+3) — one OAM entry per 8px-wide column. */
    set_sprite_tile(oam + 0u, t);
    set_sprite_tile(oam + 1u, (uint8_t)(t + 2u));

    move_sprite(oam + 0u, dx,      dy);
    move_sprite(oam + 1u, dx + 8u, dy);

    set_sprite_prop(oam + 0u, p);
    set_sprite_prop(oam + 1u, p);
}

/* AABB collision: NPC hitbox 16x16 */
uint8_t npc_check_collision(uint8_t idx, uint16_t px, uint16_t py, uint8_t pw, uint8_t ph) BANKED {
    if (idx >= MAX_NPCS || !npcs[idx].active) return 0u;
    return (px + pw > npcs[idx].x && px < npcs[idx].x + 16u &&
            py + ph > npcs[idx].y && py < npcs[idx].y + 16u) ? 1u : 0u;
}

void npc_interact(uint8_t idx) BANKED {
    if (idx >= MAX_NPCS || !npcs[idx].active) return;
    dialogue_show_text(lang_str((LangStringId)npcs[idx].dialogue_id));
}

/* --- Bulk helpers --- */

void npc_update_all(void) BANKED {
    uint8_t i;
    for (i = 0u; i < MAX_NPCS; i++) npc_update(i);
}

void npc_draw_all(uint16_t cam_x, uint16_t cam_y) BANKED {
    uint8_t i;
    for (i = 0u; i < MAX_NPCS; i++) npc_draw(i, cam_x, cam_y);
}

/* Returns 1 if any active NPC's AABB overlaps the given rect */
uint8_t npc_solid_at(uint16_t px, uint16_t py, uint8_t pw, uint8_t ph) BANKED {
    uint8_t i;
    for (i = 0u; i < MAX_NPCS; i++) {
        if (npc_check_collision(i, px, py, pw, ph)) return 1u;
    }
    return 0u;
}
