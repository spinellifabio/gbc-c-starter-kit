"""Runs the tests/rom/test_*.c ROMs headless in BGB and checks their SRAM result block.
Needs the cmake build dir (cmake --preset ninja-gbdk) and BGB (env BGB_EXE to override)."""
import os
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BGB = Path(os.environ.get("BGB_EXE", ROOT.parent / "emulator" / "bgbw64" / "bgb64.exe"))
RESULT_OFFSET = 0x100  # keep in sync with RESULT_ADDR in tests/rom/harness.h


@unittest.skipUnless(BGB.exists() and (ROOT / "build").exists(), "BGB or build dir missing")
class RomCase(unittest.TestCase):
    rom = None
    checks = ()  # names, in the order of the CHECK() calls in the ROM's C source

    @classmethod
    def setUpClass(cls):
        if cls.rom is None:
            raise unittest.SkipTest("base class")
        subprocess.run(["cmake", "--build", str(ROOT / "build"), "--target", "test_rom"],
                       check=True, capture_output=True)
        rom = ROOT / "build" / "test" / f"{cls.rom}.gbc"
        # sdld truncates map symbols to 9 chars: "_test_don"
        addr = re.search(r"([0-9A-F]{8})\s+_test_don\b", rom.with_suffix(".map").read_text()).group(1)
        cls.sav = rom.with_suffix(".sav")
        cls.sav.unlink(missing_ok=True)
        cls.command = [str(BGB), "-hf", "-br", addr[-4:], "-rom", str(rom)]
        cls.sram = cls.boot()

    @classmethod
    def boot(cls):
        """Runs the ROM on whatever .sav is there and returns its result block."""
        subprocess.run(cls.command, check=True, timeout=60)
        return cls.sav.read_bytes()[RESULT_OFFSET:]

    def test_all_checks_pass(self):
        self.assertEqual(self.sram[0], 0xA5, "test ROM did not finish")
        self.assertEqual(self.sram[1], len(self.checks))
        for i, name in enumerate(self.checks):
            with self.subTest(name):
                self.assertEqual(self.sram[2 + i], 1)


class Save(RomCase):
    rom = "test_save"
    checks = (
        "erased slot is empty", "out-of-range write rejected", "write ok", "read is valid",
        "fields round-trip", "slots independent", "flipped byte -> corrupted",
        "bad version -> corrupted", "erase -> empty", "autosave read valid", "state round-trip",
        "overwrite replaces slot",
    )

    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        cls.second_boot = cls.boot()

    def test_save_persists_across_boots(self):
        self.assertEqual(list(self.second_boot[:3]), [0xA5, 1, 1])


class Utils(RomCase):
    rom = "test_utils"
    checks = (
        "int_to_str 0", "int_to_str 65535", "int_to_str zero-pad", "int_to_str min_digits < digits",
        "int_to_str inner zeros", "tile of space", "tile of A", "tile of ~",
        "tile below space -> space", "tile DEL -> space", "tile high bit -> space",
        "cgb fade out is black", "cgb fade in restores", "cgb fade_reset restores",
        "clear_screen blank == cls blank", "clear_screen reaches off-screen map","print_centered starts at col 0", "print_centered truncates at 20",
        "print_centered does not wrap",
    )


class World(RomCase):
    rom = "test_world"
    checks = (
        "lose life 2->1", "lose life 1->0 signals game over", "no underflow, no repeat signal",
        "npc overlap", "npc left edge touch", "npc right edge touch", "npc 1px inside",
        "npc inactive slot", "npc index out of range", "npc_solid_at",
        "object hit", "inactive object ignored", "empty space no hit",
        "npc beyond 255 px", "no uint8 wrap",
    )


class Bank(RomCase):
    rom = "test_bank"
    checks = (
        "tables in different banks", "table a readable", "table b readable",
        "banked call a", "banked call b",
    )


class Lang(RomCase):
    rom = "test_lang"
    checks = tuple(
        f"{lang}: {name}" for lang in ("EN", "IT") for name in (
            "every string filled", "UI strings fit their space", "dialogue words fit the box",
            "intro words fit the box", "intro fits the text buffer",
        )
    ) + ("out-of-range id is empty",)


class Audio(RomCase):
    rom = "test_audio"
    checks = (
        "sound off is a no-op, request kept", "enabled while paused stays silent",
        "resume plays the song", "ISR restores the ROM bank", "title loops",
        "jingle plays once", "step on noise, BGM untouched", "higher priority preempts",
        "lower priority dropped", "BGM ducks", "BGM volume restored", "fade out halfway",
        "fade out ends silent", "fade in starts low", "fade in ends full",
        "new song cancels a running fade", "fade in from full does not overshoot",
        "cappuccom jingle ends in time", "treasure fanfare plays once", "intro loops",
    )


if __name__ == "__main__":
    unittest.main()
