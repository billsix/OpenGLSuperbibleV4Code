# A GLUT-shaped shim on GLFW, so the C++ demos run natively on Wayland

**Completed:** 2026-12-22 (go-ahead: William Emerison Six <billsix@gmail.com>,
2026-12-22, overnight batch)

**Created:** 2026-11-23

**Source:** the maintainer's question (William Emerison Six <billsix@gmail.com>,
2026-11-23): how hard is a GLUT-like wrapper on GLFW, with Wayland preferred over X;
findings from the session that also produced
`tasks/archive/2026/11/23/headless-demo-gaps.md`.

The unchanged demos build two ways: `SB4_GLUT=freeglut` (the default) and
`SB4_GLUT=glfw`, a GLUT subset over GLFW 3.4 in `examples/glut_shim/` that opens a
native Wayland window. GLee was replaced by glad 2 under both. Every demo built both
ways and ran under Xvfb (88 of 88 alive each way), and the shim build ran on weston (86
of 88; the two failures are the Xlib-only chapter 21 programs). The real Wayland desktop
check is the maintainer's: `tasks/glut-shim-desktop-check.md`.

## Decisions (William Emerison Six <billsix@gmail.com>, 2026-12-22)

The maintainer also asked for GLee to be replaced with a modern loader that serves the
fixed-function and the shader demos, and noted the interaction with the macOS and
Windows build (`tasks/cmake-verify-macos-windows.md`).

1. Build the GLFW shim even if freeglut's Wayland backend works; check that backend
   first and record the result. GLFW is the one current windowing library on Linux,
   Windows and macOS.
2. The shim lives in this repository, `examples/glut_shim/`.
3. The loader is glad 2, generated for `gl:compatibility` 2.1 plus the extensions the
   demos query (`tasks/reference/dependency-and-portability-audit.md`, section 3),
   loaded through `glfwGetProcAddress` under the shim. A header maps the demos' `GLEE_*`
   names onto glad's, so no demo changes. Not GLEW: Fedora's GLEW is built for GLX,
   which a Wayland-native (EGL) window does not have.
4. glad replaces GLee under both freeglut and the shim; `GLee.c` and `GLee.h` are
   deleted.
5. freeglut stays the default until the maintainer runs the shim on his Wayland desktop.
6. `tasks/cmake-verify-macos-windows.md` tests the shim plus glad on macOS and Windows.
7. Verification: every demo both ways under Xvfb, and under a Wayland compositor in the
   container if one runs nested; the maintainer's desktop run is the real check.

## What was done

