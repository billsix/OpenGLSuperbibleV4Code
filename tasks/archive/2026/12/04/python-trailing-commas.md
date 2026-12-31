# Python: wrapped calls stack one argument per line (trailing commas)

**Created:** 2026-12-04 (William Emerison Six <billsix@gmail.com>). **Done:**
2026-12-04, overnight batch, branch `overnight-2026-12-04`.

## What was done

The shared Python coding standard says a wrapped call, signature or display stacks its
items one per line, by a trailing comma after the last item
(github.com/billsix/runClaudeInContainer
`tasks/reference/coding-standards/python-coding-standard.md`, "A wrapped call stacks its
arguments one per line"). The shared tool `add_trailing_commas.py` (same repository,
`tasks/reference/`) added the commas, and `ruff format` stacked them.

- **Scope:** every tracked `.py` file of the repository: the Python port (`python/`) and
  `tools/`. Left out: `tools/check_local_annotations.py` and `tools/ci_local.py`, shared
  tools kept byte-identical to their canonical copies in runClaudeInContainer.
- **Baseline:** 1 file(s) had drifted from the pinned ruff; commit `6ef76c8` formatted
  them first.
- **Commits:** 504 commas in 100 files, then `ruff format` (`2f20b94`). A second run of
  the tool added nothing. The format commits are in `.git-blame-ignore-revs`.
- **Gates:** `format.sh` (clang-format, ruff check, ruff format) clean; `make check`'s
  import check 105 of 105 modules; `make type-check`'s annotation checker clean (each
  run through `make shell-exec` on the existing image).
