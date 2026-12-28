"""Report direct dependencies between a project's source directories.

A dependency is an include of a project header, an import of a partition of the same module
(import :GraphState;), an import of another module (import App.Core;), which points at the folder
that module's files share, or an import of a project header as a header unit
(import "Libraries/Juce.h";), which counts as an include of that header. The roots in the layer
file are scanned as one tree, so a directory is named by its path under a root (Processor/Playback).
A primary interface's own re-exports (export import :Partition;) are the module's definition, not
dependencies.

A use is a dependency too, where no line of the file says so. A unit of a module sees more of the
module than it imports: an implementation unit (module App.Core;) receives every interface
partition, a partition receives what the partitions it imports import, and a forward declaration
(class Theme;) stands in for an import. So a file that names a class, struct, enum, union or
namespace another partition of its module declares, from another directory, depends on that
directory, and the first line that names it is reported as the site. A name two partitions declare
belongs to neither. A name written after a qualifier counts only when the qualifier is a namespace
its declaration stands in (KitUI::Theme): after any other it is a member of that class or the name
of another library (Identifiers::Theme, juce::Timer). A line that gives the name to something of its
own, a member or an enumerator (static const Identifier Theme; enum class Kind { Node, Arrow };),
does not use it.

No two directories may depend on each other, directly or through others. The rules are the
"layers" section of the project's JuceKit.json, or a file of their own given with --layers. They may
list ranks, an order in which a directory uses only directories on later rows; rules without ranks
check the cycles alone. Their external rules deny a top-level directory some library headers;
a file that includes or imports a project header is held to the library headers that header reaches,
so a header unit cannot carry a denied library into a directory. What a rule denies is a prefix of a
library header's name ("juce_gui_basics/", "JuceKit/JuceInterface.h"), of a library module's name
("JuceKit.Core") or of a qualified name ("KitUI::"), so a directory may use a library's module and
still be held to the names its rule allows ("KitUI::CanvasIdentifiers").

"confined" keeps calls to the directories that wrap them: each key is the text of a call, such as
".getProperty(", and its value lists the directories, with everything below them, that may make it.
Every other directory has to go through what those declare.

"testRoots" are the folders of the project's tests. They are scanned in the same tree, so a cycle
between test folders, or one that runs through a test folder, fails like any other. Their files may
use what a module exports only for tests and may make confined calls, since a test builds the
states the wrapped calls would refuse.

An implementation unit (module App.Core;) receives its module's interface, and with it every module
the interface units import, so importing one of those again in the .cpp is reported. Header units are
not: only a file's own import of a header brings in the header's macros.
"""

import argparse
from collections import defaultdict
import json
import os
from pathlib import Path, PurePosixPath
import posixpath
import re
import sys


