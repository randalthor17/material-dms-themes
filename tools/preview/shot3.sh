#!/usr/bin/env bash
# usage: shot.sh OUT_THEME_DIR MODE(light|dark) EXTRA(popover|dialog|"") OUT.png  -- GTK3 demo under Xvfb with the generated theme
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
theme=$(realpath "$1"); m=$2; extra=${3:-}; png=$4
cfg=$(mktemp -d); mkdir -p "$cfg/gtk-3.0"; mkdir -p "$cfg/themes"; cp "$theme"/config/gtk-3.0/* "$cfg/gtk-3.0/"; cp -r "$theme"/data/themes/M3E "$cfg/themes/"
[ "$m" = dark ] && export GTK_THEME=M3E:dark || export GTK_THEME=M3E; export XDG_DATA_HOME=$cfg
export XDG_CONFIG_HOME=$cfg GDK_BACKEND=x11 GSK_RENDERER=cairo DISPLAY=:78 HOME=$cfg LIBGL_ALWAYS_SOFTWARE=1 NO_AT_BRIDGE=1
Xvfb :78 -screen 0 1000x740x24 >/dev/null 2>&1 & X=$!; sleep 2
python3 "$here/gtk3_demo.py" $extra >"$cfg/log" 2>&1 & A=$!; sleep 7
import -window root "$png"; kill $A $X 2>/dev/null || true
tail -3 "$cfg/log" >&2 || true
