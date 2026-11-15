"""What run-plugin works out from a project folder: its root, its build folder, its plugin and the format."""

import unittest
from pathlib import Path
from unittest import mock

from juceloader import project
from juceloader.errors import LoaderError

from support import IsolatedTestCase, make_project


class Root(IsolatedTestCase):

    def test_root_is_found_from_a_subfolder(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        nested = root / "Source" / "UI"
        nested.mkdir(parents=True)
        self.assertEqual(project.find_root(nested), root)

    def test_outside_a_repository_there_is_no_root(self):
        outside = self.home / "loose"
        outside.mkdir()
        self.assertIsNone(project.find_root(outside))


class BuildFolder(IsolatedTestCase):

    def test_debug_is_preferred_over_release(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        release = root / "cmake-build-release"
        release.mkdir()
        (release / "CMakeCache.txt").write_text("")
        self.assertEqual(project.find_build_dir(root), root / "cmake-build-debug")

    def test_release_is_chosen_when_asked_for(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        release = root / "cmake-build-release"
        release.mkdir()
        (release / "CMakeCache.txt").write_text("")
        self.assertEqual(project.find_build_dir(root, "release"), release)

    def test_an_asked_for_configuration_that_was_never_configured_is_none(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        self.assertIsNone(project.find_build_dir(root, "release"))

    def test_a_folder_without_a_cmake_cache_is_not_a_build_folder(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"], build_folder="build")
        (root / "cmake-build-debug").mkdir()
        self.assertEqual(project.find_build_dir(root), root / "build")

    def test_an_override_relative_to_the_root(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"], build_folder="out/xcode")
        self.assertEqual(project.find_build_dir(root, override=Path("out/xcode")), root / "out" / "xcode")


class Plugins(IsolatedTestCase):

    def test_target_and_product_come_from_the_artefacts_not_the_folder_name(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3", "au", "standalone"])
        plugins = project.find_plugins(root / "cmake-build-debug")
        self.assertEqual(len(plugins), 1)
        plugin = plugins[0]
        self.assertEqual(plugin.target, "KitCat")
        self.assertEqual(plugin.product, "Kit-Cat")
        self.assertEqual(plugin.formats, {"vst3", "au", "standalone"})
        self.assertEqual(plugin.built["vst3"], root / "cmake-build-debug" / "KitCat_artefacts" / "Debug" / "VST3" / "Kit-Cat.vst3")

    def test_artefact_folders_without_a_plugin_format_are_ignored(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        probe = root / "cmake-build-debug" / "KitCatProbe_artefacts" / "Debug"
        probe.mkdir(parents=True)
        (probe / "KitCatProbe").write_text("")
        self.assertEqual([plugin.target for plugin in project.find_plugins(root / "cmake-build-debug")], ["KitCat"])

    def test_only_built_formats_are_listed(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["au"])
        plugin = project.find_plugins(root / "cmake-build-debug")[0]
        self.assertEqual(plugin.formats, {"au"})
        self.assertEqual(set(plugin.built), {"au"})

    def test_with_nothing_built_the_cmake_targets_are_used(self):
        root = self.home / "Fresh"
        build_dir = root / "cmake-build-debug"
        build_dir.mkdir(parents=True)
        (build_dir / "CMakeCache.txt").write_text("")
        with mock.patch.object(project, "targets_from_cmake", return_value={"Fresh": {"vst3", "standalone"}}) as targets:
            plugins = project.find_plugins(build_dir)
        targets.assert_called_once_with(build_dir)
        self.assertEqual(len(plugins), 1)
        self.assertEqual(plugins[0].target, "Fresh")
        self.assertEqual(plugins[0].product, "Fresh")
        self.assertEqual(plugins[0].formats, {"vst3", "standalone"})
        self.assertEqual(plugins[0].built, {})


class Format(IsolatedTestCase):

    def test_vst3_is_the_default(self):
        self.assertEqual(project.choose_format({"vst3", "au", "standalone"}, None), "vst3")

    def test_the_only_plugin_format_is_used_when_vst3_is_missing(self):
        self.assertEqual(project.choose_format({"au", "standalone"}, None), "au")

    def test_standalone_is_chosen_only_when_it_is_all_there_is(self):
        self.assertEqual(project.choose_format({"standalone"}, None), "standalone")

    def test_a_requested_format_wins(self):
        self.assertEqual(project.choose_format({"vst3", "au"}, "au"), "au")

    def test_a_requested_format_the_project_does_not_build_is_an_error(self):
        with self.assertRaises(LoaderError):
            project.choose_format({"vst3"}, "au")

    def test_no_formats_is_an_error(self):
        with self.assertRaises(LoaderError):
            project.choose_format(set(), None)


class Names(IsolatedTestCase):

    def test_normalise_ignores_case_spaces_dashes_and_underscores(self):
        self.assertEqual(project.normalise("Kit-Cat"), "kitcat")
        self.assertEqual(project.normalise("Sequence_Tree Dev"), "sequencetreedev")


if __name__ == "__main__":
    unittest.main()
