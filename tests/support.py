"""Fixtures shared by the tests: a fake JUCE project on disk and isolated config and state folders."""

import gzip
import os
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock


def make_bundle(path):
    """Create an empty macOS bundle folder, the shape JUCE gives a built plugin or app."""
    (path / "Contents").mkdir(parents=True)


def make_project(parent, folder, target, product, formats, build_folder="cmake-build-debug", config="Debug"):
    """Create a git repository holding a configured build folder with JUCE artefacts for the given formats."""
    root = parent / folder
    build_dir = root / build_folder
    build_dir.mkdir(parents=True)
    (build_dir / "CMakeCache.txt").write_text("CMAKE_BUILD_TYPE:STRING=" + config + "\n")
    artefacts = build_dir / (target + "_artefacts")
    (artefacts / "JuceLibraryCode" / (target + "_VST3")).mkdir(parents=True)
    layout = {
        "vst3": ("VST3", ".vst3"),
        "au": ("AU", ".component"),
        "standalone": ("Standalone", ".app"),
    }
    for name in formats:
        folder_name, extension = layout[name]
        make_bundle(artefacts / config / folder_name / (product + extension))
    subprocess.run(["git", "init", "-q", str(root)], check=True)
    return root


def make_live_set(path, plugins):
    """Write a gzipped Ableton Live set whose devices are the given (info tag, plugin name) pairs."""
    devices = []
    for tag, name in plugins:
        name_tag = "PlugName" if tag == "VstPluginInfo" else "Name"
        devices.append(
            "<PluginDevice Id=\"0\"><PluginDesc><" + tag + " Id=\"0\">"
            "<Preset><Vst3Preset Id=\"0\"><Name Value=\"\" /></Vst3Preset></Preset>"
            "<" + name_tag + " Value=\"" + name + "\" />"
            "</" + tag + "></PluginDesc></PluginDevice>"
        )
    document = (
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
        "<Ableton><LiveSet><Tracks><MidiTrack Id=\"0\"><DeviceChain><Devices>"
        + "".join(devices)
        + "</Devices></DeviceChain></MidiTrack></Tracks></LiveSet></Ableton>"
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    with gzip.open(path, "wb") as handle:
        handle.write(document.encode("utf-8"))
    return path


class IsolatedTestCase(unittest.TestCase):
    """A test case whose config and state folders live in a fresh temporary folder."""

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.home = Path(self.temp.name).resolve()
        environment = {
            "JUCELOADER_CONFIG_HOME": str(self.home / "config"),
            "JUCELOADER_STATE_HOME": str(self.home / "state"),
        }
        patcher = mock.patch.dict(os.environ, environment)
        patcher.start()
        self.addCleanup(patcher.stop)
