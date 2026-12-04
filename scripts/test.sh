#!/usr/bin/env bash
# Phase-1 checks: generation works for fixture seeds x schemes x modes and every role/token resolves.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd); d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
for seed in '#6750A4' '#0B6E4F' '#C2410C'; do
  for type in scheme-tonal-spot scheme-expressive scheme-cmf; do
    for mode in light dark; do
      "$root/scripts/generate.sh" --color "$seed" --type "$type" --mode "$mode" --out "$d/o" >/dev/null
      grep -q "^primary=#" "$d/o/smoke.txt" && grep -q "button_sm_height=40dp" "$d/o/smoke.txt" || { echo "FAIL $seed $type $mode"; exit 1; }
      for m in light dark; do python3 -I "$root/tools/check_kde.py" "$d/o/kde/color-schemes/M3E-$m.colors"; done || { echo "KDE scheme FAIL $seed $type $mode"; exit 1; }
      jq -e '.colors | has("success") and has("warning_container")' "$d/o/palette.json" >/dev/null
      jq -e . "$d/o/qtengine/config.json" >/dev/null
      python3 -I "$root/tools/check_gtk.py" 4 "$d"/o/gtk-4.0/m3e-*.css
      python3 -I "$root/tools/check_gtk.py" 3 "$d"/o/gtk-3.0/m3e-*.css "$d"/o/themes/M3E/gtk-3.0/m3e-*.css
      ! grep -rlE '\{\{|@(MODE|Mode|VIEW|ROOT|OUT)@' "$d"/o || { echo "unresolved template in output"; exit 1; }
      jq -e '.colors | length >= 50' "$d/o/palette.json" >/dev/null
    done
  done
done
"$root/scripts/generate.sh" --source dms --dms "$root/tests/fixtures/dms-colors.json" --out "$d/dms" >/dev/null
jq -e '.scheme == "dms" and (.colors | has("surface_container_high") and has("success"))' "$d/dms/palette.json" >/dev/null
for m in light dark; do python3 -I "$root/tools/check_kde.py" "$d/dms/kde/color-schemes/M3E-$m.colors"; done
spec=$(jq -r .spec <(m3e-palette --color '#6750A4' --type scheme-cmf)); [ "$spec" = 2026 ] || { echo "cmf spec=$spec"; exit 1; }
echo "ok"
