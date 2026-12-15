#!/usr/bin/bash
set -eu
exec /usr/bin/python3 -I -B "$(dirname "$(realpath "$0")")/package.py" uninstall "$@"
