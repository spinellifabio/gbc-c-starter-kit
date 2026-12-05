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
 * block. Exceptions: boot splashes (before any scene) and the gameplay world,
 * which owns 168-255 while it runs (gameplay sprites all sit below 128).
 */
#define VRAM_SHARED_FIRST        128u

/* ── Background tiles ─────────────────────────────────────── */
#define VRAM_BG_FONT               0u   /*   0- 95: font_ibm (96)           */
#define VRAM_BG_LOGO              96u   /*  96-103: title banner            */
#define VRAM_BG_BORDER           104u   /* 104-111: dialogue box frame (8)  */
#define VRAM_BG_WORLD           168u   /* 168-249: world tiles, gameplay only (82 max) */

/* ── Sprite tiles (8x16 mode) ─────────────────────────────── */
#define VRAM_SPR_PLAYER            0u   /*   0- 99: idle (20) + run (80)    */
#define TREASURE_TILE            100u   /* 100-103                          */
#define HAZARD_TILE              104u   /* 104-107                          */
#define CAT_IDLE_TILE            108u   /* 108-115 (2 frames x 4)           */
#define WOMAN_TILE               128u   /* 128-167, 40 max (shared block)   */
#define VRAM_SPR_DYNAMIC         168u   /* 168-255: sprite.c allocator (unused; world tiles live here in gameplay) */

/* ── Boot scratch (same range) ────────────────────────────── */
/* The gameplay world (res/maps/world_data.inc, VRAM_BG_WORLD) reloads this range at
 * every gameplay entry, so splashes/intro art there is overwritten on purpose. */
/* Splashes, then the intro background, reuse 168-255 before any other scene.
 * -tile_origin values in assets/assets.json must stay inside this range. */
#define SPLASH_TILE_FIRST        168u
#define SPLASH_SPRITE_TILE       250u   /* 250-255: particles               */

#endif /* VRAM_LAYOUT_H */