SOURCE_SUFFIXES = {".h", ".cpp", ".cppm", ".mm"}
TOKENS = re.compile(
    r'(?P<comment>//[^\n]*|/\*[\s\S]*?(?:\*/|\Z))'
    r'|(?P<raw>R"(?P<delimiter>[^()\\\s]{0,16})\([\s\S]*?\)(?P=delimiter)")'
    r'|(?P<angle_prefix>\binclude(?:[^\S\n]|/\*[^\n]*?\*/)*)<[^>\n]+>'
    r'|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\''
)
INCLUDE = re.compile(r'^[^\S\n]*#[^\S\n]*include[^\S\n]*(?:"([^"\n]+)"|<([^>\n]+)>)')
HEADER_IMPORT = re.compile(r'^[^\S\n]*(?:export[^\S\n]+)?import[^\S\n]*(?:"([^"\n]+)"|<([^>\n]+)>)[^\S\n]*;')
MODULE = re.compile(r'^[^\S\n]*(export[^\S\n]+)?module[^\S\n]+([\w.]+)(?:[^\S\n]*:[^\S\n]*(\w+))?[^\S\n]*;')
IMPORT = re.compile(r'^[^\S\n]*(export[^\S\n]+)?import[^\S\n]+(?:([\w.]+)|:[^\S\n]*(\w+))[^\S\n]*;')
QUALIFIED_NAME = re.compile(r'(?<![\w:])(?:::)?([A-Za-z_]\w*::[A-Za-z_]\w*)')
OPENED_NAMESPACE = re.compile(r'\b(?:using\s+namespace|namespace\s+\w+\s*=)\s*(?:::)?([A-Za-z_]\w*)\s*;')
STRING = re.compile(r'"(?:[^"\\\n]|\\.)*"')
LIBRARY_HEADERS = "JuceKit/"
EXPORTED_NAME = re.compile(r'\bexport[^\S\n]+(?:class|struct|union|enum(?:[^\S\n]+class)?|using|namespace)[^\S\n]+(\w+)\b(?![^\S\n]*;)')
EXPORTED_VALUE = re.compile(r'^[^\S\n]*export[^\S\n]+(?!(?:module|import|class|struct|union|enum|using|namespace|template)\b)[^;{=(]*?(?<!\w)(\w+)[^\S\n]*[(=;{]')
TEMPLATE_ARGUMENTS = re.compile(r'<[^<>]*>')
DECLARED_TYPE = re.compile(r'^[^\S\n]*(?:export[^\S\n]+)?(?:class|struct|union|enum(?:[^\S\n]+(?:class|struct))?)[^\S\n]+(\w+)\b(?![^\S\n]*[;<])')
DECLARED_NAMESPACE = re.compile(r'^[^\S\n]*(?:export[^\S\n]+)?(?:inline[^\S\n]+)?namespace\b[^\S\n]*([\w:]*)')
QUALIFIER = re.compile(r'(\w+)[^\S\n]*::[^\S\n]*$')


def string_list(path, value, label):
    if not isinstance(value, list) or not all(isinstance(item, str) and item for item in value):
        raise ValueError(f"{path}: {label} must be an array of non-empty strings")
    return value


def load_layers(path):
    try:
        layers = json.loads(path.read_text(encoding="utf-8"))
    except (ValueError, RecursionError) as error:
        raise ValueError(f"{path}: {error}") from error

    if isinstance(layers, dict) and ({"modules", "layers"} & set(layers)):
        layers = layers.get("layers", {})
    if not isinstance(layers, dict):
        return load_ranks(path, layers), {}, {}, {}, [], []
    known = {"roots", "testRoots", "ranks", "external", "testOnly", "confined"}
    if set(layers) - known:
        raise ValueError(f"{path}: unknown keys {sorted(set(layers) - known)}")
    roots = string_list(path, layers.get("roots", []), "roots") if "roots" in layers else []
    test_roots = string_list(path, layers.get("testRoots", []), "testRoots")
    external = layers.get("external", {})
    testOnly = layers.get("testOnly", {})
    confined = layers.get("confined", {})
    if not isinstance(external, dict) or not isinstance(testOnly, dict):
        raise ValueError(f"{path}: external and testOnly must be objects keyed by top-level directory")
    if not isinstance(confined, dict) or not all(confined):
        raise ValueError(f"{path}: confined must be an object keyed by the text of a call")
    homes = {call: string_list(path, directories, f"confined {call}") for call, directories in confined.items()}
    rules = {}
    for layer, rule in external.items():
        if not isinstance(rule, dict) or set(rule) - {"deny", "allow"} or "deny" not in rule:
            raise ValueError(f"{path}: external rule for {layer!r} needs deny and may have allow")
        rules[layer] = {
            "deny": string_list(path, rule["deny"], f"external {layer} deny"),
            "allow": set(string_list(path, rule.get("allow", []), f"external {layer} allow")),
        }
    partitions = {layer: set(string_list(path, names, f"testOnly {layer}")) for layer, names in testOnly.items()}
    ranks = load_ranks(path, layers["ranks"]) if "ranks" in layers else None
    return ranks, rules, partitions, homes, roots, test_roots


def load_ranks(path, rows):
    if not isinstance(rows, list) or not rows:
        raise ValueError(f"{path}: expected a non-empty array of ranks")
    ranks = {}
    for rank, row in enumerate(rows):
        if not isinstance(row, list) or not row:
            raise ValueError(f"{path}: rank {rank + 1} must be a non-empty array")
        for name in row:
            if not isinstance(name, str) or not name or not name.isprintable():
                raise ValueError(f"{path}: invalid directory at rank {rank + 1}: {name!r}")
            parts = name.split("/")
            if name != "." and (any(part in {"", ".", ".."} for part in parts) or "\\" in name or ":" in name):
                raise ValueError(f"{path}: directory must use exact source-relative spelling: {name!r}")
            if name in ranks:
                raise ValueError(f"{path}: duplicate directory: {name}")
            ranks[name] = rank
    return ranks


