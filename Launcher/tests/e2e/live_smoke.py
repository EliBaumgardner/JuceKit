#!/usr/bin/env python3
"""Open throwaway copies of a dev set in the real Ableton Live and check, from Live's own log, that the plugin loads.

Run from a JUCE project that run-plugin is set up for, with the plugin already built and installed:

    python3 /path/to/JuceKit/Launcher/tests/e2e/live_smoke.py [--set FILE]

Two copies of the project's dev set are made in a temporary folder, one with the plugin saved under
other codes and one with the plugin removed. Each is opened with `run-plugin --no-build`, which must
repair it, and Live's Log.txt is read for the plugin loading with the class id the build is configured
with. run-plugin waits for that itself; the log is read again here, so the check does not rest on
run-plugin's word. The project's real dev set, settings and launch record are never touched. Live is
closed after each case.
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO))

from juceloader import args as run_args, daws, plan, project
from juceloader.daws import ableton
from juceloader.errors import LoaderError
from juceloader.project import PluginCodes

STALE_MANUFACTURER = int.from_bytes(b"ANON", "big")


def close_live(adapter) -> str:
    """Quit Live as a user would; if a dialog keeps it open, end the process, which is safe because only a throwaway set is open."""
    if adapter.quit(30.0):
        return "closed Live"
    subprocess.run(["pkill", "-x", "Live"], check=False)
    time.sleep(2.0)
    return "ended Live (a dialog kept it open, so it did not quit by itself)"


def strip_plugin(text: str, plugin_name: str) -> str:
    """The set's text with every VST3 device named plugin_name removed."""
    def keep(match: re.Match) -> str:
        info = ableton.VST3_INFO_BLOCK.search(match.group(0))
        named = ableton.VST3_INFO_NAME.search(info.group(0)) if info else None
        return "" if named and named.group(1).lower() == plugin_name.lower() else match.group(0)

    return ableton.DEVICE_BLOCK.sub(keep, text)


def make_cases(source: Path, folder: Path, plugin_name: str, codes: PluginCodes) -> dict[str, Path]:
    """Write the two throwaway sets: the plugin saved under other codes, and the plugin absent."""
    if "vst3" not in ableton.plugin_formats_in_session(source, plugin_name, None).loadable:
        raise LoaderError(f"{source} holds no {plugin_name} (vst3) device to build the test sets from")
    text = ableton._read_set(source)
    stale, _ = ableton.retarget_vst3(text, plugin_name, PluginCodes(manufacturer=STALE_MANUFACTURER, plugin=codes.plugin))
    cases = {"stale identity": stale, "plugin missing": strip_plugin(text, plugin_name)}
    paths = {}
    for index, (label, body) in enumerate(cases.items()):
        path = folder / f"case{index}" / "smoke.als"
        path.parent.mkdir()
        ableton._write_set(path, body)
        paths[label] = path
    return paths


def run_case(label: str, session: Path, project_root: Path, plugin_name: str, codes: PluginCodes, environment: dict) -> bool:
    """Open one throwaway set through run-plugin, check Live's log for the plugin, close Live, and say what happened."""
    adapter = daws.get("ableton")
    subprocess.run([str(REPO / "bin" / "run-plugin"), "set", str(session)], cwd=project_root, env=environment, check=True, capture_output=True)
    before = ableton.live_log_sizes()
    started = subprocess.run([str(REPO / "bin" / "run-plugin"), "--no-build"], cwd=project_root, env=environment, capture_output=True, text=True)
    print(f"[{label}] run-plugin exited {started.returncode}")
    for line in started.stdout.splitlines()[-4:] + started.stderr.splitlines():
        print(f"    {line}")

    verdict = ableton.load_verdict(ableton.live_log_since(before), plugin_name, codes)
    if verdict is None:
        print(f"[{label}] FAIL Live's log says nothing about {plugin_name} loading (a dialog may be waiting in Live)")
    else:
        print(f"[{label}] {'PASS' if verdict.loaded else 'FAIL'} {verdict.text}")
    print(f"[{label}] {close_live(adapter)}")
    return started.returncode == 0 and verdict is not None and verdict.loaded


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--set", type=Path, help="a set holding the plugin to copy (default: the project's dev set)")
    options = parser.parse_args()

    resolved = plan.resolve(run_args.parse([]), Path.cwd())
    source = options.set or resolved.session
    if source is None:
        raise LoaderError("the project has no dev set; pass one with --set")
    codes = project.read_codes(resolved.build_dir, resolved.plugin_target)
    if codes is None:
        raise LoaderError(f"{resolved.build_dir} records no manufacturer and plugin codes")

    adapter = daws.get("ableton")
    if not adapter.quit(300.0):
        raise LoaderError("Live is open and was not closed; nothing was run")
    print(f"{resolved.plugin_name}: build codes {codes.text()}")

    with tempfile.TemporaryDirectory() as scratch:
        folder = Path(scratch)
        environment = dict(os.environ, JUCELOADER_CONFIG_HOME=str(folder / "config"), JUCELOADER_STATE_HOME=str(folder / "state"))
        project_root = resolved.root
        subprocess.run([str(REPO / "bin" / "run-plugin"), "init"], cwd=project_root, env=environment, check=True, capture_output=True)
        results = [
            run_case(label, path, project_root, resolved.plugin_name, codes, environment)
            for label, path in make_cases(source, folder, resolved.plugin_name, codes).items()
        ]
    print("all cases passed" if all(results) else "some cases failed")
    return 0 if all(results) else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except LoaderError as err:
        sys.stderr.write(f"live_smoke: {err}\n")
        sys.exit(1)
