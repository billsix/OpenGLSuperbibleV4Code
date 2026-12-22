#!/usr/bin/env bash
#
# Install the headless Wayland compositor and the Wayland development headers into an
# ephemeral project container. They are a test-time addition for this task, not part of
# the image: weston for a compositor, the -devel packages to build freeglut's Wayland
# backend. Skips the install when weston is already present.
set -uo pipefail
command -v weston >/dev/null && exit 0
dnf install -y weston wayland-devel libxkbcommon-devel mesa-libEGL-devel >/tmp/dnf-wayland.log 2>&1 \
    || { tail -5 /tmp/dnf-wayland.log; exit 1; }