def discover_files(roots):
    def raise_walk_error(error):
        raise error

    files = {}
    for root in roots:
        if not root.is_dir():
            raise ValueError(f"{root}: source directory does not exist or is not a directory")
        for directory, _, names in os.walk(root, onerror=raise_walk_error):
            for name in names:
                path = Path(directory) / name
                spelling = path.relative_to(root).as_posix()
                if path.is_file() and spelling in files and path.suffix in SOURCE_SUFFIXES:
                    raise ValueError(f"{path}: {spelling} is also {files[spelling]}")
                if path.is_file():
                    files[spelling] = path
                elif path.suffix in SOURCE_SUFFIXES:
                    raise ValueError(f"{path}: source file is unavailable or is not a regular file")
    return files


def logical_lines(source):
    lines = []
    line_numbers = []
    parts = []
    physical_lines = source.split("\n")
    for line_number, line in enumerate(physical_lines, 1):
        if not parts:
            line_numbers.append(line_number)
        if line.endswith("\\") and line_number < len(physical_lines):
            parts.append(line[:-1])
            continue
        parts.append(line)
        lines.append("".join(parts))
        parts.clear()
    return "\n".join(lines), line_numbers


def mask_token(match):
    token = match.group()
    if match.group("comment") is not None:
        return re.sub(r"[^\n]", " ", token)
    if match.group("raw") is not None:
        return re.sub(r"[^\n]", "x", token)
    prefix = match.group("angle_prefix")
    if prefix is not None:
        masked = re.sub(r"/\*.*?\*/", " ", prefix)
        return masked + token[len(prefix):]
    return token


def clean_lines(source):
    logical_source, line_numbers = logical_lines(source)
    clean_source = TOKENS.sub(mask_token, logical_source)
    return list(zip(clean_source.split("\n"), line_numbers))


def include_directives(lines):
    for line, line_number in lines:
        match = INCLUDE.match(line) or HEADER_IMPORT.match(line)
        if match:
            quoted, angled = match.groups()
            yield line_number, quoted or angled, quoted is not None


def module_declaration(lines):
    for line, _ in lines:
        match = MODULE.match(line)
        if match and match.group(2):
            return match.group(1) is not None, match.group(2), match.group(3)
    return None


def import_directives(lines):
    for line, line_number in lines:
        match = IMPORT.match(line)
        if match:
            exported, module, partition = match.groups()
            yield line_number, exported is not None, module, partition


def resolve_include(name, quoted, directory, files):
    candidates = [posixpath.normpath(name)]
    if quoted:
        candidates.insert(0, posixpath.normpath(posixpath.join(directory, name)))
    for candidate in candidates:
        if candidate in files:
            return candidate
    return None


def project_include_names(files, directories):
    prefixes = set()
    basenames = set()
    for directory in directories:
        prefixes.update(parent.as_posix() for parent in PurePosixPath(directory).parents)
        prefixes.add(directory)
    for path in files:
        basenames.add(posixpath.basename(path))
    prefixes.discard(".")
    return prefixes, basenames


def read_sources(files, sources):
    lines = {}
    for source in sources:
        path = files[source]
        try:
            lines[source] = clean_lines(path.read_text(encoding="utf-8-sig"))
        except UnicodeError as error:
            raise ValueError(f"{path}: {error}") from error
    return lines


def module_units(lines):
    units = {}
    primaries = {}
    partitions = {}
    for source, source_lines in lines.items():
        declaration = module_declaration(source_lines)
        if declaration is None:
            continue
        exported, module, partition = declaration
        units[source] = (exported, module, partition)
        if partition is not None:
            partitions[module, partition] = source
        elif exported:
            primaries[module] = source
    for module in {module for module, _ in partitions} - set(primaries):
        folders = [posixpath.dirname(source) or "." for (owner, _), source in partitions.items() if owner == module]
        primaries[module] = posixpath.normpath(posixpath.join(posixpath.commonpath(folders), module))
    return units, primaries, partitions


