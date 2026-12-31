"""Turn the port's set-and-restore pairs into with blocks, where the C++ has a guard.

    python convert_pairs.py [--dry-run] [demo ...]

A pair is two calls in the same list of statements: glPushMatrix / glPopMatrix,
or glDisable / glEnable of one capability (either one first). A capability pair is
converted when the C++ demo guards that capability the same number of times; a matrix
pair always is. Every other pair is printed and left alone. A second run changes nothing.
"""

from __future__ import annotations

import ast
import collections
import pathlib
import re
import sys

ROOT: pathlib.Path = pathlib.Path(__file__).resolve().parents[3]
PUSH: str = "matrix"
# Demos whose capability pairs stay bare although the C++ guards them.
BARE: frozenset[str] = frozenset(
    {
        # texture generation is off when the frame starts (the port turns it off for the menu bar)
        "chapt09/texgen",
    }
)
# Capability pairs of the port's own (picking by color, or C++ that is not built here): state on since setup_rc.
ALSO: dict[str, frozenset[str]] = {
    "chapt12/moons": frozenset({"Disabled GL_LIGHTING"}),
    "chapt12/planets": frozenset({"Disabled GL_LIGHTING"}),
    "chapt12/select": frozenset({"Disabled GL_LIGHTING"}),
    "chapt19/SphereWorld32": frozenset(
        {
            "Disabled GL_DEPTH_TEST",
            "Disabled GL_LIGHTING",
            "Disabled GL_TEXTURE_2D",
            "Enabled GL_BLEND",
            "Enabled GL_STENCIL_TEST",
        }
    ),
}
# A call that binds, the C++ guard for it, and the context manager. The pair ends where 0 is bound.
BINDINGS: dict[str, tuple[str, str]] = {
    "glUseProgram": ("UsedProgram", "use_program"),
    "glBindBuffer": ("BoundBuffer", "bound_buffer"),
    "glBindFramebuffer": ("BoundFramebuffer", "bound_framebuffer"),
}


def gl_call(statement: ast.stmt) -> tuple[str, str]:
    """The name and the arguments of a ``GL.gl…`` statement, or two empty strings."""
    match statement:
        case ast.Expr(value=ast.Call(func=ast.Attribute(value=ast.Name(id="GL"), attr=name), args=arguments)):
            return name, ", ".join(ast.unparse(argument) for argument in arguments)
        case _:
            return "", ""


def guards(cpp_directory: pathlib.Path) -> collections.Counter[str]:
    """How often the C++ demo guards each capability, as "Disabled GL_LIGHTING"."""
    found: collections.Counter[str] = collections.Counter()
    for path in cpp_directory.glob("*.cpp"):
        text: str = path.read_text(encoding="latin-1")
        # "gl_state::Disabled name{GL_A, GL_B}": the class, then the list in the braces
        for kind, names in re.findall(r"gl_state::(Disabled|Enabled) \w+\s*\{([^}]*)\}", text):
            found.update(f"{kind} {name.strip()}" for name in names.split(","))
        for guard, _ in BINDINGS.values():
            found[guard] += len(re.findall(rf"gl_state::{guard} \w+", text))
    return found


def pairs_in(statements: list[ast.stmt]) -> dict[int, tuple[int, str]]:
    """Opening index -> (closing index, what it is) for one list of statements."""
    result: dict[int, tuple[int, str]] = {}
    pushes: list[int] = []
    set_at: dict[str, tuple[int, str]] = {}
    for index, statement in enumerate(statements):
        name, argument = gl_call(statement)
        match name:
            case "glPushMatrix":
                pushes.append(index)
            case "glPopMatrix" if pushes:
                result[pushes.pop()] = (index, PUSH)
            case "glDisable" | "glEnable":
                opened: tuple[int, str] | None = set_at.get(argument)
                if opened is not None and opened[1] != name:
                    kind: str = "Disabled" if opened[1] == "glDisable" else "Enabled"
                    result[opened[0]] = (index, f"{kind} {argument.removeprefix('GL.')}")
                    del set_at[argument]
                else:
                    set_at[argument] = (index, name)
            case "glUseProgram" | "glBindBuffer" | "glBindFramebuffer":
                # keyed by the call and its target; the last argument is what is bound
                target, _, bound = argument.rpartition(", ")
                key: str = f"{name} {target}"
                earlier: tuple[int, str] | None = set_at.pop(key, None)
                if bound != "0":
                    set_at[key] = (index, argument)
                elif earlier is not None:
                    result[earlier[0]] = (index, f"{BINDINGS[name][0]} {earlier[1]}")
            case _:
                pass
    return result


