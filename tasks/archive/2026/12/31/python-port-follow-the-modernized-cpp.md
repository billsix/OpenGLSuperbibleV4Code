# Bring the Python port up to the modernized C++

**Completed:** 2026-12-31, on branch `python-port-gacalc-0.4.0`

**Asked for by:** William Emerison Six <billsix@gmail.com>, 2026-12-31: a follow-up on
whatever the C++ modernization of that day also meant for the port

The port was written from the older C++ and repeated some of what was cleaned up there.
None of the C++'s defects was in it.

- **`python/_shader_loader.py`:** `load_shader` and `link_program`, for the ten demos
  that each had a copy. `chapt15/shaders` keeps the sequence written out, as its C++
  does. A shader that does not compile now ends a demo with the file's path and the
  compiler's message; before, it raised PyOpenGL's exception, which does not name the
  file.
- **`python/_picture.py`:** `load_picture`, for the 23 demos that read, flipped and
  classified a picture by hand. It takes 8-bit RGB and RGBA, which is what every picture
  here is, and refuses anything else.
- **`make_planar_shadow_matrix`** is in `python/_geometry.py`, for ten demos.
- **Menu modes have names** in `chapt07/operations`, `chapt09/pointsprites`,
  `chapt09/texgen` and `chapt11/starrynight`, the ones their C++ has.

Which helpers are shared and which stay in each demo:
`tasks/reference/python-port/translation-guide.md`, "Helper-replacement exemplars".

## Decisions (William Emerison Six <billsix@gmail.com>, 2026-12-31)

1. The work came after the gacalc upgrade
   (`tasks/archive/2026/12/31/upgrade-gacalc-0.4.0.md`), which edits the same files.
2. The port does not validate its programs, though the C++ does: on a desktop driver
   validation finds nothing that linking did not, and it is one more thing on the page.

## Milestones

1. The shader loader. Commit: `dbeec9b`
2. The picture loader. Commit: `bb5b91f`
3. The shadow matrix and the menu names. Commit: `defef6f`
4. This record.

One script did the edits, `tasks/adhoc/python-port-follow-the-modernized-cpp/apply.py`,
in git history; seven files were finished by hand.

## Checks

- `tools/capture_python_demos.sh`: the picture and the OpenGL state of every frame are
  the same as before, for all 101 programs.
- A syntax error in a shader file, a call to a missing GLSL function and a missing
  picture each end with a message that names the trouble.
- The menus were not clicked. The four demos with named modes are the same program as
  before once each name is replaced by its number, compared as syntax trees.
- Not checked: a real display, macOS, Windows.
