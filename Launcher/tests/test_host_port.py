"""The launcher's test port client against JuceKit's real HostTestPort, served by the stand-in program JuceKit's own build makes.

JuceKit's ctest sets JUCEKIT_HOST_PORT_PROGRAM to that program; without it these tests are skipped.
"""

import os
import subprocess
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import mock

from juceloader import testport

PROGRAM = os.environ.get("JUCEKIT_HOST_PORT_PROGRAM")
PLUGIN = "HostPortProbe"
START_WAIT = 20.0
EXIT_WAIT = 20.0


@unittest.skipUnless(PROGRAM, "JUCEKIT_HOST_PORT_PROGRAM names no program")
class RealPort(unittest.TestCase):

    def setUp(self):
        folder = TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.state_home = Path(folder.name)
        environment = mock.patch.dict(os.environ, {"JUCELOADER_STATE_HOME": folder.name})
        environment.start()
        self.addCleanup(environment.stop)
        self.program = subprocess.Popen([PROGRAM], stdin=subprocess.PIPE)
        self.addCleanup(self.stop_program)
        self.port = testport.wait_for_port(PLUGIN, START_WAIT, poll=0.1)
        self.assertIsNotNone(self.port, "the program wrote no port file into the folder the launcher reads")

    def stop_program(self):
        if self.program.poll() is None:
            self.program.kill()
        self.program.wait()

    def test_status_reports_what_the_plugin_recorded(self):
        status = testport.status(self.port.port)
        self.assertEqual(status["plugin"], PLUGIN)
        self.assertEqual(status["sampleRate"], 48000.0)
        self.assertEqual(status["blockSize"], 256)
        self.assertEqual(status["lastBlockSize"], 256)
        self.assertEqual(status["blocks"], 1)
        self.assertEqual(status["bpm"], 120.0)
        self.assertIs(status["playing"], True)

    def test_a_state_that_is_set_is_the_state_read_back(self):
        state = bytes(range(256)) * 3
        self.assertEqual(testport.set_state(self.port.port, state)["plugin"], PLUGIN)
        self.assertEqual(testport.get_state(self.port.port), state)

    def test_an_unknown_command_is_refused_with_its_name(self):
        with self.assertRaises(testport.TestPortError) as caught:
            testport.request(self.port.port, {"command": "nonsense"})
        self.assertIn("nonsense", str(caught.exception))

    def test_the_port_file_is_this_process_and_goes_when_the_plugin_does(self):
        self.assertEqual(self.port.pid, self.program.pid)
        self.assertEqual(self.port.path.parent, self.state_home / "ports")
        self.program.stdin.close()
        self.assertEqual(self.program.wait(timeout=EXIT_WAIT), 0)
        self.assertFalse(self.port.path.exists())


if __name__ == "__main__":
    unittest.main()
