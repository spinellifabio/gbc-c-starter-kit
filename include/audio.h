#ifndef AUDIO_H
#define AUDIO_H

#include <gb/gb.h>
#include <stdint.h>

typedef enum {
    SFX_UI_MOVE   = 0,
    SFX_UI_SELECT = 1,
    SFX_UI_BACK   = 2,
    SFX_STEP      = 3,
    SFX_PICKUP    = 4,
    SFX_ERROR     = 5,
    SFX_STAR      = 6,
    SFX_CRACK     = 7,
    SFX_DING      = 8,
    SFX_COUNT
} SfxId;

#define SFX_PRIO_DUCK 3u  /* SFX at this priority or above duck the BGM */

/* Running SFX, ticked down by bgm_vbl_update() */
extern uint8_t g_sfx_ticks;
extern uint8_t g_sfx_prio;

void audio_init(void) BANKED;
void audio_set_enabled(uint8_t enabled) BANKED;
void sfx_play(SfxId id) BANKED;  /* ignored while a higher priority SFX plays */

#endif /* AUDIO_H */
