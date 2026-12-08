#ifndef BGM_H
#define BGM_H

#include <gb/gb.h>
#include <stdint.h>

/* Note entry: freq register value (11-bit, 0 = rest), duration in VBL frames */
typedef struct {
    uint16_t freq;
    uint8_t  duration;
} BgmNote;

/* Sentinels (duration 0) closing a song */
#define BGM_NOTE_END  { 0xFFFFu, 0u }  /* loop back to note 0 */
#define BGM_NOTE_STOP { 0x0000u, 0u }  /* one-shot: stop */

typedef enum {
    BGM_TITLE = 0,
    BGM_GAMEPLAY,
    BGM_SPLASH_JINGLE,
    BGM_GAMEOVER_STING,
    BGM_INTRO,
    BGM_CAPPUCCOM_JINGLE,
    BGM_TREASURE_FANFARE,
    BGM_COUNT,
    BGM_NONE = 0xFF
} BgmSongId;

/* Banked song data (bgm_songs.c), read only by bgm.c */
BANKREF_EXTERN(bgm_song_table)
extern const BgmNote *const bgm_song_table[BGM_COUNT];

#define BGM_FADE_NONE 0u
#define BGM_FADE_IN   1u
#define BGM_FADE_OUT  2u

/* Player state (bgm.c), also written by the banked controls (audio.c) */
extern uint8_t g_bgm_paused;
extern uint8_t g_bgm_cur;       /* requested BgmSongId */
extern uint8_t g_fade_dir;      /* FADE_* */
extern uint8_t g_fade_period;
extern uint8_t g_fade_cnt;

/* Bank 0 (bgm.c) */
void bgm_play(BgmSongId id);   /* remembered while sound is off */
void bgm_stop(void);
void bgm_vbl_update(void);     /* called from add_VBL() — do not call directly */

/* Banked (audio.c): not used by the ISR */
void bgm_pause(void) BANKED;
void bgm_resume(void) BANKED;
void bgm_fade_in(uint8_t frames) BANKED;   /* non-blocking, master volume */
void bgm_fade_out(uint8_t frames) BANKED;  /* non-blocking, ends with bgm_stop() */

#endif /* BGM_H */
