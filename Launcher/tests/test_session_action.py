"""What a run does with the dev set so the plugin in it loads the build."""

import unittest
from pathlib import Path
from unittest import mock

from juceloader import args, cli, config, history, session
from juceloader.daws.base import LoadVerdict, SessionHolding
from juceloader.project import PluginCodes

from support import IsolatedTestCase, make_live_set, make_project

OLD = PluginCodes(manufacturer=0x414E4F4E, plugin=0x53543031)
NEW = PluginCodes(manufacturer=0x41524E56, plugin=0x53543031)


class FakeLive:
    """A stand-in for the Ableton adapter that records what a run asks of it."""

    name = "ableton"
    title = "Ableton Live"
    formats = ("vst3", "au")
    editable_formats = ("vst3",)
    checked_formats = ("vst3",)

    def __init__(self, holding, verdict=LoadVerdict(True, "Live loaded SequenceTree")):
        self.holding = holding
        self.verdict = verdict
        self.events = []
        self.calls = []
        self.opened = []
        self.installed = []

    def find_app(self):
        return Path("/Applications/Live.app")

    def quit(self, timeout):
        self.calls.append("quit")
        self.events.append("quit")
        return True

    def watch_load(self):
        self.events.append("watch")
        return "mark"

    def confirm_load(self, watch, plugin_name, codes, timeout):
        self.events.append("confirm")
        return self.verdict

    def plugin_formats_in_session(self, session, plugin_name, codes):
        return self.holding

    def install_plugin(self, session, plugin_name, codes, fmt):
        self.calls.append("install")
        self.events.append("install")
        self.installed.append((session, plugin_name, codes, fmt))
        return "changed the set"

    def open(self, session):
        self.calls.append("open")
        self.events.append("open")
        self.opened.append(session)


class ChoosingTheAction(IsolatedTestCase):

    def action(self, holding, fmt="vst3"):
        return session.action(mock.Mock(format=fmt), holding, FakeLive(holding))

    def test_a_loadable_instance_is_reopened(self):
        self.assertEqual(self.action(SessionHolding(loadable={"vst3"}, expected=NEW)), session.SessionAction.REOPEN)

    def test_an_instance_saved_under_other_codes_is_updated(self):
        self.assertEqual(self.action(SessionHolding(stale={"vst3": OLD}, expected=NEW)), session.SessionAction.UPDATE)

    def test_a_stale_instance_is_updated_even_beside_a_loadable_one(self):
        self.assertEqual(self.action(SessionHolding(loadable={"vst3"}, stale={"vst3": OLD}, expected=NEW)), session.SessionAction.UPDATE)

    def test_a_stale_instance_of_another_format_does_not_touch_the_set(self):
        self.assertEqual(self.action(SessionHolding(loadable={"vst3"}, stale={"au": OLD}, expected=NEW)), session.SessionAction.REOPEN)

    def test_a_set_without_the_plugin_gets_it_added(self):
        self.assertEqual(self.action(SessionHolding(expected=NEW)), session.SessionAction.ADD)

    def test_a_format_the_daw_cannot_edit_is_left_for_the_user(self):
        self.assertEqual(self.action(SessionHolding(expected=NEW), fmt="au"), session.SessionAction.BY_HAND)

    def test_an_empty_session_cannot_be_given_the_plugin(self):
        self.assertEqual(self.action(None), session.SessionAction.BY_HAND)


