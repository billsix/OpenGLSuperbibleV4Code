"""Reads, compiles and links the GLSL shaders of a demo.

Each function does one step of the sequence that ``chapt15/shaders`` writes
out in full. A demo cannot go on without its shaders, so a step that fails
prints OpenGL's info log to stderr and ends the program with status 1. The C++
demos have the same two functions in ``examples/src/shared/shader_loader.h``.
"""

import sys

import OpenGL.GL as GL
from OpenGL.constant import Constant


def load_shader(kind: Constant, path: str) -> int:
    """Read a shader's source from a file and compile it.

    Args:
        kind: ``GL_VERTEX_SHADER`` or ``GL_FRAGMENT_SHADER``.
        path: The file that holds the source.

    Returns:
        The shader's name.
    """
    with open(path) as source_file:
        source: str = source_file.read()
    shader: int = GL.glCreateShader(kind)
    GL.glShaderSource(shader, source)
    GL.glCompileShader(shader)
    if not GL.glGetShaderiv(shader, GL.GL_COMPILE_STATUS):
        log: str = GL.glGetShaderInfoLog(shader).decode()
        sys.exit(f"Shader {path} does not compile:\n{log}")
    return shader


def link_program(*shaders: int) -> int:
    """Attach the shaders to a new program object and link it.

    Args:
        shaders: The names that ``load_shader`` returned.

    Returns:
        The program's name.
    """
    program: int = GL.glCreateProgram()
    shader: int
    for shader in shaders:
        GL.glAttachShader(program, shader)
    GL.glLinkProgram(program)
    if not GL.glGetProgramiv(program, GL.GL_LINK_STATUS):
        log: str = GL.glGetProgramInfoLog(program).decode()
        sys.exit(f"Shader program does not link:\n{log}")
    return program
