"""The tool command: finding a project's own applications, remembering one, and working out what a tool run builds and opens."""

import shutil
import subprocess
import unittest
from pathlib import Path
from unittest import mock

from juceloader import args, cli, config, plan, project
from juceloader.errors import LoaderError, UsageError

REAL_RUN = subprocess.run

from support import IsolatedTestCase, make_bundle, make_project


class ToolTestCase(IsolatedTestCase):

    def setUp(self):
        super().setUp()
        self.root = make_project(self.home, "SequenceTree", "SequenceTree", "SequenceTree", ["vst3", "standalone"])
        self.build_dir = self.root / "cmake-build-debug"

    def add_app(self, name):
        make_bundle(self.build_dir / (name + ".app"))

    def resolve(self, words):
        return plan.resolve_tool(args.parse(["tool"] + words), self.root)


class FindingApps(ToolTestCase):

    def test_a_plugins_standalone_copy_is_not_an_application(self):
        self.assertEqual(project.find_apps(self.build_dir), [])

    def test_a_bundle_beside_the_cache_is_an_application_named_by_its_file(self):
        self.add_app("SequenceTree_Design")
        found = project.find_apps(self.build_dir)
        self.assertEqual([app.target for app in found], ["SequenceTree_Design"])
        self.assertEqual(found[0].path, self.build_dir / "SequenceTree_Design.app")

    def test_a_bundle_under_a_targets_artefacts_is_named_by_the_artefacts_folder(self):
        make_bundle(self.build_dir / "Probe_artefacts" / "Debug" / "Probe Tool.app")
        found = project.find_apps(self.build_dir)
        self.assertEqual([app.target for app in found], ["Probe"])

    def test_a_missing_build_folder_has_no_applications(self):
        self.assertEqual(project.find_apps(self.home / "nothing"), [])


class Remembering(ToolTestCase):

    def test_the_target_and_the_arguments_are_read_back(self):
        config.save(config.ProjectConfig(root=self.root, app_target="SequenceTree_Design", app_args="--open /a b/100%.json"))
        loaded = config.load(self.root)
        self.assertEqual(loaded.app_target, "SequenceTree_Design")
        self.assertEqual(loaded.app_args, "--open /a b/100%.json")

    def test_a_project_without_an_application_reads_back_none(self):
        config.save(config.ProjectConfig(root=self.root))
        loaded = config.load(self.root)
        self.assertIsNone(loaded.app_target)
        self.assertIsNone(loaded.app_args)


class Words(unittest.TestCase):

    def test_tool_takes_a_project_a_configuration_and_no_build(self):
        request = args.parse(["tool", "kitcat", "release", "--no-build"])
        self.assertEqual(request.command, "tool")
        self.assertEqual(request.project, "kitcat")
        self.assertEqual(request.build_config, "release")
        self.assertFalse(request.build)
        self.assertIsNone(request.tool_args)

    def test_the_words_after_a_double_dash_are_the_apps_and_nothing_else_is_read(self):
        request = args.parse(["tool", "--", "--open", "debug", "x.json"])
        self.assertEqual(request.tool_args, ["--open", "debug", "x.json"])
        self.assertIsNone(request.project)
        self.assertIsNone(request.build_config)

    def test_a_daw_word_is_a_project_name_for_tool(self):
        self.assertEqual(args.parse(["tool", "reaper"]).project, "reaper")

    def test_an_unknown_option_is_an_error(self):
        with self.assertRaises(UsageError):
            args.parse(["tool", "--seconds"])

    def test_init_takes_the_application_and_its_arguments_as_one_value_each(self):
        request = args.parse(["init", "--app", "Design", "--app-args", "--open /x/y.json"])
        self.assertEqual(request.app_target, "Design")
        self.assertEqual(request.app_args, "--open /x/y.json")


