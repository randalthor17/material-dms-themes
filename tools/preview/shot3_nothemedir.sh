#!/usr/bin/env bash
# GTK 3 gallery on the stock Adwaita theme (no M3E theme dir): what a Flatpak sandbox that cannot read settings.ini gets.
# usage: shot3_nothemedir.sh GENERATED_OUT_DIR OUT.png
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); theme=$(realpath "$1"); png=$2
cfg=$(mktemp -d); mkdir -p "$cfg/gtk-3.0"; cp "$theme"/config/gtk-3.0/* "$cfg/gtk-3.0/"
export XDG_CONFIG_HOME=$cfg GDK_BACKEND=x11 GSK_RENDERER=cairo DISPLAY=:78 HOME=$cfg NO_AT_BRIDGE=1 GTK_THEME=Adwaita
Xvfb :78 -screen 0 1000x740x24 >/dev/null 2>&1 & X=$!; sleep 2
python3 "$here/gtk3_demo.py" >"$cfg/log" 2>&1 & A=$!; sleep 7
import -window root "$png"; kill $A $X 2>/dev/null || true
