"""Name the menu entries, and the matrix guards nested in another guard.

Runs once, on the tree that ``constants_and_loops.py`` leaves: the guards are
found by line number.

Usage: ``python3 tasks/adhoc/cpp-names-and-constants/menu_and_guard_names.py``
"""

import pathlib
import re

SRC: pathlib.Path = pathlib.Path(__file__).resolve().parents[3] / "examples/src"
# File, and for each line with a nested guard what its matrix places.
GUARDS: dict[str, dict[int, str]] = {
    "chapt04/sphereworld/sphereworld.cpp": {76: "sphere", 82: "torus", 86: "moon"},
    "chapt05/sphereworld/sphereworld.cpp": {122: "moon", 158: "shadow"},
    "chapt06/fogged/fogged.cpp": {129: "moon", 165: "shadow"},
    "chapt06/multisample/multisample.cpp": {124: "moon", 160: "shadow"},
    "chapt06/reflection/reflection.cpp": {87: "moon", 108: "reflection"},
    "chapt06/sphereworld/sphereworld.cpp": {137: "moon", 175: "shadow"},
    "chapt08/sphereworld/sphereworld.cpp": {182: "moon", 222: "shadow"},
    "chapt09/cubemap/cubemap.cpp": {190: "sphere", 195: "texture"},
    "chapt09/multitexture/multitexture.cpp": {248: "sphere", 254: "texture"},
    "chapt09/sphereworld/sphereworld.cpp": {184: "moon", 224: "shadow"},
    "chapt10/snowman/snowman.cpp": {106: "body", 132: "hat"},
    "chapt11/sphereworld/sphereworld.cpp": {232: "moon", 284: "shadow"},
    "chapt11/thunderbird/thunderbird.cpp": {178: "body"},
    "chapt11/thundergl/thundergl.cpp": {
        412: "texture",
        436: "bird",
        445: "bird",
        454: "bird",
        463: "bird",
    },
    "chapt11/vbo/thundergl.cpp": {
        412: "texture",
        436: "bird",
        445: "bird",
        454: "bird",
        463: "bird",
    },
    "chapt12/moons/moons.cpp": {47: "earth", 64: "mars"},
    "chapt12/planets/planets.cpp": {
        52: "mercury",
        61: "venus",
        70: "earth",
        79: "mars",
    },
    "chapt18/fboenvmap/fboenvmap.cpp": {354: "modelview", 380: "face"},
}
# File, the first menu value, and the entries' names from that value on.
MENUS: dict[str, tuple[int, str]] = {
    "chapt03/star/star.cpp": (1, "SOLID OUTLINE POINTS EDGES_ON EDGES_OFF"),
    "chapt03/triangle/triangle.cpp": (1, "DEPTH_TEST CULL_FACE OUTLINE_BACK"),
    "chapt05/spot/spot.cpp": (
        1,
        "FLAT_SHADING SMOOTH_SHADING LOW_TESS MEDIUM_TESS HIGH_TESS",
    ),
    "chapt06/smoother/smoother.cpp": (1, "ANTIALIASED NORMAL"),
    "chapt07/imaging/imaging.cpp": (
        0,
        "SAVE_IMAGE RAW_IMAGE INCREASE_CONTRAST INVERT_COLOR EMBOSS SHARPEN"
        " HISTOGRAM",
    ),
    "chapt07/operations/operations.cpp": (
        0,
        "SAVE_IMAGE DRAW_PIXELS FLIP_PIXELS ZOOM_PIXELS JUST_RED JUST_GREEN"
        " JUST_BLUE BLACK_AND_WHITE INVERT_COLORS",
    ),
    "chapt08/tunnel/tunnel.cpp": (
        0,
        "NEAREST LINEAR NEAREST_MIPMAP_NEAREST NEAREST_MIPMAP_LINEAR"
        " LINEAR_MIPMAP_NEAREST LINEAR_MIPMAP_LINEAR",
    ),
    "chapt09/anisotropic/anisotropic.cpp": (
        0,
        "NEAREST LINEAR NEAREST_MIPMAP_NEAREST NEAREST_MIPMAP_LINEAR"
        " LINEAR_MIPMAP_NEAREST LINEAR_MIPMAP_LINEAR ANISOTROPIC_ON"
        " ANISOTROPIC_OFF",
    ),
    "chapt09/pointsprites/pointsprites.cpp": (
        1,
        "NORMAL_POINTS ANTIALIASED_POINTS POINT_SPRITES",
    ),
    "chapt09/texgen/texgen.cpp": (1, "OBJECT_LINEAR EYE_LINEAR SPHERE_MAP"),
    "chapt11/sphereworld/sphereworld.cpp": (0, "WITHOUT_LISTS WITH_LISTS"),
    "chapt11/starrynight/starrynight.cpp": (
        1,
        "NORMAL_POINTS ANTIALIASED_POINTS POINT_SPRITES",
    ),
    "chapt13/occquery/occquery.cpp": (
        1,
        "TOGGLE_OCCLUSION TOGGLE_BOUNDING_VOLUME FIRST_SHAPE",
    ),
    "chapt14/shadowmap/shadowmap.cpp": (
        1,
        "TOGGLE_SHADOWS TOGGLE_SHADOW_MAP TOGGLE_CONTROL",
    ),
    "chapt15/shaders/shaders.cpp": (
        1,
        "TOGGLE_VERTEX_SHADER TOGGLE_FRAGMENT_SHADER TOGGLE_FLICKER",
    ),
    "chapt16/vertexblend/vertexblend.cpp": (1, "TOGGLE_BLENDING TOGGLE_BONES"),
    "chapt17/imageproc/imageproc.cpp": (6, "FIRST_SHADER"),
    "chapt18/fbodrawbuffers/fbodrawbuffers.cpp": (
        1,
        "TOGGLE_DRAW_BUFFERS TOGGLE_POST_PROCESSING",
    ),
    "chapt18/fboenvmap/fboenvmap.cpp": (
        1,
        "TOGGLE_ENV_MAP TOGGLE_SHOW_ENV_MAP TOGGLE_FBO",
    ),
    "chapt18/fboshadowmap/fboshadowmap.cpp": (
        1,
        "TOGGLE_SHADOWS TOGGLE_SHADOW_MAP TOGGLE_CONTROL TOGGLE_FBO",
    ),
    "chapt18/pixbufobj/pixbufobj.cpp": (
        1,
        "TOGGLE_PBOS TOGGLE_MOTION_BLUR STREAM_DRAW STREAM_READ STREAM_COPY"
        " STATIC_DRAW STATIC_READ STATIC_COPY DYNAMIC_DRAW DYNAMIC_READ"
        " DYNAMIC_COPY",
    ),
    "chapt18/texfloat/texfloat.cpp": (
        1,
        "CLAMPED TRIVIAL IRIS WHITEBALANCE FIRST_EXR",
    ),
}
# "case 3:", "glutAddMenuEntry("text", 3)", "glutChangeToMenuEntry(3, "text",
# 3)" (whose first number is a position, not a value), and the comparisons and
# subtractions of the value. Group 1 is what stands before the number, group 2
# the number.
USE: re.Pattern[str] = re.compile(
    r'(\bcase |glutAddMenuEntry\("[^"]*", '
    r'|glutChangeToMenuEntry\(\s*\d+,\s*"[^"]*",\s*'
    r"|value == |value - |iMethod == |iRenderMode = |iMethod = )(\d+)\b"
)
# The first line of a function.
FUNCTION: re.Pattern[str] = re.compile(r"^\w[^\n;=]*\([^;{]*\) \{$", re.MULTILINE)


