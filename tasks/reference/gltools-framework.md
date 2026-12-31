# The GLTools shared framework (`examples/src/shared/`)

**Reference doc** — the library every demo builds on. Verified against source
2026-08-02. Sibling docs: `architecture-overview.md`, `build-and-imgui-fork.md`,
`chapter-demo-inventory.md`, `chapt18-advanced-buffers.md`.

**Edition marker (verified):** this is unambiguously **4th-edition GLTools** —
immediate-mode `gltDraw*` helpers + `CVBOMesh`, ARB shader entry points, and an
extension loader (the book shipped GLee; the CMake build uses glad 2 since 2026-12-22).
The 5th-edition stack (`GLShaderManager`, `GLBatch`/`GLTriangleBatch`, `gltMake*`) is
**absent** repo-wide (grep confirmed empty). Don't expect 5th-ed APIs when comparing to
anything.

## Live/dead verdict (the part that saves you time)

| File | Status | Evidence |
| -- | -- | -- |
| `math3d.h`/`.cpp` | **LIVE (core)** | linked in every Makefile; 17 direct + universal transitive includes |
| `glframe.h` | **LIVE** | 28 includes; `GLFrame` used in 17 demos |
| `glfrustum.h` | **DEAD** | 0 includes (verified); calls a `m3d*f` API that **does not exist** here (only in a comment at `math3d.cpp:1024`) + case-wrong includes — a 5th-ed header orphaned in-tree; would not compile |
| `gltools.h`/`.cpp` | **LIVE (umbrella)** | 106 includes; `gltLoadImage` in 22, `gltDrawTorus` in 12, `gltDrawSphere` in 6 |
| `gl_state.h` | **LIVE** | 68 demos; not part of the book's GLTools (added 2026-12-31) |
| `shader_loader.h`/`.cpp` | **LIVE** | the 10 shader demos of chapters 16 to 18; not part of the book's GLTools (added 2026-12-31) |
| `sb4_gl_loader.h`/`.c`, `glad/` | **LIVE (universal)** | the extension loader in the CMake build (glad 2; replaced the book's GLee on 2026-12-22) |
| `TriangleMesh` | LIVE, marginal | 1 demo (`chapt11/thundergl`) |
| `VBOMesh` | **LIVE** | 5 demos |
| `stopwatch.h` | **LIVE** | 6 demos (animation timing) |
| `wglext.h` | LIVE, Win32-only | `#ifdef _WIN32` in `gltools.cpp`; compiled out elsewhere |
| `openexr-*/` | Vendored, single-consumer | only `chapt18/texfloat`; bundled libs for Win/Mac, **system** OpenEXR on Linux |

## `math3d.h` / `math3d.cpp` — the math core

C-array types, column-major, OpenGL-style. Vectors `M3DVector{2,3,4}{f,d}`
(`math3d.h:20-27`), matrices `M3DMatrix33{f,d}` (9) / `M3DMatrix44{f,d}` (16)
(`:33-46`).

- **Inline vector ops (header):** load/copy/add/subtract/scale (`:95-265`); **cross**
  `m3dCrossProduct` `:273`; **dot** `m3dDotProduct` `:290`; angle `:301`;
  length/normalize `m3dNormalizeVector` `:338`; distance-to-plane `:702`.
- **Inline matrix ops (header):** copy/get/set column & row `:386-492`;
  `m3dTransformVector3/4` `:541-579`; `m3dRotateVector` `:583`; translation builders
  `:630-656`; transpose `:672-685`.
- **Out-of-line (`math3d.cpp`):** `m3dLoadIdentity33/44` `:14`; **matrix multiply**
  `m3dMatrixMultiply44/33` `:84-143`; **rotation builders** (Rodrigues)
  `m3dRotationMatrix33/44` `:145-365`; **matrix inverse** `m3dInvertMatrix44`
  `:367-641`; `m3dProjectXY/XYZ` (gluProject replacements) `:702-761`; `m3dFindNormal`
  `:763`; `m3dGetPlaneEquation` `:807`; Catmull-Rom `:857`; `m3dRaySphereTest` `:914`;
  `m3dCalculateTangentBasis` (normal mapping) `:966`; **`m3dMakePlanarShadowMatrix`
  `:1026`** (the planar-shadow squash used by ch05/08 sphereworld).

**Latent internal inconsistencies (flagged, verify before relying):** `m3dCatmullRom`
declared (`:740`) vs `m3dCatmullRom3` defined (`math3d.cpp:857`); `m3dProjectXY` header
vs cpp signatures differ (`math3d.h:730` vs `math3d.cpp:702`); a `m3dMatrixMultiply` (no
`44`) and a mis-suffixed multiply exist (`math3d.cpp:96,127`). They compile only because
callers use the correctly-named overloads.

## `glframe.h` — the camera / actor frame (`GLFrame`)

An orthonormal reference frame (`glframe.h:13`): members `vOrigin`, `vForward` (-Z
look), `vUp` (+Y) (`:15-17`); the X axis is derived (`up × forward`), not stored. This
is the core placement abstraction (sphereworld camera, jet, etc.).

- Movement: `TranslateWorld/Local`, `MoveForward/Up/Right` (`:97-135`).
- **Matrix assembly:** `GetMatrix` `:138`; `GetCameraOrientation` (transposed,
  translation-free) `:169`; **`ApplyCameraTransform`** `:212`
  (`glMultMatrixf`+`glTranslatef`, the fast `gluLookAt` replacement);
  **`ApplyActorTransform`** `:236` (object placement).
- Rotations `RotateLocalX/Y/Z` `:246`; `Normalize` (re-orthonormalize) `:305`;
  `RotateWorld/Local` `:320-352`; conversions `LocalToWorld` `:359` / `WorldToLocal`
  `:380` (uses `m3dInvertMatrix44`).

## `gltools.h` / `gltools.cpp` — the umbrella utility header

`gltools.h` is the master include (106 demos) — brings in the loader header
`sb4_gl_loader.h` and the platform GL/GLU/GLUT headers (per-platform blocks), and
defines `glutCreateWindow` as `sb4CreateWindowAndLoadGL` so the loader runs once the
window's context exists. It also holds the endian swap helpers.

- **Geometry (immediate-mode `glBegin`/`glEnd`):** `gltDrawTorus` `gltools.cpp:180` (12
  demos), `gltDrawSphere` `:227` (6), `gltDrawUnitAxes` `:114` (GLU-quadric RGB axis
  gizmo). These are the 4th-ed `gltDraw*` helpers — no `gltMake*`, no `GLBatch`.
- **Pictures:** `gltLoadImage` returns a `GltImage` (width, height, internal format,
  channel order, and the pixels in a `std::vector`). It reads 8, 24 and 32-bit TGA files
  without RLE; a file it cannot read is named on stderr and ends the program with status
  1\. `gltLoadTGA` is the book's signature over the same reader, for chapters 19 and 20
  only: the caller calls `free()`. `gltWriteTGA` saves a screenshot.
- **Extension/version:** `gltGetOpenGLVersion` `:22`, `gltIsExtSupported` `:43`,
  `gltIsWGLExtSupported` (Win32) `:69`.

## `sb4_gl_loader.h` / `sb4_gl_loader.c` / `glad/` — the extension loader (universal)

**glad 2** (github.com/Dav1dde/glad), generated by `tools/update-glad.sh`
(`make update-glad`) for an OpenGL **2.1 compatibility** profile plus the 21 extensions
the demos test or call (the list is in the script), with glad's built-in loader. The
generated `glad/include/glad/gl.h`, `glad/include/KHR/khrplatform.h` and `glad/src/gl.c`
are third-party (MIT for glad, Apache 2.0 for the Khronos specifications;
`glad/LICENSE`) and never formatted (`glad/.clang-format`). CMake builds them as the
`sb4_glad` library.

- `sb4_gl_loader.h` includes `glad/gl.h` (which must come before any other GL header)
  and maps every `GLEE_*` name the demos test onto glad's `GLAD_GL_*` flag, so the demos
  read as printed.
- `sb4CreateWindowAndLoadGL` (`sb4_gl_loader.c`) calls `glutCreateWindow`, then
  `sb4LoadGL`: under the GLFW shim (`SB4_GLUT_GLFW`) `gladLoadGL(glfwGetProcAddress)`,
  which works for GLX, EGL (native Wayland), WGL and NSGL contexts; under freeglut and
  Apple's GLUT `gladLoaderLoadGL()` (GLX on Linux, WGL plus the `opengl32.dll` exports
  on Windows, the OpenGL framework on macOS). It exits with a message if loading fails.
