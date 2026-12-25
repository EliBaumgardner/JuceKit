"""The decisions a run-plugin test makes around playing: how long to play, which notes count, which crash reports and log lines are its own."""

import json
import os
import time
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import mock

from juceloader import args, config, midi, scenario, testrun
from juceloader.daws import ableton
from juceloader.errors import LoaderError


class PlayLength(unittest.TestCase):

    def setUp(self):
        self.folder = TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.cwd = Path(self.folder.name)
        (self.cwd / "case.json").write_text(json.dumps({"seconds": 3}))

    def test_seconds_on_the_command_line_win(self):
        request = args.parse(["test", "case.json", "--seconds", "1.5"])
        case = testrun.scenario_for(request, self.cwd, config.TestSettings(seconds=9))
        self.assertEqual(case.seconds, 1.5)

    def test_the_scenario_file_wins_over_the_project_settings(self):
        case = testrun.scenario_for(args.parse(["test", "case.json"]), self.cwd, config.TestSettings(seconds=9))
        self.assertEqual(case.seconds, 3)

    def test_the_project_settings_apply_without_a_scenario(self):
        self.assertEqual(testrun.scenario_for(args.parse(["test"]), self.cwd, config.TestSettings(seconds=9)).seconds, 9)
        self.assertEqual(testrun.scenario_for(args.parse(["test"]), self.cwd, config.TestSettings()).seconds, 4.0)


def event(source, data):
    return midi.MidiEvent(source, 0.0, tuple(data))


class CountedNotes(unittest.TestCase):

    def setUp(self):
        self.recording = testrun.Recording(
            events=[event("IAC Bus 1", [0x90, 36, 127]), event("Plug", [0x90, 60, 90]), event("IAC Bus 1", [0x90, 60, 90])],
            status=None,
            started_by="",
        )

    def test_a_probe_on_the_remote_port_leaves_out_the_transport_notes(self):
        settings = config.TestSettings(play_note=36, remote_port="IAC Bus 1")
        outcome = testrun.outcome(self.recording, "Plug", "IAC Bus 1", settings)
        self.assertEqual(outcome.notes, [60])
        self.assertEqual(outcome.routed_notes, [60])

    def test_a_probe_on_another_port_keeps_every_note(self):
        settings = config.TestSettings(play_note=36, remote_port="IAC Bus 2")
        self.assertEqual(testrun.outcome(self.recording, "Plug", "IAC Bus 1", settings).routed_notes, [36, 60])

    def test_no_output_port_means_no_notes_and_no_probe_means_no_routed_notes(self):
        outcome = testrun.outcome(self.recording, None, None, config.TestSettings())
        self.assertEqual(outcome.notes, [])
        self.assertIsNone(outcome.routed_notes)


class CrashReports(unittest.TestCase):

    def test_only_reports_of_the_daws_process_written_since_the_start(self):
        with TemporaryDirectory() as folder:
            reports = Path(folder)
            old = reports / "Live-2026-12-01-100000.ips"
            new = reports / "Live-2026-12-08-160000.ips"
            other = reports / "Logic Pro-2026-12-08-160000.ips"
            text = reports / "Live-2026-12-08-160001.txt"
            for path in (old, new, other, text):
                path.write_text("{}")
            os.utime(old, (1000, 1000))
            with mock.patch.dict(os.environ, {"JUCELOADER_CRASH_REPORTS": folder}):
                found = ableton.Ableton().crash_reports_since(time.time() - 60)
        self.assertEqual(found, ["Live-2026-12-08-160000.ips"])


class LiveLog(unittest.TestCase):

    def test_error_lines_naming_the_plugin(self):
        text = "\n".join([
            "2026-12-08T16:00:00: info: VST3: Restored: SequenceTree",
            "2026-12-08T16:00:01: error: VST3: Restore 1 failed: SequenceTree",
            "2026-12-08T16:00:02: error: Audio device lost",
        ])
        self.assertEqual(ableton.log_errors(text, "SequenceTree"), ["2026-12-08T16:00:01: error: VST3: Restore 1 failed: SequenceTree"])

    def test_a_transport_note_needs_a_remote_port(self):
        with self.assertRaises(LoaderError):
            ableton.remote_port(config.TestSettings(play_note=36))
        self.assertEqual(ableton.remote_port(config.TestSettings(play_note=36, remote_port="IAC Bus 1")), "IAC Bus 1")


if __name__ == "__main__":
    unittest.main()
