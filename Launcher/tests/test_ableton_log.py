"""Reading Live's Log.txt for a plugin loading, run on lines copied from a real Live 12.2.7 log."""

import os
import threading
import time
import unittest
from pathlib import Path
from unittest import mock

from juceloader import args, cli
from juceloader.daws import ableton
from juceloader.daws.base import Daw, LoadVerdict
from juceloader.plan import Plan
from juceloader.project import PluginCodes
from support import IsolatedTestCase

CODES = PluginCodes(manufacturer=int.from_bytes(b"ARNV", "big"), plugin=int.from_bytes(b"ST01", "big"))
OTHER = PluginCodes(manufacturer=int.from_bytes(b"ANON", "big"), plugin=int.from_bytes(b"ST01", "big"))

CREATED_LOG = """\
2026-11-17T02:14:17.901161: info: VST3: Going to create: SequenceTree
2026-11-17T02:14:18.320992: info: VST3: plugin processor successfully loaded: ArsNova 'SequenceTree' v1.0.0 (cid: {ABCDEF01-9182-FAEB-4152-4E5653543031})
2026-11-17T02:14:18.350032: info: VST3: Created: SequenceTree
"""

RESTORED_LOG = """\
2026-11-17T12:42:02.087200: info: Loading document "/private/var/folders/T/case0/smoke.als"
2026-11-17T12:42:02.113168: info: VST3: Going to restore: SequenceTree
2026-11-17T12:42:02.702227: info: VST3: plugin processor successfully loaded: ArsNova 'SequenceTree' v1.0.0 (cid: {ABCDEF01-9182-FAEB-4152-4E5653543031})
2026-11-17T12:42:02.733343: info: VST3: Restored: SequenceTree
"""

FAILED_LOG = """\
2026-11-17T01:56:23.263191: info: VST3: Going to restore: SequenceTree
2026-11-17T01:56:23.263310: error: VST3: Restore 1 failed: SequenceTree
"""


class LoadVerdictTest(unittest.TestCase):
    def test_a_set_restoring_the_plugin_loaded(self):
        verdict = ableton.load_verdict(RESTORED_LOG, "SequenceTree", CODES)
        self.assertTrue(verdict.loaded)
        self.assertIn("ARNV/ST01", verdict.text)

    def test_a_plugin_created_by_hand_loaded(self):
        self.assertTrue(ableton.load_verdict(CREATED_LOG, "SequenceTree", CODES).loaded)

    def test_a_failed_restore_did_not_load(self):
        self.assertFalse(ableton.load_verdict(FAILED_LOG, "SequenceTree", CODES).loaded)

    def test_another_plugins_failed_restore_is_not_this_ones(self):
        self.assertIsNone(ableton.load_verdict(FAILED_LOG.replace("SequenceTree", "Other"), "SequenceTree", CODES))

    def test_a_load_under_another_class_id_did_not_load(self):
        verdict = ableton.load_verdict(RESTORED_LOG, "SequenceTree", OTHER)
        self.assertFalse(verdict.loaded)
        self.assertIn("ABCDEF01-9182-FAEB-4152-4E5653543031", verdict.text)

    def test_without_codes_any_class_id_counts(self):
        self.assertTrue(ableton.load_verdict(RESTORED_LOG, "SequenceTree", None).loaded)

    def test_no_verdict_until_the_plugin_is_restored(self):
        partial = "\n".join(RESTORED_LOG.splitlines()[:3])
        self.assertIsNone(ableton.load_verdict(partial, "SequenceTree", CODES))

    def test_an_empty_log_has_no_verdict(self):
        self.assertIsNone(ableton.load_verdict("", "SequenceTree", CODES))