- Every ImGui panel is drawn with the OpenGL 2 renderer. The vendored OpenGL 3 renderer
  is not built: its shaders ask for GLSL 1.30, and macOS gives these demos 1.20. A demo
  that has a shader program in use switches it off around
  `ImGui_ImplOpenGL2_RenderDrawData` (`chapt15/shaders`).

The book's loader, GLee 5.21 (© 2006 Ben Woodhouse, ~30k lines resolving entry points
through `glXGetProcAddress`/`wglGetProcAddress`), was deleted when glad replaced it; it
could not load in a native Wayland (EGL) process. The old per-platform Makefiles and
project files under `examples/projects/` still name `GLee.c` and no longer build.

## `shader_loader.h` / `shader_loader.cpp` — shaders from files

This project's own files, not the book's. `gltLoadShader(type, file)` compiles a file,
`gltLinkProgram({shaders})` links, and `gltValidateProgram(program)` validates a program
against the state of the moment, so a demo calls it before the first drawing that uses
the program. Each prints the file's name or OpenGL's info log and exits with status 1
when its step fails. `chapt15/shaders` does not use them: it is the book's first shader
demo, and it keeps the whole sequence written out.

## `gl_state.h` — scope guards for OpenGL state

This project's own header, not the book's. Each class sets a piece of OpenGL state in
its constructor and puts it back in its destructor, so a pair of braces shows how long
the change lasts:

