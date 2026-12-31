"""Run one demo of the Python port and record what each frame looked like.

    python tools/capture_python_frames.py DEMO.py FRAMES

One line per frame on standard output: a hash of the pixels in the back buffer,
the capabilities that are on, the depth of the matrix stacks, and what is
bound. The clock is replaced by one that moves 1/30 second a frame, and from
the third frame on a key is pressed each frame, so two runs of the same code
print the same lines. tools/capture_python_demos.sh runs it for every demo.
"""

from __future__ import annotations

import hashlib
import os
import random
import runpy
import sys
import time
from collections.abc import Callable
from typing import Any

import glfw
import OpenGL.GL as GL

CAPABILITIES: tuple[str, ...] = tuple(
    """
    GL_ALPHA_TEST GL_AUTO_NORMAL GL_BLEND GL_COLOR_LOGIC_OP
    GL_COLOR_MATERIAL GL_CULL_FACE GL_DEPTH_TEST GL_DITHER GL_FOG
    GL_LIGHT0 GL_LIGHT1 GL_LIGHT2 GL_LIGHTING GL_LINE_SMOOTH
    GL_LINE_STIPPLE GL_MULTISAMPLE GL_NORMALIZE GL_POINT_SMOOTH
    GL_POINT_SPRITE GL_POLYGON_OFFSET_FILL GL_POLYGON_SMOOTH
    GL_POLYGON_STIPPLE GL_RESCALE_NORMAL GL_SCISSOR_TEST GL_STENCIL_TEST
    GL_TEXTURE_1D GL_TEXTURE_2D GL_TEXTURE_CUBE_MAP GL_TEXTURE_GEN_Q
    GL_TEXTURE_GEN_R GL_TEXTURE_GEN_S GL_TEXTURE_GEN_T GL_VERTEX_ARRAY
    GL_NORMAL_ARRAY GL_COLOR_ARRAY GL_TEXTURE_COORD_ARRAY
    """.split()
)
INTEGERS: tuple[str, ...] = tuple(
    """
    GL_MODELVIEW_STACK_DEPTH GL_PROJECTION_STACK_DEPTH
    GL_TEXTURE_STACK_DEPTH GL_ATTRIB_STACK_DEPTH GL_MATRIX_MODE
    GL_CURRENT_PROGRAM GL_ACTIVE_TEXTURE GL_TEXTURE_BINDING_2D
    GL_ARRAY_BUFFER_BINDING GL_ELEMENT_ARRAY_BUFFER_BINDING
    GL_PIXEL_PACK_BUFFER_BINDING GL_PIXEL_UNPACK_BUFFER_BINDING
    GL_FRAMEBUFFER_BINDING
    """.split()
)
KEYS: str = "WASD123456789 QERTYUIOPFGHJKLZXCVBNM0"


def main() -> None:
    path: str = os.path.abspath(sys.argv[1])
    frames: int = int(sys.argv[2])
    clock: list[float] = [1000.0]
    frame: list[int] = [0]
    key_callback: list[Callable[..., None] | None] = [None]
    swap: Callable[[Any], None] = glfw.swap_buffers
    set_key: Callable[..., Any] = glfw.set_key_callback
    get_key: Callable[[Any, int], int] = glfw.get_key

    def pressed() -> int:
        # 0 when no key is down; the arrows come after the letters and digits
        index: int = frame[0] - 3
        arrows: tuple[int, ...] = (
            glfw.KEY_UP,
            glfw.KEY_LEFT,
            glfw.KEY_DOWN,
            glfw.KEY_RIGHT,
        )
        if index < 0:
            return 0
        if index < len(arrows):
            return arrows[index]
        index -= len(arrows)
        return ord(KEYS[index]) if index < len(KEYS) else 0

    def record(window: Any) -> None:
        width: int
        height: int
        width, height = glfw.get_framebuffer_size(window)
        while GL.glGetError() != GL.GL_NO_ERROR:
            pass
        words: list[str] = []
        name: str
        for name in CAPABILITIES:
            try:
                if GL.glIsEnabled(getattr(GL, name)):
                    words.append(name[3:])
            except Exception:
                words.append(f"no:{name}")
        for name in INTEGERS:
            try:
                words.append(
                    f"{name[3:]}={GL.glGetIntegerv(getattr(GL, name))}"
                )
            except Exception:
                words.append(f"no:{name}")
        bound: int = GL.glGetIntegerv(GL.GL_PIXEL_PACK_BUFFER_BINDING)
        GL.glBindBuffer(GL.GL_PIXEL_PACK_BUFFER, 0)
        pixels: bytes = GL.glReadPixels(
            0,
            0,
            width,
            height,
            GL.GL_RGBA,
            GL.GL_UNSIGNED_BYTE,
            outputType=bytes,
        )
        GL.glBindBuffer(GL.GL_PIXEL_PACK_BUFFER, bound)
        digest: str = hashlib.sha256(pixels).hexdigest()[:16]
        colors: int = len(
            {pixels[i : i + 4] for i in range(0, len(pixels), 4 * 97)}
        )
        print(
            f"{frame[0]} {width}x{height} {digest} colors={colors}",
            *words,
            flush=True,
        )
        swap(window)
        frame[0] += 1
        clock[0] += 1.0 / 30.0
        key: int = pressed()
        if key and key_callback[0] is not None:
            key_callback[0](window, key, 0, glfw.PRESS, 0)
        if frame[0] >= frames:
            print("end", flush=True)
            os._exit(0)

    def remember(window: Any, callback: Callable[..., None] | None) -> Any:
        key_callback[0] = callback
        return set_key(window, callback)

    glfw.swap_buffers = record
    glfw.set_key_callback = remember
    glfw.get_key = lambda window, key: (
        glfw.PRESS if key == pressed() else get_key(window, key)
    )
    glfw.get_time = lambda: clock[0]
    time.monotonic = lambda: clock[0]
    time.time = lambda: clock[0]
    random.seed(0)
    sys.argv = [path]
    os.chdir(os.path.dirname(path))
    sys.path.insert(0, os.path.dirname(path))
    runpy.run_path(path, run_name="__main__")
    print("returned", flush=True)


if __name__ == "__main__":
    main()
