# Sourced, not run: start a headless weston (software rendering, no display hardware)
# and point this shell's Wayland clients at it. Defines stop_headless_weston.
# --debug turns on the screenshooter protocol weston-screenshooter needs.
export XDG_RUNTIME_DIR=/tmp/xdg-runtime
mkdir -p "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
export LIBGL_ALWAYS_SOFTWARE=1
weston --backend=headless --renderer=pixman --socket=wayland-sb4 --idle-time=0 --debug \
    --width=800 --height=600 >/tmp/weston.log 2>&1 &
weston_pid=$!
for _ in 1 2 3 4 5 6 7 8 9 10; do
    [ -S "$XDG_RUNTIME_DIR/wayland-sb4" ] && break
    sleep 0.5
done
[ -S "$XDG_RUNTIME_DIR/wayland-sb4" ] || { echo "weston did not start:"; tail -5 /tmp/weston.log; }
export WAYLAND_DISPLAY=wayland-sb4
export XDG_SESSION_TYPE=wayland
unset DISPLAY

stop_headless_weston() {
    kill "$weston_pid" 2>/dev/null
    wait "$weston_pid" 2>/dev/null
}