class Planning(ToolTestCase):

    def test_the_only_application_is_chosen(self):
        self.add_app("SequenceTree_Design")
        result = self.resolve([])
        self.assertEqual(result.target, "SequenceTree_Design")
        self.assertEqual(result.app_path, self.build_dir / "SequenceTree_Design.app")
        self.assertEqual(result.args, [])
        self.assertEqual(result.build_dir, self.build_dir)

    def test_the_target_in_the_settings_is_chosen_even_before_it_is_built(self):
        config.save(config.ProjectConfig(root=self.root, app_target="SequenceTree_Design"))
        result = self.resolve([])
        self.assertEqual(result.target, "SequenceTree_Design")
        self.assertIsNone(result.app_path)

    def test_the_target_in_the_settings_wins_over_the_applications_found(self):
        self.add_app("One")
        self.add_app("Two")
        config.save(config.ProjectConfig(root=self.root, app_target="Two"))
        self.assertEqual(self.resolve([]).target, "Two")

    def test_several_applications_and_no_setting_is_an_error_naming_them(self):
        self.add_app("One")
        self.add_app("Two")
        with self.assertRaises(LoaderError) as raised:
            self.resolve([])
        self.assertIn("One, Two", str(raised.exception))

    def test_no_application_and_no_setting_is_an_error(self):
        with self.assertRaises(LoaderError):
            self.resolve([])

    def test_the_arguments_in_the_settings_are_split_like_a_shell_would(self):
        config.save(config.ProjectConfig(root=self.root, app_target="Design", app_args='--open "/a b/c.json" --x'))
        self.assertEqual(self.resolve([]).args, ["--open", "/a b/c.json", "--x"])

    def test_arguments_after_a_double_dash_replace_the_settings(self):
        config.save(config.ProjectConfig(root=self.root, app_target="Design", app_args="--open /a.json"))
        self.assertEqual(self.resolve(["--", "--open", "/b.json"]).args, ["--open", "/b.json"])


class PointingAtAnotherProject(ToolTestCase):

    def setUp(self):
        super().setUp()
        self.add_app("SequenceTree_Design")
        config.save(config.ProjectConfig(root=self.root, app_args="--open /x.json"))
        self.library = make_project(self.home, "JuceKitDesign", "Library", "Library", [])
        config.save(config.ProjectConfig(root=self.library, app_project="SequenceTree"))

    def test_the_library_runs_the_other_projects_application(self):
        result = plan.resolve_tool(args.parse(["tool"]), self.library)
        self.assertEqual(result.root, self.root)
        self.assertEqual(result.target, "SequenceTree_Design")
        self.assertEqual(result.build_dir, self.build_dir)
        self.assertEqual(result.args, ["--open", "/x.json"])

    def test_the_library_needs_no_build_folder_of_its_own(self):
        shutil.rmtree(self.library / "cmake-build-debug")
        self.assertEqual(plan.resolve_tool(args.parse(["tool"]), self.library).target, "SequenceTree_Design")

    def test_a_pointer_to_an_unknown_project_is_an_error(self):
        config.save(config.ProjectConfig(root=self.library, app_project="Nowhere"))
        with self.assertRaises(LoaderError):
            plan.resolve_tool(args.parse(["tool"]), self.library)

    def test_the_pointer_is_read_back(self):
        self.assertEqual(config.load(self.library).app_project, "SequenceTree")

    def test_init_takes_the_pointer(self):
        self.assertEqual(args.parse(["init", "--app-project", "sequencetree"]).app_project, "sequencetree")


class PlainRun(ToolTestCase):

    def test_a_project_with_a_plugin_runs_the_plugin(self):
        self.add_app("SequenceTree_Design")
        self.assertFalse(plan.runs_as_tool(args.parse([]), self.root))

    def test_a_project_with_only_an_application_runs_it(self):
        library = make_project(self.home, "Library", "Library", "Library", [])
        make_bundle(library / "cmake-build-debug" / "Host.app")
        self.assertTrue(plan.runs_as_tool(args.parse([]), library))

    def test_a_project_with_neither_runs_the_plugin_path_and_fails_there(self):
        library = make_project(self.home, "Library", "Library", "Library", [])
        self.assertFalse(plan.runs_as_tool(args.parse([]), library))

    def test_a_pointer_to_another_project_runs_as_a_tool(self):
        library = make_project(self.home, "Library", "Library", "Library", [])
        config.save(config.ProjectConfig(root=library, app_project="SequenceTree"))
        self.assertTrue(plan.runs_as_tool(args.parse([]), library))


