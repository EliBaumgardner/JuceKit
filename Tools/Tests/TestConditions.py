"""Exercise the JUCE condition check through its command-line interface."""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


CHECKER = Path(__file__).resolve().parent.parent / "CheckConditions.py"


class ConditionTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        self.write("Source/Libraries/Juce.h", "#include <juce_core/juce_core.h>\n")
        self.write("Source/Libraries/Interface.h", 'export import "Libraries/Juce.h";\n')
        self.write("Source/Libraries/System.h", "#include <unistd.h>\n")

    def write(self, path, contents):
        target = self.root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(contents, encoding="utf-8")

    def check(self, *failures, folders=("Source",)):
        result = subprocess.run(
            [sys.executable, str(CHECKER), *(str(self.root / folder) for folder in folders)],
            text=True, capture_output=True, check=False,
        )
        self.assertEqual(result.returncode, int(bool(failures)), result.stderr or result.stdout)
        found = [line.split(": ", 1)[0] for line in result.stdout.splitlines() if ": tests " in line]
        self.assertEqual(found, [str(self.root / failure) for failure in failures])

    def test_a_condition_needs_the_import_in_its_own_file(self):
        self.write("Source/App/Port.cpp", 'module App.Main;\n\nimport std;\nimport App.Core;\n\n#if JUCE_WINDOWS\n#endif\n')
        self.check("Source/App/Port.cpp:6")

        self.write("Source/App/Port.cpp", 'module App.Main;\n\nimport "Libraries/Juce.h";\n\n#if JUCE_WINDOWS\n#endif\n')
        self.check()

    def test_every_form_of_condition_is_read(self):
        self.write("Source/App/Forms.cpp", (
            "#ifdef JUCE_MAC\n#elif JUCE_LINUX\n#endif\n"
            "#ifndef JUCE_IOS\n#endif\n"
            "  # if ! defined (JUCE_DEBUG)\n#endif\n"
            "#if defined(__APPLE__) || \\\n    JUCE_BSD\n#endif\n"
        ))
        self.check(*(f"Source/App/Forms.cpp:{line}" for line in (1, 2, 4, 6, 8)))

    def test_other_macros_comments_and_uses_outside_conditions_pass(self):
        self.write("Source/App/Other.cpp", (
            "#if defined(_WIN32) || JucePlugin_IsSynth || MY_JUCE_FLAG\n#endif\n"
            "// #if JUCE_MAC\n/*\n#if JUCE_MAC\n*/\n"
            "#if 1 // JUCE_MAC\n#endif\n"
            "JUCE_LEAK_DETECTOR(Other)\n"
        ))
        self.check()

    def test_the_import_must_stand_above_the_condition(self):
        self.write("Source/App/Late.cpp", '#if JUCE_MAC\n#endif\nimport "Libraries/Juce.h";\n#if JUCE_MAC\n#endif\n')
        self.check("Source/App/Late.cpp:1")

    def test_headers_carry_juce_and_other_headers_do_not(self):
        self.write("Source/App/Through.cpp", 'import "Libraries/Interface.h";\n#if JUCE_MAC\n#endif\n')
        self.write("Source/App/Direct.cpp", '#include <JuceHeader.h>\n#if JUCE_MAC\n#endif\n')
        self.write("Source/App/Kit.cpp", 'import "JuceKit/JuceInterface.h";\n#if JUCE_MAC\n#endif\n')
        self.check()

        self.write("Source/App/Through.cpp", 'import "Libraries/System.h";\n#if JUCE_MAC\n#endif\n')
        self.check("Source/App/Through.cpp:2")

    def test_a_header_that_only_imports_juce_carries_no_macros(self):
        self.write("Source/Libraries/Interface.h", 'import "Libraries/Juce.h";\n')
        self.write("Source/App/Through.cpp", 'import "Libraries/Interface.h";\n#if JUCE_MAC\n#endif\n')
        self.check("Source/App/Through.cpp:2")

    def test_tests_find_the_headers_of_another_folder(self):
        self.write("Tests/PortTests.cpp", 'import "Libraries/Juce.h";\n#if JUCE_MAC\n#endif\n')
        self.check(folders=("Source", "Tests"))

        self.write("Tests/PortTests.cpp", "import App.Main;\n#if JUCE_MAC\n#endif\n")
        self.check("Tests/PortTests.cpp:2", folders=("Source", "Tests"))

    def test_a_missing_folder_is_an_error(self):
        result = subprocess.run([sys.executable, str(CHECKER), str(self.root / "Missing")], text=True, capture_output=True, check=False)
        self.assertEqual(result.returncode, 2)
        self.assertIn("Missing", result.stderr)


if __name__ == "__main__":
    unittest.main()
