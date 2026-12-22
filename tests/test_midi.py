"""Reading the helper's MIDI recording into notes, the bytes a note is sent as, and recording through the helper."""

import json
import os
import stat
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import mock

from juceloader import midi
from juceloader.errors import LoaderError


def line(source, t, data):
    return json.dumps({"source": source, "t": t, "bytes": data})


class ParsingEvents(unittest.TestCase):

    def test_one_event_per_line_with_ready_and_blank_lines_skipped(self):
        text = "\n".join([json.dumps({"ready": 1}), line("A", 0.5, [144, 60, 100]), "", line("B", 0.75, [128, 60, 0])]) + "\n"
        self.assertEqual(midi.parse_events(text), [
            midi.MidiEvent("A", 0.5, (144, 60, 100)),
            midi.MidiEvent("B", 0.75, (128, 60, 0)),
        ])

    def test_a_malformed_line_stops_with_an_error(self):
        with self.assertRaises(LoaderError):
            midi.parse_events("{not json\n")
        with self.assertRaises(LoaderError):
            midi.parse_events(json.dumps({"source": "A", "t": 0.1}) + "\n")


class Notes(unittest.TestCase):

    def setUp(self):
        self.events = [
            midi.MidiEvent("A", 0.1, (0x90, 60, 100)),
            midi.MidiEvent("A", 0.2, (0x80, 60, 0)),
            midi.MidiEvent("B", 0.2, (0x93, 62, 90)),
            midi.MidiEvent("A", 0.3, (0x90, 64, 0)),
            midi.MidiEvent("A", 0.4, (0x9F, 67, 1)),
            midi.MidiEvent("A", 0.5, (0xB0, 7, 100)),
        ]

    def test_note_ons_with_velocity_above_zero_from_one_source_in_order(self):
        self.assertEqual(midi.notes(self.events, "A"), [60, 67])
        self.assertEqual(midi.notes(self.events, "B"), [62])

    def test_ignored_pitches_are_left_out(self):
        self.assertEqual(midi.notes(self.events, "A", ignore=[60]), [67])

    def test_note_on_and_note_off_bytes(self):
        self.assertEqual(midi.note_on(60), bytes([0x90, 60, 127]))
        self.assertEqual(midi.note_on(61, velocity=5, channel=16), bytes([0x9F, 61, 5]))
        self.assertEqual(midi.note_off(60, channel=2), bytes([0x81, 60, 0]))

    def test_out_of_range_notes_are_refused(self):
        with self.assertRaises(ValueError):
            midi.note_on(128)
        with self.assertRaises(ValueError):
            midi.note_off(-1)


FAKE_HELPER = """#!/usr/bin/env python3
import json, sys, time
args = sys.argv[1:]
if args[0] == "sources":
    print(json.dumps(["IAC Driver Bus 1", "SequenceTree"]))
elif args[0] == "send":
    open(sys.argv[0] + ".sent", "a").write(" ".join(args[1:]) + "\\n")
elif args[0] == "listen":
    if args[3] == "Missing":
        sys.stderr.write("no MIDI source named Missing\\n"); sys.exit(1)
    print(json.dumps({"ready": len(args) - 3}), flush=True)
    time.sleep(float(args[2]))
    print(json.dumps({"source": args[3], "t": 0.25, "bytes": [144, 60, 90]}))
"""


class ThroughTheHelper(unittest.TestCase):

    def setUp(self):
        self.folder = TemporaryDirectory()
        self.helper = Path(self.folder.name) / "jlhelper"
        self.helper.write_text(FAKE_HELPER)
        self.helper.chmod(self.helper.stat().st_mode | stat.S_IEXEC)
        patcher = mock.patch("juceloader.native.helper_path", return_value=self.helper)
        patcher.start()
        self.addCleanup(patcher.stop)
        self.addCleanup(self.folder.cleanup)

    def test_sources(self):
        self.assertEqual(midi.sources(), ["IAC Driver Bus 1", "SequenceTree"])

    def test_send_passes_the_destination_and_hex_bytes(self):
        midi.send("IAC Driver Bus 1", midi.note_on(60))
        self.assertEqual(Path(str(self.helper) + ".sent").read_text(), "IAC Driver Bus 1 903c7f\n")

    def test_recorder_returns_the_events_recorded(self):
        recorder = midi.Recorder(["SequenceTree"], 0.2)
        recorder.start()
        self.assertEqual(recorder.finish(), [midi.MidiEvent("SequenceTree", 0.25, (144, 60, 90))])

    def test_recorder_start_stops_with_the_helpers_message(self):
        recorder = midi.Recorder(["Missing"], 0.2)
        with self.assertRaises(LoaderError) as caught:
            recorder.start()
        self.assertIn("no MIDI source named Missing", str(caught.exception))


if __name__ == "__main__":
    unittest.main()
