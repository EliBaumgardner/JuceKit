"""Exercise the public layer checker through its command-line interface."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


CHECKER = Path(__file__).resolve().parent.parent / "CheckLayers.py"


class LayerTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        self.source = self.root / "Source"
        self.source.mkdir()
        self.layers = self.root / "layers.json"
        self.layers.write_text(json.dumps([["First"], ["Second", "Peer"], ["Third"], ["Fourth"], ["Fifth"]]), encoding="utf-8")

    def write(self, path, contents=""):
        target = self.source / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(contents, encoding="utf-8")

    def command(self, *arguments, expected=0):
        result = subprocess.run(
            [sys.executable, str(CHECKER), "--source", str(self.source), "--layers", str(self.layers), *arguments],
            cwd=self.root, text=True, capture_output=True, check=False,
        )
        self.assertEqual(result.returncode, expected, result.stderr or result.stdout)
        return result

    def test_clean_chain_detects_isolated_upward_regression(self):
        self.write("First/A.h", '#include <Second/B.h>\n')
        self.write("Second/B.h", '#include "Third/C.h"\n')
        self.write("Third/C.h")
        self.write("Fourth/D.h")
        self.command("--check")

        self.write("Fourth/D.h", '#include "First/A.h"\n')
        result = json.loads(self.command("--check", "--json", expected=1).stdout)
        self.assertEqual(result["cyclic_groups"], [])
        self.assertEqual(result["rank_violations"], [
            {"source": "Fourth/D.h", "line": 1, "target": "First/A.h", "kind": "upward"}
        ])
        self.assertEqual(json.loads(self.command("--json").stdout), result)

        self.write("Fourth/D.h")
        self.command("--check")

    def test_cycles_keep_all_sites_and_count_each_group_once(self):
        self.write("First/A.h", '#include "Second/B.h"\n#include "Second/B.h"\n')
        self.write("Second/B.h", '#include "First/A.h"\n')
        self.write("Third/C.h", '#include "Fourth/D.h"\n#include "Fifth/E.h"\n')
        self.write("Fourth/D.h", '#include "Fifth/E.h"\n')
        self.write("Fifth/E.h", '#include "Third/C.h"\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual(result["counts"], {"files": 5, "directories": 5, "internal_includes": 7, "cross_directory_edges": 6})
        groups = result["cyclic_groups"]
        self.assertEqual([group["directories"] for group in groups], [["Fifth", "Fourth", "Third"], ["First", "Second"]])
        self.assertEqual([len(group["edges"]) for group in groups], [4, 2])
        self.assertEqual([site["line"] for site in groups[1]["edges"][0]["sites"]], [1, 2])
        human = self.command().stdout
        self.assertIn("Cyclic groups: 2", human)
        self.assertIn("First/A.h:2 -> Second/B.h", human)

    def test_peers_and_undeclared_directories(self):
        self.write("Second/B.h", '#include "Peer/C.h"\n#include "Second/Nested/E.h"\n')
        self.write("Peer/C.h")
        self.write("Unknown/Isolated.cpp")
        self.write("Second/Nested/E.h")
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual(result["undeclared_directories"], ["Second/Nested", "Unknown"])
        self.assertEqual(result["rank_violations"], [
            {"source": "Second/B.h", "line": 1, "target": "Peer/C.h", "kind": "peer"}
        ])

    def test_resolution_and_literal_directives(self):
        self.write("Same.h")
        self.write("First/Same.h")
        self.write("Second/B.h")
        self.write("First/A.mm", (
            '// #include "Second/B.h"\n'
            '/*\n#include "First/Missing.h"\n*/\n'
            'const auto text = R"tag(\n#include "First/Missing.h"\n)tag";\n'
            '#if 0\n#include "Same.h"\n'
            '#else\n#include <Same.h>\n#include /* operand */ <Second//B.h>\n#endif\n'
            '/* leading */ # /* middle */ include \\\n "../Second/./B.h" // trailing\n'
            '// continued \\\n#include "First/Missing.h"\n'
            '#include "Vendor/B.h"\n#include <System.h>\n#include HEADER_MACRO\n'
        ))
        result = json.loads(self.command("--json").stdout)
        self.assertEqual(result["counts"], {"files": 4, "directories": 3, "internal_includes": 4, "cross_directory_edges": 2})
        self.assertEqual(result["undeclared_directories"], ["."])
        self.assertEqual(result["unresolved_includes"], [])

        self.layers.write_text('[["First"], ["Second", "."]]', encoding="utf-8")
        self.command("--check")

    def test_unresolved_project_paths_report_physical_lines(self):
        self.write("First/A.cpp", '#include \\\n"First/Missing.h"\n#include "../Missing.h"\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual(result["unresolved_includes"], [
            {"source": "First/A.cpp", "line": 1, "target": "First/Missing.h"},
            {"source": "First/A.cpp", "line": 3, "target": "../Missing.h"},
        ])

    def test_missing_and_unreadable_inputs(self):
        missing = self.source / "Missing"
        for flag, path in (("--source", missing), ("--layers", missing), ("--layers", self.source)):
            for mode in ([], ["--check"]):
                result = self.command(flag, str(path), *mode, expected=2)
                self.assertIn(str(path), result.stderr)

        self.write("First/A.h")
        invalid = self.source / "First/A.h"
        invalid.write_bytes(bytes([255]))
        self.assertIn(str(invalid), self.command("--check", expected=2).stderr)

    def test_library_includes_and_test_only_partitions(self):
        self.layers.write_text(json.dumps({
            "ranks": [["First"], ["Second"]],
            "external": {"Second": {"deny": ["Gui/"], "allow": ["Gui/Colour.h"]}},
            "testOnly": {"Second": ["Probe"]},
        }), encoding="utf-8")
        self.write("Second/Open.cppm", 'module;\n#include <Gui/Colour.h>\n#include <Audio/Buffer.h>\nexport module App.Second:Open;\nexport class Graph;\n')
        self.write("Second/Probe.cppm", 'export module App.Second:Probe;\nexport class Graph;\nexport class Probe {};\n')
        self.write("First/A.cppm", 'export module App.First:A;\nimport App.Second;\nexport class A { Graph* graph; };\n')
        self.command("--check")

        self.write("First/A.cppm", 'export module App.First:A;\nimport App.Second;\n// Probe\nexport class A { Probe probe; };\n')
        self.write("Second/Open.cppm", 'module;\n#include <Gui/Colour.h>\n#include <Gui/Window.h>\nexport module App.Second:Open;\n')
        result = json.loads(self.command("--check", "--json", expected=1).stdout)
        self.assertEqual(result["external_violations"], [
            {"source": "Second/Open.cppm", "line": 3, "target": "Gui/Window.h"}
        ])
        self.assertEqual(result["test_only_uses"], [
            {"source": "First/A.cppm", "line": 4, "target": "Probe"}
        ])
        human = self.command().stdout
        self.assertIn("Second/Open.cppm:3 -> Gui/Window.h", human)
        self.assertIn("First/A.cppm:4 -> Probe", human)

    def test_confined_calls_are_made_only_in_their_directories(self):
        self.layers.write_text(json.dumps({"confined": {".getProperty(": ["First/Schema"]}}), encoding="utf-8")
        self.write("First/Schema/Fields.cpp", 'int read(Tree tree) { return tree.getProperty(name); }\n')
        self.write("First/Schema/Old/Fields.cpp", 'int read(Tree tree) { return tree.getProperty(name); }\n')
        self.write("Second/Text.cpp", '// tree.getProperty(name)\nconst char* text = "tree.getProperty(name)";\nint count = report->getProperty(name);\n')
        self.command("--check")

        self.write("Second/Reader.cpp", 'int read(Tree tree) {\n    return tree.getProperty(name);\n}\n')
        result = json.loads(self.command("--check", "--json", expected=1).stdout)
        self.assertEqual(result["confined_uses"], [{"source": "Second/Reader.cpp", "line": 2, "target": ".getProperty("}])
        self.assertIn("Second/Reader.cpp:2 -> .getProperty(", self.command().stdout)

        self.layers.write_text(json.dumps({"confined": {".getProperty(": ["First/Missing"]}}), encoding="utf-8")
        self.assertIn("First/Missing", self.command("--json", expected=2).stderr)

    def test_test_only_partitions_guard_their_functions_and_variables(self):
        self.layers.write_text(json.dumps({"testOnly": {"Second": ["Probe"]}}), encoding="utf-8")
        self.write("Second/Probe.cppm", 'export module App.Second:Probe;\nexport class Graph;\n'
                                        'export const std::vector<int>& probeCounts(Graph& graph);\n'
                                        'export constexpr int probeLimit = 4;\n'
                                        'export bool operator==(const Graph& left, const Graph& right);\n')
        self.write("Second/Reader.cpp", 'module App.Second;\nint limit = probeLimit;\n')
        self.write("First/A.cppm", 'export module App.First:A;\nimport App.Second;\nexport class A { Graph* graph; bool operator==(const A&) const; };\n')
        self.command("--check")

        self.write("First/B.cpp", 'module App.First;\nint limit = probeLimit;\nint counted(Graph& graph) {\n    return probeCounts(graph).size();\n}\n')
        result = json.loads(self.command("--check", "--json", expected=1).stdout)
        self.assertEqual(result["test_only_uses"], [
            {"source": "First/B.cpp", "line": 2, "target": "probeLimit"},
            {"source": "First/B.cpp", "line": 4, "target": "probeCounts"},
        ])

    def test_test_roots_share_the_tree_and_may_use_what_tests_are_given(self):
        tests = self.root / "Tests"
        (tests / "Checks").mkdir(parents=True)
        self.layers.write_text(json.dumps({
            "testRoots": ["Tests"],
            "testOnly": {"First": ["Probe"]},
            "confined": {".getProperty(": ["First/Schema"]},
        }), encoding="utf-8")
        self.write("First/Schema/Fields.cpp", 'int read(Tree tree) { return tree.getProperty(name); }\n')
        self.write("First/Probe.cppm", 'export module App.First:Probe;\nexport class Probe {};\n')
        (tests / "Checks/ProbeTests.cpp").write_text('import App.First;\nint read(Tree tree) { Probe probe; return tree.getProperty(name); }\n', encoding="utf-8")
        result = json.loads(self.command("--tests", str(tests), "--check", "--json").stdout)
        self.assertEqual(result["counts"]["files"], 3)

        result = json.loads(self.command("--source", str(tests), "--check", "--json", expected=1).stdout)
        self.assertEqual(result["test_only_uses"], [{"source": "Checks/ProbeTests.cpp", "line": 2, "target": "Probe"}])
        self.assertEqual(result["confined_uses"], [{"source": "Checks/ProbeTests.cpp", "line": 2, "target": ".getProperty("}])

        self.write("First/Uses.h", '#include "Checks/Shared.h"\n')
        (tests / "Checks/Shared.h").write_text('#include "First/Uses.h"\n', encoding="utf-8")
        result = json.loads(self.command("--tests", str(tests), "--check", "--json", expected=1).stdout)
        self.assertEqual([group["directories"] for group in result["cyclic_groups"]], [["Checks", "First"]])

    def test_layers_section_of_jucekit_json_is_the_default(self):
        (self.root / "JuceKit.json").write_text(json.dumps({
            "modules": {"App.Core": {"folder": "Source/Core"}},
            "layers": {"roots": ["Source"], "external": {"Core": {"deny": ["Gui/"]}}},
        }), encoding="utf-8")
        self.write("Core/A.h", '#include <Gui/Window.h>\n')
        result = subprocess.run([sys.executable, str(CHECKER), "--check", "--json"], cwd=self.root, text=True, capture_output=True, check=False)
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(json.loads(result.stdout)["external_violations"], [
            {"source": "Core/A.h", "line": 1, "target": "Gui/Window.h"}
        ])

    def test_imports_are_dependencies(self):
        self.write("Fourth/Fourth.cppm", 'export module App.Fourth;\nexport import :D;\nexport import :Low;\n')
        self.write("Fourth/D.cppm", 'export module App.Fourth:D;\n')
        self.write("Fifth/Low.cppm", 'export module App.Fourth:Low;\n')
        self.write("Fifth/E.cpp", 'module App.Fourth;\nimport :Low;\n')
        self.write("Third/C.cppm", 'export module App.Third:C;\nimport App.Fourth;\nimport std;\n')
        result = json.loads(self.command("--json", "--check").stdout)
        self.assertEqual(result["counts"]["internal_includes"], 2)

        self.write("Fifth/E.cpp", 'module App.Fourth;\nimport :D;\nimport :Missing;\nimport App.Missing;\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual(result["rank_violations"], [
            {"source": "Fifth/E.cpp", "line": 2, "target": "Fourth/D.cppm", "kind": "upward"}
        ])
        self.assertEqual(result["unresolved_includes"], [
            {"source": "Fifth/E.cpp", "line": 3, "target": ":Missing"},
            {"source": "Fifth/E.cpp", "line": 4, "target": "App.Missing"},
        ])

    def test_an_imported_module_stands_for_the_folder_its_files_share(self):
        self.layers.write_text(json.dumps([["First"], ["Second"], ["Second/Deep"], ["Second/Wide"]]), encoding="utf-8")
        self.write("Second/Deep/B.cppm", 'export module App.Second:B;\n')
        self.write("Second/Wide/C.cppm", 'export module App.Second:C;\nimport App.First;\n')
        self.write("First/A.cppm", 'export module App.First:A;\nimport App.Second;\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual(result["rank_violations"], [
            {"source": "Second/Wide/C.cppm", "line": 2, "target": "First/App.First", "kind": "upward"}
        ])
        self.assertEqual(result["unresolved_includes"], [])
        self.assertEqual(result["counts"]["internal_includes"], 2)

    def test_header_unit_imports_are_dependencies(self):
        self.write("Fourth/Juce.h")
        self.write("Third/C.cppm", 'export module App.Third:C;\nimport "Fourth/Juce.h";\nimport <vector>;\n')
        result = json.loads(self.command("--json", "--check").stdout)
        self.assertEqual(result["counts"]["internal_includes"], 1)

        self.write("Fourth/Juce.h", 'export import "Third/C.cppm";\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual(result["rank_violations"], [
            {"source": "Fourth/Juce.h", "line": 1, "target": "Third/C.cppm", "kind": "upward"}
        ])

    def test_header_units_carry_their_library_includes(self):
        self.layers.write_text(json.dumps({
            "roots": ["Source"],
            "external": {"Second": {"deny": ["Gui/"], "allow": ["Gui/Colour.h"]}},
        }), encoding="utf-8")
        self.write("Libraries/Audio.h", '#include <Audio/Buffer.h>\n#include <Gui/Colour.h>\n')
        self.write("Libraries/Interface.h", 'export import "Libraries/Audio.h";\n#include <Gui/Window.h>\n')
        self.write("Second/B.cpp", 'module App.Second;\nimport "Libraries/Audio.h";\n')
        self.write("First/A.cpp", 'module App.First;\nimport "Libraries/Interface.h";\n')
        self.command("--check")

        self.write("Second/B.cpp", 'module App.Second;\nimport "Libraries/Audio.h";\nimport "Libraries/Interface.h";\n')
        result = json.loads(self.command("--check", "--json", expected=1).stdout)
        self.assertEqual(result["external_violations"], [
            {"source": "Second/B.cpp", "line": 3, "target": "Gui/Window.h", "through": "Libraries/Interface.h"}
        ])
        self.assertIn("Second/B.cpp:3 -> Gui/Window.h through Libraries/Interface.h", self.command().stdout)

    def test_a_rule_denies_library_modules_and_the_names_of_a_namespace(self):
        self.layers.write_text(json.dumps({
            "external": {
                "First": {"deny": ["Kit.Core"]},
                "Second": {"deny": ["JuceKit/JuceInterface.h", "KitUI::"], "allow": ["KitUI::Ids"]},
            },
        }), encoding="utf-8")
        self.write("First/A.cppm", "export module App.First;\nimport Kit.Core;\n")
        self.write("Second/B.cppm", "export module App.Second;\nimport Kit.Core;\nimport \"JuceKit/JuceProcessor.h\";\n"
                                    "import \"JuceKit/JuceInterface.h\";\nauto id = KitUI::Ids::Name;\nKitUI::Button* button;\n"
                                    "// KitUI::Comment\nauto text = \"KitUI::Text\";\n")
        self.write("Second/C.cpp", "module App.Second;\nusing namespace KitUI;\nButton* button;\n")
        self.write("Second/D.cpp", "module App.Second;\nnamespace Controls = ::KitUI;\nusing namespace std;\n")
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual(result["external_violations"], [
            {"source": "First/A.cppm", "line": 2, "target": "Kit.Core"},
            {"source": "Second/B.cppm", "line": 4, "target": "JuceKit/JuceInterface.h"},
            {"source": "Second/B.cppm", "line": 6, "target": "KitUI::Button"},
            {"source": "Second/C.cpp", "line": 2, "target": "KitUI::"},
            {"source": "Second/D.cpp", "line": 2, "target": "KitUI::"},
        ])

    def test_implementation_units_repeat_no_import_of_their_module(self):
        self.write("First/A.cppm", 'export module App.First:A;\nimport "First/Macros.h";\nimport App.Second;\nimport std;\n')
        self.write("First/Detail.cppm", 'module App.First:Detail;\nimport App.Third;\n')
        self.write("First/Macros.h")
        self.write("Second/B.cppm", 'export module App.Second:B;\n')
        self.write("Third/C.cppm", 'export module App.Third:C;\n')
        self.write("First/A.cpp", 'module App.First;\nimport "First/Macros.h";\nimport App.Third;\nimport :Detail;\n')
        self.write("First/Main.cpp", 'import App.Second;\nimport std;\n')
        self.command("--check")

        self.write("First/A.cpp", 'module App.First;\nimport App.Second;\nimport App.Third;\nimport std;\n')
        result = json.loads(self.command("--check", "--json", expected=1).stdout)
        self.assertEqual(result["repeated_imports"], [
            {"source": "First/A.cpp", "line": 2, "target": "App.Second"},
            {"source": "First/A.cpp", "line": 4, "target": "std"},
        ])
        self.assertIn("First/A.cpp:4 -> std", self.command().stdout)

    def test_a_use_without_an_import_is_a_dependency(self):
        self.layers.write_text(json.dumps({"roots": ["Source"]}), encoding="utf-8")
        self.write("Fruit/Apple.cppm", 'export module App.Food:Apple;\nexport class Apple { public: int weigh(); };\n')
        self.write("Bowl/Banana.cppm", 'export module App.Food:Banana;\nimport :Apple;\nexport class Banana { public: Apple* apple = nullptr; int length = 1; };\n')
        self.write("Fruit/Apple.cpp", 'module App.Food;\nint Apple::weigh() { return 1; }\n')
        self.command("--check")

        self.write("Fruit/Apple.cpp", 'module App.Food;\n// Banana\nint Apple::weigh()\n{\n    Banana banana;\n    return banana.length;\n}\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual([group["directories"] for group in result["cyclic_groups"]], [["Bowl", "Fruit"]])
        self.assertEqual(result["cyclic_groups"][0]["edges"][1]["sites"], [
            {"source": "Fruit/Apple.cpp", "line": 5, "target": "Bowl/Banana.cppm", "name": "Banana"}
        ])
        self.assertIn("Fruit/Apple.cpp:5 -> Bowl/Banana.cppm (names Banana)", self.command().stdout)

    def test_a_forward_declaration_does_not_hide_a_dependency(self):
        self.layers.write_text(json.dumps({"roots": ["Source"]}), encoding="utf-8")
        self.write("Paint/Brush.cppm", 'export module App.Draw:Brush;\nexport namespace Draw\n{\nclass Button;\nclass Brush { public: void paint(Button& button); };\n}\n')
        self.write("Controls/Button.cppm", 'export module App.Draw:Button;\nimport :Brush;\nexport namespace Draw\n{\nclass Button { public: Brush* brush = nullptr; };\n}\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual([group["directories"] for group in result["cyclic_groups"]], [["Controls", "Paint"]])
        self.assertEqual(result["cyclic_groups"][0]["edges"][1]["sites"], [
            {"source": "Paint/Brush.cppm", "line": 5, "target": "Controls/Button.cppm", "name": "Button"}
        ])

    def test_a_name_that_only_looks_like_a_use_is_no_dependency(self):
        self.layers.write_text(json.dumps({"roots": ["Source"]}), encoding="utf-8")
        self.write("Controls/Button.cppm", 'export module App.Draw:Button;\nimport :Names;\nexport namespace Draw\n{\nclass Button { public: enum class Look { Flat }; };\nclass Timer {};\n}\n')
        self.write("Controls/Slider.cppm", 'export module App.Draw:Slider;\nexport namespace Wind\n{\nclass Timer {};\nclass Slider {};\n}\n')
        self.write("Names/Names.cppm", (
            'export module App.Draw:Names;\n'
            'export namespace Draw\n{\n'
            'struct Names { static const int Button; static const int Slider = 2; };\n'
            'enum class Kind { Button, Slider };\n'
            '}\n'
        ))
        self.write("Names/Names.cpp", (
            'module App.Draw;\n'
            'const int Draw::Names::Button = 1;\n'
            'static const char* label = "Button";\n'
            'static juce::Timer* timer = nullptr;\n'
            'static int look = static_cast<int>(Other::Look::Flat);\n'
            'static Timer* shared = nullptr;\n'
        ))
        result = json.loads(self.command("--json", "--check").stdout)
        self.assertEqual(result["counts"]["cross_directory_edges"], 1)

        self.write("Names/Names.cpp", 'module App.Draw;\nstatic Draw::Button* button = nullptr;\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual([group["directories"] for group in result["cyclic_groups"]], [["Controls", "Names"]])

    def test_without_ranks_only_cycles_fail(self):
        self.layers.write_text(json.dumps({"roots": ["Source"]}), encoding="utf-8")
        self.write("Unlisted/A.h", '#include "Other/B.h"\n')
        self.write("Other/B.h")
        result = json.loads(self.command("--json", "--check").stdout)
        self.assertEqual(result["undeclared_directories"], [])
        self.assertEqual(result["rank_violations"], [])

        self.write("Other/B.h", '#include "Unlisted/A.h"\n')
        result = json.loads(self.command("--json", "--check", expected=1).stdout)
        self.assertEqual([group["directories"] for group in result["cyclic_groups"]], [["Other", "Unlisted"]])

    def test_include_roots_scan_as_one_tree(self):
        second = self.root / "Second"
        (second / "Third").mkdir(parents=True)
        (second / "Third/C.h").write_text('#include "First/A.h"\n', encoding="utf-8")
        self.write("First/A.h")
        self.layers.write_text(json.dumps({"roots": ["Source", "Second"], "ranks": [["Third"], ["First"]]}), encoding="utf-8")
        result = json.loads(self.command("--source", str(second), "--json", "--check").stdout)
        self.assertEqual(result["counts"]["files"], 2)
        self.assertEqual(result["unresolved_includes"], [])

        self.write("Third/D.h")
        (second / "Third/D.h").write_text("", encoding="utf-8")
        result = self.command("--source", str(second), "--check", expected=2)
        self.assertIn("Third/D.h is also", result.stderr)

    def test_malformed_layer_rules_rejected(self):
        for invalid in ('{"ranks": []}', '{"ranks": [["First"]], "other": {}}',
                        '{"ranks": [["First"]], "testOnly": {"First": "A"}}',
                        '{"ranks": [["First"]], "roots": "Source"}',
                        '{"ranks": [["First"]], "external": {"First": {"allow": ["Gui/"]}}}',
                        '{"ranks": [["First"]], "external": {"First": {"deny": [""]}}}'):
            with self.subTest(layers=invalid):
                self.layers.write_text(invalid, encoding="utf-8")
                self.assertIn(str(self.layers), self.command("--json", expected=2).stderr)

    def test_malformed_ranks_rejected(self):
        for invalid in ('null', '{', '[]', '[[]]', '[["First"], ["First"]]', '[[8]]',
                        '[["../First"]]', '[["First/"]]', '[["/First"]]', '[["First//Nested"]]'):
            with self.subTest(layers=invalid):
                self.layers.write_text(invalid, encoding="utf-8")
                self.assertIn(str(self.layers), self.command("--json", expected=2).stderr)


if __name__ == "__main__":
    unittest.main()
