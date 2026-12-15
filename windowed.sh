#!/usr/bin/bash
# Test the shell with a private KWin display inside Plasma Wayland.
set -euo pipefail
if [[ -z ${WAYLAND_DISPLAY:-} || -z ${XDG_RUNTIME_DIR:-} || $EUID -eq 0 ]];then
    echo "Запустите из сеанса Wayland от обычного пользователя." >&2
    exit 1
fi
root=$(dirname "$(realpath "$0")")
outer=$WAYLAND_DISPLAY
# KWin splits --exit-with-session like a command line. Use a short path.
tmp=$(mktemp -d "$XDG_RUNTIME_DIR/lunaria.XXXXXXXX")
trap 'python3 -I -c "import shutil,sys;shutil.rmtree(sys.argv[1])" "$tmp"' EXIT
mkdir -p "$tmp/data/applications" "$tmp/config"
python3 -I - "$root" "$tmp" <<'PY'
from pathlib import Path
import sys
root,tmp=map(Path,sys.argv[1:])
for p in (root/'session/applications').glob('*.desktop'):
    text=p.read_text()
    out=[]
    for line in text.splitlines():
        if line.startswith("Exec="):
            exe,_,args=line[5:].partition(" ")
            line='Exec="'+str(root/Path(exe).name)+'" '+args
        else:
            line=line.replace('/usr/local/lib/lunaria-session',str(root))
        out.append(line)
    (tmp/'data/applications'/p.name).write_text('\n'.join(out)+'\n')
PY
cat > "$tmp/shell" <<'RUN'
#!/usr/bin/bash
set -eu
export XDG_CONFIG_HOME="$LUNARIA_USER_CONFIG"
export LUNARIA_SESSION=1
dbus-update-activation-environment WAYLAND_DISPLAY XDG_CONFIG_HOME XDG_DATA_DIRS XDG_CURRENT_DESKTOP QT_QPA_PLATFORMTHEME
cd "$HOME"
exec "$LUNARIA_ROOT/lunaria-shell"
RUN
chmod 700 "$tmp/shell"
export LUNARIA_USER_CONFIG="${XDG_CONFIG_HOME:-$HOME/.config}"
export LUNARIA_ROOT="$root" XDG_CONFIG_HOME="$tmp/config" XDG_CURRENT_DESKTOP=X-Lunaria:KDE
export XDG_DATA_DIRS="$tmp/data:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
export XDG_MENU_PREFIX=plasma- QT_QPA_PLATFORMTHEME=kde
unset QT_QPA_PLATFORM WAYLAND_SOCKET DISPLAY
dbus-run-session -- kwin_wayland --wayland-display "$outer" --socket "$(basename "$tmp")-display" --width 1366 --height 768 --no-kactivities --exit-with-session "$tmp/shell"
