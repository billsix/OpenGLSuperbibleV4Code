"""Move ten demos onto examples/src/shared/shader_loader.h.

Removes each demo's LoadShaderText and MAX_INFO_LOG_SIZE, rewrites PrepareShader
as calls to the shared functions, and replaces each validation block. Run twice,
the second run changes nothing.

Usage: ``python3 tasks/adhoc/cpp-one-shader-loader/use_shader_loader.py``
"""

import pathlib
import re

SRC: pathlib.Path = pathlib.Path(__file__).resolve().parents[3] / "examples/src"
# The function from its comment to the brace that closes it at the line start.
LOAD_TEXT: re.Pattern[str] = re.compile(
    r"// Load shader from disk into a null-terminated string\n"
    r"GLchar\* LoadShaderText\(.*?\n}\n\n",
    re.DOTALL,
)
# PrepareShader's body, between its braces.
PREPARE: re.Pattern[str] = re.compile(
    r"(void PrepareShader\(GLint shaderNum\) \{\n)(.*?)(\n}\n)", re.DOTALL
)
# From "GLint success;" to the brace that closes "if (!success)", around one
# glValidateProgram. Group 1 is the indent, group 2 the program.
VALIDATE: re.Pattern[str] = re.compile(
    r"^( +)GLint success;\n\n +glValidateProgram\((.*?)\);\n.*?\n\1}\n\n",
    re.DOTALL | re.MULTILINE,
)
LOG_SIZE: re.Pattern[str] = re.compile(r"#define MAX_INFO_LOG_SIZE 2048\n\n?")
# The include of gltools.h, with or without a comment after it.
GLTOOLS: re.Pattern[str] = re.compile(
    r'^#include "../../shared/gltools\.h".*\n', re.MULTILINE
)
INCLUDE: str = '#include "../../shared/shader_loader.h"\n'


def prepare_body(old: str) -> str:
    """Write PrepareShader's new body from what the old one loaded.

    Args:
        old: The old body.

    Returns:
        str: The new body, keeping any uniform lookups the old one ended with.
    """
    lines: list[str] = ["  const std::string name = shaderNames[shaderNum];"]
    shaders: list[str] = []
    for array, kind, extension in (
        ("vShader", "GL_VERTEX_SHADER", "vs"),
        ("fShader", "GL_FRAGMENT_SHADER", "fs"),
    ):
        if f"{array}[shaderNum] = glCreateShader" in old:
            lines.append(
                f"  {array}[shaderNum] = gltLoadShader({kind},"
                f' "./shaders/" + name + ".{extension}");'
            )
            shaders.append(f"{array}[shaderNum]")
    lines.append(
        f"  progObj[shaderNum] = gltLinkProgram({{{', '.join(shaders)}}});\n"
    )
    # What follows the link check: the lookups of vertexblend, then the flag.
    lines.append(old[old.rindex("\n  }\n") + len("\n  }\n") :].lstrip("\n"))
    return "\n".join(lines)


def main() -> None:
    """Rewrite each demo that has its own LoadShaderText."""
    for path in sorted(SRC.glob("chapt1[678]/*/*.cpp")):
        text: str = path.read_text()
        if "GLchar* LoadShaderText" not in text:
            continue
        text = LOAD_TEXT.sub("", text)
        text = PREPARE.sub(
            lambda match: match[1] + prepare_body(match[2]) + match[3], text
        )
        text = VALIDATE.sub(r"\1gltValidateProgram(\2);\n", text)
        text = LOG_SIZE.sub("", text)
        text = GLTOOLS.sub(lambda match: match[0] + INCLUDE, text, count=1)
        path.write_text(text)
        print(path.relative_to(SRC))


if __name__ == "__main__":
    main()