def name_menu(text: str, first: int, names: list[str]) -> str:
    """Declare the names of a menu's values and use them.

    Args:
        text: The source of the program.
        first: The value of the first name.
        names: The names, without ``MENU_``.

    Returns:
        str: The new source.
    """
    values: dict[int, str] = {
        first + index: f"MENU_{name}" for index, name in enumerate(names)
    }
    new: str = USE.sub(
        lambda match: match[1] + values.get(int(match[2]), match[2]), text
    )
    use: int = min(
        found
        for name in values.values()
        if (found := new.find(name)) >= 0
    )
    starts: list[int] = [m.start() for m in FUNCTION.finditer(new, 0, use)]
    # A use before every function is a file-scope variable's first value.
    at: int = starts[-1] if starts and starts[-1] < use else 0
    if new.rfind("\n}", 0, use) > at or at == 0:
        at = new.rindex("\n", 0, use) + 1
    while new[new.rindex("\n", 0, at - 1) + 1 :].startswith("//"):
        at = new.rindex("\n", 0, at - 1) + 1
    lines: list[str] = [
        f"constexpr int {name} = {value};\n" for value, name in values.items()
    ]
    declared: str = "// What each menu entry passes to ProcessMenu\n"
    return f"{new[:at]}{declared}{''.join(lines)}\n{new[at:]}"


def main() -> None:
    """Rewrite the programs in place."""
    for name, guards in GUARDS.items():
        path: pathlib.Path = SRC / name
        lines: list[str] = path.read_text(encoding="latin-1").split("\n")
        for number, what in guards.items():
            line: str = lines[number - 1]
            if "PushedMatrix pushed_matrix;" not in line:
                raise ValueError(f"{name}:{number} holds {line!r}")
            lines[number - 1] = line.replace("pushed_matrix", f"{what}_matrix")
        path.write_text("\n".join(lines), encoding="latin-1")
    for name, (first, names) in MENUS.items():
        path = SRC / name
        text: str = path.read_text(encoding="latin-1")
        path.write_text(name_menu(text, first, names.split()), encoding="latin-1")


if __name__ == "__main__":
    main()