def import_sites(source, source_lines, units, primaries, partitions):
    unit = units.get(source)
    is_primary = unit is not None and unit[0] and unit[2] is None
    for line, exported, module, partition in import_directives(source_lines):
        if partition is not None:
            if is_primary and exported:
                continue
            owner = unit[1] if unit is not None else None
            target = partitions.get((owner, partition))
            yield line, target, f":{partition}"
        else:
            yield line, primaries.get(module), module


def scan_includes(files, ranks):
    sources = sorted(path for path in files if PurePosixPath(path).suffix in SOURCE_SUFFIXES)
    directories = {posixpath.dirname(path) or "." for path in sources}
    prefixes, basenames = project_include_names(files, directories | set(ranks or {}))
    internal = []
    external = []
    unresolved = []
    lines = read_sources(files, sources)
    units, primaries, partitions = module_units(lines)
    for source in sources:
        directory = posixpath.dirname(source) or "."
        for line, target, name in import_sites(source, lines[source], units, primaries, partitions):
            if target is None:
                if name.startswith(":") or any(name.startswith(prefix) for prefix in project_modules(primaries)):
                    unresolved.append({"source": source, "line": line, "target": name})
                else:
                    external.append({"source": source, "line": line, "target": name})
                continue
            internal.append({"source": source, "line": line, "target": target})
            directories.add(posixpath.dirname(target) or ".")
        for line, name, quoted in include_directives(lines[source]):
            target = resolve_include(name, quoted, directory, files)
            if target is not None:
                internal.append({"source": source, "line": line, "target": target})
                directories.add(posixpath.dirname(target) or ".")
                continue

            normalized = posixpath.normpath(name)
            top_level = normalized.split("/", 1)[0]
            local_prefix = posixpath.normpath(posixpath.join(directory, top_level))
            if (name.startswith(("./", "../"))
                    or top_level in prefixes
                    or ("/" not in name and name in basenames)
                    or (quoted and "/" in name and local_prefix in prefixes)):
                unresolved.append({"source": source, "line": line, "target": name})
            elif not quoted or name.startswith(LIBRARY_HEADERS):
                external.append({"source": source, "line": line, "target": name})
    return len(sources), directories, internal, external, unresolved, lines, units, partitions


def project_modules(primaries):
    return {name.split(".", 1)[0] + "." for name in primaries} | set(primaries)


def declared_names(source_lines):
    """The types and namespaces a file declares outside every class and function, with the namespaces it opens."""
    names = set()
    namespaces = set()
    blocks = []
    opens_namespace = False
    for line, _ in source_lines:
        code = STRING.sub('""', line)
        outside = all(blocks)
        namespace = DECLARED_NAMESPACE.match(code)
        declared = DECLARED_TYPE.match(code)
        if namespace and outside:
            opens_namespace = True
            parts = [part for part in namespace.group(1).split("::") if part]
            namespaces.update(parts)
            names.update(parts[-1:])
        elif declared and outside:
            names.add(declared.group(1))
        for character in code:
            if character == "{":
                blocks.append(opens_namespace)
                opens_namespace = False
            elif character == "}" and blocks:
                blocks.pop()
            elif character == ";":
                opens_namespace = False
    return names, namespaces


def partition_names(lines, partitions):
    """Each name exactly one partition of a module declares, with the file that declares it, and the namespaces each file opens."""
    owners = defaultdict(lambda: defaultdict(set))
    namespaces = {}
    for (module, _), source in partitions.items():
        names, namespaces[source] = declared_names(lines[source])
        for name in names:
            owners[module][name].add(source)
    homes = {module: {name: next(iter(sources)) for name, sources in names.items() if len(sources) == 1}
             for module, names in owners.items()}
    return homes, namespaces


def declares_its_own(code, match):
    """Whether the name at match is a member or enumerator the line declares, not the type of that name."""
    before = code[:match.start()].rstrip()[-1:]
    after = code[match.end():].lstrip()[:1]
    member = after in {";", "="} and before != "="
    enumerator = after in {",", "}"} and before in {"", "{", ","}
    return member or enumerator


