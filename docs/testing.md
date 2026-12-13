# Testing

## Automated

```bash
python -m unittest discover -s tests
```

Needs the configured build dir and BGB (`BGB_EXE` overrides the path); the ROM suites are skipped
without them. Suites: `save` (including persistence across two boots), `utils`, `world`, `bank`,
`audio` (including SFX priority), `lang`, plus the Python asset and world-map tests.

## Manual checklist

Build with `cmake --build --preset build-rom`, then load `rom/gbc-c-starter-kit.gbc`. Run every row
in each column, forcing the emulated model to Game Boy Color or original Game Boy in the emulator's
system settings. Mark `ok`, `fail` (with a note below) or `n/a`.

| # | Check | BGB CGB | BGB DMG | SameBoy CGB | SameBoy DMG | Hardware |
|---|-------|---------|---------|-------------|-------------|----------|
| 1 | Full flow: splash, intro, title, options, gameplay, game over / win, credits, title | | | | | |
| 2 | Colours correct on CGB; on DMG all text and sprites readable (no invisible palettes) | | | | | |
| 3 | EN and IT: every screen and dialogue is readable, nothing clipped or overlapping | | | | | |
| 4 | Simultaneous input (Left+Right, Up+Down, A+B, START+SELECT, direction+A) in menus, dialogue and gameplay: no lock-up or skipped screen | | | | | |
| 5 | Idle 5 minutes on title, a yes/no prompt and gameplay (8-bit counters wrap many times): blink, animation and input keep working | | | | | |
| 6 | Menu input to SFX is immediate (< 1 frame; check with frame advance) | | | | | |
| 7 | SOUND off silences instantly; SOUND on brings the music back instantly | | | | | |
| 8 | BGM has no stutter, including during dialogue and scene changes | | | | | |
| 9 | New game, continue, overwrite and erase from the slot menu | | | | | |
| 10 | Save, close the emulator (or power off), reopen: the slot is still there | | | | | |
| 11 | Corrupt a used slot (hex-edit the `.sav`: slots are 32 bytes from offset 0; change one byte at slot offset 4-31, since bytes 0-3 are the magic and read as EMPTY): menu shows CORRUPTED, A starts a new game, and after winning the slot is valid again | | | | | |

Run log (date, ROM commit, emulator versions, hardware model or "not available"):

- Not run yet.
