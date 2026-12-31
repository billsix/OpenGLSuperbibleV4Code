"""Turn numeric macros into constexpr and declare loop variables in their loops.

A counter moves into its loops only when every use of it in the function is
inside a ``for`` that sets it first, and no such loop is inside another one of
the same counter. Run twice, the second run changes nothing.

Usage: ``python3 tasks/adhoc/cpp-names-and-constants/constants_and_loops.py``
"""

import pathlib
import re

SRC: pathlib.Path = pathlib.Path(__file__).resolve().parents[3] / "examples/src"
UNBUILT: frozenset[str] = frozenset({"chapt19", "chapt20", "chapt22"})
# "#define NAME 12  // comment": the name, the number (perhaps in parentheses),
# the rest of the line.
NUMERIC_DEFINE: re.Pattern[str] = re.compile(
    r"^#define ([A-Za-z]\w*)\s+\(?(-?[0-9][0-9.]*f?)\)?([ \t]*(?://.*)?)$",
    re.MULTILINE,
)
# A function: the line with its name, to the brace that closes it at the start
# of a line.
FUNCTION: re.Pattern[str] = re.compile(
    r"^[A-Za-z][^\n;=#]*\([^;{]*\) \{\n.*?^}", re.DOTALL | re.MULTILINE
)
# "  int i, j;  // comment": indent, type, names.
COUNTERS: re.Pattern[str] = re.compile(
    r"^( +)(int|GLint) ([a-z]\w*(?:, [a-z]\w*)*);[^\n]*\n", re.MULTILINE
)
# "  GLUquadricObj* pObj;  // comment": indent, type with any star, name.
SINGLE: re.Pattern[str] = re.compile(
    r"^( +)([A-Za-z]\w*(?: ?\*| ))\s*([A-Za-z]\w*);[^\n]*\n", re.MULTILINE
)
# Strings, character literals and comments, blanked out before counting uses.
NOT_CODE: re.Pattern[str] = re.compile(
    r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/', re.DOTALL
)


def constant(match: re.Match[str]) -> str:
    """Write one macro as a constexpr of the type its literal has.

    Args:
        match: A match of ``NUMERIC_DEFINE``.

    Returns:
        str: The declaration, with the macro's comment.
    """
    name, number, rest = match.groups()
    # A name the system headers define too stays a macro, inside its #ifndef.
    if name == "M_PI":
        return match[0]
    kind: str = (
        "float" if number.endswith("f") else "double" if "." in number else "int"
    )
    return f"constexpr {kind} {name} = {number};{rest}"


def matching(text: str, start: int, pair: str) -> int:
    """Find the bracket that closes the one at ``start``.

    Args:
        text: Code with strings and comments blanked.
        start: The index of the opening bracket.
        pair: The opening and the closing bracket.

    Returns:
        int: The index just past the closing bracket.
    """
    depth: int = 0
    for index in range(start, len(text)):
        depth += {pair[0]: 1, pair[1]: -1}.get(text[index], 0)
        if depth == 0:
            return index + 1
    raise ValueError(f"no {pair[1]} for the {pair[0]} at {start}")


def statement_end(text: str, start: int) -> int:
    """Find the end of the statement that starts at or after ``start``.

    Args:
        text: Code with strings and comments blanked.
        start: Where to look from.

    Returns:
        int: The index just past the statement.
    """
    start += len(text[start:]) - len(text[start:].lstrip())
    if text[start] == "{":
        return matching(text, start, "{}")
    head: re.Match[str] | None = re.match(r"(for|if|while) \(", text[start:])
    if head is None:
        return text.index(";", start) + 1
    end: int = statement_end(
        text, matching(text, start + head.end() - 1, "()")
    )
    other: re.Match[str] | None = re.match(r"\s*else\b", text[end:])
    if head[1] == "if" and other is not None:
        return statement_end(text, end + other.end())
    return end


