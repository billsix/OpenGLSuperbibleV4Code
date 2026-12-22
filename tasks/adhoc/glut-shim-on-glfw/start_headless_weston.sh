# shellcheck shell=bash
# Sourced, not run: start weston with software rendering and no display hardware, and
# point this shell's Wayland clients at it. Defines stop_headless_weston.
# WESTON_BACKEND=headless (the default) has no input devices, so no wl_seat;
# WESTON_BACKEND=x11 runs weston as a window on a private Xvfb (:97), whose seat
# has a pointer and a keyboard, and whose screen import -window root can capture.
# --debug turns on the screenshooter protocol weston-screenshooter needs.
export XDG_RUNTIME_DIR=/tmp/xdg-runtime
mkdir -p "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
export LIBGL_ALWAYS_SOFTWARE=1
xvfb_pid=""
case "${WESTON_BACKEND:-headless}" in
    headless)
        weston --backend=headless --renderer=pixman --socket=wayland-sb4 --idle-time=0 --debug \
            --width=800 --height=600 >/tmp/weston.log 2>&1 &
        ;;
    x11)
        Xvfb :97 -screen 0 800x600x24 >/dev/null 2>&1 &
        xvfb_pid=$!
        sleep 1
        DISPLAY=:97 weston --backend=x11 --renderer=pixman --socket=wayland-sb4 --idle-time=0 --debug \
            --width=800 --height=600 >/tmp/weston.log 2>&1 &
        ;;
    *)
        echo "WESTON_BACKEND=$WESTON_BACKEND: expected headless or x11" >&2
        ;;
esac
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
    kill "$weston_pid" $xvfb_pid 2>/dev/null
    wait "$weston_pid" 2>/dev/null
}
