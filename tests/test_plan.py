"""How a request and the project on disk combine into one plan: what to build and where to open it."""

import unittest
from unittest import mock

from juceloader import args, config, daws, history, plan
from juceloader.errors import LoaderError

from support import IsolatedTestCase, make_live_set, make_project


class PlanTestCase(IsolatedTestCase):

    def setUp(self):
        super().setUp()
        patcher = mock.patch.object(daws, "installed", return_value=["ableton"])
        self.installed = patcher.start()
        self.addCleanup(patcher.stop)
        self.root = make_project(self.home, "SequenceTree", "SequenceTree", "SequenceTree", ["vst3", "au", "standalone"])

    def resolve(self, words, cwd=None):
        return plan.resolve(args.parse(words), cwd or self.root)


class Defaults(PlanTestCase):

    def test_no_words_inside_the_project(self):
        result = self.resolve([])
        self.assertEqual(result.root, self.root)
        self.assertEqual(result.plugin_target, "SequenceTree")
        self.assertEqual(result.plugin_name, "SequenceTree")
        self.assertEqual(result.format, "vst3")
        self.assertEqual(result.target, "SequenceTree_VST3")
        self.assertEqual(result.build_dir, self.root / "cmake-build-debug")
        self.assertEqual(result.daw, "ableton")
        self.assertIsNone(result.session)

    def test_every_decision_carries_a_reason(self):
        result = self.resolve([])
        for field in ("project", "plugin", "format", "build_dir", "daw"):
            self.assertTrue(result.reasons.get(field), field)

    def test_standalone_needs_no_daw(self):
        result = self.resolve(["standalone"])
        self.assertEqual(result.format, "standalone")
        self.assertEqual(result.target, "SequenceTree_Standalone")
        self.assertIsNone(result.daw)

    def test_au_target_name(self):
        self.assertEqual(self.resolve(["au"]).target, "SequenceTree_AU")

    def test_outside_any_project_with_no_name_is_an_error(self):
        outside = self.home / "loose"
        outside.mkdir()
        with self.assertRaises(LoaderError):
            self.resolve([], cwd=outside)


class ProjectByName(PlanTestCase):

    def test_an_initialised_project_is_found_by_name_from_anywhere(self):
        kitcat = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        config.save(config.ProjectConfig(root=kitcat))
        result = self.resolve(["kitcat"], cwd=self.root)
        self.assertEqual(result.root, kitcat)
        self.assertEqual(result.target, "KitCat_VST3")
        self.assertEqual(result.plugin_name, "Kit-Cat")

    def test_an_unknown_name_is_an_error(self):
        with self.assertRaises(LoaderError):
            self.resolve(["nothing"])


class Daw(PlanTestCase):

    def test_no_installed_daw_is_an_error(self):
        self.installed.return_value = []
        with self.assertRaises(LoaderError):
            self.resolve([])

    def test_several_installed_and_nothing_else_to_go_on_is_an_error(self):
        self.installed.return_value = ["ableton", "reaper"]
        with self.assertRaises(LoaderError):
            self.resolve([])

    def test_the_dev_set_file_type_decides(self):
        self.installed.return_value = ["ableton", "reaper"]
        dev_set = make_live_set(self.home / "Sets" / "Dev.als", [])
        config.save(config.ProjectConfig(root=self.root, dev_set=dev_set))
        result = self.resolve([])
        self.assertEqual(result.daw, "ableton")
        self.assertEqual(result.session, dev_set)

    def test_history_decides_over_the_installed_list(self):
        self.installed.return_value = ["ableton", "reaper"]
        history.record(self.root, "ableton", "vst3")
        self.assertEqual(self.resolve([]).daw, "ableton")

    def test_the_config_decides_over_history(self):
        self.installed.return_value = ["ableton", "reaper"]
        history.record(self.root, "reaper", "vst3")
        config.save(config.ProjectConfig(root=self.root, daw="ableton"))
        self.assertEqual(self.resolve([]).daw, "ableton")

    def test_the_command_line_decides_over_everything(self):
        history.record(self.root, "reaper", "vst3")
        config.save(config.ProjectConfig(root=self.root, daw="reaper"))
        self.assertEqual(self.resolve(["live"]).daw, "ableton")


class Settings(PlanTestCase):

    def test_config_format_is_used_when_none_is_asked_for(self):
        config.save(config.ProjectConfig(root=self.root, format="au"))
        self.assertEqual(self.resolve([]).format, "au")
        self.assertEqual(self.resolve(["vst3"]).format, "vst3")

    def test_a_dev_set_that_no_longer_exists_is_an_error(self):
        config.save(config.ProjectConfig(root=self.root, dev_set=self.home / "gone.als"))
        with self.assertRaises(LoaderError):
            self.resolve([])

    def test_release_uses_the_release_build_folder(self):
        release = self.root / "cmake-build-release"
        artefact = release / "SequenceTree_artefacts" / "Release" / "VST3" / "SequenceTree.vst3" / "Contents"
        artefact.mkdir(parents=True)
        (release / "CMakeCache.txt").write_text("")
        self.assertEqual(self.resolve(["release"]).build_dir, release)

    def test_a_missing_build_folder_is_an_error(self):
        with self.assertRaises(LoaderError):
            self.resolve(["release"])

    def test_several_plugins_in_one_build_folder_need_the_config_to_choose(self):
        extra = self.root / "cmake-build-debug" / "Other_artefacts" / "Debug" / "VST3" / "Other.vst3" / "Contents"
        extra.mkdir(parents=True)
        with self.assertRaises(LoaderError):
            self.resolve([])
        config.save(config.ProjectConfig(root=self.root, plugin_target="Other"))
        self.assertEqual(self.resolve([]).target, "Other_VST3")


if __name__ == "__main__":
    unittest.main()
