"""Talking to a plugin's test port: the framing JUCE's InterprocessConnection uses, finding the port a live instance wrote, and one request."""

import json
import os
import socket
import struct
import threading
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from juceloader import testport
from juceloader.errors import LoaderError


def write_port_file(directory, name, plugin, pid, port):
    path = Path(directory) / name
    path.write_text(json.dumps({"plugin": plugin, "pid": pid, "port": port}))
    return path


class Framing(unittest.TestCase):

    def test_encode_puts_magic_and_size_little_endian_before_the_json(self):
        data = testport.encode({"command": "status"})
        magic, size = struct.unpack("<II", data[:8])
        self.assertEqual(magic, 0xF2B49E2C)
        self.assertEqual(size, len(data) - 8)
        self.assertEqual(json.loads(data[8:].decode("utf-8")), {"command": "status"})

    def test_decode_reads_back_what_encode_wrote(self):
        self.assertEqual(testport.decode(testport.encode({"ok": True, "n": 3})), {"ok": True, "n": 3})

    def test_decode_refuses_a_wrong_magic_number(self):
        body = b'{"ok": true}'
        with self.assertRaises(testport.TestPortError):
            testport.decode(struct.pack("<II", 0x12345678, len(body)) + body)

    def test_decode_refuses_a_size_that_does_not_match(self):
        body = b'{"ok": true}'
        with self.assertRaises(testport.TestPortError):
            testport.decode(struct.pack("<II", testport.MAGIC, len(body) + 4) + body)

    def test_decode_refuses_a_short_header_and_a_body_that_is_not_an_object(self):
        with self.assertRaises(testport.TestPortError):
            testport.decode(b"\x2c\x9e")
        body = b"[1, 2]"
        with self.assertRaises(testport.TestPortError):
            testport.decode(struct.pack("<II", testport.MAGIC, len(body)) + body)

    def test_the_error_is_a_loader_error(self):
        self.assertTrue(issubclass(testport.TestPortError, LoaderError))


class FindingPorts(unittest.TestCase):

    def test_only_files_of_the_named_plugin_whose_process_is_alive(self):
        with TemporaryDirectory() as folder:
            write_port_file(folder, "SequenceTree-10-1.json", "SequenceTree", 10, 5001)
            write_port_file(folder, "SequenceTree-11-1.json", "SequenceTree", 11, 5002)
            write_port_file(folder, "KitCat-10-1.json", "KitCat", 10, 5003)
            found = testport.find_ports("SequenceTree", Path(folder), alive=lambda pid: pid == 10)
        self.assertEqual([(p.plugin, p.pid, p.port) for p in found], [("SequenceTree", 10, 5001)])

    def test_newest_file_first(self):
        with TemporaryDirectory() as folder:
            older = write_port_file(folder, "P-1-1.json", "P", 1, 6001)
            newer = write_port_file(folder, "P-1-2.json", "P", 1, 6002)
            os.utime(older, (1000, 1000))
            os.utime(newer, (2000, 2000))
            found = testport.find_ports("P", Path(folder), alive=lambda pid: True)
        self.assertEqual([p.port for p in found], [6002, 6001])

    def test_malformed_files_and_a_missing_folder_are_skipped(self):
        with TemporaryDirectory() as folder:
            (Path(folder) / "P-1-1.json").write_text("{not json")
            (Path(folder) / "P-1-2.json").write_text(json.dumps({"plugin": "P", "pid": 1}))
            self.assertEqual(testport.find_ports("P", Path(folder), alive=lambda pid: True), [])
            self.assertEqual(testport.find_ports("P", Path(folder) / "absent", alive=lambda pid: True), [])

    def test_wait_for_port_returns_none_after_the_timeout(self):
        with TemporaryDirectory() as folder:
            self.assertIsNone(testport.wait_for_port("P", 0.2, poll=0.05, directory=Path(folder), alive=lambda pid: True))

    def test_wait_for_port_returns_the_newest_port(self):
        with TemporaryDirectory() as folder:
            write_port_file(folder, "P-1-1.json", "P", 1, 7001)
            found = testport.wait_for_port("P", 1.0, poll=0.05, directory=Path(folder), alive=lambda pid: True)
        self.assertEqual(found.port, 7001)

    def test_pid_alive_for_this_process_and_not_for_an_unused_pid(self):
        self.assertTrue(testport.pid_alive(os.getpid()))
        self.assertFalse(testport.pid_alive(2 ** 22 + 7))


def serve_once(reply):
    """Accept one connection on a free local port, read one framed message, answer with `reply`, and return (port, received list)."""
    listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    listener.bind(("127.0.0.1", 0))
    listener.listen(1)
    received = []

    def run():
        connection, _ = listener.accept()
        with connection:
            header = connection.recv(8, socket.MSG_WAITALL)
            _, size = struct.unpack("<II", header)
            body = connection.recv(size, socket.MSG_WAITALL)
            received.append(testport.decode(header + body))
            connection.sendall(testport.encode(reply))
        listener.close()

    threading.Thread(target=run, daemon=True).start()
    return listener.getsockname()[1], received


class Requests(unittest.TestCase):

    def test_request_sends_the_payload_and_returns_the_reply(self):
        port, received = serve_once({"ok": True, "playing": False})
        reply = testport.request(port, {"command": "status"})
        self.assertEqual(reply, {"ok": True, "playing": False})
        self.assertEqual(received, [{"command": "status"}])

    def test_a_reply_that_is_not_ok_raises_its_error(self):
        port, _ = serve_once({"ok": False, "error": "unknown command"})
        with self.assertRaises(testport.TestPortError) as caught:
            testport.request(port, {"command": "nonsense"})
        self.assertIn("unknown command", str(caught.exception))

    def test_set_state_sends_the_bytes_as_base64_and_get_state_decodes_them(self):
        port, received = serve_once({"ok": True, "playing": False})
        testport.set_state(port, b"\x00\xffpatch")
        self.assertEqual(received, [{"command": "setState", "state": "AP9wYXRjaA=="}])
        port, received = serve_once({"ok": True, "state": "AP9wYXRjaA=="})
        self.assertEqual(testport.get_state(port), b"\x00\xffpatch")
        self.assertEqual(received, [{"command": "getState"}])

    def test_a_get_state_reply_without_base64_state_raises(self):
        for reply in ({"ok": True}, {"ok": True, "state": "not base64!"}):
            port, _ = serve_once(reply)
            with self.assertRaises(testport.TestPortError):
                testport.get_state(port)

    def test_a_closed_port_raises(self):
        listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        listener.bind(("127.0.0.1", 0))
        port = listener.getsockname()[1]
        listener.close()
        with self.assertRaises(testport.TestPortError):
            testport.request(port, {"command": "status"}, timeout=1.0)


if __name__ == "__main__":
    unittest.main()
