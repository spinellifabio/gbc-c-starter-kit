# Design guide, translated to GBC

Starting values to tune by playing, not rules. Frames are at 60 FPS.

## Movement and platforming

- Fixed point (8.8 in `int16_t`/`uint16_t`), no floats. Tune in tiles and frames.
- Jump: height about 3.5 metatiles, apex in about 21 frames, tap hop about 30% of it.
  Fall gravity about 1.8x rise gravity.
- Coyote time 6 frames, jump buffer 6-8 frames, counted as integers. A jump clears both.
- Variable height: cut upward speed to about half on release. Use one method only.
- Top speed reached in 3-6 frames; air control about 2/3 of ground acceleration.
- Cap fall speed under 4 px/frame so 8 px floors are never skipped.
- Collision: check tile flags from a `const` table at the leading edge, one axis at a time.

## Game feel

- One feedback bundle per event, sized in tiers: SFX and flash first; add shake
  (1-3 px via `SCX_REG`/`SCY_REG`) and hit-stop (3-8 frames) only for impacts.
- Hit-stop freezes bodies, not music, VBL handlers or input reading (buffer presses).
- Effects restore their exact rest value. At most 3 large flashes per second.
- Reuse `effects.c` before adding an effect.

## Levels

- Measure the real jump before sizing. Required gaps about 0.7 of reach, optional
  ones up to 0.95.
- Teach a mechanic where failing is cheap, then test it under pressure.
- Alternate intensity and rest; rest or save before the climax.
- Drops are one-way: check every area can be left, with the keys held at that point.
- Screen is 20x18 tiles: guide with landmarks and contrast, not detail. Keep sprites
  readable against the background and under 10 per scanline.

## RPG

- Set targets first (level cap, hours), then derive tables. Store them `const` in ROM.
- Normal enemy dies in 2-4 hits, player survives 5-8, boss takes 25-60.
- Prefer LUTs over runtime multiply/divide. A ratio damage formula
  (`atk * K / (K + def)`) avoids zero damage but needs a divide: precompute it, or use
  subtraction with a minimum of 1 and cap defense.
- Store base stats only; recompute derived ones. Save quest counters, not just "done".
- Any `SaveSlot` layout change: bump the version (`include/save.h`) and extend `test_save`.

## Attribution

Condensed and adapted for GBC from the `platformer`, `rpg`, `game-feel` and
`level-design` skills of
[awesome-gamedev-agent-skills](https://github.com/gamedev-skills/awesome-gamedev-agent-skills)
at commit `93d39af1870675611f2542b4aa417cd42b2314a0`, Apache License 2.0
(<https://www.apache.org/licenses/LICENSE-2.0>). Modified: values converted to frames
and tiles, engine-specific content removed.