class Running(ToolTestCase):

    def setUp(self):
        super().setUp()
        config.save(config.ProjectConfig(root=self.root, app_target="Design", app_args="--open /x.json"))
        self.opened = []

        def build(build_dir, target):
            make_bundle(build_dir / (target + ".app"))

        patches = [
            mock.patch.object(cli.build, "build", side_effect=build),
            mock.patch.object(cli.subprocess, "run", side_effect=self.run_command),
            mock.patch.object(cli.appctl, "path_running", return_value=False),
        ]
        for patcher in patches:
            patcher.start()
            self.addCleanup(patcher.stop)

    def run_command(self, command, **options):
        if command[0] == "open":
            self.opened.append(command)
            return mock.Mock(returncode=0)
        if command[0] == "cmake":
            return mock.Mock(returncode=1, stdout="")
        return REAL_RUN(command, **options)

    def test_an_application_not_built_yet_is_built_then_opened_with_its_arguments(self):
        self.assertEqual(cli._run_tool(args.parse(["tool"]), self.root), 0)
        bundle = str(self.build_dir / "Design.app")
        self.assertEqual(self.opened, [["open", bundle, "--args", "--open", "/x.json"]])

    def test_no_build_opens_what_is_there(self):
        self.add_app("Design")
        cli._run_tool(args.parse(["tool", "--no-build"]), self.root)
        cli.build.build.assert_not_called()
        self.assertEqual(len(self.opened), 1)

    def test_no_build_with_nothing_built_is_an_error(self):
        with self.assertRaises(LoaderError):
            cli._run_tool(args.parse(["tool", "--no-build"]), self.root)

    def test_keep_open_protects_a_running_tool_with_or_without_a_build(self):
        self.add_app("Design")
        settings = config.find_by_name("SequenceTree")
        settings.app_keep_open = True
        config.save(settings)
        library = make_project(self.home, "Library", "Library", "Library", [])
        config.save(config.ProjectConfig(root=library, app_project="SequenceTree"))
        cli.appctl.path_running.return_value = True

        with mock.patch.object(cli, "_quit_standalone") as quit_app:
            for words, cwd in [(["tool", "SequenceTree", "--no-build", "--", "--open", "/y.json"], self.home),
                               ([], library)]:
                with self.subTest(words=words), mock.patch.object(Path, "cwd", return_value=cwd):
                    self.assertEqual(cli.main(words), 1)
            quit_app.assert_not_called()
        cli.build.build.assert_not_called()
        self.assertEqual(self.opened, [])

    def test_keep_open_still_launches_a_closed_tool(self):
        self.add_app("Design")
        config.save(config.ProjectConfig(root=self.root, app_target="Design", app_keep_open=True))
        with mock.patch.object(cli, "_quit_standalone") as quit_app:
            self.assertEqual(cli._run_tool(args.parse(["tool", "--no-build"]), self.root), 0)
            quit_app.assert_not_called()
        self.assertEqual(self.opened, [["open", str(self.build_dir / "Design.app")]])

    def test_a_copy_that_will_not_close_stops_the_run_before_building(self):
        self.add_app("Design")
        with mock.patch.object(cli, "_quit_standalone", return_value=False):
            with self.assertRaises(LoaderError):
                cli._run_tool(args.parse(["tool"]), self.root)
        cli.build.build.assert_not_called()


class Init(IsolatedTestCase):

    def test_init_in_a_project_with_nothing_to_run_records_it_and_succeeds(self):
        library = make_project(self.home, "Library", "Library", "Library", [])
        with mock.patch.object(Path, "cwd", return_value=library):
            self.assertEqual(cli.main(["init"]), 0)
        self.assertEqual(config.load(library).root, library)


if __name__ == "__main__":
    unittest.main()
