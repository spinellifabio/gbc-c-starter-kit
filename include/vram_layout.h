#ifndef VRAM_LAYOUT_H
#define VRAM_LAYOUT_H

/*
 * VRAM tile map: the single place that assigns tile indices.
 *
 * LCDC uses the default 0x8800 BG addressing, so:
 *   BG tiles   0-127  (0x9000)  background only
 *   BG/sprite 128-255 (0x8800)  SAME memory for BG and sprites
 *   sprite     0-127  (0x8000)  sprites only
 *
 * Rule: BG art stays below VRAM_SHARED_FIRST, because sprites own the shared
 * block. Only exception: boot splashes, which run before any scene.
 */
#define VRAM_SHARED_FIRST        128u

/* ── Background tiles ─────────────────────────────────────── */
#define VRAM_BG_FONT               0u   /*   0- 95: font_ibm (96)           */
#define VRAM_BG_LOGO              96u   /*  96-103: title banner            */
#define VRAM_BG_WORLD            104u   /* 104-127: world tileset (24 max)  */

/* ── Sprite tiles (8x16 mode) ─────────────────────────────── */
#define VRAM_SPR_PLAYER            0u   /*   0- 99: idle (20) + run (80)    */
#define TREASURE_TILE            100u   /* 100-103                          */
#define HAZARD_TILE              104u   /* 104-107                          */
#define CAT_IDLE_TILE            108u   /* 108-127                          */
#define CUTSCENE_PLAYER_TILE     128u   /* 128-147 (shared block)           */
#define CUTSCENE_NPC_TILE        148u   /* 148-167 (shared block)           */
#define VRAM_SPR_DYNAMIC         168u   /* 168-255: sprite.c allocator      */

/* ── Boot splash scratch (same range, boot only) ──────────── */
/* -tile_origin values in assets/assets.json must stay inside this range. */
#define SPLASH_TILE_FIRST        168u
#define SPLASH_SPRITE_TILE       250u   /* 250-255: particles               */

#endif /* VRAM_LAYOUT_H */
