#!/bin/bash
set -eu
cd "$(dirname "$0")"
bash build-shell.sh
bash files/build.sh
bash terminal/build.sh
bash build.sh
