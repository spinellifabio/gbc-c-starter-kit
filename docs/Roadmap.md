# GBC Prototype Roadmap

This roadmap defines the steps to complete the text-based prototype on GameBoy Color, ready to evolve into a mini game framework.

---

## 1. Core Template and Menu

- [x] Multiple splash screens, skippable with START/A
- [x] Title screen with START and SELECT → options
- [x] Dynamic options menu with cursor, LEFT/RIGHT to change values
- [x] Consolidated global settings: sound, difficulty, lives, mode, language, game_name, version
- [x] Input flush check to prevent stuck keys

## 2. Game Over (Completed)

- [x] Game over screen with delay before it becomes skippable (~3–4s)
- [x] Ability to set different messages/game over variants for future scenarios

## 3. Game State Management (Completed)

- [x] Centralized game state structure (lives, score, level)
- [x] State initialization and reset functionality
- [x] Integration with game over and menu systems

## 4. Sprites and Visual Content

- [x] Sprite management (OAM, tile reuse) — `sprite.c`: ref-counted tile alloc, OAM bitmap, 16 sprite handles
- [x] Background layer management separate from UI — `background.c`: content tiles 0–127, font disjoint at 128+
- [x] Dynamic palette and DMG/CGB compatibility — `palette.c`: alloc/free slots 0–7, grayscale fallback
- [x] Visual effects: blink, fade, scroll, basic animations — `effects.c`: `EffectState[4]` = 44 B WRAM

## 5. Intro Video / Cutscene

- [x] Animated intro screen (sprite/background)
- [x] Text dialogue synced with frames → speed up with `A` button
- [x] Ability to skip the entire video with one button
- [x] Final link to the title screen

## 6. Advanced Title Screen

- [x] Display game_name + version + optional logo
- [x] START → **Slot Selection / Continue** (see Section 7; slot menu in `src/slot_menu.c`)
- [x] SELECT → options menu
- [x] Multilanguage options working also in UI messages

## 7. Save System (3 Slots) and Game Resume

- [x] **SRAM Map**: define `SaveSlot` with header, version, checksum, language, difficulty, lives, progress flags, seed, etc. (`include/save.h`)
  - [x] Header: magic `"GBCP"`, version `u8`, slot_id `u8`
  - [x] Checksum CRC16 or 16-bit sum (16-bit sum over first 30 bytes)
  - [x] Padding for 16/32 B alignment (32 B/slot, `reserved[13]`)
- [x] **3 Slots**: contiguous layout in SRAM (0xA000, 32 B/slot)
- [x] **Pre-Game Slot Menu** (`src/slot_menu.c`):
  - [x] 3 slots with state: `EMPTY` / summary (lives, diff, score); `play_count` as timestamp stand-in
  - [x] Actions: `CONTINUE`, `NEW GAME`, `OVERWRITE` (confirm), `ERASE` (double confirm)
- [x] **Title Flow**: START → slot menu; select/continue/new (`src/main.c`)
- [x] **Save API** (`src/save.c`):
  - [x] `save_init()`, `save_slot_read(i, out)`, `save_slot_write(i, in)`, `save_slot_erase(i)`
  - [x] `save_autosave(i)` at checkpoints/events
- [x] **Compatibility & Safety**:
  - [x] Format versioning; safe invalidation
  - [x] Checksum validation; `CORRUPTED` state
- [x] **Multilingual UI/UX**: localized labels for slot menu (`STR_SLOT_*`, EN/IT)
- [x] **Performance**: SRAM writes bracketed `ENABLE_RAM`/`DISABLE_RAM` + `__critical`; input flushed during I/O

## 8. Gameplay Test / Mini RPG

- [x] Gameplay screen with controllable character (tile-based movement)
- [x] Interaction with map elements (NPC, objects)
- [x] At least two events:
  - [x] leads to `game_over_screen` (hazard depletes lives)
  - [x] leads to completion (credits) (treasure secured → win)
- [x] Update of global state (e.g., lives, score, language)
- [x] **Save integration**: autosave on win; restore state from slot on CONTINUE (`src/main.c`)

## 8b. Game Completion / Credits

- [x] Scrolling or static credits screen
- [x] Ability to return to title or full reset
- [x] Global language respected also in credits

## 9. Audio (BGM + SFX)

### 9.1 Audio Architecture

- [x] **BGM Driver**: lightweight custom VBL note sequencer (`bgm.c`) using Pulse1; no external dependency
- [x] **Tick timing**: `bgm_vbl_update()` registered via `add_VBL()` — fires every VBL (~60 Hz)
- [x] **Panning/stereo**: per-SFX NR51 mask (all presets centred for now; same register on DMG and CGB); master volume consistent with `settings.sound_on`
- [x] **ROM banking**: songs in autobanked `bgm_songs.c`, read by the bank-0 ISR with bank save/restore; SFX table banked with `audio.c`

### 9.2 Background Music (BGM)

