"""Move the built demos from gltLoadTGA to gltLoadImage.

In each function that loads a picture into locals, the five locals become one
``GltImage image`` and the ``free`` goes. Files that hold the picture in
file-scope variables, or keep other ``malloc`` blocks, are edited by hand. Run
twice, the second run changes nothing.

Usage: ``python3 tasks/adhoc/cpp-image-type-for-targa-files/use_image_type.py``
"""

import pathlib
import re

SRC: pathlib.Path = pathlib.Path(__file__).resolve().parents[3] / "examples/src"
UNBUILT: frozenset[str] = frozenset({"chapt19", "chapt20", "chapt22"})
# "  pBytes = gltLoadTGA("a.tga", &w, &h, &c, &f);", perhaps over several lines
# and perhaps with "GLbyte* " in front. Groups: indent, pixels, file name, then
# the width, height, components and format variables.
LOAD: re.Pattern[str] = re.compile(
    r"^( +)(?:GLbyte\* )?(\w+) =\s+gltLoadTGA\(\s*([^,]+),"
    r"\s*&(\w+),\s*&(\w+),\s*&(\w+),\s*&(\w+)\);",
    re.MULTILINE,
)
# One function: from a line that starts with its return type to the brace that
# closes it at the line start.
FUNCTION: re.Pattern[str] = re.compile(
    r"^(?:void|int) \w+\([^)]*\) \{\n.*?^}\n", re.DOTALL | re.MULTILINE
)


def convert(function: str) -> str:
    """Convert one function.

    Args:
        function: Its source, from the return type to the closing brace.

    Returns:
        str: The converted source, unchanged when it loads no picture.
    """
    loads: list[re.Match[str]] = list(LOAD.finditer(function))
    if not loads:
        return function
    pixels, _, width, height, components, form = loads[0].groups()[1:]
    declared: set[str] = set()
    indents: list[str] = [load[1] for load in loads]

    def replace(match: re.Match[str]) -> str:
        indent: str = match[1]
        call: str = f"gltLoadImage({match[3].strip()});"
        if indent in declared:
            return f"{indent}image = {call}"
        declared.add(indent)
        const: str = "const " if indents.count(indent) == 1 else ""
        return f"{indent}{const}GltImage image = {call}"

    text: str = LOAD.sub(replace, function)
    # The declarations: "GLbyte* p;", "GLint w, h, c;", "GLenum f;".
    text = re.sub(rf"^ +GLbyte\* ?{pixels}( = NULL)?;.*\n", "", text, flags=re.M)
    text = re.sub(
        rf"^ +GLint {width}, {height}, {components};.*\n", "", text, flags=re.M
    )
    text = re.sub(rf"^ +GLenum {form};.*\n", "", text, flags=re.M)
    text = re.sub(rf"\n?^ +free\({pixels}\);\n", "\n", text, flags=re.M)
    # A free that stood before the closing brace leaves a blank line there.
    text = re.sub(r"\n\n(\s*})", r"\n\1", text)
    for name, member in (
        (width, "width"),
        (height, "height"),
        (components, "components"),
        (form, "format"),
        (pixels, "pixels.data()"),
    ):
        text = re.sub(
            rf"(?:\((?:void|GLubyte)\*\))?(?<![\w.]){name}\b(?!\()",
            f"image.{member}",
            text,
        )
    return text


def main() -> None:
    """Convert every built demo in place."""
    for path in sorted(SRC.glob("chapt*/*/*.cpp")):
        if path.relative_to(SRC).parts[0] in UNBUILT:
            continue
        text: str = path.read_bytes().decode("latin-1")
        new: str = FUNCTION.sub(lambda match: convert(match[0]), text)
        if new != text:
            path.write_bytes(new.encode("latin-1"))
            print(path.relative_to(SRC))


if __name__ == "__main__":
    main()
