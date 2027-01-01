# operations.py
# Demonstrates per-channel pixel transfer operations: flip, zoom,
# isolated R/G/B channels, B&W conversion, color inversion. C++ used a
# right-click GLUT menu; replaced here with an ImGui radio panel.
# OpenGL SuperBible, Chapter 7
# Python port of Operations.cpp by Richard S. Wright Jr.

import dataclasses
import os
import sys
import typing

import glfw
import numpy as np
import OpenGL.GL as GL
import OpenGL.GLU as GLU
from imgui_bundle import imgui
from imgui_bundle.python_backends.glfw_backend import GlfwRenderer
from OpenGL.constant import Constant

PWD: str = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(PWD)))
import _common  # noqa: E402
from _picture import Picture, load_picture  # noqa: E402

ASSET_DIR: str = _common.asset_dir(PWD)

# The menu's entries, by the names the C++ gives them
MENU_DRAW_PIXELS: int = 1
MENU_FLIP_PIXELS: int = 2
MENU_ZOOM_PIXELS: int = 3
MENU_JUST_RED: int = 4
MENU_JUST_GREEN: int = 5
MENU_JUST_BLUE: int = 6
MENU_BLACK_AND_WHITE: int = 7
MENU_INVERT_COLORS: int = 8


@dataclasses.dataclass
class AppState:
    """The app's mutable state; the one instance is ``state`` below."""

    # glfw window handle; set in main()
    window: typing.Any = None
    image_data: np.ndarray | None = None
    image_w: int = 0
    image_h: int = 0
    image_fmt: Constant = GL.GL_RGB

    i_render_mode: int = MENU_DRAW_PIXELS


state: AppState = AppState()


def load_image() -> None:
    picture: Picture = load_picture(os.path.join(ASSET_DIR, "horse.tga"))
    state.image_w = picture.width
    state.image_h = picture.height
    state.image_fmt = picture.format
    state.image_data = picture.pixels


def render_scene() -> None:
    GL.glClear(GL.GL_COLOR_BUFFER_BIT)
    GL.glRasterPos2i(0, 0)

    modified: np.ndarray | None = None
    modified_fmt: Constant = state.image_fmt

    if state.i_render_mode == MENU_FLIP_PIXELS:
        # Flip
        GL.glPixelZoom(-1.0, -1.0)
        GL.glRasterPos2i(state.image_w, state.image_h)
    elif state.i_render_mode == MENU_ZOOM_PIXELS:
        # Zoom
        viewport: np.ndarray = GL.glGetIntegerv(GL.GL_VIEWPORT)
        GL.glPixelZoom(viewport[2] / state.image_w, viewport[3] / state.image_h)
    elif state.i_render_mode == MENU_JUST_RED:
        GL.glPixelTransferf(GL.GL_RED_SCALE, 1.0)
        GL.glPixelTransferf(GL.GL_GREEN_SCALE, 0.0)
        GL.glPixelTransferf(GL.GL_BLUE_SCALE, 0.0)
    elif state.i_render_mode == MENU_JUST_GREEN:
        GL.glPixelTransferf(GL.GL_RED_SCALE, 0.0)
        GL.glPixelTransferf(GL.GL_GREEN_SCALE, 1.0)
        GL.glPixelTransferf(GL.GL_BLUE_SCALE, 0.0)
    elif state.i_render_mode == MENU_JUST_BLUE:
        GL.glPixelTransferf(GL.GL_RED_SCALE, 0.0)
        GL.glPixelTransferf(GL.GL_GREEN_SCALE, 0.0)
        GL.glPixelTransferf(GL.GL_BLUE_SCALE, 1.0)
    elif state.i_render_mode == MENU_BLACK_AND_WHITE:
        # Black & white. C++ did this via glPixelTransfer scale + a
        # GL_LUMINANCE readback round-trip; same math (Rec. 601 weights)
        # in numpy, no driver dependency.
        weights: np.ndarray = np.array([0.30, 0.59, 0.11], dtype=np.float32)
        lum: np.ndarray = (
            state.image_data[:, :, :3].astype(np.float32) @ weights
        )
        modified = np.ascontiguousarray(np.clip(lum, 0, 255).astype(np.uint8))
        modified_fmt = GL.GL_LUMINANCE
    elif state.i_render_mode == MENU_INVERT_COLORS:
        # C++ used glPixelMapfv with 255 entries to invert via lookup.
        # Mesa segfaults on the non-power-of-2 size, and the array was
        # one short for a full 0..255 mapping anyway. Plain numpy.
        modified = np.ascontiguousarray(255 - state.image_data[:, :, :3])
        modified_fmt = GL.GL_RGB

    if modified is None:
        GL.glDrawPixels(
            state.image_w,
            state.image_h,
            state.image_fmt,
            GL.GL_UNSIGNED_BYTE,
            state.image_data,
        )
    else:
        GL.glDrawPixels(
            state.image_w,
            state.image_h,
            modified_fmt,
            GL.GL_UNSIGNED_BYTE,
            modified,
        )

    # Reset
    GL.glPixelTransferf(GL.GL_RED_SCALE, 1.0)
    GL.glPixelTransferf(GL.GL_GREEN_SCALE, 1.0)
    GL.glPixelTransferf(GL.GL_BLUE_SCALE, 1.0)
    GL.glPixelZoom(1.0, 1.0)


