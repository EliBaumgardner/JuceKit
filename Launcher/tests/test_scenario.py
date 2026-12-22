"""Reading a test scenario file and judging what a test run saw against it."""

import json
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from juceloader import scenario
from juceloader.errors import LoaderError


def write(folder, content, name="case.json"):
    path = Path(folder) / name
    path.write_text(content if isinstance(content, str) else json.dumps(content))
    return path


class Loading(unittest.TestCase):

    def test_defaults_when_the_file_sets_nothing(self):
        with TemporaryDirectory() as folder:
            loaded = scenario.load(write(folder, {}))
        self.assertEqual(loaded, scenario.Scenario())
        self.assertEqual(loaded.seconds, 4.0)
        self.assertTrue(loaded.screenshot)
        self.assertIsNone(loaded.notes)
        self.assertEqual(loaded.status, {})

    def test_every_key_and_a_state_path_relative_to_the_file(self):
        with TemporaryDirectory() as folder:
            (Path(folder) / "graph.state").write_bytes(b"x")
            loaded = scenario.load(write(folder, {
                "seconds": 2.5,
                "state": "graph.state",
                "screenshot": False,
                "expect": {"notes": [60, 62], "routed_notes": [60], "status": {"playing": True}},
            }))
            self.assertEqual(loaded.state, (Path(folder) / "graph.state").resolve())
        self.assertEqual(loaded.seconds, 2.5)
        self.assertFalse(loaded.screenshot)
        self.assertEqual(loaded.notes, [60, 62])
        self.assertEqual(loaded.routed_notes, [60])
        self.assertEqual(loaded.status, {"playing": True})

    def test_unknown_keys_are_refused_at_both_levels(self):
        with TemporaryDirectory() as folder:
            with self.assertRaises(LoaderError) as caught:
                scenario.load(write(folder, {"second": 2}))
            self.assertIn("second", str(caught.exception))
            with self.assertRaises(LoaderError) as caught:
                scenario.load(write(folder, {"expect": {"note": [60]}}))
            self.assertIn("note", str(caught.exception))

    def test_bad_files_and_values_are_refused(self):
        with TemporaryDirectory() as folder:
            for content in ("{not json", "[1]", {"seconds": 0}, {"seconds": "two"}, {"expect": {"notes": [60, 128]}},
                            {"expect": {"notes": "60"}}, {"state": "absent.state"}, {"screenshot": "yes"}, {"expect": {"status": []}}):
                with self.subTest(content=content):
                    with self.assertRaises(LoaderError):
                        scenario.load(write(folder, content))
            with self.assertRaises(LoaderError):
                scenario.load(Path(folder) / "absent.json")


class Judging(unittest.TestCase):

    def test_nothing_expected_and_nothing_wrong_passes(self):
        self.assertEqual(scenario.failures(scenario.Scenario(), scenario.Outcome(notes=[])), [])

    def test_expected_notes_must_open_what_was_played(self):
        expected = scenario.Scenario(notes=[60, 62])
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[60, 62, 64])), [])
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[60, 61, 62])),
                         ["expected notes [60, 62] at the start, played [60, 61, 62]"])
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[60])),
                         ["expected notes [60, 62] at the start, played [60]"])

    def test_routed_notes_need_a_probe_and_must_open_what_it_received(self):
        expected = scenario.Scenario(routed_notes=[60])
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[60])),
                         ["expected routed notes but no probe port is set"])
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[60], routed_notes=[])),
                         ["expected routed notes [60] at the start, the probe received []"])
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[60], routed_notes=[60, 61])), [])

    def test_status_is_a_subset_match(self):
        expected = scenario.Scenario(status={"playing": True, "host": "Ableton Live"})
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[])),
                         ["expected plugin status but the plugin has no test port"])
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[], status={"playing": True, "host": "Ableton Live", "blocks": 9})), [])
        self.assertEqual(scenario.failures(expected, scenario.Outcome(notes=[], status={"playing": False})),
                         ["status has no host", "status playing is False, expected True"])

    def test_crashes_log_errors_and_a_closed_daw_always_fail_first(self):
        outcome = scenario.Outcome(notes=[], crash_reports=["Live-2026-12-08.ips"], log_errors=["error: VST3: x"], daw_running=False)
        self.assertEqual(scenario.failures(scenario.Scenario(notes=[1]), outcome), [
            "the DAW is no longer running",
            "crash report: Live-2026-12-08.ips",
            "DAW log: error: VST3: x",
            "expected notes [1] at the start, played []",
        ])


if __name__ == "__main__":
    unittest.main()
