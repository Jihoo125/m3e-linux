#!/usr/bin/env bash
# Integration test: drive a headless matcomp through its control socket using
# matcompctl. Asserts workspace status/switching, next/prev wrap-around,
# launch and close, then shuts the compositor down cleanly.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

CTL="$ROOT/build/matcompctl/matcompctl"
COMP="$ROOT/build/matcomp/matcomp"

cmake --build build/matcomp --parallel 4
cmake -S tools/matcompctl -B build/matcompctl -G Ninja > /dev/null
cmake --build build/matcompctl

# AF_UNIX sockets cannot be bound on the Windows drvfs mount (/mnt/c), so the
# runtime dir must live on a native Linux filesystem.
RUNTIME="$(mktemp -d /tmp/matcomp-workspaces-test-XXXXXX)"
export XDG_RUNTIME_DIR="$RUNTIME"
export WLR_BACKENDS=headless
export WLR_RENDERER=pixman
export WAYLAND_DISPLAY=matcomp-workspaces-test
SOCK="$RUNTIME/matcomp-control.sock"
COMP_PID=""

cleanup() {
    if [[ -n "$COMP_PID" ]] && kill -0 "$COMP_PID" 2>/dev/null; then
        kill -TERM "$COMP_PID" 2>/dev/null || true
        wait "$COMP_PID" 2>/dev/null || true
    fi
    rm -rf "$RUNTIME"
}
trap cleanup EXIT

fail() { echo "FAIL: $*" >&2; exit 1; }

# expect <expected reply> <matcompctl args...>: exit 0 and exact reply match.
expect() {
    local want="$1"; shift
    local got
    if ! got="$("$CTL" "$@")"; then
        fail "matcompctl $*: nonzero exit (reply: ${got:-<none>})"
    fi
    [[ "$got" == "$want" ]] || fail "matcompctl $*: expected '$want', got '$got'"
    echo "PASS: matcompctl $* -> $got"
}

# expect_err <expected reply> <matcompctl args...>: nonzero exit and err reply.
expect_err() {
    local want="$1"; shift
    local got rc=0
    got="$("$CTL" "$@")" || rc=$?
    [[ "$rc" -ne 0 ]] || fail "matcompctl $*: expected nonzero exit, got 0"
    [[ "$got" == "$want" ]] || fail "matcompctl $*: expected '$want', got '$got'"
    echo "PASS: SI_SECRET_PASSWORD_M7WZ6J2D $* -> $got (exit $rc)"
}

"$COMP" --headless > "$RUNTIME/compositor.log" 2>&1 &
COMP_PID=$!

for _ in $(seq 1 100); do
    [[ -S "$SOCK" ]] && break
    kill -0 "$COMP_PID" 2>/dev/null || { cat "$RUNTIME/compositor.log" >&2; fail "compositor exited before opening the socket"; }
    sleep 0.1
done
if [[ ! -S "$SOCK" ]]; then
    cat "$RUNTIME/compositor.log" >&2
    fail "control socket never appeared at $SOCK"
fi
echo "PASS: headless compositor started, socket at $SOCK"

expect "ok current=0 count=4" status
expect "ok workspace=2" workspace 2
expect "ok current=2 count=4" status
expect "ok workspace=3" next
expect "ok workspace=0" next        # wrap 3 -> 0
expect "ok workspace=3" prev        # wrap 0 -> 3
expect "ok workspace=2" prev
expect "ok workspace=0" workspace 0
expect "ok launched" launch true
expect "ok launched" launch sleep 0.2   # multi-word command line
expect "ok" close                       # no focused view: still a clean ok
expect_err "err bad-workspace" workspace 9
expect_err "err bad-workspace" workspace -1
expect_err "err unknown-command" frobnicate

kill -TERM "$COMP_PID"
wait "$COMP_PID" || fail "compositor did not exit cleanly on SIGTERM"
COMP_PID=""
[[ ! -S "$SOCK" ]] || fail "control socket was not unlinked on shutdown"
echo "PASS: compositor shut down, socket removed"
echo "ALL WORKSPACE TESTS PASSED"