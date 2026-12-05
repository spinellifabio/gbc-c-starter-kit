# GBC C Starter Kit

![GitHub Repo stars](https://img.shields.io/github/stars/spinellifabio/gbc-c-starter-kit)
![Last Commit](https://img.shields.io/github/last-commit/spinellifabio/gbc-c-starter-kit)
![Issues](https://img.shields.io/github/issues/spinellifabio/gbc-c-starter-kit)

<!-- Linguaggio -->
![C](https://img.shields.io/badge/language-C-555.svg)
![Windows](https://img.shields.io/badge/OS-Windows-blue.svg)
![VS Code](https://img.shields.io/badge/Editor-VS%20Code-blue.svg)
![version](https://img.shields.io/github/v/tag/spinellifabio/gbc-c-starter-kit?label=version)

A starter kit for developing **Game Boy Color** games in **C**, powered by **gbdk-2020**, **CMake**, and **Ninja**.
Provides a clean project structure and build setup to jumpstart your homebrew development.

## Description

This repository is a **template project** for Game Boy Color homebrew development.
It includes a ready-to-use setup with **gbdk-2020**, **CMake**, and **Ninja**, providing developers with:

- A clean folder structure for source code and assets
- A complete build configuration for cross-platform compilation
- A minimal working example to start coding right away

## Requirements

This project is primarily set up for **Windows** with **Visual Studio Code**,
but it can be adapted to other platforms with minor changes.

Make sure the following tools are installed:

- [**gbdk-2020**](https://github.com/gbdk-2020/gbdk-2020) – C compiler and libraries for Game Boy / Game Boy Color development
- [**CMake**](https://cmake.org/download/) (version 3.16 or higher) – project configuration and build system generator
- [**Ninja**](https://ninja-build.org/) – fast, portable build system
- [**Python 3**](https://www.python.org/) – runs the test suite and the asset pipeline (`tools/gen_assets.py`)
- [**Visual Studio Code**](https://code.visualstudio.com/) with CMake Tools extension (recommended)
- [**bgbw64**](https://bgb.bircd.org/) – Game Boy / Game Boy Color emulator used to run the compiled ROMs (also required by the headless tests)

The C compiler is provided by gbdk-2020 (`lcc`); no separate GCC/Clang is needed.

## Features

- Preconfigured project structure for **Game Boy Color** homebrew in C
- Ready-to-use **CMake** setup for modern project management
- Support for **Ninja** as a fast and portable build system
- Compatible with **Visual Studio Code** on Windows (with CMake Tools extension)
- Integrated with **bgbw64 emulator** for testing the compiled ROMs directly from the project
- State-based game loop with smooth screen transitions
- Parody boot splashes and an animated intro cutscene (dialogue synced to frames, skippable)
- **Game State Management**
  - Centralized game state tracking (lives, score, level)
  - Easy state initialization and reset
  - Extensible structure for future game mechanics
- Save system with 3 SRAM slots (checksum validation, `CORRUPTED` detection) and a pre-game slot menu
- Background music (custom Pulse1 driver) and sound effects (Pulse2)
- English / Italian UI, switchable at runtime
- Clean folder layout for source code, headers, and assets
- Easy to extend for larger projects

### Graphics & Display

- **Advanced Sprite Management**
  - Efficient OAM handling with automatic tile reuse
  - Support for multi-tile sprites (up to 2x2)
  - Dynamic sprite allocation and deallocation
  - CGB palette support with DMG fallback

- **Background System**
  - Multiple background layer support (game, UI, etc.)
  - Smooth scrolling capabilities
  - CGB attribute map support
  - Dynamic palette management
  - Efficient VRAM usage

### Technical Features

- **DMG/CGB Compatibility**
  - Auto-detection of hardware
  - Graceful degradation on DMG
  - Full CGB features when available

- **Memory Management**
  - Efficient VRAM usage
  - Optimized sprite and background updates
  - Safe memory access patterns

## Getting Started

Follow these steps to build and run your first Game Boy Color ROM:

1. **Clone the repository**

```bash
git clone https://github.com/spinellifabio/gbc-c-starter-kit.git
cd gbc-c-starter-kit
```

2. **Configure with the CMake preset** (uses `cmake/gbdk-toolchain.cmake`, Ninja generator)

```bash
cmake --preset ninja-gbdk
```

3. **Build the ROM**

```bash
cmake --build --preset build-rom
```

The ROM is written to `rom/gbc-c-starter-kit.gbc`.

4. **Run the ROM in bgbw64**

```bash
cmake --build build --target run
```

By default the prototype runs through splash, intro, title, and the pre-game slot menu (CONTINUE / NEW GAME), then gameplay. Winning or losing leads to the win/game-over screen, then credits (skippable with START/SELECT) before returning to the title screen.

### Tests and asset pipeline

- Unit-style checks for the asset pipeline and `tools/gen_assets.py`: `python -m unittest discover -s tests`
- Headless ROM checks (`save`, `utils`, `world`, `bank`), run in bgbw64 via `tests/test_rom.py`: `cmake --build build --target test_rom`, then the same unittest command
- Regenerate `res/` from `assets/assets.json` (requires gbdk-2020 `png2asset`): `cmake --build build --target assets`

### Prototype controls

- Title: `START` to play, `SELECT` for options.
- Dialogue Yes/No: `LEFT/RIGHT` moves the cursor, `A` confirms current choice, `B` snaps to **No** and confirms.

### Visual Studio Code (recommended)

If you are using **Visual Studio Code** with the *CMake Tools* extension:

- Open the folder `gbc-c-starter-kit/` in VS Code
- Select the CMake preset for **Ninja**
- Build the project using the CMake Tools commands
- The compiled ROM will automatically launch in **bgbw64** if configured in `CMakeLists.txt`

## Configuration / Custom Paths

Some paths in this template are **preconfigured for Windows** and may need to be updated according to your system setup.

### 1. gbdk-2020 include path

The CMake toolchain (`cmake/gbdk-toolchain.cmake`) reads `GBDK_ROOT` from the environment, from `-DGBDK_ROOT=...`, or defaults to `C:/gbdk`. Set it to your gbdk-2020 install.

In `.vscode/settings.json`, update the `C_Cpp.default.includePath` entry to match where you installed **gbdk-2020**:

```json
"C_Cpp.default.includePath": [
    "C:/path/to/your/gbdk/include",
    "${workspaceFolder}/src"
]
```

### 2. BGB Emulator path

The emulator is expected at `../emulator/bgbw64/bgb64.exe`, relative to the project folder. `.vscode/tasks.json` and `.vscode/launch.json` use the same relative path. Update these if your emulator lives elsewhere.

**tasks.json**

```json
"command": "\"${workspaceFolder}/../emulator/bgbw64/bgb64.exe\" \"${workspaceFolder}/rom/${workspaceFolderBasename}.gbc\""
```

**launch.json**

```json
"program": "${workspaceFolder}/../emulator/bgbw64/bgb64.exe",
"args": [
    "${workspaceFolder}/rom/${workspaceFolderBasename}.gbc"
]
```

### 3. CMake run target

In `CMakeLists.txt`, the emulator path is set in the `BGB_EXE` variable:

```cmake
set(BGB_EXE "${CMAKE_CURRENT_SOURCE_DIR}/../emulator/bgbw64/bgb64.exe")
```

Adjust this path to match your system, so the `run` target can launch the ROM automatically after building. The headless tests also honour a `BGB_EXE` environment variable.

> **Tip:** If you move your emulator or gbdk installation in the future, make sure to update all relevant paths in these files to avoid build or launch errors. ⚠️

## Project Structure

The repository is organized as follows:

```text
gbc-c-starter-kit/
│── .vscode/                    # VS Code configuration (tasks, launch settings)
│   │── extensions.json         # VS Code extensions
│   │── launch.json             # Launch configuration
│   │── settings.json           # User settings
│   └── tasks.json              # CMake tasks
│── build/                      # Output directory (generated after compilation)
│── cmake/                      # CMake scripts
│   └── gbdk-toolchain.cmake    # Toolchain configuration
│── docs/                       # Project documentation
│── assets/                     # Art sources (PNG) and assets.json manifest
│── include/                    # Header files (one per module, e.g. sprite.h, save.h, palette.h)
│── lib/gbt_player/             # Vendored GBT player (MOD playback)
│── res/                        # Generated C resources (sprites/, tiles/, music/)
│── rom/                        # Compiled ROMs (generated)
│── src/                        # C source code (one module per screen/system)
│── tests/                      # Headless ROM tests (rom/) and Python tests
│── tools/                      # gen_assets.py (asset pipeline), mod2gbt
│── .gitignore                  # Ignored files
│── CHANGELOG.md                # Release notes (generated with git-cliff)
│── CMakeLists.txt              # Main build configuration
│── CMakePresets.json           # CMake presets
│── CONTRIBUTING.md             # Contributor and coding-style guide
└── README.md                   # Project documentation
```

This structure keeps source code, headers, and assets separated for clarity.
The `build/`, `CMakeFiles/`, and `rom/` directories are ignored by version control and only contain generated files.

### Screens Flow

The following diagram shows the screen flow for the GBC prototype. Nodes styled in green are **implemented**; nodes in red are **planned** in the roadmap.

![Screens Flow](docs/screens-flow.png)

## Examples

The `examples/` folder contains a curated set of reference projects from gbdk-2020, each buildable independently via Makefile:

| Folder | Demonstrates |
|--------|-------------|
| `template_minimal/` | Minimal game loop — scaffold for a new project |
| `colorbar/` | CGB palettes, dual-bank VRAM tile/attribute split |
| `hblank_copy/` | HBlank ISR, fast VRAM animation with dual banking |
| `sound/` | All 4 audio channels, direct register control |
| `space/` | Sprites, scrolling, input — complete mini-game |

See [`examples/README.md`](examples/README.md) for build instructions.

## Goal

The goal of this starter kit is to provide a **solid foundation for Game Boy Color homebrew development**.

It is designed for developers who want to:

- Quickly start coding in **C** for the Game Boy Color
- Use a modern and maintainable build system with **CMake** and **Ninja**
- Test ROMs immediately using the integrated **bgbw64 emulator**
- Have a clean and organized project structure that can scale for larger projects

This template is meant to reduce setup time, allowing developers to focus on **creating games** rather than configuring the build environment.

See the **[Roadmap](docs/Roadmap.md)** for planned features and updates.

## Agent skills evaluated

Skills from [gamedev-skills/awesome-gamedev-agent-skills](https://github.com/gamedev-skills/awesome-gamedev-agent-skills)
(Apache-2.0) were evaluated for this kit. **None is installed**: none targets Game Boy, GBDK or 8-bit hardware.
Project guidance lives in [`.claude/skills/gbc-dev`](.claude/skills/gbc-dev/SKILL.md) and
[`.claude/skills/gbc-assets`](.claude/skills/gbc-assets/SKILL.md).

| Skill | Outcome for this project |
|-------|--------------------------|
| [platformer](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/genres/platformer) | Condensed into `gbc-dev` design notes |
| [rpg](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/genres/rpg) | Condensed into `gbc-dev` design notes |
| [game-feel](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/game-feel) | Condensed into `gbc-dev` design notes |
| [level-design](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/level-design) | Condensed into `gbc-dev` design notes |
| [performance-optimization](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/performance-optimization) | Replaced by `gbc-dev` hardware notes and the `romusage` report |
| [create-game-assets](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/create-game-assets) | Covered by `gbc-assets` and `tools/gen_assets.py` |
| [save-systems](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/save-systems) | Covered by `src/save.c` |
| [audio-design](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/audio-design) | Covered by `src/bgm.c` and `src/audio.c` |
| [input-systems](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/input-systems) | Covered by `src/input.c` |
| [game-ui-ux](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/game-ui-ux) | Covered by the existing screens, `dialogue.c` and `utils.c` |
| [game-docs](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/workflows/game-docs) | Covered by this README, the Roadmap and `specs/` |
| [prototype-fast](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/workflows/prototype-fast) | Covered by Spec Kit and `examples/` |
| [camera-systems](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/camera-systems) | Deferred (basic scrolling in `gameplay.c`) |
| [game-ai](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/game-ai) | Deferred (simple NPC behaviour in `npc.c`) |
| [physics-tuning](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/physics-tuning) | Deferred (tile collision in `gameplay.c`) |
| [dialogue-systems](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/dialogue-systems) | Deferred (basic dialogue box in `dialogue.c`) |
| [procedural-gen](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/disciplines/procedural-gen) | Deferred |
| [puzzle](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/genres/puzzle) | Deferred |
| [roguelike](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/genres/roguelike) | Deferred |
| [card-game](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/genres/card-game) | Deferred |
| [visual-novel](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/genres/visual-novel) | Deferred |
| [tower-defense](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/main/skills/genres/tower-defense) | Deferred |

### Ideas not implemented

To pick up with the first game that needs them:

- Genre guidance for puzzle, roguelike, card game, visual novel, tower defense and dialogue-heavy games
- Procedural level generation
- Camera and tilemap streaming for maps larger than the 32x32 hardware background
- Platformer physics (gravity, jumping)
- Further automated checks beyond ROM banks and sprite VRAM, such as the 10-sprites-per-scanline limit
- [hUGEDriver](https://github.com/SuperDisk/hUGEDriver) / [hUGETracker](https://github.com/SuperDisk/hUGETracker)
  for tracker-based music (the kit keeps its own sequencer for now)

## Keywords

gameboy-color, gbc, gbdk-2020, cmake, ninja, c-programming, starter-kit, template, homebrew, romhacking, bgbw64

## Resources / Documentation

- [Game Boy History](https://laroldsretrogameyard.com/articles/long-live-the-nintendo-game-boy/) – A detailed history of the Game Boy
- [GBDK-2020 Official Documentation](https://gbdk-2020.github.io/gbdk-2020/) – Reference for Game Boy / Game Boy Color development in C
- [Game Boy Development Wiki](https://gbdev.io/) – Guides and technical details about the hardware
- [Ninja Build System](https://ninja-build.org/) – Documentation for the build tool
- [CMake Documentation](https://cmake.org/cmake/help/latest/) – Full reference for CMake commands and usage
- [bgbw64 Emulator](https://bgb.bircd.org/) – Official emulator for testing Game Boy / Game Boy Color ROMs
- [Free Game Boy / Game Boy Color Assets](https://itch.io/game-assets/free/tag-gameboy/tag-pixel-art/tag-retro) – Free game assets for Game Boy / Game Boy Color homebrew development
- [PNG to GB Asset Converter](https://laroldsretrogameyard.com/tutorials/gb/png2asset-graphics-creation-for-gbdk-2020/) – Tool for converting PNG files to Game Boy graphics
- [RPG-Style Movement](https://laroldsretrogameyard.com/tutorials/gb/rpg-style-movement-in-gbdk/) – Tutorial for RPG-style movement in Game Boy development
- [Game Boy Graphics](https://irfanbstr.medium.com/gbdk-2020-understanding-the-gameboys-graphics-847ef2d2db08) - Understanding the Game Boy's Graphics in Game Boy development
- [Learn about retro game development!](<https://laroldsretrogameyard.com/category/tutorials/gb/>) – A collection of tutorials for Game Boy development
- [Drawing Advanced Dialogue Boxes](https://laroldsretrogameyard.com/tutorials/gb/drawing-advanced-dialogue-boxes/) - Tutorial for drawing advanced dialogue boxes in Game Boy development

## Credits

```text
 $$$$$$\  $$$$$$$\   $$$$$$\         $$$$$$\         $$$$$$\    $$\                          $$\                               $$\   $$\ $$\   $$\
$$  __$$\ $$  __$$\ $$  __$$\       $$  __$$\       $$  __$$\   $$ |                         $$ |                              $$ | $$  |\__|  $$ |
$$ /  \__|$$ |  $$ |$$ /  \__|      $$ /  \__|      $$ /  \__|$$$$$$\    $$$$$$\   $$$$$$\ $$$$$$\    $$$$$$\   $$$$$$\        $$ |$$  / $$\ $$$$$$\
$$ |$$$$\ $$$$$$$\ |$$ |            $$ |            \$$$$$$\  \_$$  _|   \____$$\ $$  __$$\\_$$  _|  $$  __$$\ $$  __$$\       $$$$$  /  $$ |\_$$  _|
$$ |\_$$ |$$  __$$\ $$ |            $$ |             \____$$\   $$ |     $$$$$$$ |$$ |  \__| $$ |    $$$$$$$$ |$$ |  \__|      $$  $$<   $$ |  $$ |
$$ |  $$ |$$ |  $$ |$$ |  $$\       $$ |  $$\       $$\   $$ |  $$ |$$\ $$  __$$ |$$ |       $$ |$$\ $$   ____|$$ |            $$ |\$$\  $$ |  $$ |$$\
\$$$$$$  |$$$$$$$  |\$$$$$$  |      \$$$$$$  |      \$$$$$$  |  \$$$$  |\$$$$$$$ |$$ |       \$$$$  |\$$$$$$$\ $$ |            $$ | \$$\ $$ |  \$$$$  |
 \______/ \_______/  \______/        \______/        \______/    \____/  \_______|\__|        \____/  \_______|\__|            \__|  \__|\__|   \____/

                                                                                                         v0.1.0 - Code assembled in spare time by Fabio
```