class LiveLogTest(IsolatedTestCase):
    def setUp(self):
        super().setUp()
        folder = self.home / "prefs" / "Live 12.2.7"
        folder.mkdir(parents=True)
        self.log = folder / "Log.txt"
        self.log.write_text("old line from an earlier run\nerror: VST3: Restore 1 failed: SequenceTree\n")
        patcher = mock.patch.dict(os.environ, {ableton.PREFERENCES_ENV: str(self.home / "prefs")})
        patcher.start()
        self.addCleanup(patcher.stop)

    def append(self, text):
        with open(self.log, "a") as handle:
            handle.write(text)

    def test_only_what_live_wrote_after_the_mark_is_read(self):
        mark = ableton.live_log_sizes()
        self.append(RESTORED_LOG)
        self.assertEqual(ableton.live_log_since(mark), RESTORED_LOG)

    def test_a_log_that_appears_after_the_mark_is_read_whole(self):
        mark = ableton.live_log_sizes()
        newer = self.home / "prefs" / "Live 12.3"
        newer.mkdir()
        (newer / "Log.txt").write_text(RESTORED_LOG)
        self.assertEqual(ableton.live_log_since(mark), RESTORED_LOG)

    def test_confirm_load_ignores_failures_from_before_the_mark(self):
        adapter = ableton.Ableton()
        mark = adapter.watch_load()
        self.append(RESTORED_LOG)
        self.assertTrue(adapter.confirm_load(mark, "SequenceTree", CODES, 1.0).loaded)

    def test_confirm_load_waits_for_the_log(self):
        adapter = ableton.Ableton()
        mark = adapter.watch_load()
        threading.Timer(0.3, self.append, args=(RESTORED_LOG,)).start()
        started = time.time()
        self.assertTrue(adapter.confirm_load(mark, "SequenceTree", CODES, 5.0, poll=0.05).loaded)
        self.assertLess(time.time() - started, 4.0)

    def test_confirm_load_gives_up_with_no_verdict(self):
        adapter = ableton.Ableton()
        mark = adapter.watch_load()
        self.assertIsNone(adapter.confirm_load(mark, "SequenceTree", CODES, 0.2, poll=0.05))


class FakeDaw(Daw):
    title = "Fake Live"

    def __init__(self, verdict=None, interrupted=False):
        self.verdict = verdict
        self.interrupted = interrupted

    def confirm_load(self, watch, plugin_name, codes, timeout):
        if self.interrupted:
            raise KeyboardInterrupt
        return self.verdict


class ConfirmLoadTest(unittest.TestCase):
    def run_confirm(self, daw):
        plan_obj = Plan(root=Path("."), plugin_target="T", plugin_name="SequenceTree", format="vst3", target="T_VST3",
                        build_dir=Path("."), daw="ableton", session=Path("x.als"), reasons={})
        with mock.patch("sys.stdout"), mock.patch("sys.stderr"):
            return cli._confirm_load(plan_obj, CODES, object(), daw)

    def test_a_load_exits_zero(self):
        self.assertEqual(self.run_confirm(FakeDaw(LoadVerdict(True, "Live loaded SequenceTree"))), 0)

    def test_a_failed_load_exits_one(self):
        self.assertEqual(self.run_confirm(FakeDaw(LoadVerdict(False, "Live could not restore SequenceTree"))), 1)

    def test_no_verdict_exits_zero_and_says_so(self):
        self.assertEqual(self.run_confirm(FakeDaw(None)), 0)

    def test_ctrl_c_stops_waiting_without_failing(self):
        self.assertEqual(self.run_confirm(FakeDaw(interrupted=True)), 0)


class QuitAdapter(Daw):
    title = "Fake Live"

    def __init__(self, running, closes):
        self.running = running
        self.closes = closes
        self.asked = False

    def is_running(self):
        return self.running

    def quit(self, timeout):
        self.asked = True
        return self.closes


class QuitCommandTest(unittest.TestCase):
    def run_quit(self, adapter, daw="ableton"):
        with mock.patch.object(cli.daws, "get", return_value=adapter), mock.patch("sys.stdout"), mock.patch("sys.stderr"):
            return cli._run_quit(args.Request(command="quit", daw=daw), Path("."))

    def test_a_running_daw_is_asked_to_quit(self):
        adapter = QuitAdapter(running=True, closes=True)
        self.assertEqual(self.run_quit(adapter), 0)
        self.assertTrue(adapter.asked)

    def test_a_daw_that_is_not_running_is_left_alone(self):
        adapter = QuitAdapter(running=False, closes=True)
        self.assertEqual(self.run_quit(adapter), 0)
        self.assertFalse(adapter.asked)

    def test_a_cancelled_quit_exits_one(self):
        self.assertEqual(self.run_quit(QuitAdapter(running=True, closes=False)), 1)

    def test_with_no_daw_named_every_installed_one_is_tried(self):
        adapter = QuitAdapter(running=True, closes=True)
        with mock.patch.object(cli.daws, "installed", return_value=["ableton"]):
            self.assertEqual(self.run_quit(adapter, daw=None), 0)
        self.assertTrue(adapter.asked)


if __name__ == "__main__":
    unittest.main()
