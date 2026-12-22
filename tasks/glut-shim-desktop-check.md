# Run the GLUT shim on the Wayland desktop, then choose the default GLUT

**Status:** blocked **Priority:** 3 **Difficulty:** 1

**Blocked on:** the maintainer running the shim build on his Wayland desktop.

**Recheck:** `make run-c GLUT=glfw DEMO=chapt03/star` (and the demos below) on the
desktop; cleared when they open as native Wayland windows, draw, and respond.

**Created:** 2026-12-22 (William Emerison Six <billsix@gmail.com>, from the overnight
batch)

**Source:** `tasks/archive/2026/12/22/glut-shim-on-glfw.md` ("Left for the maintainer").

## BLUF

The GLUT shim on GLFW (`SB4_GLUT=glfw`) ran every demo under Xvfb and 86 of 88 on weston
in the container, but not yet on a real Wayland desktop. Done means: the maintainer has
run it there, the result is recorded here, and he has decided whether `SB4_GLUT=glfw`
becomes the Linux default (proposed — needs go-ahead).

## Context

- The shim is `examples/glut_shim/`; how it maps GLUT onto GLFW is in the archived task
  above. `make run-c GLUT=glfw` builds `build/cmake-ctr-glfw` and keeps the session's
  Wayland variables, so GLFW opens a Wayland window. For an XWayland side-by-side, in
  `make shell`: `SB4_GLFW_PLATFORM=x11 GLUT=glfw tools/run_c_demo.sh chapt03/star`.
- During the overnight batch, a test run reached this desktop by accident and opened 54
  demos (chapters 1 to 10) for about 5 seconds each; all stayed alive (no pixels were
  captured).

## Plan

1. `[HOST] make run-c GLUT=glfw DEMO=<demo>` for `chapt01/block` (arrow keys),
   `chapt03/star` (right-click menu, sub-menus), `chapt14/shadowmap` (entries that
   change), `chapt15/shaders` (ImGui panel plus menu), `chapt06/motionblur`,
   `chapt02/simple` (single-buffered) and `chapt18/hdrbloom`.
2. Report per demo: opened, drew right, keys/mouse/menus responded, any `glut shim:`
   line on stderr, and HiDPI scaling if the display is scaled.
3. If all is well, decide the default: (a) keep freeglut, or (b) make `SB4_GLUT=glfw`
   the Linux default (one line in `CMakeLists.txt`, plus `README.md` and `CLAUDE.md`).
