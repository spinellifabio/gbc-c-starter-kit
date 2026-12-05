#ifndef NPC_H
#define NPC_H

#include <gb/gb.h>
#include <stdint.h>

/* OAM slots 24-31: 2 slots per NPC (8x16 mode — one entry per 8px column). */
#define NPC_OAM_BASE  24u
#define MAX_NPCS       4u

/* NPC behavior types */
#define NPC_TYPE_STATIC  0u
#define NPC_TYPE_CAT     1u

/* Cat AI states */
#define NPC_STATE_REST    0u
#define NPC_STATE_SPRINT  1u

typedef struct {
    uint16_t x;                 /* top-left of the 16x16 sprite, world px */
    uint16_t y;
    uint8_t active;
    uint8_t anim_timer;
    uint8_t sprite_tile;        /* current base tile (toggled by animation) */
    uint8_t sprite_tile_base;   /* frame A tile (animation origin) */
    uint8_t palette;            /* CGB palette index (0-based) */
    uint8_t dialogue_id;        /* cast to LangStringId on use */
    uint8_t npc_type;           /* NPC_TYPE_STATIC / NPC_TYPE_CAT */
    uint8_t ai_state;           /* NPC_STATE_REST / NPC_STATE_SPRINT */
    uint8_t ai_timer;           /* frames in current AI state */
    uint8_t ai_dir;             /* 0=right 1=left 2=up 3=down (cycles) */
} Npc;

/* Initialize one NPC slot. Returns 1 on success, 0 if index out of range. */
uint8_t npc_init(uint8_t idx, uint16_t x, uint16_t y,
                 uint8_t sprite_tile_base, uint8_t palette, uint8_t dialogue_id) BANKED;

/* Zero array + seed world NPCs. Call from reset_gameplay(). */
void npc_init_all(void) BANKED;

/* Per-NPC functions */
void    npc_update(uint8_t idx) BANKED;
void    npc_draw(uint8_t idx, uint16_t cam_x, uint16_t cam_y) BANKED;
uint8_t npc_check_collision(uint8_t idx, uint16_t px, uint16_t py, uint8_t pw, uint8_t ph) BANKED;
void    npc_interact(uint8_t idx) BANKED;

/* Bulk helpers — iterate all active NPCs */
void npc_update_all(void) BANKED;
void npc_draw_all(uint16_t cam_x, uint16_t cam_y) BANKED;

/* Returns 1 if any active NPC blocks the given AABB (solid collision) */
uint8_t npc_solid_at(uint16_t px, uint16_t py, uint8_t pw, uint8_t ph) BANKED;

#endif /* NPC_H */
