# Container template conformance: no ~/.gnupg mount, no --skip-unavailable, mdformat

**Completed:** 2026-12-21, on branch `template-conformance-2026-12-21` (fleet check,
William Emerison Six <billsix@gmail.com>: "go ahead with the fleet conformance check").

**Source:** github.com/billsix/runClaudeInContainer
`tasks/review/2026/12/21/fleet-template-conformance.md`, findings 2 and 3, and one found
while fixing them.

## What was done

- `make shell` no longer mounts the host's `~/.gnupg`, and `.extrabashrc` no longer
  exports `GPG_TTY`: no signing key enters a container (the maintainer signs on the
  host; agents commit unsigned). `CLAUDE.md` says so. The review's checks did not cover
  this mount; it turned up while fixing finding 3, and only this repository and its
  sibling had it.
- `entrypoint/01-install-base.sh` and `02-install-graphics.sh` no longer pass
  `--skip-unavailable` (nor carry the comment explaining it), so a renamed package fails
  the build.
- The shared mdformat files are runClaudeInContainer's current copies, with the excludes
  in a new `.mdformat-exclude`.

Done with that review's `tasks/adhoc/fleet-template-conformance-check/`
`drop_gnupg_and_skip_unavailable.py` (a second run changed nothing) and
`update_mdformat_copies.py`.

## Verification

`make image` built with no `--skip-unavailable` (so every package resolved on Fedora
45); `make -n shell` names no `.gnupg`; the new `format-markdown.sh`, run from the root
with the pinned mdformat, exits 0 and changes no file.
