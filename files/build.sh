#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
g++ -std=c++20 -Wall -Wextra -Wpedantic -fPIC -O1 -g0  files.cpp -o ../lunaria-files.tmp $(pkg-config --cflags --libs Qt6Widgets Qt6Svg Qt6Multimedia KF6WindowSystem)
mv -f ../lunaria-files.tmp ../lunaria-files
