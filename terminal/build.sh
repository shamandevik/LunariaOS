#!/bin/bash
set -eu
cd "$(dirname "$0")"
incs=()
for d in /usr/include/KF6/*; do if [[ -d "$d" ]];then incs+=("-I$d");fi;done
g++ -std=c++20 -Wall -fPIC -O1 "${incs[@]}" terminal.cpp -o ../lunaria-terminal $(pkg-config --cflags --libs Qt6Widgets Qt6Xml KF6WindowSystem) -lKF6Parts -lKF6CoreAddons
