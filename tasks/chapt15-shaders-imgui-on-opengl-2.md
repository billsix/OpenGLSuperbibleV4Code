# `chapt15/shaders` fails on macOS over the shader version

**Status:** blocked (go-ahead: William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Blocked on:** the maintainer's run of the demo on macOS (milestone 2)

**Recheck:** ask whether `chapt15/shaders` opened on the Mac; only a Mac can show it.

**Priority:** 1

**Difficulty:** 2

**Created:** 2026-12-31

## BLUF

`chapt15/shaders` builds on macOS and fails when it runs, over the version of a shader.
The shader is not the demo's: it belongs to the ImGui panel. Done means the demo runs in
an OpenGL 2.1 context with GLSL 1.20, which is what macOS gives a program like this.

## Context (read first)

- The demo's own two shaders name no version, so they are GLSL 1.10 and compile there.
- It was the only demo that drew ImGui with the OpenGL 3 renderer
  (`contrib/imgui/imgui_impl_opengl3.cpp`), whose shaders start with `#version 130`.
  `chapt02/bounce`, `chapt05/ambient` and `chapt08/pyramid` use the OpenGL 2 renderer,
  which has no shaders.
- **Mesa can stand in for macOS:**
  `MESA_GL_VERSION_OVERRIDE=2.1 MESA_GLSL_VERSION_OVERRIDE=120`, and
  `MESA_EXTENSION_OVERRIDE=-GL_ARB_vertex_array_object` for the extension that macOS's
  2.1 context is believed to lack. Under the first two the demo crashed on Linux, in the
  link of ImGui's program.
- **Asking the OpenGL 3 renderer for `#version 120` is not enough:** it then runs under
  the first two settings, and calls a null `glGenVertexArrays` under the third.

## Milestones

1. The demo draws its panel with the OpenGL 2 renderer. Check: it runs under all three
   settings, its panel works, and the scene is as before. Commit: `ca2d9f3`.
2. The demo on macOS. Check, by the maintainer: `chapt15/shaders` opens, shows the scene
   and the panel, and prints no shader error.

## Notes

- **The exact message from macOS was not recorded**; the cause was found from the
  maintainer's report ("because of the shader version") and the stand-in above.
- **A crash of Mesa's, not the demo's:** with the version overrides, switching off both
  shaders in the panel crashes inside Mesa's shader cache, with the old renderer too.
  Set `MESA_SHADER_CACHE_DISABLE=true` to test that.
