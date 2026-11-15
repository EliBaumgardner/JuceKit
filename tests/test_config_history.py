"""The per-project settings run-plugin keeps outside the project, and its record of past launches."""

import unittest

from juceloader import config, history

from support import IsolatedTestCase, make_project


class ProjectSettings(IsolatedTestCase):

    def test_settings_are_written_outside_the_project_and_read_back(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        dev_set = self.home / "Sets" / "Kit-Cat Dev.als"
        saved = config.ProjectConfig(root=root, plugin_target="KitCat", plugin_name="Kit-Cat", format="vst3", daw="ableton", dev_set=dev_set)
        config.save(saved)
        written = [path for path in (self.home / "config").rglob("*") if path.is_file()]
        self.assertTrue(written)
        self.assertFalse([path for path in root.rglob("*") if "juceloader" in path.name.lower()])
        loaded = config.load(root)
        self.assertEqual(loaded.root, root)
        self.assertEqual(loaded.plugin_target, "KitCat")
        self.assertEqual(loaded.plugin_name, "Kit-Cat")
        self.assertEqual(loaded.format, "vst3")
        self.assertEqual(loaded.daw, "ableton")
        self.assertEqual(loaded.dev_set, dev_set)
        self.assertIsNone(loaded.build_dir)

    def test_a_project_never_initialised_has_no_settings(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        self.assertIsNone(config.load(root))

    def test_projects_are_found_by_a_loose_spelling_of_their_folder_name(self):
        kitcat = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        tree = make_project(self.home, "SequenceTree", "SequenceTree", "SequenceTree", ["vst3"])
        config.save(config.ProjectConfig(root=kitcat))
        config.save(config.ProjectConfig(root=tree))
        self.assertEqual(config.find_by_name("kitcat").root, kitcat)
        self.assertEqual(config.find_by_name("Sequence_Tree").root, tree)
        self.assertIsNone(config.find_by_name("nothing"))
        self.assertEqual({entry.root for entry in config.all_projects()}, {kitcat, tree})

    def test_saving_again_replaces_the_earlier_settings(self):
        root = make_project(self.home, "Kit-Cat", "KitCat", "Kit-Cat", ["vst3"])
        config.save(config.ProjectConfig(root=root, dev_set=self.home / "a.als"))
        config.save(config.ProjectConfig(root=root, dev_set=None))
        self.assertIsNone(config.load(root).dev_set)
        self.assertEqual(len(config.all_projects()), 1)


class Launches(IsolatedTestCase):

    def test_no_launches_means_no_favourite(self):
        self.assertIsNone(history.most_used_daw(self.home / "Kit-Cat"))

    def test_the_most_used_daw_for_that_project_wins(self):
        kitcat = self.home / "Kit-Cat"
        other = self.home / "Other"
        history.record(kitcat, "ableton", "vst3")
        history.record(kitcat, "ableton", "au")
        history.record(kitcat, "reaper", "vst3")
        history.record(other, "reaper", "vst3")
        history.record(other, "reaper", "vst3")
        history.record(other, "reaper", "vst3")
        self.assertEqual(history.most_used_daw(kitcat), "ableton")
        self.assertEqual(history.most_used_daw(other), "reaper")

    def test_a_tie_goes_to_the_most_recent(self):
        root = self.home / "Kit-Cat"
        history.record(root, "reaper", "vst3")
        history.record(root, "ableton", "vst3")
        self.assertEqual(history.most_used_daw(root), "ableton")

    def test_launches_are_kept_in_the_state_folder(self):
        history.record(self.home / "Kit-Cat", "ableton", "vst3")
        self.assertTrue([path for path in (self.home / "state").rglob("*") if path.is_file()])


if __name__ == "__main__":
    unittest.main()
