"""Reading which formats of a plugin an Ableton Live set already holds."""

import unittest

from juceloader.daws import ableton

from support import IsolatedTestCase, make_live_set


class FormatsInSet(IsolatedTestCase):

    def test_a_vst3_instance(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree")])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "SequenceTree"), {"vst3"})

    def test_every_format_present_is_reported(self):
        live_set = make_live_set(self.home / "Dev.als", [
            ("Vst3PluginInfo", "Kit-Cat"),
            ("AuPluginInfo", "Kit-Cat"),
            ("VstPluginInfo", "Kit-Cat"),
        ])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "Kit-Cat"), {"vst3", "au", "vst"})

    def test_other_plugins_and_preset_names_do_not_count(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "Serum"), ("AuPluginInfo", "Kit-Cat")])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "SequenceTree"), set())

    def test_the_name_is_matched_ignoring_case(self):
        live_set = make_live_set(self.home / "Dev.als", [("AuPluginInfo", "SequenceTree")])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "sequencetree"), {"au"})

    def test_a_set_without_the_plugin(self):
        live_set = make_live_set(self.home / "Dev.als", [])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "SequenceTree"), set())


if __name__ == "__main__":
    unittest.main()
