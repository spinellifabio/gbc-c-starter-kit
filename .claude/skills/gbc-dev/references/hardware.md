# GBC hardware and project budgets

Sources: [Pan Docs](https://gbdev.io/pandocs/), headers and examples in `$GBDK_ROOT` (4.4.0).

## Hardware limits (absolute)

| Resource | Limit |
|----------|-------|
| CPU | SM83, 4.19 MHz, 8.39 MHz in CGB double speed |
| Frame | 59.73 Hz, 70224 dots; VBlank = 10 of 154 lines (about 1.09 ms) |
| Screen | 160x144; BG map 32x32 tiles, hardware scroll `SCX_REG`/`SCY_REG` |
| Sprites | 40 in OAM, 10 per scanline (extra ones vanish); 8x8 or 8x16 |
| Palettes (CGB) | 8 BG + 8 OBJ, 4 colors each, RGB555; OBJ color 0 is transparent |
| VRAM | 2 banks of 8 KB (CGB), `VBK_REG`; not accessible during PPU mode 3 |
| OAM | not accessible during modes 2 and 3; use GBDK shadow OAM + DMA |
| WRAM | 32 KB on CGB: 4 KB fixed + 7 switchable 4 KB banks |
| HRAM | 127 bytes |
| Audio | 2 pulse, 1 wave, 1 noise |
| ROM | 16 KB fixed bank 0 + switchable banks (MBC) |

## Project budgets

- Frame target 60 FPS. CPU first, then RAM/ROM.
- Cartridge: MBC5 + RAM + battery, 8 ROM banks (128 KB), 8 KB SRAM (3 save slots,
  `include/save.h`; test results at offset 0x100).
- Sprite mode 8x16. Tile layout: `include/vram_layout.h`. Palette slots: comments and code in
  `src/game_system.c`, defines in `include/game_objects.h` (source of truth).
- ROM/WRAM use: printed by every relink (`romusage`). `WRAM_LO` shows static data
  only, not stack.
- `_cpu == CGB_TYPE` guards every color feature; DMG must still run.

## Banking

- Autobanking is on: put `#pragma bank 255` in the file, declare `BANKREF` /
  `BANKREF_EXTERN`, call code as `BANKED`, read data after `SWITCH_ROM(BANK(sym))`
  from code in bank 0. Working multi-file sample: `tests/rom/test_bank.c`.
- The MBC type must reach the linker (`-Wl-yt0x1B`).
- Bank 0 (`ROM_0`) holds all unbanked code and must stay under 16 KB. If it overflows,
  `lcc` only warns and still writes a ROM; `romusage -E -R` fails the build.
- Banked in the game: screens (not intro), `gameplay`, `npc`, `game_objects`, `save`,
  `dialogue` (callers pass bank-0 or RAM text, never their own literals), `audio`,
  sprite art. New screens, features and sprite art go in banks too.
- **Banked code never reads another bank's data.** Banked data is read only by bank 0
  code, after `SWITCH_ROM(BANK(sym))` (see `game_system.c`, `intro.c`).
- Bank 0 on purpose: ISR/VBL handlers and what they call, `utils`, `lang`
  (they take or return pointers), `game_system`, `intro`, tilesets and logo.
- A `BANKED` call costs extra cycles: keep per-pixel or per-tile helpers `static` in
  the same file.
- Do not pin several files to the same fixed `#pragma bank N` without a test; this
  broke the audio data here before. Use 255.
- Code that calls `SWITCH_ROM` stays in bank 0.
