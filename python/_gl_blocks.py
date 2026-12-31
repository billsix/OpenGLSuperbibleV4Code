"""Context managers for the state that gacalc's ``gl_state`` does not cover.

``gacalc.gl.gl_state`` has the ones for capabilities, programs, buffers and
framebuffers. The C++ demos use the guards of ``examples/src/shared/gl_state.h``
in the same places, so a demo's blocks are the same in both languages.
"""

from __future__ import annotations

import contextlib
from collections.abc import Generator

import OpenGL.GL as GL


@contextlib.contextmanager
def pushed_matrix() -> Generator[None]:
    """Save the current matrix, and put it back when the block ends.

    The matrix that is put back is the one of the stack that is current then:
    a block that changes ``glMatrixMode`` changes it back before it ends.
    """
    GL.glPushMatrix()
    try:
        yield
    finally:
        GL.glPopMatrix()
