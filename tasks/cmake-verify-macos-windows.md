# Verify the CMake build on macOS and Windows, then delete the old project trees

**Status:** in progress. The default build (`-DSB4_GLUT=freeglut`) succeeds on macOS and
on Windows, and many demos were run on Windows (reported by William Emerison Six
<billsix@gmail.com>, 2026-12-31). Left, all the maintainer's: the check demos below, the
second build (`-DSB4_GLUT=glfw`) on both, and the decision to delete the old trees.

**Priority:** 5

**Difficulty:** 4 (the maintainer's runs; fixes depend on what they print)

**Created:** 2026-11-23

**Depends on:** merge of branch `cmake-stage2` (the CMake build, archived task
`tasks/archive/2026/11/23/cmake-crossplatform-build.md`)

## BLUF

The default CMake build succeeds on Linux, macOS and Windows. Done means: on macOS and
on Windows (Visual Studio 2022) the build succeeds both ways, with the platform GLUT
(`-DSB4_GLUT=freeglut`, the default) and with the GLUT shim on GLFW (`-DSB4_GLUT=glfw`),
both loading OpenGL through glad 2; `chapt01/block` and the four check demos below run;
then the other chapters are widened, and the per-platform trees under
`examples/projects/` (Makefiles, Xcode, Visual Studio: about 280 files, which no longer
build since `GLee.c` was deleted) are deleted.

## Context

- `README.md` has the commands. On Windows, freeglut 3.8.0 is downloaded and built
  static by CMake (`SB4_FETCH_FREEGLUT`, default ON there). On macOS the system GLUT
  framework is used.
- With `-DSB4_GLUT=glfw`, GLFW 3.4 is downloaded and built by CMake on Windows and macOS
  (`SB4_FETCH_GLFW`, default ON there). The shim (`examples/glut_shim/`) was built and
  run on Linux only (X11 under Xvfb, Wayland under a headless weston:
  `tasks/archive/2026/12/22/glut-shim-on-glfw.md`). On macOS GLFW asks for the default
  context, a legacy 2.1 one, which is what the demos need.
- The loader is glad 2 (`examples/src/shared/glad/`,
  `tasks/reference/gltools-framework.md`): under freeglut and Apple's GLUT it loads with
  glad's own loader (WGL plus the `opengl32.dll` exports on Windows, the OpenGL
  framework on macOS); under the shim through `glfwGetProcAddress`. A demo that cannot
  load prints `Could not load the OpenGL entry points (glad).` and exits.
- `tasks/reference/windows-build-history.md` records how the old Visual Studio projects
  failed (NuGet `nupengl.core`) and `tasks/reference/audit-summary.md` the plan and
  findings. The first error message is wanted verbatim, not summarized.
- Chapters 19 (Win32/MFC), 20 (Carbon/Cocoa) and 22 are not in the CMake build.

## Plan

1. Maintainer, macOS, from the repository root (each build directory is separate, so the
   two can sit side by side):

   ```sh
   cmake -B build/cmake && cmake --build build/cmake                                  # Apple GLUT + glad
   cmake -B build/cmake-glfw -DSB4_GLUT=glfw && cmake --build build/cmake-glfw        # GLUT shim + GLFW + glad
   ```

   Run each demo from its own directory, in both trees (`build/cmake/bin/...` and
   `build/cmake-glfw/bin/...`), for example
   `(cd build/cmake-glfw/bin/chapt01/block && ./block)`: `chapt01/block` (textures,
   arrow keys), `chapt03/star` (right-click menu with a sub-menu), `chapt14/shadowmap`
   (a menu whose entries change after a choice), `chapt15/shaders` (GLSL, an ImGui panel
   and a right-click menu together), `chapt18/hdrbloom` (framebuffer objects, float
   textures).

2. Maintainer, Windows, Visual Studio 2022 Developer prompt, the same two builds with
   `--config Release` on each `cmake --build`; the demos are under
   `build\cmake\bin\<chapter>\<demo>\Release\` or beside it (report which).
   `chapt01/block` first.

3. What to report, per platform and per build (`freeglut` or `glfw`): the first
   configure or compile error verbatim; for each demo, whether a window opened, whether
   it drew (a screenshot of `block` and of an open `star` sub-menu helps), whether the
   menu opened on the right button and its choice took effect, and anything the demo
   printed (a GLFW error line starts with `glut shim: GLFW error`).

4. Fix what fails, one platform at a time, widening after `block` works.

5. When both platforms build, delete `examples/projects/` and the `.gitignore` entries
   for the per-demo Linux binaries, and update `CLAUDE.md` and
   `tasks/reference/build-and-imgui-fork.md` (which still describes the old layout).

## Open questions

None.

## History

- 2026-11-23: filed when the Linux half of the CMake task was archived, at the
  maintainer's request.
- 2026-12-22: widened to test the GLUT shim on GLFW and the glad 2 loader, which
  replaced GLee (`tasks/archive/2026/12/22/glut-shim-on-glfw.md`).
- 2026-12-31: the maintainer built it on macOS and on Windows with the README's default
  commands. macOS needed one fix
  (`tasks/archive/2026/12/31/macos-glu-callback-type.md`), and `chapt15/shaders` failed
  when run (`tasks/chapt15-shaders-imgui-on-opengl-2.md`). On Windows, PowerShell
  rejected the `&&` of the README's command (Windows PowerShell 5.1 does not have it),
  so the README gives two lines; and Windows refused to start `chapt05/shinyjet`
  (`tasks/windows-blocks-shinyjet.md`), while many other demos ran.
