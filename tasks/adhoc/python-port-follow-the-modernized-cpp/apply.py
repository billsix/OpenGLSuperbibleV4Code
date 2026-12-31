"""Make the Python port use the shared loaders: python apply.py shaders|pictures|shadow.

Run ruff's import fixes afterwards: they remove the imports that a step leaves unused.
"""

import pathlib
import re
import sys
from collections.abc import Callable

PORT: pathlib.Path = pathlib.Path(__file__).resolve().parents[3] / "python"


def function_end(text: str, start: int) -> int:
    """Where the top-level statement after the one at ``start`` begins."""
    # a line that starts in the first column with a name, a decorator or a comment
    following: re.Match[str] | None = re.compile(r"^[A-Za-z@#]", re.M).search(text, start + 1)
    return following.start() if following else len(text)


def add_import(text: str, line: str) -> str:
    """Put an import of one of the port's shared modules next to ``import _common``."""
    return text.replace("import _common  # noqa: E402\n", f"import _common  # noqa: E402\n{line}  # noqa: E402\n", 1)


def shaders(name: str, text: str) -> str:
    """Compile and link through ``_shader_loader``."""
    start: int = text.find("def prepare_shader(")
    if start < 0 or "_shader_loader" in text:
        return text
    end: int = function_end(text, start)
    body: str = text[start:end]
    # the opening of a file and the reading of it, up to the end of that statement
    opened: re.Pattern[str] = re.compile(r"    with open\(\s*(.+?),?\s*\) as f:\n        (\w+): str = f\.read\(\)\n", re.S)
    paths: dict[str, str] = {match[2]: match[1] for match in opened.finditer(body)}
    body = opened.sub("", body).replace("    f: typing.TextIO\n", "")
    # state.v_shader[n] = shaders_mod.compileShader(vs_src, GL.GL_VERTEX_SHADER)
    compiled: re.Pattern[str] = re.compile(r"shaders_mod\.compileShader\(\s*(\w+),\s*(GL\.\w+),?\s*\)")
    body = compiled.sub(lambda match: f"load_shader({match[2]}, {paths[match[1]]},)", body)
    attached: list[str] = re.findall(r"glAttachShader\([^,]+(?:\[\w+\])?, (.+)\)\n", body)
    # from glCreateProgram to the sys.exit of the link check
    linked: re.Pattern[str] = re.compile(r"(state\.prog_obj(?:\[\w+\])?) = GL\.glCreateProgram\(\)\n.*?sys\.exit\(1\)\n", re.S)
    body, count = linked.subn(lambda match: f"{match[1]} = link_program({', '.join(attached)})\n", body)
    if count != 1 or not attached or not paths:
        raise ValueError(name)
    return add_import(text[:start] + body + text[end:], "from _shader_loader import link_program, load_shader")


def pictures(name: str, text: str) -> str:
    """Read pictures through ``_picture``."""
    if "iio.imread" not in text or name == "_picture.py":
        return text
    # from the reading to the last statement that prepares the pixels, its format or its size
    prepared: re.Pattern[str] = re.compile(
        r"^( +)img: np\.ndarray = (?:np\.flipud\()?iio\.imread\((.+)\)\n"
        r"(?:\1(?:"
        r"# OpenGL expects.*|# \(height, width\).*|"
        r"img = .*|if img\.ndim.*\n\1    img = .*|(?:img_size|shape|img_shape|channels): .*|"
        r"(?:fmt|internal): Constant(?: = (?:\(\n.*\n\1\)|.*))?|"
        r"if img\.ndim == 3 and img\.shape\[2\] == 4:\n(?:\1    .*\n)+(?:\1elif .*\n(?:\1    .*\n)+)?\1else:\n(?:\1    .*\n)*\1    .*|"
        r"state\.image_[hw] = img_size\[[01]\]"
        r")\n)+",
        re.M,
    )
    position: int = 0
    while match := prepared.search(text, position):
        path: str = match[2].removesuffix(")") if "flipud(iio" in match[0] else match[2]
        end: int = function_end(text, match.start())
        rest: str = text[match.end() : end]
        size: str
        for size in ("img_size", "shape", "img_shape"):
            rest = re.sub(rf"\b{size}\[1\]", "picture.width", rest)
            rest = re.sub(rf"\b{size}\[0\]", "picture.height", rest)
        rest = re.sub(r"\bfmt\b", "picture.format", rest)
        if "RGBA8" in match[0]:
            rest = re.sub(r"\binternal\b", "GL.GL_RGBA8 if picture.format == GL.GL_RGBA else GL.GL_RGB8", rest)
        rest = re.sub(r"\binternal\b", "picture.format", rest)
        rest = re.sub(r"\bnp\.ascontiguousarray\(img, dtype=np\.uint8\)", "picture.pixels", rest)
        rest = re.sub(r"(?<![\w.])img\b", "picture.pixels", rest)
        line: str = f"{match[1]}picture: Picture = load_picture({path})\n"
        text = text[: match.start()] + line + rest + text[end:]
        position = match.start() + len(line)
    if "iio.imread" in text:
        raise ValueError(name)
    return add_import(text, "from _picture import Picture, load_picture")


def shadow(name: str, text: str) -> str:
    """Take ``make_planar_shadow_matrix`` from ``_geometry``."""
    start: int = text.find("def make_planar_shadow_matrix(")
    if start < 0 or name == "_geometry.py":
        return text
    text = text[:start] + text[function_end(text, start) :]
    return add_import(text, "from _geometry import make_planar_shadow_matrix")


def main() -> None:
    """Apply one step to every file of the port."""
    step: Callable[[str, str], str]
    match sys.argv[1:]:
        case ["shaders"]:
            step = shaders
        case ["pictures"]:
            step = pictures
        case ["shadow"]:
            step = shadow
        case _:
            sys.exit(__doc__)
    path: pathlib.Path
    for path in sorted(PORT.glob("**/*.py")):
        old: str = path.read_text()
        new: str = step(path.name, old)
        if new != old:
            path.write_text(new)
            print(path.relative_to(PORT))


if __name__ == "__main__":
    main()
