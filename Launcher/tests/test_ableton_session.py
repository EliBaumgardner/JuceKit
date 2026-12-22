"""Reading which formats of a plugin an Ableton Live set already holds."""

import unittest

from juceloader.daws import ableton
from juceloader.project import PluginCodes

from support import IsolatedTestCase, make_live_set

OLD_CODES = (0x414E4F4E, 0x53543031)
NEW_CODES = (0x41524E56, 0x53543031)
NEW_PLUGIN_CODES = PluginCodes(manufacturer=NEW_CODES[0], plugin=NEW_CODES[1])


class FormatsInSet(IsolatedTestCase):

    def test_a_vst3_instance(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree")])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "SequenceTree", None).loadable, {"vst3"})

    def test_every_format_present_is_reported(self):
        live_set = make_live_set(self.home / "Dev.als", [
            ("Vst3PluginInfo", "Kit-Cat"),
            ("AuPluginInfo", "Kit-Cat"),
            ("VstPluginInfo", "Kit-Cat"),
        ])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "Kit-Cat", None).loadable, {"vst3", "au", "vst"})

    def test_other_plugins_and_preset_names_do_not_count(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "Serum"), ("AuPluginInfo", "Kit-Cat")])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "SequenceTree", None).loadable, set())

    def test_the_name_is_matched_ignoring_case(self):
        live_set = make_live_set(self.home / "Dev.als", [("AuPluginInfo", "SequenceTree")])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "sequencetree", None).loadable, {"au"})

    def test_a_set_without_the_plugin(self):
        live_set = make_live_set(self.home / "Dev.als", [])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", None)
        self.assertEqual(holding.loadable, set())
        self.assertEqual(holding.stale, {})


class SavedIdentity(IsolatedTestCase):

    def test_a_device_saved_with_the_builds_codes_will_load(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree", NEW_CODES)])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW_PLUGIN_CODES)
        self.assertEqual(holding.loadable, {"vst3"})
        self.assertEqual(holding.stale, {})

    def test_a_device_saved_with_another_manufacturer_code_is_stale(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree", OLD_CODES)])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW_PLUGIN_CODES)
        self.assertEqual(holding.loadable, set())
        self.assertEqual(holding.stale, {"vst3": PluginCodes(manufacturer=OLD_CODES[0], plugin=OLD_CODES[1])})
        self.assertEqual(holding.expected, NEW_PLUGIN_CODES)

    def test_a_device_saved_with_another_plugin_code_is_stale(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree", (NEW_CODES[0], 0x53543032))])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW_PLUGIN_CODES)
        self.assertEqual(holding.loadable, set())
        self.assertEqual(list(holding.stale), ["vst3"])

    def test_a_stale_instance_is_still_reported_beside_a_loadable_one(self):
        live_set = make_live_set(self.home / "Dev.als", [
            ("Vst3PluginInfo", "SequenceTree", OLD_CODES),
            ("Vst3PluginInfo", "SequenceTree", NEW_CODES),
        ])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW_PLUGIN_CODES)
        self.assertEqual(holding.loadable, {"vst3"})
        self.assertEqual(list(holding.stale), ["vst3"])

    def test_without_the_builds_codes_the_name_alone_decides(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree", OLD_CODES)])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", None)
        self.assertEqual(holding.loadable, {"vst3"})
        self.assertEqual(holding.stale, {})

    def test_a_device_with_no_saved_class_id_is_matched_by_name(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree")])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW_PLUGIN_CODES)
        self.assertEqual(holding.loadable, {"vst3"})

    def test_an_audio_unit_is_matched_by_name_only(self):
        live_set = make_live_set(self.home / "Dev.als", [("AuPluginInfo", "SequenceTree")])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW_PLUGIN_CODES)
        self.assertEqual(holding.loadable, {"au"})


if __name__ == "__main__":
    unittest.main()