- [x] API: `bgm_play(BgmSongId)`, `bgm_stop()`, `bgm_pause()`, `bgm_resume()`
- [x] **Transitions**: non-blocking `bgm_fade_in/out(frames)` on master volume
- [x] **Channel allocation**: BGM uses Pulse1 (NR10-NR14); leaves Pulse2/Noise free for SFX
- [ ] **Asset pipeline**: richer song format (tracker-style, banked)
- [ ] Minimum tracks:
  - [x] Short Splash jingle (one-shot)
  - [x] Title loop (C-major arpeggio)
  - [ ] Options ambience
  - [x] Gameplay loop
  - [x] Game Over sting (one-shot)
  - [x] Intro cutscene loop, CAPPUCCOM splash jingle, treasure fanfare
- [x] **Budget**: VBL update < 1% CPU; song data in ROM as `const BgmNote[]`

### 9.3 Sound Effects (SFX)

- [x] API: `sfx_play(id)`
- [x] Priority: per-preset `prio`, lower priority SFX are dropped while a higher one plays (no queue)
- [ ] **Channel policy**:
  - [x] Noise: hits/steps
  - [x] Pulse2: UI click/confirm, gameplay SFX
  - [ ] Wave (occasional): short special effects
- [x] **Interaction with BGM**:
  - [x] Light ducking of BGM during high-priority SFX
- [x] **Preset instruments**: UI (move, select, back), gameplay (step, pickup, error)
- [ ] **SFX table**: alert, more gameplay variants

### 9.4 State/Configuration

- [x] `settings.sound_on` turns APU on/off: fast muting (NR52) + the requested song restarts on re-enable
- [ ] **DEBUG mode**: overlay with channel levels, simplified VU, FPS vs audio tick
- [x] **Failsafe**: if driver not initialized → API no-op

### 9.5 Flow Integration

- [x] Splash: short jingle (one per splash)
- [x] Intro cutscene: walking loop
- [x] Treasure: one-shot fanfare, then the gameplay loop restarts
- [x] Title: BGM loop; pauses when entering options, resumes on exit, fades out on START
- [x] Gameplay: BGM loop with fade in/out
- [x] Game Over: one-shot sting
- [x] Options menu: SFX for move/confirm/back
- [x] Gameplay: SFX on step (throttled), life lost/error

### 9.6 Performance & Safety

- [ ] Audio update **outside** critical DMA/OAM sections
- [ ] Avoid APU writes during STAT mode 3 (if using LCD ISR)
- [x] No heap usage; `const` tables in ROM; audio state ≤ 64 B in WRAM

## 10. Multilanguage

- [x] All texts: splash, title, options, dialogue, game over, credits
- [x] Real-time language switch via options menu
- [x] Prepared for more than two languages (scalable)
- [x] **New slot menu entries** (see Section 6) integrated in `lang.h/.c` (`STR_SLOT_*`)

## 11. Refactoring and Optimization

- [x] Consolidate common functions (flush_input, draw_text_center, etc.)
- [x] Separate modules: menu, gameplay, splash, audio, settings, **save**
- [ ] Cycle control to maintain 60 FPS
- [x] RAM/ROM profiling (`romusage` report on every ROM link)
- [x] Bank 0 under 16 KB: screens, gameplay, save, dialogue and sprite art autobanked
- [ ] Footprint reduction where possible

## 12. Testing & Debug

- [x] Headless ROM tests for `save`, `utils`, `world`, `bank`, `audio`, `lang` (`tests/rom/`, run by `tests/test_rom.py`) and Python tests for the asset pipeline
- [ ] Test on emulators (BGB, SameBoy) and real hardware (checklist: `docs/testing.md`)
- [ ] Edge cases: simultaneous input, frame_counter overflow, incompatible palettes
- [ ] Verify complete multilanguage behavior
- [ ] **Save tests**:
  - [ ] Create new slot, overwrite, delete (save layer tested; slot menu: `docs/testing.md` row 9)
  - [ ] Checksum integrity and `CORRUPTED` handling (save layer tested; slot menu: `docs/testing.md` row 11)
  - [x] Persistence across reboots/emulator save files
  - [ ] Version migration (N/A until the `SaveSlot` layout changes; an unknown version already reads as `CORRUPTED`)
- [ ] **Audio tests**:
  - [ ] Verify BGM update timing (no stutter) at 60 FPS
  - [x] SFX priority over BGM (channel rubber-banding) and ducking
  - [ ] Panning/stereo on CGB and DMG fallback
  - [ ] Input→SFX latency < 1 frame in menus
  - [x] Instant mute/unmute and channel state restore

---

## Extra / Optional

These objectives are **additional**, useful as extra value for future games.

