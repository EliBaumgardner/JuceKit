"""Report preprocessor conditions that test a JUCE macro JUCE has not been imported for.

JUCE defines JUCE_MAC, JUCE_WINDOWS and its other platform macros in its own headers, and only the
current platform's. A macro nobody defined counts as 0, so in a file without JUCE's headers
`#if JUCE_WINDOWS` is false on every platform and the compiler says nothing: the code is left out.
No compiler warning can tell that apart from a correct file, where JUCE_WINDOWS is undefined on a Mac.

A named module never carries macros, so `import App.Core;` does not help. A file that tests a JUCE_
macro therefore needs, above the test, one of:
  - an include or import of a header that is JUCE's or holds it (<juce_core/juce_core.h>,
    "JuceHeader.h", "JuceKit/JuceProcessor.h")
  - an include or import of a project header that passes one on: an imported header passes on what it
    includes and what it imports with `export import`, an included header everything it sees

The folders given are read as one tree, so a test finds the headers its imports name from Source.
"""

import argparse
import posixpath
from pathlib import Path, PurePosixPath
import re
import sys

from CheckLayers import HEADER_IMPORT, INCLUDE, SOURCE_SUFFIXES, discover_files, read_sources, resolve_include


CONDITION = re.compile(r'^[^\S\n]*#[^\S\n]*(?:if|ifdef|ifndef|elif|elifdef|elifndef)\b(.*)')
JUCE_MACRO = re.compile(r'\bJUCE_\w+')
JUCE_HEADERS = ("juce_", "JuceHeader.h", "JuceKit/JuceProcessor.h", "JuceKit/JuceInterface.h")


class MacroReach:
    def __init__(self, files, lines):
        self.files = files
        self.directives = {source: list(self.header_directives(source_lines)) for source, source_lines in lines.items()}

    @staticmethod
    def header_directives(source_lines):
        for line, line_number in source_lines:
            included = INCLUDE.match(line)
            match = included or HEADER_IMPORT.match(line)
            if match:
                quoted, angled = match.groups()
                yield line_number, quoted or angled, quoted is not None, included is not None, line.lstrip().startswith("export")

    def first_line(self, source):
        """The first line of a file that brings in JUCE's macros, or None."""
        for line_number, name, quoted, included, _ in self.directives[source]:
            if self.brings_juce(source, name, quoted, included, set()):
                return line_number
        return None

    def brings_juce(self, source, name, quoted, included, visited):
        if name.startswith(JUCE_HEADERS):
            return True
        target = resolve_include(name, quoted, posixpath.dirname(source), self.files)
        if target not in self.directives or (target, included) in visited:
            return False
        visited.add((target, included))
        return any(
            self.brings_juce(target, below, below_quoted, included and below_included, visited)
            for _, below, below_quoted, below_included, exported in self.directives[target]
            if included or below_included or exported
        )


def unset_conditions(files):
    lines = read_sources(files, sorted(path for path in files if PurePosixPath(path).suffix in SOURCE_SUFFIXES))
    reach = MacroReach(files, lines)
    for source, source_lines in lines.items():
        tests = [(line_number, macro) for line, line_number in source_lines
                 for condition in CONDITION.findall(line) for macro in JUCE_MACRO.findall(condition)]
        if not tests:
            continue
        first = reach.first_line(source)
        for line_number, macro in tests:
            if first is None or line_number < first:
                yield files[source], line_number, macro


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("folders", type=Path, nargs="+", help="the include roots to read")
    options = parser.parse_args()
    try:
        found = list(unset_conditions(discover_files(options.folders)))
    except (OSError, ValueError) as error:
        print(f"CheckConditions: {error}", file=sys.stderr)
        return 2

    for path, line_number, macro in found:
        print(f"{path}:{line_number}: tests {macro}, but nothing above it brings in JUCE's macros, so the condition is always false; import the header that holds JUCE")
    print(f"Conditions on a JUCE macro without JUCE: {len(found)}")
    return int(bool(found))


if __name__ == "__main__":
    sys.exit(main())