def use_sites(lines, units, partitions, includes):
    """The first line of each module unit that names what a partition in another directory declares, where no import says so."""
    homes, namespaces = partition_names(lines, partitions)
    stated = {(site["source"], site["target"]) for site in includes}
    sites = []
    for source, (_, module, _) in sorted(units.items()):
        names = homes.get(module, {})
        if not names:
            continue
        pattern = re.compile(r"(?<![\w])(" + "|".join(sorted(map(re.escape, names))) + r")(?![\w])")
        found = set()
        for line, line_number in lines[source]:
            code = STRING.sub('""', line)
            for match in pattern.finditer(code):
                target = names[match.group(1)]
                qualifier = QUALIFIER.search(code[:match.start()])
                foreign = qualifier is not None and qualifier.group(1) not in namespaces[target]
                same_directory = posixpath.dirname(target) == posixpath.dirname(source)
                if foreign or same_directory or target in found or (source, target) in stated or declares_its_own(code, match):
                    continue
                found.add(target)
                sites.append({"source": source, "line": line_number, "target": target, "name": match.group(1)})
    return sites


def directory_edges(includes):
    edges = defaultdict(list)
    for site in includes:
        source = posixpath.dirname(site["source"]) or "."
        target = posixpath.dirname(site["target"]) or "."
        if source != target:
            edges[source, target].append(site)
    return edges


def finish_order(graph):
    order = []
    visited = set()
    for start in sorted(graph):
        if start in visited:
            continue
        visiting = [(start, iter(graph[start]))]
        visited.add(start)
        while visiting:
            node, neighbours = visiting[-1]
            neighbour = next(neighbours, None)
            if neighbour is None:
                order.append(node)
                visiting.pop()
            elif neighbour not in visited:
                visited.add(neighbour)
                visiting.append((neighbour, iter(graph[neighbour])))
    return order


def cyclic_groups(directories, edges):
    graph = {directory: [] for directory in directories}
    reverse = {directory: [] for directory in directories}
    for source, target in sorted(edges):
        graph[source].append(target)
        reverse[target].append(source)

    groups = []
    remaining = set(directories)
    for start in reversed(finish_order(graph)):
        if start not in remaining:
            continue
        component = []
        pending = [start]
        remaining.remove(start)
        while pending:
            node = pending.pop()
            component.append(node)
            for neighbour in reverse[node]:
                if neighbour in remaining:
                    remaining.remove(neighbour)
                    pending.append(neighbour)
        if len(component) > 1:
            groups.append(sorted(component))
    reports = []
    for group in sorted(groups):
        members = set(group)
        reports.append({
            "directories": group,
            "edges": [
                {"source": source, "target": target, "sites": edges[source, target]}
                for source in group
                for target in graph[source]
                if target in members
            ],
        })
    return reports


def rank_violations(ranks, edges):
    violations = []
    for (source, target), sites in edges.items():
        if source not in ranks or target not in ranks or ranks[source] < ranks[target]:
            continue
        kind = "upward"
        if ranks[source] == ranks[target]:
            kind = "peer"
        violations.extend({**site, "kind": kind} for site in sites)
    return sorted(violations, key=lambda site: (site["source"], site["line"], site["target"]))


def top_directory(path):
    return path.split("/", 1)[0]


def qualified_uses(lines, rules):
    for source, source_lines in lines.items():
        rule = rules.get(top_directory(source))
        if rule is None or not any("::" in prefix for prefix in rule["deny"]):
            continue
        for line, line_number in source_lines:
            code = STRING.sub('""', line)
            opened = [name + "::" for name in OPENED_NAMESPACE.findall(code)]
            for name in [*QUALIFIED_NAME.findall(code), *opened]:
                yield {"source": source, "line": line_number, "target": name}


