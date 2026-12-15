#!/usr/bin/bash
# Inject QtTest only into an isolated copy of the single-window preview.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp"/{home,config,files}
cp ./*{.qml,.png,.svg} ./lunaria-shell "$tmp/"
cp files/*.svg "$tmp/files/"
sed -i '1i import QtTest
/^Item {$/a\    id: scene
/^    Flyouts {$/a\        id: menu
/^Item {$/r tests/settings.qml.inc' "$tmp/Preview.qml"
export QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=kde QT_QUICK_BACKEND=software
export HOME=$tmp/home XDG_CONFIG_HOME=$tmp/config QT_FORCE_STDERR_LOGGING=1 QT_SCALE_FACTOR=1
"$tmp/lunaria-shell" --preview --capture "$tmp/result.png" 2>&1 | tee "$tmp/log"
test "$(grep -c 'qml: PASS ' "$tmp/log")" = 25
! grep -Eq 'qml: FAIL |(Type|Reference|Syntax)Error:' "$tmp/log"
