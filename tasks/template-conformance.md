# Container template conformance: no ~/.gnupg mount, no --skip-unavailable, mdformat

**Status:** in progress (fleet check, William Emerison Six <billsix@gmail.com>,
2026-12-21: "go ahead with the fleet conformance check")

**Priority:** 2

**Difficulty:** 1

**Source:** github.com/billsix/runClaudeInContainer
`tasks/review/2026/12/21/fleet-template-conformance.md`, findings 2 and 3, and one found
while fixing them.

## BLUF

`make shell` mounts the host's `~/.gnupg` (a signing key must never enter a container:
the maintainer signs on the host, agents commit unsigned); the install scripts pass
`--skip-unavailable`, which hides a renamed package; and the shared mdformat files are
the copies from before `.mdformat-exclude`. Done means all three are gone or current.

## Open questions

None.