```cpp
{
  const gl_state::Disabled disabled{GL_DEPTH_TEST, GL_LIGHTING};
  const gl_state::PushedMatrix pushed_matrix;
  glMultMatrixf(mShadowMatrix);
  DrawInhabitants(1);
}
```

| Guard | At the closing brace |
| -- | -- |
| `PushedMatrix`, `PushedAttributes` | pops the matrix or the attribute groups |
| `Enabled`, `Disabled` | puts each capability back as it was |
| `UsedProgram`, `BoundBuffer`, `BoundFramebuffer` | binds 0 |

- **A guard inside another guard's scope is named for what it places** (`moon_matrix`,
  `shadow_matrix`), so that it does not hide the outer one.
- **Every guard has a name.** An unnamed one is undone at the semicolon; the
  constructors are `[[nodiscard]]`, so g++ and clang++ warn.
- **What is current at the brace is what gets restored.** The matrix mode has to be the
  one the push was made in, and for a texture capability the active texture unit has to
  be the one that was active at the guard.
- **An `int` buffer name needs a `static_cast<GLuint>`.** Braces do not allow the
  narrowing: g++ only warns, clang++ (macOS) stops.
- **A guard restores; it does not replace a call that sets.** The sky-box demos
  (`chapt09/cubemap`, `chapt09/multitexture`, `chapt11/thundergl`, `chapt11/vbo`) turn
  texture generation off for the sky box and on for the model, and nothing enables it
  beforehand, so a `Disabled` around the sky box loses the reflection. Those calls stay
  bare.
- Also bare: `glBegin` / `glEnd`, client arrays, state set once in `SetupRC`, menu
  switches, and four demos with matrix pairs whose halves are in different blocks
  (`chapt01/block`, `chapt06/motionblur`, `chapt12/select`, `chapt18/fboenvmap`).

## Mesh classes & timing

- **`CTriangleMesh`** (`TriangleMesh.h`): an indexed triangle container. `AddTriangle`
  finds repeated vertices (within 1e-6) and builds an index array; `Draw()` uses client
  vertex arrays. The arrays are `std::vector`, so a mesh can be copied. 1 demo.
- **`CVBOMesh`** (`VBOMesh.h`): the same interface, but `EndMesh()` moves the arrays to
  buffer objects and `Draw()` reads them from there. It owns the buffer objects, so it
  cannot be copied. 5 demos. The two classes are nearly the same code; they stay two
  because chapter 11 compares the two ways of drawing.
- **`CStopWatch`** (`stopwatch.h`): elapsed seconds on `std::chrono::steady_clock`.

## OpenEXR (vendored)

Full bundled **OpenEXR 1.4.0** with prebuilt Windows `.lib` + Mac `.a`. **Only
`chapt18/texfloat` uses it** (`#include <ImfRgbaFile.h>` `texfloat.cpp:8`, loads
`openexr-images/*.exr`). Nuance: the **Linux** Makefile links *system* OpenEXR
(`-I/usr/local/include/OpenEXR -lIlmImf -lIlmThread`), not these subtrees — the bundled
libs exist to satisfy the Windows/Mac projects that have no system package. See
`chapt18-advanced-buffers.md`.