class RunningWithADevSet(IsolatedTestCase):

    def setUp(self):
        super().setUp()
        self.root = make_project(self.home, "SequenceTree", "SequenceTree", "SequenceTree", ["vst3"])
        self.dev_set = make_live_set(self.home / "Dev.als", [])
        config.save(config.ProjectConfig(root=self.root, plugin_target="SequenceTree", plugin_name="SequenceTree", daw="ableton", dev_set=self.dev_set))

    def run_with(self, holding, verdict=LoadVerdict(True, "Live loaded SequenceTree")):
        live = FakeLive(holding, verdict)
        request = args.parse(["--no-build"])
        patches = [
            mock.patch.object(cli.daws, "get", return_value=live),
            mock.patch.object(cli.build, "install_warning", return_value=None),
            mock.patch.object(cli.project, "read_codes", return_value=NEW),
            mock.patch.object(cli.history, "record"),
        ]
        for patch in patches:
            patch.start()
            self.addCleanup(patch.stop)
        return live, request

    def backups(self):
        return list((self.home / "state" / "backups").glob("SequenceTree-*.als"))

    def test_a_stale_device_is_rewritten_after_a_copy_is_kept_and_before_live_opens(self):
        live, request = self.run_with(SessionHolding(stale={"vst3": OLD}, expected=NEW))
        before = self.dev_set.read_bytes()
        self.assertEqual(cli._run_run(request, self.root), 0)
        self.assertEqual(live.calls, ["quit", "install", "open"])
        self.assertEqual(live.installed, [(self.dev_set, "SequenceTree", NEW, "vst3")])
        self.assertEqual(live.opened, [self.dev_set])
        self.assertEqual([copy.read_bytes() for copy in self.backups()], [before])
        self.assertEqual(config.load(self.root).dev_set, self.dev_set)

    def test_a_set_without_the_plugin_has_it_added_the_same_way(self):
        live, request = self.run_with(SessionHolding(expected=NEW))
        self.assertEqual(cli._run_run(request, self.root), 0)
        self.assertEqual(live.calls, ["quit", "install", "open"])
        self.assertEqual(len(self.backups()), 1)

    def test_a_loadable_device_reopens_the_set_without_touching_it(self):
        live, request = self.run_with(SessionHolding(loadable={"vst3"}, expected=NEW))
        self.assertEqual(cli._run_run(request, self.root), 0)
        self.assertEqual(live.calls, ["quit", "open"])
        self.assertEqual(live.opened, [self.dev_set])
        self.assertEqual(self.backups(), [])

    def test_a_stale_device_in_another_format_leaves_the_set_alone(self):
        live, request = self.run_with(SessionHolding(loadable={"vst3"}, stale={"au": OLD}, expected=NEW))
        self.assertEqual(cli._run_run(request, self.root), 0)
        self.assertEqual(live.calls, ["quit", "open"])
        self.assertEqual(self.backups(), [])

    def test_the_load_is_watched_before_live_opens_and_confirmed_after(self):
        live, request = self.run_with(SessionHolding(stale={"vst3": OLD}, expected=NEW))
        cli._run_run(request, self.root)
        self.assertEqual(live.events, ["quit", "install", "watch", "open", "confirm"])

    def test_a_load_the_daw_reports_failed_fails_the_run(self):
        live, request = self.run_with(SessionHolding(loadable={"vst3"}, expected=NEW), LoadVerdict(False, "Live could not restore SequenceTree"))
        with mock.patch("sys.stderr"):
            self.assertEqual(cli._run_run(request, self.root), 1)

    def test_a_format_left_to_the_user_is_not_watched(self):
        live, request = self.run_with(SessionHolding(expected=NEW))
        live.editable_formats = ()
        cli._run_run(request, self.root)
        self.assertNotIn("watch", live.events)
        self.assertNotIn("confirm", live.events)

    def test_there_is_no_restore_command(self):
        self.assertEqual(args.parse(["set", "restore"]).command, "set")
        self.assertFalse(hasattr(cli, "_run_restore"))


class RunningWithoutADevSet(IsolatedTestCase):

    def test_an_empty_session_opens_and_nothing_is_edited(self):
        root = make_project(self.home, "SequenceTree", "SequenceTree", "SequenceTree", ["vst3"])
        config.save(config.ProjectConfig(root=root, plugin_target="SequenceTree", plugin_name="SequenceTree", daw="ableton"))
        live = FakeLive(None)
        for patch in (
            mock.patch.object(cli.daws, "get", return_value=live),
            mock.patch.object(cli.build, "install_warning", return_value=None),
            mock.patch.object(cli.project, "read_codes", return_value=NEW),
            mock.patch.object(cli.history, "record"),
        ):
            patch.start()
            self.addCleanup(patch.stop)
        self.assertEqual(cli._run_run(args.parse(["--no-build"]), root), 0)
        self.assertEqual(live.calls, ["quit", "open"])
        self.assertEqual(live.opened, [None])
        self.assertNotIn("watch", live.events)


class TheBackupName(IsolatedTestCase):

    def test_a_backup_is_named_for_the_project_and_keeps_the_extension(self):
        root = make_project(self.home, "SequenceTree", "SequenceTree", "SequenceTree", ["vst3"])
        session = make_live_set(self.home / "Dev.als", [])
        copy_path = history.backup_session(root, session)
        self.assertTrue(copy_path.name.startswith("SequenceTree-"))
        self.assertEqual(copy_path.suffix, ".als")
        self.assertEqual(copy_path.parent, self.home / "state" / "backups")


if __name__ == "__main__":
    unittest.main()