- [ ] **Achievements / RetroAchievements**
  - [ ] Integrate achievements via [RetroAchievements](https://retroachievements.org/)
  - [ ] Practical examples:
    - Quick skip of intro
    - Reached Game Over
    - Completion / The End
    - Speedrun / quick completion
  - [ ] Module to flag achievement and send signals to RetroAchievements API

- [ ] **Results Export**
  - [ ] Encode results in modulated audio
  - [ ] External platform able to read score, progress, achievements
  - [ ] Minimum: success/failure, score, player name
  - [ ] **Simple alternative: NFC sticker + manual entry (honor system)**
    - No link between console and web: the cartridge/case carries an NFC sticker (e.g. NTAG213) holding a static, parametrized URL to the results page
    - URL identifies game and build: `https://<host>/r?g=<game_id>&v=<version>&b=<build>` (e.g. `?g=gbcp&v=1.2.0&b=ab12`)
      - `g` = game id (short slug, from `game_name`), `v` = `version` from `g_settings`, `b` = optional build/ROM hash (distinguishes patched ROMs)
      - Optional `&l=<lang>` and `&d=<difficulty>` if results must be split by mode
      - Params are fixed at flash time: one sticker per game+version; page rejects unknown `g`/`v`
      - Same values shown on screen next to the check code, so the page can cross-check what the player types
    - Game shows final results on the credits/win screen (score, player name, optional short check code); player reads them
    - Player taps phone on the sticker → page opens → types the result by hand → submit
    - Trust-based, but **check code is mandatory**: page rejects any submission without a valid code
    - Check code = keyed hash (16-32 bit, shown as ~8 base32/hex chars) over `g|v|b|score|name`, with a secret key compiled into the ROM; page recomputes it with the same key
      - Plain 16-bit sum is NOT enough: no key, so a cheater can compute valid codes by hand
      - Stops casual cheating (typing a made-up score) and catches typos; also binds the result to game/version/build
      - Limit: the key lives in the ROM, so anyone who dumps it can forge codes. Accepted; real anti-cheat would need a server-side session, out of scope
      - Mitigations if needed: one code per run (include `seed`/`play_count`), page rejects duplicate codes, rotate key per version
    - Cost: zero firmware work beyond a results screen; no audio encoding, no extra hardware on the GBC

- [ ] **Extra Visual / Gameplay**
  - [ ] Advanced mini visual effects (shake, fade, parallax scroll)
  - [ ] More complex sprite animations (NPC walking cycles, battles)
  - [ ] Additional languages for narrative texts or dialogues
  - [ ] Persistent score tracking via temporary save on RAM/EEPROM

## 13. Art Assets — Sprites & Backgrounds

Tracks which visual assets still need custom artwork to replace placeholders.

### Sprite Assets

| Asset file | Used by | Status | Notes |
|------------|---------|--------|-------|
| `res/sprites/player_idle.h` | Player standing (4 dirs) | Placeholder | Replace with final character art |
| `res/sprites/player_run.h` | Player walking (4 dirs × 6 frames) | Placeholder | Replace with final character art |
| `res/sprites/cat_idle.h` | Cat NPC (idle + sprint AI), intro cutscene | Done (grey tabby, 2 frames) | Walk/sprint frames still missing |
| `res/sprites/woman.h` | Woman in the intro cutscene | Done (idle front + 6 run frames, from Modern Interiors `Amelia`) | Free pack license is non-commercial |
| `assets/sprites/Alex_*` | Man in the intro cutscene | Reused as is | Palette aligned with the shared palette |

> All sprites: 16×16 px, 8×16 OAM mode, up to 4 CGB palettes. Use `png2asset` to regenerate `.h`/`.c` from source PNG.

**VRAM budget (current):**
```
  0- 19 : player_idle       (20 tiles)
 20- 99 : player_run        (80 tiles)
100-103 : obj_treasure       (4 tiles)
104-107 : obj_hazard         (4 tiles)
108-115 : cat_idle           (8 tiles)
128-157 : woman             (30 tiles)
```
152 of 256 VRAM sprite tiles used. 88 tiles free (indices 168–255) — managed by `sprite_alloc` via `TileAlloc` ref-count table (`SPRITE_FIRST_FREE_TILE = 168`).

### Background / Tileset Assets

| Asset | Used by | Status | Notes |
|-------|---------|--------|-------|
| `res/maps/world_data.inc` | Gameplay island, 32x32 cells (generated by `tools/build_world.py` from `assets/tileset/NEW Overworld`) | Done | 82 of 82 tiles in 168-249 (gameplay only), BG palette slots 2-7, animated waves (water tiles + foam colour), per-cell solid/slow flags |
| `res/tiles/intro_bg.*` | Intro cutscene (trees, house, path, grass; tiles from `assets/tileset/NEW Overworld`) | Done | 75 tiles in boot scratch 168+, BG palette slots 2-6 |
| *(missing)* | Splash screen | Placeholder (solid black) | Replace with dedicated art when ready |
| *(missing)* | Title screen logo/background | Placeholder (solid black) | Logo/tilemap art needed; high priority |
| *(missing)* | Options screen background | Placeholder (solid black) | Optional decorative art |
| *(missing)* | Game Over screen | Placeholder (solid black) | Optional decorative art |
| *(missing)* | Win / Credits screen | Placeholder (solid black) | Optional decorative art |

### Asset Priority Order

1. **`cat_idle`** — unlock real cat NPC visuals
2. ~~`cutscene_player` / `cutscene_npc`~~ — replaced by `woman` + Alex in the intro
3. **Title screen logo** — first thing player sees; high visual impact
4. **`player_idle` / `player_run`** — character defines visual identity
5. **`tileset`** — world look defines game feel
6. Splash, Game Over, Credits — polish pass
