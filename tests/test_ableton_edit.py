"""Editing an Ableton Live set so the plugin in it loads the build: rewriting a saved identity and adding the device."""

import gzip
import unittest
import xml.etree.ElementTree as ET

from juceloader.daws import ableton
from juceloader.errors import LoaderError
from juceloader.project import PluginCodes

from support import IsolatedTestCase, make_live_set

OLD_CODES = (0x414E4F4E, 0x53543031)
NEW_CODES = (0x41524E56, 0x53543031)
NEW = PluginCodes(manufacturer=NEW_CODES[0], plugin=NEW_CODES[1])


def text_of(path):
    with gzip.open(path, "rb") as handle:
        return handle.read().decode("utf-8")


class RewritingASavedIdentity(IsolatedTestCase):

    def edit(self, plugins):
        live_set = make_live_set(self.home / "Dev.als", plugins)
        message = ableton.Ableton().install_plugin(live_set, "SequenceTree", NEW, "vst3")
        return live_set, message

    def test_a_device_saved_under_other_codes_loads_the_build_afterwards(self):
        live_set, message = self.edit([("Vst3PluginInfo", "SequenceTree", OLD_CODES)])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW)
        self.assertEqual(holding.loadable, {"vst3"})
        self.assertEqual(holding.stale, {})
        self.assertIn("updated 1", message)

    def test_every_stale_device_is_rewritten_and_a_good_one_is_left_alone(self):
        live_set, message = self.edit([
            ("Vst3PluginInfo", "SequenceTree", OLD_CODES),
            ("Vst3PluginInfo", "SequenceTree", NEW_CODES),
            ("Vst3PluginInfo", "SequenceTree", OLD_CODES),
        ])
        self.assertIn("updated 2", message)
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW).stale, {})
        self.assertNotIn(str(ableton._signed(OLD_CODES[0])), text_of(live_set))

    def test_other_plugins_keep_their_identity(self):
        live_set, message = self.edit([
            ("Vst3PluginInfo", "SequenceTree", OLD_CODES),
            ("Vst3PluginInfo", "Serum", OLD_CODES),
        ])
        self.assertEqual(ableton.plugin_formats_in_session(live_set, "Serum", NEW).stale, {"vst3": PluginCodes(*OLD_CODES)})

    def test_the_browser_id_follows_the_class_id(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree", OLD_CODES)])
        old_guid = ableton._guid((*ableton.JUCE_CLASS_ID_WORDS, *OLD_CODES))
        text = text_of(live_set).replace("<PluginDevice Id=\"0\">", f'<PluginDevice Id="0"><BranchDeviceId Value="device:vst3:instr:{old_guid}" />')
        with gzip.open(live_set, "wb") as handle:
            handle.write(text.encode("utf-8"))
        ableton.Ableton().install_plugin(live_set, "SequenceTree", NEW, "vst3")
        edited = text_of(live_set)
        self.assertNotIn(old_guid, edited)
        self.assertIn("device:vst3:instr:" + ableton._guid((*ableton.JUCE_CLASS_ID_WORDS, *NEW_CODES)), edited)

    def test_only_the_identity_changes(self):
        live_set = make_live_set(self.home / "Dev.als", [("Vst3PluginInfo", "SequenceTree", OLD_CODES)])
        before = text_of(live_set).split("\n")
        ableton.Ableton().install_plugin(live_set, "SequenceTree", NEW, "vst3")
        after = text_of(live_set).split("\n")
        self.assertEqual(len(before), len(after))
        self.assertEqual(len(text_of(live_set)), len(text_of(live_set).replace(str(ableton._signed(NEW_CODES[0])), "")) + len(str(ableton._signed(NEW_CODES[0]))))


class AddingTheDevice(IsolatedTestCase):

    def install(self, plugins):
        live_set = make_live_set(self.home / "Dev.als", plugins)
        message = ableton.Ableton().install_plugin(live_set, "SequenceTree", NEW, "vst3")
        return live_set, message

    def test_a_set_without_the_plugin_gets_a_loadable_device(self):
        live_set, message = self.install([("Vst3PluginInfo", "Serum")])
        holding = ableton.plugin_formats_in_session(live_set, "SequenceTree", NEW)
        self.assertEqual(holding.loadable, {"vst3"})
        self.assertIn("added", message)

    def test_the_new_set_is_still_well_formed_and_has_no_placeholders_left(self):
        live_set, message = self.install([])
        text = text_of(live_set)
        ET.fromstring(text.encode("utf-8"))
        self.assertNotIn("@", text)

    def test_the_new_device_is_the_first_in_the_first_midi_track(self):
        live_set, message = self.install([("Vst3PluginInfo", "Serum")])
        root = ET.fromstring(text_of(live_set).encode("utf-8"))
        first = root.find(".//MidiTrack/DeviceChain/Devices")[0]
        self.assertEqual(first.find(".//Vst3PluginInfo/Name").attrib["Value"], "SequenceTree")

    def test_the_pointee_counter_moves_past_the_ids_the_device_took(self):
        live_set, message = self.install([])
        text = text_of(live_set)
        counter = int(ableton.NEXT_POINTEE_ID.search(text).group(1))
        taken = [int(n) for n in __import__("re").findall(r'(?:AutomationTarget|ModulationTarget|Pointee) Id="(\d+)"', text)]
        self.assertEqual(min(taken), 100)
        self.assertEqual(counter, max(taken) + 1)

    def test_the_device_takes_an_id_not_used_by_its_neighbours(self):
        text = (
            "<Ableton><LiveSet><NextPointeeId Value=\"5\" /><Tracks><MidiTrack Id=\"0\">\n"
            "\t<DeviceChain>\n\t\t<Devices>\n\t\t\t<DrumGroupDevice Id=\"3\">\n\t\t\t</DrumGroupDevice>\n\t\t</Devices>\n\t</DeviceChain>\n"
            "</MidiTrack></Tracks></LiveSet></Ableton>"
        )
        added = ableton.add_vst3(text, "SequenceTree", NEW)
        self.assertIn('<PluginDevice Id="4">', added)
        ET.fromstring(added.encode("utf-8"))

    def test_an_empty_device_chain_is_filled(self):
        text = "<Ableton><LiveSet><NextPointeeId Value=\"5\" /><Tracks><MidiTrack Id=\"0\"><DeviceChain><Devices /></DeviceChain></MidiTrack></Tracks></LiveSet></Ableton>"
        added = ableton.add_vst3(text, "SequenceTree", NEW)
        root = ET.fromstring(added.encode("utf-8"))
        self.assertEqual(len(root.find(".//MidiTrack/DeviceChain/Devices")), 1)

    def test_a_name_with_a_quote_stays_well_formed(self):
        text = "<Ableton><LiveSet><NextPointeeId Value=\"5\" /><Tracks><MidiTrack Id=\"0\"><DeviceChain><Devices /></DeviceChain></MidiTrack></Tracks></LiveSet></Ableton>"
        added = ableton.add_vst3(text, 'Kit "Cat" & Co', NEW)
        root = ET.fromstring(added.encode("utf-8"))
        self.assertEqual(root.find(".//Vst3PluginInfo/Name").attrib["Value"], 'Kit "Cat" & Co')

    def test_a_set_with_no_midi_track_is_an_error_that_leaves_it_alone(self):
        live_set = self.home / "Audio.als"
        with gzip.open(live_set, "wb") as handle:
            handle.write(b'<Ableton><LiveSet><NextPointeeId Value="5" /><Tracks><AudioTrack Id="0" /></Tracks></LiveSet></Ableton>')
        with self.assertRaises(LoaderError):
            ableton.Ableton().install_plugin(live_set, "SequenceTree", NEW, "vst3")
        self.assertIn("AudioTrack", text_of(live_set))

    def test_without_the_builds_codes_nothing_is_changed(self):
        live_set = make_live_set(self.home / "Dev.als", [])
        before = live_set.read_bytes()
        with self.assertRaises(LoaderError):
            ableton.Ableton().install_plugin(live_set, "SequenceTree", None, "vst3")
        self.assertEqual(live_set.read_bytes(), before)

    def test_a_format_that_cannot_be_edited_is_refused(self):
        live_set = make_live_set(self.home / "Dev.als", [])
        with self.assertRaises(LoaderError):
            ableton.Ableton().install_plugin(live_set, "SequenceTree", NEW, "au")


if __name__ == "__main__":
    unittest.main()
