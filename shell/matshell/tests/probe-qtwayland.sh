#!/usr/bin/env bash
# Probe Qt Wayland client private headers / shell-integration plugin API.
set -u
echo "== qt6 packages =="
dpkg -l 2>/dev/null | grep -E 'qt6-(wayland|base|declarative)' || true
echo "== QtWaylandClient private headers =="
for d in /usr/include/x86_64-linux-gnu/qt6/QtWaylandClient /usr/include/qt6/QtWaylandClient; do
    [ -d "$d" ] && ls "$d" | head -50
done
echo "== private shell integration headers =="
find /usr/include -name 'qwaylandshellintegration*' 2>/dev/null || true
find /usr/include -name 'qwaylandshellsurface*' 2>/dev/null || true
echo "== existing shell integration plugins =="
find /usr/lib -type d -name 'wayland-shell-integration' 2>/dev/null || true
echo "== wayland-scanner =="
command -v wayland-scanner || true
echo "== wlroots version =="
grep -R 'WLR_VERSION' /usr/include/wlr/version.h 2>/dev/null || true
echo "== cmake Qt6WaylandClient private module =="
ls /usr/lib/x86_64-linux-gnu/cmake/ 2>/dev/null | grep -i wayland || true