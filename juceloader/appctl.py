"""Quitting macOS applications: ask politely, answer a save dialog with Don't Save, and wait until the app is gone."""

import subprocess
import time
from dataclasses import dataclass
from typing import Callable, Optional

DONT_SAVE_BUTTONS = ("Don't Save", "Don’t Save", "Discard", "Delete", "Close Without Saving", "No")

PRESS_BUTTON_SCRIPT = """\
on pressFirst(scope, names)
    tell application "System Events"
        repeat with n in names
            try
                click (first button of scope whose name is (n as text))
                return true
            end try
        end repeat
    end tell
    return false
end pressFirst

tell application id "{bundle_id}" to activate
delay 0.5
set names to {{{names}}}
set pressed to false
tell application "System Events" to tell (first process whose bundle identifier is "{bundle_id}")
    repeat with w in windows
        if my pressFirst(w, names) then
            set pressed to true
            exit repeat
        end if
        try
            if my pressFirst(sheet 1 of w, names) then
                set pressed to true
                exit repeat
            end if
        end try
    end repeat
    if not pressed then keystroke "{key}"{modifier}
end tell
if pressed then return "clicked"
return "typed"
"""


@dataclass(frozen=True)
class Pacing:
    """How long a quit waits before answering a save dialog, how often it tries again, and how often it looks."""

    grace: float = 2.0
    retry: float = 3.0
    attempts: int = 3
    poll: float = 0.25


def bundle_running(bundle_id: str) -> bool:
    """Whether an application with this bundle id is running, whichever edition or version it is."""
    result = subprocess.run(["lsappinfo", "find", f"bundleid={bundle_id}"], capture_output=True, text=True, check=False)
    return bool(result.stdout.strip())


def path_running(app_path: str) -> bool:
    """Whether the executable of the app bundle at this path is running."""
    result = subprocess.run(["pgrep", "-f", f"{app_path}/Contents/MacOS/"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False)
    return result.returncode == 0


def request_quit(application: str) -> None:
    """Ask an application, named as AppleScript names it, to quit; returns at once, whatever the application then does."""
    subprocess.run(
        ["osascript", "-e", "ignoring application responses", "-e", f"tell {application} to quit", "-e", "end ignoring"],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=False,
    )


def press_dont_save(bundle_id: str, key: str = "d", command: bool = True) -> str:
    """Answer the save dialog of the application with this bundle id: click a Don't Save style button, else type its shortcut.

    Returns "clicked" or "typed", or "" when macOS did not let the script control the application's windows.
    """
    names = ", ".join(f'"{name}"' for name in DONT_SAVE_BUTTONS)
    script = PRESS_BUTTON_SCRIPT.format(bundle_id=bundle_id, names=names, key=key, modifier=" using {command down}" if command else "")
    try:
        result = subprocess.run(["osascript", "-e", script], capture_output=True, text=True, timeout=20, check=False)
    except subprocess.TimeoutExpired:
        return ""
    return result.stdout.strip()


def wait_for_quit(is_running: Callable[[], bool], dismiss: Optional[Callable[[], None]], timeout: float, pacing: Pacing = Pacing()) -> bool:
    """Wait until is_running turns false, calling dismiss after the grace period and again at each retry; False if it is still running at timeout."""
    start = time.time()
    attempts = 0
    next_attempt = start + pacing.grace
    while time.time() - start < timeout:
        time.sleep(pacing.poll)
        if not is_running():
            return True
        if dismiss is not None and attempts < pacing.attempts and time.time() >= next_attempt:
            dismiss()
            attempts += 1
            next_attempt = time.time() + pacing.retry
    return not is_running()
