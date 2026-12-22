"""How the words after run-plugin become a request."""

import unittest

from juceloader import args
from juceloader.errors import LoaderError, UsageError


class RunWords(unittest.TestCase):

    def test_no_words_is_a_run_with_everything_left_to_deduce(self):
        request = args.parse([])
        self.assertEqual(request.command, "run")
        self.assertIsNone(request.project)
        self.assertIsNone(request.daw)
        self.assertIsNone(request.format)
        self.assertIsNone(request.build_config)
        self.assertTrue(request.build)

    def test_words_are_recognised_in_any_order_and_any_case(self):
        for words in (["Ableton", "sequenceTree", "vst"], ["vst3", "ableton", "SequenceTree"], ["sequencetree", "VST3", "live"]):
            request = args.parse(words)
            self.assertEqual(request.command, "run")
            self.assertEqual(request.daw, "ableton")
            self.assertEqual(request.format, "vst3")
            self.assertEqual(request.project.lower(), "sequencetree")

    def test_format_aliases(self):
        self.assertEqual(args.parse(["vst"]).format, "vst3")
        self.assertEqual(args.parse(["au"]).format, "au")
        self.assertEqual(args.parse(["component"]).format, "au")
        self.assertEqual(args.parse(["standalone"]).format, "standalone")
        self.assertEqual(args.parse(["app"]).format, "standalone")

    def test_build_configuration_words(self):
        self.assertEqual(args.parse(["release"]).build_config, "release")
        self.assertEqual(args.parse(["debug", "kitcat"]).build_config, "debug")

    def test_no_build_flag(self):
        self.assertFalse(args.parse(["--no-build"]).build)

    def test_a_second_unrecognised_word_is_a_usage_error(self):
        with self.assertRaises(UsageError):
            args.parse(["sequencetree", "kitcat"])

    def test_two_formats_is_a_usage_error(self):
        with self.assertRaises(UsageError):
            args.parse(["vst3", "au"])

    def test_unknown_flag_is_a_usage_error(self):
        with self.assertRaises(UsageError):
            args.parse(["--frobnicate"])

    def test_usage_error_is_a_loader_error(self):
        self.assertTrue(issubclass(UsageError, LoaderError))


class Commands(unittest.TestCase):

    def test_help_with_and_without_topic(self):
        self.assertEqual(args.parse(["help"]).command, "help")
        self.assertIsNone(args.parse(["help"]).topic)
        self.assertEqual(args.parse(["help", "init"]).topic, "init")
        self.assertEqual(args.parse(["--help"]).command, "help")
        self.assertEqual(args.parse(["-h"]).command, "help")

    def test_show_takes_the_same_words_as_run(self):
        request = args.parse(["show", "au", "kitcat"])
        self.assertEqual(request.command, "show")
        self.assertEqual(request.format, "au")
        self.assertEqual(request.project, "kitcat")

    def test_init_options(self):
        request = args.parse(["init", "--set", "Dev.als", "--daw", "live", "--format", "vst", "--build-dir", "out"])
        self.assertEqual(request.command, "init")
        self.assertEqual(request.set_path, "Dev.als")
        self.assertEqual(request.daw, "ableton")
        self.assertEqual(request.format, "vst3")
        self.assertEqual(request.build_dir, "out")

    def test_init_rejects_an_unknown_daw(self):
        with self.assertRaises(UsageError):
            args.parse(["init", "--daw", "garageband"])

    def test_set_takes_a_file_and_an_optional_project(self):
        request = args.parse(["set", "Dev.als"])
        self.assertEqual(request.command, "set")
        self.assertEqual(request.set_path, "Dev.als")
        self.assertIsNone(request.project)
        self.assertEqual(args.parse(["set", "Dev.als", "kitcat"]).project, "kitcat")

    def test_set_restore_is_just_a_file_name_now(self):
        request = args.parse(["set", "restore"])
        self.assertEqual(request.command, "set")
        self.assertEqual(request.set_path, "restore")

    def test_set_none_clears_the_dev_set(self):
        self.assertEqual(args.parse(["set", "none"]).set_path, "")

    def test_set_without_a_file_is_a_usage_error(self):
        with self.assertRaises(UsageError):
            args.parse(["set"])

    def test_quit_with_no_word_means_every_daw(self):
        request = args.parse(["quit"])
        self.assertEqual(request.command, "quit")
        self.assertIsNone(request.daw)

    def test_quit_takes_one_daw_in_any_case(self):
        self.assertEqual(args.parse(["quit", "Live"]).daw, "ableton")

    def test_quit_rejects_an_unknown_daw_and_extra_words(self):
        with self.assertRaises(UsageError):
            args.parse(["quit", "garageband"])
        with self.assertRaises(UsageError):
            args.parse(["quit", "live", "ableton"])


class TestWords(unittest.TestCase):

    def test_test_alone_is_a_test_with_everything_left_to_deduce(self):
        request = args.parse(["test"])
        self.assertEqual(request.command, "test")
        self.assertIsNone(request.scenario)
        self.assertIsNone(request.seconds)
        self.assertIsNone(request.save_state)
        self.assertTrue(request.build)

    def test_test_takes_the_run_words_in_any_order(self):
        request = args.parse(["test", "Live", "sequenceTree", "vst3", "release", "--no-build"])
        self.assertEqual(request.command, "test")
        self.assertEqual(request.daw, "ableton")
        self.assertEqual(request.project, "sequenceTree")
        self.assertEqual(request.format, "vst3")
        self.assertEqual(request.build_config, "release")
        self.assertFalse(request.build)

    def test_a_json_word_is_the_scenario(self):
        self.assertEqual(args.parse(["test", "cases/Two.JSON", "kitcat"]).scenario, "cases/Two.JSON")
        self.assertEqual(args.parse(["test", "kitcat", "cases/Two.JSON"]).project, "kitcat")

    def test_seconds_and_save_state_take_a_value(self):
        request = args.parse(["test", "--seconds", "2.5", "--save-state", "out.state"])
        self.assertEqual(request.seconds, 2.5)
        self.assertEqual(request.save_state, "out.state")

    def test_bad_test_words_are_usage_errors(self):
        for words in (["test", "a.json", "b.json"], ["test", "--seconds"], ["test", "--seconds", "0"],
                      ["test", "--seconds", "two"], ["test", "--save-state"], ["test", "--loud"]):
            with self.subTest(words=words):
                with self.assertRaises(UsageError):
                    args.parse(words)

    def test_a_plain_run_still_has_no_scenario(self):
        self.assertIsNone(args.parse(["kitcat"]).scenario)


class InitTestFlags(unittest.TestCase):

    def test_init_takes_the_test_settings(self):
        request = args.parse(["init", "--play-note", "36", "--stop-note", "37", "--remote-port", "IAC Driver Bus 1",
                              "--probe-port", "IAC Driver Bus 2", "--output-port", "Kit-Cat"])
        self.assertEqual(request.command, "init")
        self.assertEqual(request.play_note, 36)
        self.assertEqual(request.stop_note, 37)
        self.assertEqual(request.remote_port, "IAC Driver Bus 1")
        self.assertEqual(request.probe_port, "IAC Driver Bus 2")
        self.assertEqual(request.output_port, "Kit-Cat")

    def test_init_refuses_a_note_outside_midi(self):
        for words in (["init", "--play-note", "128"], ["init", "--stop-note", "-1"], ["init", "--play-note", "C3"], ["init", "--probe-port"]):
            with self.subTest(words=words):
                with self.assertRaises(UsageError):
                    args.parse(words)


if __name__ == "__main__":
    unittest.main()
