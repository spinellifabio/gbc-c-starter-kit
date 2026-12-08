#pragma bank 255

#include <gb/gb.h>
#include <stdint.h>

#include "bgm.h"

BANKREF(bgm_song_table)

/* Frequency register values from the examples/sound/sound.c LUT */
#define N_C3 0x706u
#define N_E3 0x739u
#define N_F3 0x744u
#define N_G3 0x759u
#define N_A3 0x76Bu
#define N_B3 0x77Bu
#define N_C4 0x783u
#define N_D4 0x790u
#define N_E4 0x79Du
#define N_G4 0x7ACu
#define N_C5 0x7C1u
#define REST 0x000u

static const BgmNote title_song[] = {
    { N_C3, 12u }, { N_E3, 12u }, { N_G3, 12u }, { N_C4, 12u },
    { N_C4, 12u }, { N_G3, 12u }, { N_E3, 12u }, { N_C3, 24u },
    { REST, 12u },
    BGM_NOTE_END
};

/* Calm arpeggio: C - G - Am - F */
static const BgmNote gameplay_song[] = {
    { N_C3, 16u }, { N_E3, 16u }, { N_G3, 16u }, { N_E3, 16u },
    { N_G3, 16u }, { N_B3, 16u }, { N_D4, 16u }, { N_B3, 16u },
    { N_A3, 16u }, { N_C4, 16u }, { N_E4, 16u }, { N_C4, 16u },
    { N_F3, 16u }, { N_A3, 16u }, { N_C4, 16u }, { N_A3, 16u },
    BGM_NOTE_END
};

static const BgmNote splash_jingle[] = {
    { N_C4, 10u }, { N_E4, 10u }, { N_G4, 10u }, { N_C5, 36u },
    BGM_NOTE_STOP
};

static const BgmNote gameover_sting[] = {
    { N_C4, 18u }, { N_G3, 18u }, { N_E3, 18u }, { N_C3, 48u },
    BGM_NOTE_STOP
};

/* Light walking tune for the intro cutscene */
static const BgmNote intro_song[] = {
    { N_C4, 12u }, { N_G3, 12u }, { N_E4, 12u }, { N_G3, 12u },
    { N_D4, 12u }, { N_G3, 12u }, { N_B3, 12u }, { N_G3, 12u },
    { N_C4, 24u }, { REST, 12u },
    BGM_NOTE_END
};

/* Must end before the splash's ding (96 frames) */
static const BgmNote cappuccom_jingle[] = {
    { N_G3, 8u }, { N_C4, 8u }, { N_E4, 8u }, { N_G4, 14u },
    { N_E4, 8u }, { N_C5, 36u },
    BGM_NOTE_STOP
};

static const BgmNote treasure_fanfare[] = {
    { N_C4, 6u }, { N_E4, 6u }, { N_G4, 6u }, { N_C5, 14u },
    { REST, 4u }, { N_G4, 8u }, { N_C5, 32u },
    BGM_NOTE_STOP
};

/* Indexed by BgmSongId */
const BgmNote *const bgm_song_table[BGM_COUNT] = {
    title_song,
    gameplay_song,
    splash_jingle,
    gameover_sting,
    intro_song,
    cappuccom_jingle,
    treasure_fanfare
};
