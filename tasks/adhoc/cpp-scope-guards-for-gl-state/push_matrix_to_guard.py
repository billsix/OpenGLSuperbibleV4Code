"""Turn glPushMatrix / glPopMatrix pairs into blocks with a PushedMatrix guard.

The guard stands where the push was and its closing brace where the pop was, so
the OpenGL calls and their order do not change. A pair whose pop is the last
statement of its block needs no braces of its own. A pair whose push and pop are
in different blocks, or under different case labels, is printed and left alone.
Run clang-format afterwards.

Usage: python3 push_matrix_to_guard.py [chapter/demo ...]
With no demo named it converts every C++ demo that CMake builds. A second run
finds no pair and changes nothing.
"""

import pathlib
import re
import sys

REPO: pathlib.Path = pathlib.Path(__file__).resolve().parents[3]
SOURCES: pathlib.Path = REPO / "examples/src"
# "  glPushMatrix();" at the start of a line; group 1 is what follows it, a
# comment such as "  // Save the camera"
PUSH: re.Pattern[str] = re.compile(r"\s*glPushMatrix\(\);(.*)$")
# The same for "  glPopMatrix();"
POP: re.Pattern[str] = re.compile(r"\s*glPopMatrix\(\);(.*)$")
# "case 4:" or "default:"
CASE: re.Pattern[str] = re.compile(r"\s*(case\b.*|default\s*):")
# "add_demo(chapt05 ambient SOURCES ambient.cpp IMGUI)": the chapter, the demo,
# and the files up to the next keyword or the parenthesis
ADD_DEMO: re.Pattern[str] = re.compile(
    r"add_demo\((\S+) (\S+) SOURCES ([^A-Z)][^)]*?)(?: [A-Z]{4,}\b[^)]*)?\)"
)
# The line that includes gltools.h, and the path in front of the file name
GLTOOLS: re.Pattern[str] = re.compile(r'#include "(.*)gltools\.h"')
GUARD: str = "const gl_state::PushedMatrix pushed_matrix;"


def built_sources() -> list[pathlib.Path]:
    """The C++ files of the demos that the generated CMake files build."""
    found: list[pathlib.Path] = []
    cmake: pathlib.Path
    for cmake in sorted((REPO / "examples/cmake").glob("*.cmake")):
        chapter: str
        demo: str
        words: str
        for chapter, demo, words in ADD_DEMO.findall(cmake.read_text()):
            found += [
                SOURCES / chapter / demo / word
                for word in words.split()
                if word.endswith(".cpp")
            ]
    return found


def code_of(line: str) -> str:
    """The line without its // comment and its string literals."""
    return re.sub(r'"[^"]*"|//.*', "", line)


def convert(path: pathlib.Path) -> tuple[int, list[str]]:
    """Rewrite one file.

    Returns how many pairs changed, and a line for each call left alone.
    """
    lines: list[str] = path.read_text().split("\n")
    where: str = str(path.relative_to(SOURCES))
    # One entry for each open block: the pushes made directly in it that still
    # wait for their pop.
    blocks: list[list[int]] = [[]]
    pairs: list[tuple[int, int]] = []
    left: list[str] = []
    number: int
    line: str
    for number, line in enumerate(lines):
        if CASE.match(line):
            left += [f"{where}:{push + 1}: no pop here" for push in blocks[-1]]
            blocks[-1].clear()
        if PUSH.match(line):
            blocks[-1].append(number)
        elif POP.match(line):
            if blocks[-1]:
                pairs.append((blocks[-1].pop(), number))
            else:
                left.append(f"{where}:{number + 1}: no push here")
        character: str
        for character in code_of(line):
            match character:
                case "{":
                    blocks.append([])
                case "}":
                    left += [
                        f"{where}:{push + 1}: no pop here"
                        for push in blocks.pop()
                    ]
                case _:
                    pass
    push_line: int
    pop_line: int
    for push_line, pop_line in pairs:
        following: str = next(
            text for text in lines[pop_line + 1 :] if text.strip()
        )
        needs_braces: bool = following.strip() != "}"
        push_match: re.Match[str] | None = PUSH.match(lines[push_line])
        pop_match: re.Match[str] | None = POP.match(lines[pop_line])
        assert push_match is not None and pop_match is not None
        lines[push_line] = (
            ("{\n" if needs_braces else "") + GUARD + push_match[1]
        )
        lines[pop_line] = ("}" if needs_braces else "") + pop_match[1]
    if pairs:
        text: str = "\n".join(lines)
        if "shared/gl_state.h" not in text:
            include: re.Match[str] | None = GLTOOLS.search(text)
            assert include is not None, path
            end_of_line: int = text.index("\n", include.end())
            text = (
                f'{text[:end_of_line]}\n#include "{include[1]}gl_state.h"'
                f"  // Scope guards{text[end_of_line:]}"
            )
        path.write_text(text)
    return len(pairs), left


def main() -> None:
    """Convert the demos named on the command line, or all, and report."""
    total: int = 0
    path: pathlib.Path
    wanted: list[str] = sys.argv[1:]
    for path in built_sources():
        if wanted and str(path.parent.relative_to(SOURCES)) not in wanted:
            continue
        changed: int
        left: list[str]
        changed, left = convert(path)
        total += changed
        if left:
            print(*left, sep="\n")
    print(f"{total} pairs converted")


if __name__ == "__main__":
    main()
