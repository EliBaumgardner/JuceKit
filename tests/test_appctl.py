"""Quitting applications: the waiting, the save dialog answer, and how each DAW is named for it."""

import os
import unittest
from pathlib import Path
from unittest import mock

from juceloader import appctl, args, cli, daws
from juceloader.daws import macapp
from juceloader.daws.ableton import Ableton
from juceloader.daws.logic import Logic
from juceloader.daws.reaper import Reaper
from juceloader.errors import UsageError
from support import IsolatedTestCase, make_project

QUICK = appctl.Pacing(grace=0.0, retry=0.0, attempts=3, poll=0.0)


class WaitForQuitTest(unittest.TestCase):
    def test_an_app_that_closes_by_itself_is_not_dismissed(self):
        states = iter([True, False])
        dismiss = mock.Mock()
        patient = appctl.Pacing(grace=60.0, retry=0.0, attempts=3, poll=0.0)
        self.assertTrue(appctl.wait_for_quit(lambda: next(states), dismiss, 2.0, patient))
        dismiss.assert_not_called()

    def test_a_dialog_is_answered_and_the_app_closes(self):
        answered = []
        self.assertTrue(appctl.wait_for_quit(lambda: not answered, lambda: answered.append(1), 2.0, QUICK))
        self.assertEqual(len(answered), 1)

    def test_the_answer_is_tried_a_limited_number_of_times(self):
        dismiss = mock.Mock()
        self.assertFalse(appctl.wait_for_quit(lambda: True, dismiss, 0.3, QUICK))
        self.assertEqual(dismiss.call_count, 3)

    def test_with_nothing_to_answer_it_only_waits(self):
        self.assertFalse(appctl.wait_for_quit(lambda: True, None, 0.1, QUICK))


class ScriptedCommandsTest(unittest.TestCase):
    def run_recorded(self, call):
        with mock.patch.object(appctl.subprocess, "run") as run:
            run.return_value = mock.Mock(stdout="", returncode=0)
            call()
        return run

    def test_a_bundle_id_is_running_when_the_system_lists_it(self):
        with mock.patch.object(appctl.subprocess, "run", return_value=mock.Mock(stdout='ASN:0x0-0x18018-"Finder":\n')):
            self.assertTrue(appctl.bundle_running("com.apple.finder"))
        with mock.patch.object(appctl.subprocess, "run", return_value=mock.Mock(stdout="")):
            self.assertFalse(appctl.bundle_running("com.ableton.live"))

    def test_the_quit_request_does_not_wait_for_the_dialog(self):
        run = self.run_recorded(lambda: appctl.request_quit('application id "com.ableton.live"'))
        words = run.call_args[0][0]
        self.assertIn("ignoring application responses", words)
        self.assertIn('tell application id "com.ableton.live" to quit', words)

    def test_the_dialog_answer_names_the_app_the_buttons_and_the_shortcut(self):
        run = self.run_recorded(lambda: appctl.press_dont_save("com.cockos.reaper", "n", False))
        script = run.call_args[0][0][2]
        self.assertIn('bundle identifier is "com.cockos.reaper"', script)
        self.assertIn('"Don\'t Save"', script)
        self.assertIn('keystroke "n"', script)
        self.assertNotIn("command down", script)

    def test_a_command_shortcut_is_sent_with_the_command_key(self):
        script = self.run_recorded(lambda: appctl.press_dont_save("com.ableton.live")).call_args[0][0][2]
        self.assertIn('keystroke "d" using {command down}', script)


class VersionTest(unittest.TestCase):
    def test_only_the_dotted_number_counts(self):
        self.assertEqual(macapp.parse_version("12.2.7 (2025-11-03_828a8aa814)"), (12, 2, 7))
        self.assertGreater(macapp.parse_version("12.10"), macapp.parse_version("12.9.1"))
        self.assertEqual(macapp.parse_version(""), (0,))


