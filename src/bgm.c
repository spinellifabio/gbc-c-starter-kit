#include "bgm.h"

#include <gb/gb.h>
#include <stdint.h>

#include "audio.h"

/* Bank 0 on purpose: runs in the VBL ISR and switches ROM banks. */

#define BGM_VOL_FULL   0xF0u  /* NR12: vol 15, no envelope */
#define BGM_VOL_DUCKED 0xA0u  /* NR12: vol 10 */
#define MASTER_FULL    0x77u  /* NR50 */

static const BgmNote *bgm_song   = 0;
static uint8_t        bgm_idx    = 0u;
static uint8_t        bgm_ticks  = 0u;
static uint8_t        bgm_nr14   = 0u;  /* NR14 is write-only: kept to retrigger */

/* Shared with the banked controls in audio.c */
uint8_t g_bgm_paused   = 0u;
uint8_t g_bgm_cur      = BGM_NONE;
uint8_t g_fade_dir     = BGM_FADE_NONE;
uint8_t g_fade_period  = 0u;
uint8_t g_fade_cnt     = 0u;

static void silence_pulse1(void) {
    NR12_REG = 0x00u;
    NR14_REG = 0x80u;
}

static uint8_t bgm_volume(void) {
    return (g_sfx_ticks && g_sfx_prio >= SFX_PRIO_DUCK) ? BGM_VOL_DUCKED : BGM_VOL_FULL;
}

static void play_note(const BgmNote *n) {
    if (n->freq == 0u) {
        silence_pulse1();
        return;
    }
    bgm_nr14 = (uint8_t)(0x80u | ((n->freq >> 8u) & 0x07u));  /* trigger */
    NR10_REG = 0x00u;                             /* no sweep */
    NR11_REG = 0x80u;                             /* 50% duty, no length */
    NR12_REG = bgm_volume();
    NR13_REG = (uint8_t)(n->freq & 0xFFu);
    NR14_REG = bgm_nr14;
}

/* Safe from the ISR even in the middle of another bank switch: SWITCH_ROM
 * updates CURRENT_BANK before the MBC, so the restore is always right. */
static void read_note(BgmNote *n) {
    uint8_t saved = CURRENT_BANK;
    SWITCH_ROM(BANK(bgm_song_table));
    {   /* field by field: a struct copy would call memcpy (a loop) in the ISR */
        const BgmNote *p = &bgm_song[bgm_idx];
        n->freq = p->freq;
        n->duration = p->duration;
    }
    SWITCH_ROM(saved);
}

/* Only selects the song: the next VBL plays its first note. */
void bgm_play(BgmSongId id) {
    g_fade_dir = BGM_FADE_NONE;  /* first: a finishing fade-out would drop the request */
    g_bgm_cur = (uint8_t)id;
    if (!(NR52_REG & 0x80u)) return;
    NR50_REG = MASTER_FULL;

    CRITICAL {  /* the ISR must not see a half-written song pointer */
        uint8_t saved = CURRENT_BANK;
        SWITCH_ROM(BANK(bgm_song_table));
        bgm_song = bgm_song_table[id];
        SWITCH_ROM(saved);
        bgm_idx = 0xFFu;  /* pre-incremented to 0 */
        bgm_ticks = 0u;
    }
}

/* Also called from the ISR: no CRITICAL here (it would re-enable interrupts). */
void bgm_stop(void) {
    g_fade_dir = BGM_FADE_NONE;
    g_bgm_cur = BGM_NONE;
    bgm_song = 0;
    g_bgm_paused = 0u;
    silence_pulse1();
    NR50_REG = MASTER_FULL;  /* a fade must not leave SFX attenuated */
}

/* NR50 goes 0x00..0x77, one level on both speakers = 0x11 */
static void fade_step(void) {
    if (--g_fade_cnt) return;
    g_fade_cnt = g_fade_period;
    if (g_fade_dir == BGM_FADE_IN) {
        /* compare first: starting at full must not overshoot into the Vin bits */
        if (NR50_REG == MASTER_FULL) g_fade_dir = BGM_FADE_NONE;
        else NR50_REG += 0x11u;
    } else if (NR50_REG) {
        NR50_REG -= 0x11u;
    } else {
        bgm_stop();  /* NR50 = 0 is not mute */
    }
}

void bgm_vbl_update(void) {
    BgmNote note;
    uint8_t vol;

    if (!(NR52_REG & 0x80u)) return;
    if (g_sfx_ticks) g_sfx_ticks--;
    if (g_fade_dir) fade_step();
    if (!bgm_song || g_bgm_paused) return;

    /* Duck/unduck the sounding note: a new NR12 volume needs a retrigger */
    vol = bgm_volume();
    if (NR12_REG && NR12_REG != vol) {
        NR12_REG = vol;
        NR14_REG = bgm_nr14;
    }

    if (bgm_ticks > 0u) { bgm_ticks--; return; }

    bgm_idx++;
    read_note(&note);
    if (!note.duration) {
        if (!note.freq) {
            bgm_stop();
            return;
        }
        bgm_idx = 0u;
        read_note(&note);
    }
    play_note(&note);
    bgm_ticks = note.duration;
}
