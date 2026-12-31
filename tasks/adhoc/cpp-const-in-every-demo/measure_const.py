"""Write const and constexpr into the C++ demos where the compiler accepts them.

    python measure_const.py BUILD_DIR [FILE...]

It also counts them. BUILD_DIR is a CMake build of the tree to change,
configured with clang++ and CMAKE_EXPORT_COMPILE_COMMANDS=ON. With no file it
changes all of them; to count only, run it on a copy of the tree. clang-tidy
finds the locals that never change; nothing finds globals or constexpr, so each
declaration gets the keyword in turn and keeps it when the file compiles.
"""

import collections
import itertools
import json
import os
import pathlib
import re
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

VENDORED: tuple[str, ...] = ("body.cpp", "glass.cpp", "glad", "openexr")
CONST_LOCALS: str = (
    "{Checks: '-*,misc-const-correctness', CheckOptions: "
    "{misc-const-correctness.WarnPointersAsPointers: true}}"
)
GLOBALS: str = (
    "{Checks: '-*,cppcoreguidelines-avoid-non-const-global-variables'}"
)
# "static " or nothing, which the keyword goes after, then the rest of the line
DECLARATION: re.Pattern[str] = re.compile(r"(\s*(?:static )?)(.*)", re.S)
# a warning of clang-tidy: file, line
WARNING: re.Pattern[str] = re.compile(r"^(\S+?):(\d+):\d+: warning: ", re.M)
serial: "itertools.count[int]" = itertools.count()


class Compiler:
    """Answers whether a changed text of a file still compiles."""

    def __init__(self, build: pathlib.Path) -> None:
        self.build: pathlib.Path = build
        self.commands: dict[str, tuple[list[str], str]] = {}
        entry: dict[str, str]
        for entry in json.loads((build / "compile_commands.json").read_text()):
            name: str = os.path.normpath(entry["file"])
            if "/examples/src/" in name and not any(
                part in name for part in VENDORED
            ):
                words: list[str] = shlex.split(entry["command"])
                self.commands[name] = (
                    words[: words.index("-o")],
                    entry["directory"],
                )

    def accepts(self, name: str, text: str) -> bool:
        """Compile the text in place of the file."""
        words: list[str]
        directory: str
        words, directory = self.commands[name]
        trial: pathlib.Path = pathlib.Path(name).with_name(
            f"_trial_{os.getpid()}_{next(serial)}.cpp"
        )
        trial.write_text(text)
        try:
            return (
                subprocess.run(
                    [
                        *words,
                        "-fsyntax-only",
                        "-w",
                        "-ferror-limit=1",
                        str(trial),
                    ],
                    cwd=directory,
                    capture_output=True,
                ).returncode
                == 0
            )
        finally:
            trial.unlink()

    def tidy(self, name: str, checks: str, *options: str) -> str:
        """The warnings of clang-tidy for one file, headers left out."""
        words: list[str] = [
            "clang-tidy",
            "-p",
            str(self.build),
            "--quiet",
            "--header-filter=^$",
            f"--config={checks}",
        ]
        return subprocess.run(
            [*words, *options, name], capture_output=True, text=True
        ).stdout


def with_keyword(line: str, keyword: str) -> str:
    """Put the keyword into a declaration, in place of a const it implies."""
    found: re.Match[str] | None = DECLARATION.fullmatch(line)
    if found is None:
        raise ValueError(line)
    rest: str = found[2]
    if (
        keyword == "constexpr"
        and rest.startswith("const ")
        and "*" not in rest.split("=")[0]
    ):
        rest = rest.removeprefix("const ")
    return f"{found[1]}{keyword} {rest}"


def strengthen(
    compiler: Compiler, name: str, numbers: list[int], keywords: tuple[str, ...]
) -> dict[int, str]:
    """Give each numbered line the first keyword that compiles; write the file.

    Returns:
        The keyword that each changed line got.
    """
    lines: list[str] = pathlib.Path(name).read_text().split("\n")
    kept: dict[int, str] = {}
    number: int
    keyword: str
    for number, keyword in itertools.product(sorted(set(numbers)), keywords):
        old: str = lines[number - 1]
        if number in kept or old.lstrip().startswith(("extern ", "constexpr ")):
            continue
        lines[number - 1] = with_keyword(old, keyword)
        if compiler.accepts(name, "\n".join(lines)):
            kept[number] = keyword
        else:
            lines[number - 1] = old
    pathlib.Path(name).write_text("\n".join(lines))
    return kept


def change(compiler: Compiler, name: str) -> collections.Counter[str]:
    """Change one file as far as the compiler allows, and count what changed."""
    path: pathlib.Path = pathlib.Path(name)
    counts: collections.Counter[str] = collections.Counter()
    found: list[int] = [
        int(match[2])
        for match in WARNING.finditer(compiler.tidy(name, GLOBALS))
        if match[1] == name
    ]
    counts["globals that are not constant"] = len(set(found))
    keyword: str
    for keyword in strengthen(
        compiler, name, found, ("constexpr", "const")
    ).values():
        counts[f"globals that can be {keyword}"] += 1
    before: list[str] = path.read_text().split("\n")
    compiler.tidy(name, CONST_LOCALS, "--fix")
    # clang-tidy writes "float const x"; the house form is "const float x"
    subprocess.run(
        [
            "clang-format",
            "-i",
            "--style={BasedOnStyle: InheritParentConfig, "
            "QualifierAlignment: Left}",
            name,
        ]
    )
    if not compiler.accepts(name, path.read_text()):
        path.write_text("\n".join(before))
        counts["files whose const locals do not compile"] += 1
        return counts
    text: list[str] = path.read_text().split("\n")
    # an indented const with a value, such as "  const int n = 3;", that is no
    # reference, pointer or scope guard
    local: list[int] = [
        number
        for number, line in enumerate(text, 1)
        if re.match(r"\s+const (?!auto|gl_state)\w[^()*&]*=", line)
    ]
    counts["locals that are const"] = sum(
        1 for line in text if re.match(r"\s+const (?!gl_state)", line)
    )
    counts["of them, can be constexpr"] = len(
        strengthen(compiler, name, local, ("constexpr",))
    )
    return counts


def main() -> None:
    """Change the named files, or every file, and print the counts."""
    compiler: Compiler = Compiler(pathlib.Path(sys.argv[1]).resolve())
    names: list[str] = [
        str(pathlib.Path(name).resolve()) for name in sys.argv[2:]
    ] or sorted(compiler.commands)
    total: collections.Counter[str] = collections.Counter()
    with ThreadPoolExecutor(12) as pool:
        counts: collections.Counter[str]
        for counts in pool.map(lambda name: change(compiler, name), names):
            total += counts
    print(f"{len(names)} files")
    what: str
    for what in sorted(total):
        print(f"{total[what]:6}  {what}")


if __name__ == "__main__":
    main()