Commits on branch `overnight-2026-12-22`: `72150f2` (freeglut's Wayland backend),
`98c6b58` (glad), `bdab6ee` (the shim), `c8dd6e8` (the macOS and Windows task),
`c30d628` (verification scripts).

1. **freeglut 3.8.0's Wayland backend does not run on a current compositor.** Built from
   source (`-DSB4_FETCH_FREEGLUT=ON -DFREEGLUT_WAYLAND=ON`), `chapt01/block`,
   `chapt05/spot` and `chapt15/shaders` compiled, and each exited at start-up on weston
   15.0.2 with `failed to discover all needed compositor interfaces`. freeglut binds
   `wl_shell` (`src/wayland/fg_init_wl.c`), which weston dropped in version 10 and which
   GNOME's mutter and KDE's KWin do not offer (they offer `xdg_wm_base`).
2. **glad 2 replaced GLee.** `tools/update-glad.sh` (`make update-glad`) generates glad
   2.0.8 in a temporary venv (`--reproducible`, `gl:compatibility=2.1`, 21 extensions,
   `c --loader`; two runs gave identical files) into `examples/src/shared/glad/`, with
   glad's MIT and Khronos's Apache 2.0 notices in its `LICENSE` and a `.clang-format`
   that turns formatting off. `examples/src/shared/sb4_gl_loader.h` maps the 21 `GLEE_*`
   names onto `GLAD_GL_*`. `gltools.h` defines `glutCreateWindow` as
   `sb4CreateWindowAndLoadGL`, which creates the window and then loads (glad's own
   loader under freeglut and Apple's GLUT, `glfwGetProcAddress` under the shim). The
   demo sources did not change. The ImGui OpenGL3 renderer (one include line in the
   vendored fork) includes the new header, and CMake defines `GL_MAJOR_VERSION` and
   `GL_MINOR_VERSION` for it, since a 2.1 loader does not declare those 3.0 enums.
   `SB4_LOADER` was removed.
3. **The shim** (`examples/glut_shim/`, `glut_shim.cpp` 936 lines plus a 189-line
   `GL/glut.h` with freeglut's constant values):
   - one GLFW window, always double-buffered; depth, stencil and 4x multisampling from
     the display mode; a `GLUT_SINGLE` demo (`chapt02/glrect`, `chapt02/simple`) is
     swapped after its display callback;
   - the loop waits for events until the next timer, fires due timers in order, runs
     idle, then display; `glutLeaveMainLoop` and `GLUT_ACTION_ON_WINDOW_CLOSE`;
   - keyboard (text from the character callback, control characters and Ctrl+letter from
     the key callback), special keys with repeat, key-up callbacks, mouse positions in
     framebuffer pixels, wheel as the wheel callback or buttons 3 and 4;
   - `glutGet` answers `GLUT_DISPLAY_MODE_POSSIBLE` with 0 when an accumulation buffer
     is asked for, so `chapt06/motionblur` uses its two-texture path under the shim;
   - menus are a Dear ImGui pop-up (the vendored 1.76, its own context and font texture)
     on the attached button, with sub-menus and `glutChangeToMenuEntry`; a chosen entry
     runs after the display callback with its menu current; GL state is saved and
     restored around the pop-up;
   - the solid and wire shapes are freeglut 3.8.0's `fg_geometry.c` and `fg_teapot.c`
     unchanged, under its `COPYING`, compiled against `fg_compat/`, a small stand-in for
     freeglut's internals;
   - `SB4_GLFW_PLATFORM=x11|wayland` overrides GLFW's platform choice.
4. **CMake and tools:** `SB4_GLUT=freeglut|glfw` (default freeglut), `SB4_FETCH_GLFW`
   (GLFW 3.4 from source, default on Windows and macOS), `make run-c GLUT=glfw`,
   `entrypoint/format.sh` covering `examples/glut_shim` and skipping the vendored glad
   and freeglut files, and `tools/run_cmake_demos_xvfb.sh` forcing X11 and taking
   `SCREEN`.
5. **Docs:** `CLAUDE.md`, `README.md`, `tasks/reference/gltools-framework.md` (a glad
   section replaced the GLee one), `tasks/reference/architecture-overview.md`,
   `tasks/reference/build-and-imgui-fork.md`,
   `tasks/reference/dependency-and-portability-audit.md` (status notes in sections 1 and
   3), and `tasks/cmake-verify-macos-windows.md` (both builds per platform, five demos,
   what to report).

The old per-platform Makefiles and project files compile `GLee.c`, so they no longer
build; the CMake build is the only build.

## Verification

All runs were in the project container (`make shell-exec`), Mesa's software renderer.

- **Builds:** freeglut + glad, 0 errors; shim + glad, 0 errors; master's GLee tree (the
  baseline), 0 errors.
- **Xvfb, 800x600 screen:** GLee + freeglut, glad + freeglut, and glad + shim each had
  88 of 88 demos alive and drawing.
- **GLee against glad (both freeglut), 800x600:** 70 captures identical; the 18 that
  differ are all animated (`chapt02/bounce`, `chapt08/toon`, the six `sphereworld`s and
  `chapt06/fogged` and `multisample`, `chapt11/thunderbird`, `thundergl`, `vbo`,
  `chapt06/reflection`, `chapt18/fboenvmap`, `fbodrawbuffers`, `pixbufobj`, `hdrbloom`),
  where a capture lands on a different frame each run.
- **freeglut against the shim, 800x600:** 16 identical, 72 differ. Most demos ask for an
  800x600 or larger window: freeglut's window ran past the screen edge and the shim's
  was fitted to it, so the scene was drawn at a different size. On a 1280x1024 screen
  `chapt01/block`, `chapt05/ambient`, `chapt14/shadowmap`, `chapt17/proctex` and
  `chapt16/vertexshaders` opened at their requested size both ways and the captures were
  identical.
- **freeglut against the shim, 1280x1024 (`SCREEN=1280x1024`):** 88 of 88 alive each
  way; 67 captures identical. 18 differ for animation (the same list as above), and the
  three chapter 7 imaging demos (`imageload`, `imaging`, `operations`) differ only in
  the window frame: the image inside is the same, but the freeglut window had no title
  bar in the capture.
- **Menus under Xvfb (xdotool):** `chapt03/star`'s right-click menu opened, its Mode
  sub-menu opened, and choosing Outline redrew the star as an outline;
  `chapt14/shadowmap`'s "Toggle shadows" turned the shadows off and the reopened menu
  read "(currently OFF)"; Esc closed the menu.
- **Wayland:** weston 15.0.2 and the Wayland headers were installed into the ephemeral
  container per run, never into the image. On weston's x11 backend (weston as a window
  on a private Xvfb), 86 of 88 shim demos were alive and drew, ImGui panels and the
  motion-blur fallback included. `chapt21/GLXBasics` and `chapt21/fonts` crashed: they
  are Xlib/GLX programs (no GLUT) and the run unset `DISPLAY`. On weston's headless
  backend every demo crashed in `glfwInit`: GLFW 3.4's Wayland code dereferences the
  seat, and the headless backend offers none.
- **Gates:** clang-format clean on the shim and loader files; ruff on
  `tools/gen_chapter_cmake.py` added no finding (its 15, 14 line-length and one
  f-string, are on master too); mdformat on the changed Markdown; shellcheck on the
  scripts (the one warning in `tools/run_cmake_demos_xvfb.sh`, SC2044, is on master).
  Formatters ran on changed files by name, since the container cannot run git in a
  worktree. `make image` was not run: the Dockerfile reads no file this work changed
  (`entrypoint/format.sh` is bind-mounted at run time), and every demo was built in the
  existing image. The repo has no `ci-local` target.

**Incident:** the first shim run under Xvfb did not force X11. GLFW 3.4 chose Wayland
from `XDG_SESSION_TYPE=wayland`, and libwayland's default socket in the mounted
`/run/user/1000` is the maintainer's GNOME desktop, so 54 demos (chapter 1 through
`chapt10/axes3d`) each opened for about 5 seconds on his real desktop before the run was
stopped. All 54 stayed alive. The Xvfb runner now unsets the Wayland variables and sets
`SB4_GLFW_PLATFORM=x11`, and the weston runs use a private `XDG_RUNTIME_DIR`.

## Left for the maintainer

- Run the shim on his Wayland desktop and decide the default:
  `tasks/glut-shim-desktop-check.md`.
- macOS and Windows: `tasks/cmake-verify-macos-windows.md`.

The one-shot scripts were deleted when this task was archived; they are in commit
`c30d628` under `tasks/adhoc/glut-shim-on-glfw/`.