def scoped_counters(function: str) -> str:
    """Declare a function's loop counters in their loops.

    Args:
        function: The source of one function.

    Returns:
        str: The source, unchanged where a counter is used outside its loops.
    """
    done: set[int] = set()
    while True:
        code: str = NOT_CODE.sub(lambda m: re.sub(r"[^\n]", " ", m[0]), function)
        declaration: re.Match[str] | None = next(
            (m for m in COUNTERS.finditer(code) if m.start() not in done), None
        )
        if declaration is None:
            return function
        names: list[str] = declaration[3].split(", ")
        kept: list[str] = []
        starts: list[int] = []
        for name in names:
            spans: list[tuple[int, int]] = []
            for loop in re.finditer(rf"\bfor \({name} = ", code):
                close: int = matching(code, loop.start() + 4, "()")
                spans.append((loop.start(), statement_end(code, close)))
            uses: list[int] = [
                m.start()
                for m in re.finditer(rf"(?<![\w.]){name}\b", code)
                if m.start() >= declaration.end()
            ]
            inside: bool = all(
                sum(a <= use < b for a, b in spans) == 1 for use in uses
            )
            if spans and inside:
                starts += [a + len("for (") for a, _ in spans]
            else:
                kept.append(name)
        for start in sorted(starts, reverse=True):
            function = f"{function[:start]}{declaration[2]} {function[start:]}"
        line: str = function[declaration.start() : declaration.end()]
        if not kept:
            line = ""
        elif len(kept) < len(names):
            line = f"{declaration[1]}{declaration[2]} {', '.join(kept)};\n"
        if kept:
            done.add(declaration.start())
        function = (
            function[: declaration.start()] + line + function[declaration.end() :]
        )


def joined_declarations(function: str) -> str:
    """Move a declaration down to the assignment that first uses the name.

    Args:
        function: The source of one function.

    Returns:
        str: The source, unchanged where the first use is anything but an
        assignment in the same block.
    """
    position: int = 0
    while True:
        code: str = NOT_CODE.sub(lambda m: re.sub(r"[^\n]", " ", m[0]), function)
        declaration: re.Match[str] | None = SINGLE.search(code, position)
        if declaration is None:
            return function
        indent, kind, name = declaration.groups()
        position = declaration.end()
        use: re.Match[str] | None = re.search(
            rf"(?<![\w.]){name}\b", code[position:]
        )
        if kind.strip() in {"return", "else", "goto"} or use is None:
            continue
        line_start: int = code.rindex("\n", 0, position + use.start()) + 1
        between: list[str] = code[position:line_start].split("\n")
        same_block: bool = all(
            line.startswith(indent) for line in between if line.strip()
        )
        assigns: bool = code[line_start:].startswith(
            (f"{indent}{name} = ", f"{indent}{name} =\n")
        )
        if not (same_block and assigns):
            continue
        at: int = line_start + len(indent)
        separator: str = "" if kind.endswith(" ") else " "
        function = (
            function[: declaration.start()]
            + function[position:at]
            + kind
            + separator
            + function[at:]
        )
        position = declaration.start()


def main() -> None:
    """Rewrite the built demos and the shared library in place."""
    paths: list[pathlib.Path] = [
        *SRC.glob("chapt*/*/*.cpp"),
        *SRC.glob("chapt*/*/*.h"),
        *(SRC / "shared").glob("*.cpp"),
        *(SRC / "shared").glob("*.h"),
    ]
    for path in sorted(paths):
        if path.relative_to(SRC).parts[0] in UNBUILT or path.name == "wglext.h":
            continue
        text: str = path.read_bytes().decode("latin-1")
        new: str = NUMERIC_DEFINE.sub(constant, text)
        new = FUNCTION.sub(lambda match: joined_declarations(scoped_counters(match[0])), new)
        # A body whose first line was the declaration now starts blank.
        new = re.sub(r"\) \{\n\n", ") {\n", new) if new != text else new
        if new != text:
            path.write_bytes(new.encode("latin-1"))


if __name__ == "__main__":
    main()