class FindingADawTest(IsolatedTestCase):
    def make_app(self, folder, name, version):
        app = folder / name
        (app / "Contents").mkdir(parents=True)
        import plistlib
        with open(app / "Contents" / "Info.plist", "wb") as handle:
            plistlib.dump({"CFBundleShortVersionString": version}, handle)
        return app

    def test_the_newest_version_of_any_edition_is_found(self):
        old = self.make_app(self.home, "Ableton Live 11 Suite.app", "11.3.13")
        new = self.make_app(self.home, "Ableton Live 99 Lite.app", "99.0.1 (2099-01-01_abc123)")
        with mock.patch.object(macapp.subprocess, "run", return_value=mock.Mock(returncode=0, stdout=f"{old}\n{new}\n")):
            self.assertEqual(Ableton().find_app(), new)

    def test_an_environment_variable_names_a_particular_copy(self):
        app = self.make_app(self.home, "Chosen.app", "1.0")
        with mock.patch.dict(os.environ, {"JUCELOADER_REAPER_APP": str(app)}):
            self.assertEqual(Reaper().find_app(), app)

    def test_a_daw_with_no_app_is_not_found(self):
        with mock.patch.object(macapp.subprocess, "run", return_value=mock.Mock(returncode=0, stdout="")), \
                mock.patch.object(macapp.Path, "home", return_value=self.home / "nobody"), \
                mock.patch.object(macapp.Path, "is_dir", return_value=False):
            self.assertIsNone(Logic().find_app())


class TheDawsTest(unittest.TestCase):
    def test_every_daw_is_named_by_its_words(self):
        self.assertEqual(daws.resolve_daw("LogicPro"), "logic")
        self.assertEqual(daws.resolve_daw("reaper"), "reaper")
        self.assertEqual(daws.resolve_daw("live"), "ableton")

    def test_a_session_file_picks_its_daw(self):
        self.assertEqual(daws.for_session(Path("Song.logicx")), "logic")
        self.assertEqual(daws.for_session(Path("Song.RPP")), "reaper")

    def test_each_daw_has_what_quitting_needs(self):
        for adapter_class in daws.ADAPTERS.values():
            self.assertTrue(adapter_class.bundle_id)
            self.assertTrue(adapter_class.app_glob)
            self.assertTrue(adapter_class.title)

    def test_a_daw_that_is_not_edited_leaves_the_plugin_to_the_user(self):
        for adapter_class in (Logic, Reaper):
            self.assertEqual(adapter_class.editable_formats, ())
            self.assertEqual(adapter_class.checked_formats, ())


class QuitWordsTest(unittest.TestCase):
    def test_quit_standalone_may_name_a_project(self):
        request = args.parse(["quit", "standalone", "kitcat"])
        self.assertEqual((request.format, request.project, request.daw), ("standalone", "kitcat", None))

    def test_the_words_may_come_in_either_order(self):
        self.assertEqual(args.parse(["quit", "kitcat", "app"]).project, "kitcat")

    def test_a_daw_and_standalone_together_are_refused(self):
        with self.assertRaises(UsageError):
            args.parse(["quit", "live", "standalone"])

    def test_a_word_that_is_neither_a_daw_nor_standalone_is_refused(self):
        with self.assertRaises(UsageError):
            args.parse(["quit", "garageband"])

    def test_two_daws_are_refused(self):
        with self.assertRaises(UsageError):
            args.parse(["quit", "live", "reaper"])


class QuitStandaloneTest(IsolatedTestCase):
    def setUp(self):
        super().setUp()
        self.root = make_project(self.home, "SequenceTree", "SequenceTree", "SequenceTree", ["vst3", "standalone"])

    def quit_standalone(self, running_states):
        states = iter(running_states)
        patches = [
            mock.patch.object(cli.appctl, "path_running", side_effect=lambda path: next(states)),
            mock.patch.object(cli.appctl, "request_quit"),
            mock.patch.object(cli.appctl, "wait_for_quit", side_effect=lambda running, dismiss, timeout, pacing=None: not running()),
            mock.patch("sys.stdout"),
        ]
        for patch in patches:
            patch.start()
            self.addCleanup(patch.stop)
        return cli._run_quit(args.parse(["quit", "standalone"]), self.root)

    def test_a_running_standalone_is_asked_to_quit(self):
        self.assertEqual(self.quit_standalone([True, False]), 0)
        cli.appctl.request_quit.assert_called_once()
        self.assertIn("Standalone/SequenceTree.app", cli.appctl.request_quit.call_args[0][0])

    def test_a_standalone_that_is_not_running_is_left_alone(self):
        self.assertEqual(self.quit_standalone([False]), 0)
        cli.appctl.request_quit.assert_not_called()


if __name__ == "__main__":
    unittest.main()
