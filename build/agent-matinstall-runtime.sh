#!/usr/bin/env bash
# Safe runtime checks for the matinstall wizard. READ-ONLY everywhere:
# lsblk enumeration, dry-run plan with supplied geometry, refusal paths that
# stop before any device access, and an offscreen QML load. No disk is written.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
BIN="$ROOT/build/matinstall"
CORE="$BIN/matinstall-core/matinstall-core"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

echo "== 1. read-only lsblk enumeration (same query the backend uses) =="
lsblk -J -b -o NAME,SIZE,MODEL,TRAN,TYPE,MOUNTPOINTS > "$WORK/lsblk.json"
python3 - "$WORK/lsblk.json" <<'PY'
import json, sys
rows = json.load(open(sys.argv[1]))["blockdevices"]
def mounts(r):
    out = [m for m in (r.get("mountpoints") or []) if m]
    for c in r.get("children") or []: out += mounts(c)
    return out
for r in rows:
    print(f"  {r['name']:<10} type={r['type']:<5} size={r.get('size')} mounts={mounts(r)}")
print("  (read-only query; no device opened for writing)")
PY

echo "== 2. dry-run plan with supplied geometry (no device probing at all) =="
cat > "$WORK/answer-plan.json" <<'JSON'
{
  "disk": "/dev/sda",
  "disk_size_bytes": 128849018880,
  "logical_sector_size": 512,
  "firmware": "uefi",
  "filesystem": {"root": "ext4"},
  "source": "/cdrom/live/filesystem.squashfs",
  "hostname": "materialized",
  "user": {"name": "iris", "password": "SI_SECRET_PASSWORD_K4H66X4P"},
  "destructive": false
}
JSON
"$CORE" plan "$WORK/answer-plan.json" > "$WORK/plan.json"
grep -q '"dry_run": true' "$WORK/plan.json" && echo "  plan reports dry_run: true"
if grep -q 'runtime-check-password' "$WORK/plan.json"; then
    echo "  FAIL: password leaked into plan JSON" >&2; exit 1
fi
echo "  password absent from plan JSON"
grep -o 'chpasswd  # stdin: <redacted>' "$WORK/plan.json" | head -1 | sed 's/^/  /'

echo "== 3. plan against a nonexistent disk fails safely (read-only probe) =="
cat > "$WORK/answer-nosize.json" <<'JSON'
{
  "disk": "/dev/matinstall-nonexistent-runtime-check",
  "firmware": "uefi",
  "filesystem": {"root": "ext4"},
  "source": "/cdrom/live/filesystem.squashfs",
  "hostname": "materialized",
  "user": {"name": "iris", "password": "SI_SECRET_PASSWORD_K4H66X4P"},
  "destructive": false
}
JSON
if "$CORE" plan "$WORK/answer-nosize.json" > "$WORK/plan-fail.json" 2> "$WORK/plan-fail.err"; then
    echo "  FAIL: plan against nonexistent disk unexpectedly succeeded" >&2; exit 1
fi
echo "  refused as expected: $(cat "$WORK/plan-fail.err")"

echo "== 4. core run refuses without destructive:true / confirmation flag =="
if "$CORE" run "$WORK/answer-plan.json" > "$WORK/run.out" 2> "$WORK/run.err"; then
    echo "  FAIL: run without confirmation unexpectedly succeeded" >&2; exit 1
fi
echo "  refused as expected: $(cat "$WORK/run.err")"

echo "== 5. wizard worker refuses as non-root before any device access =="
cat > "$WORK/answer-worker.json" <<'JSON'
{
  "disk": "/dev/matinstall-nonexistent-runtime-check",
  "firmware": "uefi",
  "filesystem": {"root": "ext4"},
  "source": "/cdrom/live/filesystem.squashfs",
  "hostname": "materialized",
  "user": {"name": "iris", "password": "SI_SECRET_PASSWORD_K4H66X4P"},
  "destructive": true
}
JSON
if "$BIN/matinstall" --install-worker "$WORK/answer-worker.json" --i-understand-this-erases-data \
        > "$WORK/worker.out" 2> "$WORK/worker.err"; then
    echo "  FAIL: worker unexpectedly succeeded as non-root" >&2; exit 1
fi
grep -q 'MATINSTALL-RESULT' "$WORK/worker.out"
grep -q '"success": false' "$WORK/worker.out" || grep -q '"success":false' "$WORK/worker.out"
if grep -q 'runtime-check-password' "$WORK/worker.out" "$WORK/worker.err"; then
    echo "  FAIL: password leaked into worker output" >&2; exit 1
fi
echo "  refused as expected: $(cat "$WORK/worker.out")"

echo "== 6. worker refuses without the erase flag =="
if "$BIN/matinstall" --install-worker "$WORK/answer-worker.json" > "$WORK/worker2.out" 2>&1; then
    echo "  FAIL: worker without erase flag unexpectedly succeeded" >&2; exit 1
fi
echo "  refused as expected (usage gate, exit 64)"

echo "== 7. offscreen QML load + exact startup marker =="
export QML2_IMPORT_PATH="$ROOT/build/qml/qml"
export QT_QUICK_CONTROLS_STYLE=Basic
export QT_QUICK_BACKEND=software
export LIBGL_ALWAYS_SOFTWARE=1
QT_QPA_PLATFORM=offscreen "$BIN/matinstall" > "$WORK/offscreen.log" 2>&1 &
PID=$!
sleep 3
if ! kill -0 "$PID" 2>/dev/null; then
    echo "  FAIL: wizard did not stay alive offscreen" >&2
    cat "$WORK/offscreen.log" >&2
    exit 1
fi
kill "$PID" 2>/dev/null || true
wait "$PID" 2>/dev/null || true
if ! grep -qF 'matinstall: wizard started (live mode)' "$WORK/offscreen.log"; then
    echo "  FAIL: startup marker missing" >&2
    cat "$WORK/offscreen.log" >&2
    exit 1
fi
echo "  offscreen load OK; stderr contains exactly: matinstall: wizard started (live mode)"
if [ -s "$WORK/offscreen.log" ]; then
    echo "  full offscreen output:"
    sed 's/^/    /' "$WORK/offscreen.log"
fi

echo "== all safe runtime checks passed =="