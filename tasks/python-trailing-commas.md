# Python: wrapped calls stack one argument per line (trailing commas)

**Status:** in progress (overnight batch, 2026-12-04)

**Priority:** 3

**Difficulty:** 2

**Created:** 2026-12-04 (William Emerison Six <billsix@gmail.com>)

## BLUF

The shared Python coding standard says a wrapped call, signature or display stacks its
items one per line, by a trailing comma after the last item
(github.com/billsix/runClaudeInContainer `tasks/reference/python-coding-standard.md`, "A
wrapped call stacks its arguments one per line"). Add those commas with the shared tool
`add_trailing_commas.py` (same repository, `tasks/reference/`), then `ruff format`. Done
means a second run of the tool adds nothing and the gates pass.

## Scope

Every tracked `.py` file of the repository: the Python port (`python/`) and `tools/`.
Left out: `tools/check_local_annotations.py` and `tools/ci_local.py`, shared tools kept
byte-identical to their canonical copies in runClaudeInContainer. The C++ under
`examples/` is not Python and is untouched.

## Progress

- [x] `ruff format` on the 1 file(s) that had drifted from the pinned ruff (commit
  `6ef76c8`).
- [x] The tool added 504 commas in 100 files (this commit).
- [ ] `ruff format`, then the gates.