def external_violations(external, includes, rules, lines):
    libraries = defaultdict(list)
    for site in [*external, *qualified_uses(lines, rules)]:
        libraries[site["source"]].append(site)
    headers = defaultdict(list)
    for site in includes:
        if PurePosixPath(site["target"]).suffix == ".h":
            headers[site["source"]].append(site)

    violations = []
    for source in sorted(set(libraries) | set(headers)):
        rule = rules.get(top_directory(source))
        if rule is None:
            continue
        reached = [(site["line"], site["target"], None) for site in libraries[source]]
        reached += reached_libraries(source, headers, libraries)
        seen = set()
        for line, name, through in sorted(reached, key=lambda site: (site[0], site[1], site[2] or "")):
            if name in seen or name in rule["allow"] or not any(name.startswith(prefix) for prefix in rule["deny"]):
                continue
            seen.add(name)
            site = {"source": source, "line": line, "target": name}
            if through is not None:
                site["through"] = through
            violations.append(site)
    return violations


def reached_libraries(source, headers, libraries):
    reached = []
    for site in headers[source]:
        visited = {source, site["target"]}
        pending = [site["target"]]
        while pending:
            header = pending.pop()
            reached.extend((site["line"], library["target"], site["target"]) for library in libraries[header])
            for below in headers[header]:
                if below["target"] not in visited:
                    visited.add(below["target"])
                    pending.append(below["target"])
    return reached


def exported_names(line):
    names = EXPORTED_NAME.findall(line)
    bare = line
    while TEMPLATE_ARGUMENTS.search(bare):
        bare = TEMPLATE_ARGUMENTS.sub("", bare)
    value = EXPORTED_VALUE.match(bare)
    if value and value.group(1) != "operator":
        names.append(value.group(1))
    return names


def test_only_names(test_only, lines, units, partitions):
    names = {}
    for layer, stems in test_only.items():
        for stem in stems:
            matches = [source for (module, partition), source in partitions.items()
                       if partition == stem and top_directory(source) == layer]
            if not matches:
                raise ValueError(f"testOnly {layer}: no partition {stem}")
            for line, _ in lines[matches[0]]:
                for name in exported_names(line):
                    names[name] = (layer, matches[0])
    return names


def test_only_uses(test_only, lines, units, partitions, tests):
    names = test_only_names(test_only, lines, units, partitions)
    if not names:
        return []
    pattern = re.compile(r"\b(" + "|".join(sorted(map(re.escape, names))) + r")\b")
    violations = []
    for source, source_lines in sorted(lines.items()):
        if source in tests:
            continue
        for line, line_number in source_lines:
            for name in sorted(set(pattern.findall(line))):
                layer, partition = names[name]
                if top_directory(source) != layer:
                    violations.append({"source": source, "line": line_number, "target": name})
    return violations


def confined_uses(confined, lines, directories, tests):
    for call, homes in confined.items():
        for home in homes:
            if not any(directory == home or directory.startswith(home + "/") for directory in directories):
                raise ValueError(f"confined {call}: no directory {home}")
    violations = []
    for source, source_lines in sorted(lines.items()):
        if source in tests:
            continue
        for line, line_number in source_lines:
            code = STRING.sub('""', line)
            violations.extend(
                {"source": source, "line": line_number, "target": call}
                for call, homes in confined.items()
                if call in code and not any(source.startswith(home + "/") for home in homes)
            )
    return violations


def supplied_modules(lines, units):
    supplied = defaultdict(set)
    for source, (exported, module, _) in units.items():
        if exported:
            supplied[module].update(name for _, _, name, _ in import_directives(lines[source]) if name is not None)
    return supplied


def repeated_imports(lines, units):
    supplied = supplied_modules(lines, units)
    repeated = []
    for source, (exported, module, partition) in sorted(units.items()):
        if exported or partition is not None:
            continue
        repeated.extend(
            {"source": source, "line": line, "target": name}
            for line, _, name, _ in import_directives(lines[source])
            if name in supplied[module]
        )
    return repeated


