# A comment above every regular expression

**Completed:** 2026-12-22, on branch `regex-comments-2026-12-22` (William Emerison Six
<billsix@gmail.com>, 2026-12-22: approved the fan-out,
`tasks/archive/2026/12/22/comment-above-every-regex-fan-out.md` in
github.com/billsix/runClaudeInContainer).

## What was done

Every regular expression in this repository's own code got a plain-words comment above
it, per "A regular expression gets a comment above it" in
github.com/billsix/runClaudeInContainer `tasks/reference/code-style-conventions.md`.
`tasks/adhoc/comment-above-every-regex/discover.sh` (the fan-out's discovery script,
plus `--extended-regexp` and the C, JavaScript and Emacs Lisp idioms) listed 10 sites in
`data/regex-sites.txt`; 6 comments were added. The script and its list were removed when
this task was archived; they are in the work commit.

- `Makefile`: the `help` target's `grep --extended-regexp` (which lists each target with
  a `## description` comment) got its comment above `.PHONY: help`, outside the recipe.
- `python/chapt11/_thunderbird_data.py` (the array declaration, added under the comment
  already there), `tools/gen_chapter_cmake.py` (two) and `tools/keywordify.py` (two
  pybind11 signature patterns) got comments.
- Already commented: `_thunderbird_data.py`'s three `re.sub` calls (the comments above
  them say they strip `//` and `/* */` comments and the `f` float suffix).
- Not commented: `tools/keywordify.py:14`, a false positive (`re.sub(p, r, s)` in its
  docstring).
- Excluded beyond the fan-out's standing exclusions: `contrib/imgui/` and
  `examples/src/shared/openexr-*/` (third-party, never formatted).

## Verification

`make help` still prints the target list. `python3 -m py_compile` and
`ruff format --check` pass on the three changed Python files; `ruff check` reports the
same 15 findings on them as on the unchanged files.
