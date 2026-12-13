cmake_minimum_required(VERSION 3.21)
project(gbc-c-starter-kit VERSION 0.1.1 LANGUAGES NONE)

# === Paths ===
set(ROM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/rom")
file(MAKE_DIRECTORY "${ROM_DIR}")
set(ROM_NAME "${PROJECT_NAME}.gbc")
set(ROM_PATH "${ROM_DIR}/${ROM_NAME}")

# === Source files ===
# Explicit list preferred over glob: avoids compiling dead-code modules
set(SRC_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/audio.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/bgm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/bgm_songs.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game_system.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game_settings.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game_state.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/save.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/slot_menu.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/gameplay.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game_objects.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/npc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/dialogue.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/input.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/lang.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/utils.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/utils_banked.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/intro.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/splash.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/splash_freeze.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/splash_cappuccom.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/title_screen.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/options_screen.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/credits.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game_over.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/win_screen.c"
    # Visual content layer (feature 001-visual-content-layer)
    "${CMAKE_CURRENT_SOURCE_DIR}/src/sprite.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/background.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/palette.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/effects.c"
)
file(GLOB RES_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/res/**/*.c")
# lcc emits no depfiles: any header change rebuilds the ROMs
file(GLOB INC_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")

# === Locate tools (from GBDK_ROOT) ===
set(LCC_DEFAULT "${GBDK_ROOT}/bin/lcc.exe")
if(NOT DEFINED LCC OR LCC STREQUAL "")
  set(LCC "${LCC_DEFAULT}")
endif()
if(NOT EXISTS "${LCC}")
  message(FATAL_ERROR
    "GBDK lcc not found.\n"
    "  Tried LCC='${LCC}'\n"
    "  GBDK_ROOT='${GBDK_ROOT}'\n"
    "Fix by either:\n"
    "  1) Set env GBDK_ROOT=C:/gbdk (or your path) and reconfigure, or\n"
    "  2) Run cmake with -DGBDK_ROOT=C:/gbdk, or\n"
    "  3) Run cmake with -DLCC=full/path/to/lcc.exe")
endif()

set(PNG2ASSET_DEFAULT "${GBDK_ROOT}/bin/png2asset.exe")
if(NOT DEFINED PNG2ASSET OR PNG2ASSET STREQUAL "")
  set(PNG2ASSET "${PNG2ASSET_DEFAULT}")
endif()
if(NOT EXISTS "${PNG2ASSET}")
  message(FATAL_ERROR
    "png2asset not found.\n"
    "  Tried PNG2ASSET='${PNG2ASSET}'\n"
    "  GBDK_ROOT='${GBDK_ROOT}'\n"
    "Fix by either:\n"
    "  1) Set env GBDK_ROOT=C:/gbdk (or your path) and reconfigure, or\n"
    "  2) Run cmake with -DGBDK_ROOT=C:/gbdk, or\n"
    "  3) Run cmake with -DPNG2ASSET=full/path/to/png2asset.exe")
endif()

# === Flags ===
set(LCC_FLAGS "")
list(APPEND LCC_FLAGS ${GBDK_CFLAGS})
list(APPEND LCC_FLAGS -I${GBDK_INCLUDE_DIR})
list(APPEND LCC_FLAGS -I${CMAKE_CURRENT_SOURCE_DIR}/include)
list(APPEND LCC_FLAGS -I${CMAKE_CURRENT_SOURCE_DIR}/res/sprites)
list(APPEND LCC_FLAGS -I${CMAKE_CURRENT_SOURCE_DIR}/res/tiles)
list(APPEND LCC_FLAGS -I${CMAKE_CURRENT_SOURCE_DIR}/res/music)
list(APPEND LCC_FLAGS -I${CMAKE_CURRENT_SOURCE_DIR}/res/maps)

# --- ROM banking ---
list(APPEND LCC_FLAGS -Wm-yo8)   # 8 ROM banks = 128 KB
# list(APPEND LCC_FLAGS -Wm-yo16)  # 16 ROM banks = 256 KB
# list(APPEND LCC_FLAGS -Wm-yo32)  # 32 ROM banks = 512 KB
# list(APPEND LCC_FLAGS -Wm-yo64)  # 64 ROM banks = 1 MB
# list(APPEND LCC_FLAGS -Wm-yo128) # 128 ROM banks = 2 MB
list(APPEND LCC_FLAGS -Wm-yc)        # GameBoy Color compatible header
list(APPEND LCC_FLAGS -Wl-yt0x1B)    # cart type 0x1B = MBC5 + RAM + BATTERY (linker flag, needed for banking)
# Autobanking for files with `#pragma bank 255`. Unbanked code (ROM_0) must stay under
# 16 KB, or banked data overlaps it (romusage fails the build).
list(APPEND LCC_FLAGS -autobank -Wl-j)
list(APPEND LCC_FLAGS -Wm-ya1)       # makebin: 1 RAM bank = 8 KB battery-backed SRAM
list(APPEND LCC_FLAGS -Wl-m)         # lkgb: emit .map file for WRAM budget inspection (T027)

# === Build ROM ===
add_custom_command(
  OUTPUT "${ROM_PATH}"
  COMMAND "${LCC}" ${LCC_FLAGS} -o "${ROM_PATH}" ${SRC_FILES} ${RES_SOURCES}
  # ROM/WRAM budget report; fails the build on area overlap or overflow
  COMMAND "${GBDK_ROOT}/bin/romusage.exe" "${ROM_DIR}/${PROJECT_NAME}.map" -g -sC -E -R
  DEPENDS ${SRC_FILES} ${RES_SOURCES} ${INC_HEADERS}
          "${CMAKE_CURRENT_SOURCE_DIR}/res/maps/world_data.inc"
          "${CMAKE_CURRENT_SOURCE_DIR}/res/maps/world_map.h"
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  COMMENT "Building ${ROM_NAME} with ${LCC}"
  VERBATIM
)

add_custom_target(rom ALL DEPENDS "${ROM_PATH}")

# === Test ROMs: headless checks, run by tests/test_rom.py ===
set(TEST_DIR "${CMAKE_BINARY_DIR}/test")
set(TEST_save_SRCS  src/save.c src/game_state.c src/game_settings.c src/lang.c)
set(TEST_utils_SRCS src/utils.c src/utils_banked.c src/input.c src/lang.c)
set(TEST_world_SRCS src/game_objects.c src/npc.c src/lang.c src/game_state.c)
set(TEST_bank_SRCS  tests/rom/bank_data.c tests/rom/bank_data2.c)
set(TEST_audio_SRCS src/audio.c src/bgm.c src/bgm_songs.c)
set(TEST_lang_SRCS  src/lang.c)
file(MAKE_DIRECTORY "${TEST_DIR}")
set(TEST_ROMS "")
foreach(t save utils world bank audio lang)
  set(srcs "${CMAKE_CURRENT_SOURCE_DIR}/tests/rom/test_${t}.c")
  foreach(f ${TEST_${t}_SRCS})
    list(APPEND srcs "${CMAKE_CURRENT_SOURCE_DIR}/${f}")
  endforeach()
  add_custom_command(
    OUTPUT "${TEST_DIR}/test_${t}.gbc"
    COMMAND "${LCC}" ${LCC_FLAGS} -I${CMAKE_CURRENT_SOURCE_DIR}/tests/rom -o "${TEST_DIR}/test_${t}.gbc" ${srcs}
    DEPENDS ${srcs} ${INC_HEADERS} "${CMAKE_CURRENT_SOURCE_DIR}/tests/rom/harness.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/res/maps/world_map.h"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Building test_${t}.gbc"
    VERBATIM
  )
  list(APPEND TEST_ROMS "${TEST_DIR}/test_${t}.gbc")
endforeach()
add_custom_target(test_rom DEPENDS ${TEST_ROMS})

# === Regenerate res/ from assets/assets.json (manual: cmake --build build --target assets) ===
find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_FOUND)
  add_custom_target(assets
    COMMAND "${Python3_EXECUTABLE}" tools/gen_assets.py
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Generating res/ from assets/assets.json"
    VERBATIM
  )
else()
  message(STATUS "Python3 not found: 'assets' target disabled")
endif()

# === Run in BGB ===
set(BGB_EXE "${CMAKE_CURRENT_SOURCE_DIR}/../emulator/bgbw64/bgb64.exe")
add_custom_target(run
  COMMAND "${BGB_EXE}" "${ROM_PATH}"
  DEPENDS rom
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  COMMENT "Running ${ROM_NAME} in BGB"
  VERBATIM
)

# === IntelliSense ===
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
