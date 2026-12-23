# Apply the naming and scope rules, per language

**Completed:** 2026-12-23, by the agent in an overnight batch authorized by William
Emerison Six <billsix@gmail.com>. Created 2026-11-25 (William Emerison Six
<billsix@gmail.com>: "make a task in all of my repos for my projects in /mnt/sda1 to
apply them, per language").

**Source:** github.com/billsix/towersofhanoi
`tasks/apply-naming-and-scope-rules-per-language-across-repositories.md` (the fleet task
that wrote this one). The five rules (inline what is used once, two uses do not
automatically earn a name, declare at the point of use, nest a one-caller helper, shadow
on purpose) are in github.com/billsix/runClaudeInContainer `tasks/reference/`, each
language's standard.

## Scope

The maintainer's code: `python/`, `tools/`, `examples/glut_shim/glut_shim.cpp` and
`examples/src/shared/sb4_gl_loader.{h,c}`. Left out: the rest of `examples/` (the book
authors' C++, which `CLAUDE.md` says not to modernize) and the vendored
`contrib/imgui/`, glad, OpenEXR and freeglut shapes. `entrypoint/*.sh` was done in the
fleet pass of 2026-11-26.

## What changed (Python only)

Locals named once and read once, now written where they are read:

- The shader path passed to `open()` in `prepare_shader` of `vertexblend`,
  `fragmentshaders`, `imageproc`, `fbodrawbuffers` and `texfloat` (the form `lighting`
  and `bumpmap` already had), and the two paths in `chapt11/_thunderbird_data.py`.
- `n_faces` (`vbo`), `inv` (`toon`), `m44` (`vertexblend`), and `proj_t` and `mv_t`
  (`fboshadowmap`, whose comment now names the transposes as the code spells them).
- `n_args` and `project_rule` in `tools/keywordify.py`.

## What was left alone

- **Locals whose name mirrors the C++** (283 of 367 leads): `python/` is read side by
  side with `examples/`.
- **One-caller functions at module level.** `nest_one_caller.py --dry-run` lists 836.
  Most are the C++ program's own functions (`setup_rc`, `change_size`, `render_scene`,
  `draw_*`) or callbacks registered in `main`. The port's own 112 menu setters
  (`_nudge_cam`, `_set_mode`, `_walk`, called only from `imgui_menubar`) stayed too:
  nesting only them would give each file two layouts, and `imgui_menubar` runs every
  frame. To nest them later, the tool does it mechanically.
- **`_common.py` `want_kbd`, `pressed` and the other `update_camera` locals:** the same
  function is copied in github.com/billsix/sb7code and the Red Book port.
- **`asset_dir`'s `repo_root`:** inlined, the call wrapped over six lines.
- **Names that carry information:** light colours, `y_max_arr`/`y_min_arr` with their
  comments, the eye offsets in `GLXBasics`, values read before their source changes
  (`orig_w`, `orig_h`).
- **C++ and C (the GLUT shim, the loader; 27 leads):** the one-caller functions are GLFW
  callbacks, the public GLUT API or named phases; the locals are out-parameters, a saved
  context to restore, a value read before `erase`, or a time read once for a whole loop.
- **bash (`tools/*.sh`, 5 leads):** process ids saved from `$!` and a path that names
  the repository root.

## Verification

In the existing `superbible4` image, through `make shell-exec`: `ruff check` and
`ruff format --check` clean, 105 of 105 modules import, the annotation checker passes.
`tools/keywordify.py --check --verbose` printed the same 6,096 lines before and after.
The ten demos whose files changed (counting the `_thunderbird_data` users) ran under
Xvfb with software rendering, and the back buffer at the sixth frame was compared with
the previous commit's: nine are byte-identical; `toon` spins with the clock, so its
frames differ by the angle, with the same number of colours. No C or C++ changed, so
nothing was rebuilt and `make image` was not run.
