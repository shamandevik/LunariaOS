#!/bin/bash
set -eu
cd "$(dirname "$0")"
g++ -std=c++20 -fPIC -O1 -Wall -I/usr/include/KF6/KService main.cpp -o lunaria $(pkg-config --cflags --libs Qt6Widgets) -lKF6Service
