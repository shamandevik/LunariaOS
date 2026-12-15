#!/bin/bash
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/shell.moc" "$tmp/controls.moc"; rmdir "$tmp"' EXIT
/usr/lib/qt6/moc controls.hpp -o "$tmp/controls.moc"
/usr/lib/qt6/moc shell.cpp -o "$tmp/shell.moc"
g++ -std=c++20 -fPIC -O1 -I"$tmp" -I/usr/include/KF6/KGlobalAccel -I/usr/include/KF6/KService shell.cpp -o lunaria-shell.next $(pkg-config --cflags --libs Qt6Quick Qt6Widgets Qt6DBus KF6WindowSystem) -lLayerShellQtInterface -lKF6Service -lKF6GlobalAccel -ltag
mv -f lunaria-shell.next lunaria-shell
