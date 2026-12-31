"""Make the mechanical fixes of tasks/cpp-fix-shared-library-defects.md.

A failure exits with status 1 (an ``exit(0)`` that ends a key handler's quit
branch stays), and a table of string literals is ``const char*``. Run twice, the
second run changes nothing.

Usage: ``python3 tasks/adhoc/cpp-fix-shared-library-defects/fix_defects.py``
"""

import pathlib
import re

SRC: pathlib.Path = pathlib.Path(__file__).resolve().parents[3] / "examples/src"
UNBUILT: frozenset[str] = frozenset({"chapt19", "chapt20", "chapt22"})
# What stands above an exit(0) that is the user quitting, not a failure.
QUIT_PATHS: tuple[str, ...] = (
    "case 'q'",
    "ESC",
    "glutLeave",
    "DestroyNotify",
)
# "  exit(0);" alone on its line: the indent, then a carriage return if any.
EXIT_ZERO: re.Pattern[str] = re.compile(r"^(\s*)exit\(0\);(\r?)$")
# "char* names[N] = {" at the start of a line: a table of string literals.
LITERAL_TABLE: re.Pattern[str] = re.compile(
    r"^char\* (\w+\[\w*\]\s*=)", re.MULTILINE
)


def failing_exits(text: str) -> str:
    """Turn the ``exit(0)`` that follows an error report into ``exit(1)``.

    Args:
        text: A demo's source.

    Returns:
        str: The source, with every quit key's ``exit(0)`` unchanged.
    """
    lines: list[str] = text.split("\n")
    for index, line in enumerate(lines):
        match: re.Match[str] | None = EXIT_ZERO.match(line)
        if match is None:
            continue
        before: str = "\n".join(lines[max(0, index - 5) : index])
        if any(quit_path in before for quit_path in QUIT_PATHS):
            continue
        lines[index] = f"{match[1]}exit(1);{match[2]}"
    return "\n".join(lines)


def main() -> None:
    """Rewrite each built demo in place and report the files changed."""
    for path in sorted(SRC.glob("chapt*/*/*.c*")):
        if path.relative_to(SRC).parts[0] in UNBUILT:
            continue
        # Not every file is UTF-8, and some have CRLF: Latin-1 keeps each byte.
        text: str = path.read_bytes().decode("latin-1")
        fixed: str = LITERAL_TABLE.sub(r"const char* \1", failing_exits(text))
        if fixed != text:
            path.write_bytes(fixed.encode("latin-1"))
            print(path.relative_to(SRC))


if __name__ == "__main__":
    main()
