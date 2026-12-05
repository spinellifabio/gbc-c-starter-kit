---
name: gbc-dev
description: Game Boy Color development guide for this repo. Use for game code, design, hardware limits, ROM/RAM/VRAM budget or banking work.
---

# GBC development

Style, architecture and priorities live in `CONTRIBUTING.md`; principles in
`.specify/memory/constitution.md`. Do not restate them here.

## Load only what the task needs

| Task | Read / use |
|------|------------|
| OAM, VRAM, palettes, timing, memory, banking | `references/hardware.md` |
| Mechanics, game feel, levels, platformer, RPG | `references/design.md` |
| Add or change art | skill `gbc-assets` |
| New feature with a spec | `speckit-*` skills |
| How to do a technique in GBDK | matching sample in `examples/`, then `$GBDK_ROOT/examples` |

GBDK installed: **4.4.0**. Check an API against `$GBDK_ROOT/include` before using it;
newer online docs may list functions this version lacks.

## Validate

```bash
cmake --build --preset build-rom     # prints ROM/WRAM use; fails on overlap or overflow
python -m unittest discover -s tests # asset pipeline + headless ROM tests in BGB
```

The report prints only when the ROM relinks. `ROM_0` is the fixed bank: below 1 KB
free, bank more code before adding to it. A green build does not prove the game
works: run the touched screen in BGB or SameBoy. Nothing here is verified on real
hardware unless the user says they ran it.