def setup_rc() -> None:
    GL.glClearColor(0.0, 0.0, 0.0, 0.0)
    GL.glPixelStorei(GL.GL_UNPACK_ALIGNMENT, 1)
    load_image()


def change_size(w: int, h: int) -> None:
    if h == 0:
        h = 1
    GL.glViewport(0, 0, w, h)
    GL.glMatrixMode(GL.GL_PROJECTION)
    GL.glLoadIdentity()
    GLU.gluOrtho2D(0.0, float(w), 0.0, float(h))
    GL.glMatrixMode(GL.GL_MODELVIEW)
    GL.glLoadIdentity()


def on_framebuffer_size(_window: typing.Any, w: int, h: int) -> None:
    change_size(w, h)


def on_key(
    window: typing.Any,
    key: int,
    _scancode: int,
    action: int,
    _mods: int,
) -> None:
    if key == glfw.KEY_ESCAPE and action == glfw.PRESS:
        glfw.set_window_should_close(window, True)


def _set_mode(value: int) -> None:
    state.i_render_mode = value


def imgui_menubar() -> None:
    # All controls live in the top menubar (no keyboard nav besides Esc,
    # which the File -> Quit item covers).
    if not imgui.begin_main_menu_bar():
        return
    if imgui.begin_menu("File", True):
        _common.menu_action(
            "Quit",
            "Esc",
            lambda: glfw.set_window_should_close(state.window, True),
        )
        imgui.end_menu()
    _common.draw_view_menu(state.window)
    if imgui.begin_menu("Operations", True):
        label: str
        value: int
        for label, value in [
            ("Draw Pixels", MENU_DRAW_PIXELS),
            ("Flip Pixels", MENU_FLIP_PIXELS),
            ("Zoom Pixels", MENU_ZOOM_PIXELS),
            ("Just Red Channel", MENU_JUST_RED),
            ("Just Green Channel", MENU_JUST_GREEN),
            ("Just Blue Channel", MENU_JUST_BLUE),
            ("Black and White", MENU_BLACK_AND_WHITE),
            ("Invert Colors", MENU_INVERT_COLORS),
        ]:
            _common.menu_action(
                label,
                "",
                lambda v=value: _set_mode(v),
                selected=(state.i_render_mode == value),
            )
        imgui.end_menu()
    imgui.end_main_menu_bar()


def main() -> None:
    if not glfw.init():
        sys.exit(1)
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 1)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 4)

    window: typing.Any = glfw.create_window(  # glfw window handle
        800,
        600,
        "OpenGL Image Operations",
        None,
        None,
    )
    if not window:
        glfw.terminate()
        sys.exit(1)

    state.window = window
    glfw.make_context_current(window)
    glfw.set_framebuffer_size_callback(window, on_framebuffer_size)

    imgui.create_context()
    impl: GlfwRenderer = GlfwRenderer(window)
    # Set our key callback AFTER GlfwRenderer -- it installs its own glfw
    # key callback that doesn't chain, so Esc must be registered last.
    glfw.set_key_callback(window, on_key)

    setup_rc()
    size: tuple[int, int] = glfw.get_framebuffer_size(window)
    change_size(size[0], size[1])

    while not glfw.window_should_close(window):
        glfw.poll_events()
        impl.process_inputs()

        render_scene()

        imgui.new_frame()
        imgui_menubar()
        imgui.render()
        impl.render(imgui.get_draw_data())

        glfw.swap_buffers(window)

    impl.shutdown()
    glfw.terminate()


if __name__ == "__main__":
    main()