def statement_lists(tree: ast.AST) -> list[list[ast.stmt]]:
    """Every list of statements in the module, outermost first."""
    return [
        block
        for node in ast.walk(tree)
        for field in ("body", "orelse", "finalbody")
        if isinstance(block := getattr(node, field, None), list) and block
    ]


def convert_one(lines: list[str], tree: ast.AST, wanted: set[str]) -> tuple[list[str], bool]:
    """Convert the first group of pairs that open together and close together."""
    for statements in statement_lists(tree):
        pairs: dict[int, tuple[int, str]] = {
            start: pair for start, pair in pairs_in(statements).items() if pair[1] in wanted
        }
        if not pairs:
            continue
        first: int = min(pairs)
        run: list[int] = [first]
        while run[-1] + 1 in pairs:
            run.append(run[-1] + 1)
        closers: set[int] = {end for end, _ in pairs.values()}

        def closing_run(end: int) -> int:
            """The first index of the unbroken run of closing calls that holds ``end``."""
            while end - 1 in closers:
                end -= 1
            return end

        last_run: int = max(closing_run(pairs[start][0]) for start in run)
        group: list[int] = [start for start in run if closing_run(pairs[start][0]) == last_run]
        ends: list[int] = [pairs[start][0] for start in group]
        for start, (end, what) in pairs.items():
            if start not in group and start < max(ends) < end and closing_run(end) != last_run:
                raise ValueError(f"line {statements[start].lineno}: {what} crosses another block")
        kinds: list[str] = [pairs[start][1] for start in group]
        managers: list[str] = []
        for kind, manager in (("Disabled ", "disabled"), ("Enabled ", "enabled")):
            names: list[str] = [f"GL.{what.removeprefix(kind)}" for what in kinds if what.startswith(kind)]
            if names:
                managers.append(f"gl_state.{manager}({', '.join(names)})")
        for guard, manager in BINDINGS.values():
            managers += [f"gl_state.{manager}({what.removeprefix(guard + ' ')})" for what in kinds if what.startswith(guard)]
        if PUSH in kinds:
            managers.append("_gl_blocks.pushed_matrix()")
        indent: str = " " * statements[first].col_offset
        removed: set[int] = {
            number
            for index in [*group, *ends]
            for number in range(statements[index].lineno, (statements[index].end_lineno or 0) + 1)
        }
        top: int = statements[first].lineno
        bottom: int = statements[max(ends)].end_lineno or 0
        result: list[str] = lines[: top - 1]
        result.append(f"{indent}with {', '.join(managers)}:\n")
        for number in range(top, bottom + 1):
            line: str = lines[number - 1]
            if number not in removed:
                result.append("    " + line if line.strip() else line)
        return result + lines[bottom:], True
    return lines, False


def add_imports(text: str) -> str:
    """Import gl_state and _gl_blocks where the module now uses them."""
    if "gl_state." in text and "import gl_state" not in text:
        # the first "from X import" that is not "from __future__"; ruff sorts the block afterwards
        text = re.sub(r"^from (?!__future__)", "from gacalc.gl import gl_state\nfrom ", text, count=1, flags=re.M)
    if "_gl_blocks." in text and "import _gl_blocks" not in text:
        # after "sys.path.insert(…)", which makes python/ importable: "import _common" or "import _primitives"
        text = re.sub(r"^import _\w+[^\n]*\n", lambda m: "import _gl_blocks  # noqa: E402\n" + m[0], text, count=1, flags=re.M)
    return text


def main() -> None:
    dry_run: bool = "--dry-run" in sys.argv
    demos: list[str] = [word for word in sys.argv[1:] if not word.startswith("--")]
    for path in sorted((ROOT / "python").glob("chapt*/*/*.py")):
        demo: str = str(path.parent.relative_to(ROOT / "python"))
        if demos and demo not in demos:
            continue
        text: str = path.read_text()
        found: collections.Counter[str] = collections.Counter(
            what for block in statement_lists(ast.parse(text)) for _, what in pairs_in(block).values()
        )
        cpp: collections.Counter[str] = guards(ROOT / "examples" / "src" / demo)
        wanted: set[str] = {
            what
            for what in found
            if what == PUSH
            or what in ALSO.get(demo, frozenset())
            or (what.startswith(tuple(guard for guard, _ in BINDINGS.values())) and cpp[what.split()[0]])
            or (demo not in BARE and cpp[what] == found[what] and cpp[what])
        }
        left: list[str] = sorted(set(found) - wanted)
        if left:
            print(f"{demo}: left alone: {', '.join(left)}")
        lines: list[str] = text.splitlines(keepends=True)
        changed: bool = True
        while changed:
            lines, changed = convert_one(lines, ast.parse("".join(lines)), wanted)
        new: str = add_imports("".join(lines))
        if new != text and not dry_run:
            path.write_text(new)


if __name__ == "__main__":
    main()
