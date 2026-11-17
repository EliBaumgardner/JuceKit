"""Reading the manufacturer and plugin codes a build folder configures for a plugin target."""

import json
import unittest

from juceloader import project
from juceloader.project import PluginCodes

from support import IsolatedTestCase, make_project

DEFINES = "-DJucePlugin_Manufacturer=\\\"ArsNova\\\" -DJucePlugin_ManufacturerCode=0x41524e56 -DJucePlugin_PluginCode=0x53543031 -DJucePlugin_AUManufacturerCode=JucePlugin_ManufacturerCode"
EXPECTED = PluginCodes(manufacturer=0x41524E56, plugin=0x53543031)


class ReadCodes(IsolatedTestCase):

    def setUp(self):
        super().setUp()
        root = make_project(self.home, "SequenceTree", "SequenceTree", "SequenceTree", ["vst3"])
        self.build_dir = root / "cmake-build-debug"

    def test_compile_commands_give_the_codes_of_the_target(self):
        entries = [
            {"directory": str(self.build_dir), "output": "CMakeFiles/Other.dir/a.cpp.o", "command": "c++ -DJucePlugin_ManufacturerCode=0x4f544852 -DJucePlugin_PluginCode=0x4f303031 -c a.cpp"},
            {"directory": str(self.build_dir), "output": "CMakeFiles/SequenceTree.dir/a.cpp.o", "command": "c++ " + DEFINES + " -c a.cpp"},
        ]
        (self.build_dir / "compile_commands.json").write_text(json.dumps(entries))
        self.assertEqual(project.read_codes(self.build_dir, "SequenceTree"), EXPECTED)

    def test_ninja_defines_give_the_codes_of_the_target(self):
        ninja = (
            "build CMakeFiles/Other.dir/a.cpp.o: CXX a.cpp\n"
            "  DEFINES = -DJucePlugin_ManufacturerCode=0x4f544852 -DJucePlugin_PluginCode=0x4f303031\n"
            "build CMakeFiles/SequenceTree.dir/a.cpp.o: CXX a.cpp\n"
            "  DEFINES = " + DEFINES + "\n"
        )
        (self.build_dir / "build.ninja").write_text(ninja)
        self.assertEqual(project.read_codes(self.build_dir, "SequenceTree"), EXPECTED)

    def test_makefile_flags_give_the_codes_of_the_target(self):
        flags = self.build_dir / "CMakeFiles" / "SequenceTree.dir" / "flags.make"
        flags.parent.mkdir(parents=True)
        flags.write_text("CXX_DEFINES = " + DEFINES + "\n")
        self.assertEqual(project.read_codes(self.build_dir, "SequenceTree"), EXPECTED)

    def test_decimal_values_are_read(self):
        entries = [{"output": "CMakeFiles/SequenceTree.dir/a.cpp.o", "command": "c++ -DJucePlugin_ManufacturerCode=1095913046 -DJucePlugin_PluginCode=1398026289"}]
        (self.build_dir / "compile_commands.json").write_text(json.dumps(entries))
        self.assertEqual(project.read_codes(self.build_dir, "SequenceTree"), EXPECTED)

    def test_a_build_folder_that_records_no_codes(self):
        self.assertIsNone(project.read_codes(self.build_dir, "SequenceTree"))

    def test_a_target_with_no_entries_gets_no_codes(self):
        entries = [{"output": "CMakeFiles/SequenceTree.dir/a.cpp.o", "command": "c++ " + DEFINES}]
        (self.build_dir / "compile_commands.json").write_text(json.dumps(entries))
        self.assertIsNone(project.read_codes(self.build_dir, "KitCat"))

    def test_unreadable_compile_commands_fall_through_to_the_next_source(self):
        (self.build_dir / "compile_commands.json").write_text("not json")
        (self.build_dir / "build.ninja").write_text("build CMakeFiles/SequenceTree.dir/a.cpp.o: CXX a.cpp\n  DEFINES = " + DEFINES + "\n")
        self.assertEqual(project.read_codes(self.build_dir, "SequenceTree"), EXPECTED)

    def test_the_codes_read_back_as_the_four_character_words(self):
        self.assertEqual(EXPECTED.text(), "ARNV/ST01")


if __name__ == "__main__":
    unittest.main()
