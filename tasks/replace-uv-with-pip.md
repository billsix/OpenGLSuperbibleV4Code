# Install the image's Python packages with pip, not uv

**Status:** in progress (go-ahead from William Emerison Six <billsix@gmail.com>, 2026-12-01)
**Priority:** 3
**Difficulty:** 1
**Part of:** github.com/billsix/runClaudeInContainer `tasks/replace-uv-with-pip-in-python-image-advice.md` (the decision and the new rule)

## BLUF

`entrypoint/03-install-python.sh` builds `/venv` with `uv venv` and `uv pip install -c
python/constraints.txt`, and `make update-pins` runs `uv pip compile`. Switch both to pip, per
runClaudeInContainer `tasks/reference/python-coding-standard.md` ("Pin direct dependencies"), and
drop `uv` from `entrypoint/01-install-base.sh`. Done means no uv in the build and the image and
its gates pass.

## Context

- The venv has no `--system-site-packages`, so pip sees no distro copies; the install still takes
  `--force-reinstall`, as the rule asks of every registry install into `/venv`.
- `update-pins` becomes a `pip freeze` of a clean venv built from `python/requirements.txt`.
- `python/constraints.txt` stays as it is; the next `update-pins` rewrites it in the new form.