def scan(roots, ranks=None, rules=None, test_only=None, confined=None, test_roots=()):
    tests = set(discover_files(test_roots))
    files = discover_files([*roots, *test_roots])
    file_count, directories, includes, external, unresolved, lines, units, partitions = scan_includes(files, ranks)
    edges = directory_edges([*includes, *use_sites(lines, units, partitions, includes)])
    return {
        "counts": {
            "files": file_count,
            "directories": len(directories),
            "internal_includes": len(includes),
            "cross_directory_edges": len(edges),
        },
        "cyclic_groups": cyclic_groups(directories, edges),
        "rank_violations": rank_violations(ranks, edges) if ranks is not None else [],
        "undeclared_directories": sorted(directories - ranks.keys()) if ranks is not None else [],
        "unresolved_includes": unresolved,
        "external_violations": external_violations(external, includes, rules or {}, lines),
        "test_only_uses": test_only_uses(test_only or {}, lines, units, partitions, tests),
        "confined_uses": confined_uses(confined or {}, lines, directories, tests),
        "repeated_imports": repeated_imports(lines, units),
    }


def print_report(report):
    for label, value in report["counts"].items():
        print(f"{label.replace('_', ' ').capitalize()}: {value}")

    groups = report["cyclic_groups"]
    print(f"Cyclic groups: {len(groups)}")
    for group in groups:
        print("  " + ", ".join(group["directories"]))
        for edge in group["edges"]:
            print(f"    {edge['source']} -> {edge['target']}")
            for site in edge["sites"]:
                named = f" (names {site['name']})" if "name" in site else ""
                print(f"      {site['source']}:{site['line']} -> {site['target']}{named}")

    violations = report["rank_violations"]
    print(f"Rank violations: {len(violations)}")
    for site in violations:
        named = f", names {site['name']}" if "name" in site else ""
        print(f"  {site['source']}:{site['line']} -> {site['target']} ({site['kind']}{named})")

    undeclared = report["undeclared_directories"]
    print(f"Undeclared directories: {len(undeclared)}")
    for directory in undeclared:
        print(f"  {directory}")

    unresolved = report["unresolved_includes"]
    print(f"Unresolved project includes: {len(unresolved)}")
    for site in unresolved:
        print(f"  {site['source']}:{site['line']} -> {site['target']}")

    external = report["external_violations"]
    print(f"Denied library uses: {len(external)}")
    for site in external:
        through = f" through {site['through']}" if "through" in site else ""
        print(f"  {site['source']}:{site['line']} -> {site['target']}{through}")

    uses = report["test_only_uses"]
    print(f"Uses of declarations exported only for tests: {len(uses)}")
    for site in uses:
        print(f"  {site['source']}:{site['line']} -> {site['target']}")

    confined = report["confined_uses"]
    print(f"Calls outside the directories they are confined to: {len(confined)}")
    for site in confined:
        print(f"  {site['source']}:{site['line']} -> {site['target']}")

    repeated = report["repeated_imports"]
    print(f"Imports a .cpp already receives from its module: {len(repeated)}")
    for site in repeated:
        print(f"  {site['source']}:{site['line']} -> {site['target']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, action="append", help="an include root to scan; repeat for several (default: the roots in the layer file)")
    parser.add_argument("--tests", type=Path, action="append", help="a root of test files, scanned in the same tree; its files may use what is exported only for tests and make confined calls; repeat for several (default: the testRoots in the layer file, or none when --source is given)")
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="the project directory the layer file's roots are named from (default: the current directory)")
    parser.add_argument("--layers", type=Path, help="the layer rules: a JuceKit.json, whose \"layers\" section is read, or a file of their own (default: JuceKit.json in --root)")
    parser.add_argument("--json", action="store_true", help="write a machine-readable report")
    parser.add_argument("--check", action="store_true", help="exit 1 if the scan finds violations")
    options = parser.parse_args()
    try:
        ranks, rules, test_only, confined, roots, test_roots = load_layers(options.layers or options.root / "JuceKit.json")
        sources = options.source or [options.root / root for root in roots] or [options.root / "Source"]
        tests = options.tests or ([] if options.source else [options.root / root for root in test_roots])
        report = scan(sources, ranks, rules, test_only, confined, tests)
    except (OSError, ValueError) as error:
        print(f"CheckLayers: {error}", file=sys.stderr)
        return 2

    if options.json:
        print(json.dumps(report, indent=2))
    else:
        print_report(report)

    if options.check and any(report[key] for key in (
        "cyclic_groups", "rank_violations", "undeclared_directories", "unresolved_includes",
        "external_violations", "test_only_uses", "confined_uses", "repeated_imports",
    )):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
