#!/usr/bin/env bash
# Checks: baked templates render under plain matugen (native) and through the pinned palette, for several seeds, scheme types
# and both modes; KDE schemes pass the contrast check; GTK css parses with the real GTK parsers; nothing is left unresolved.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd); d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
check() { # OUT_DIR
  local o=$1
  for m in light dark; do python3 -I "$root/tools/check_kde.py" "$o/data/color-schemes/M3E-$m.colors"; done
  python3 -I "$root/tools/check_kde.py" "$o/data/color-schemes/M3E.colors"
  grep -q "^ColorScheme=M3E$" "$o/data/color-schemes/M3E.colors"
  python3 -I "$root/tools/check_gtk.py" 4 "$o"/config/gtk-4.0/m3e-*.css "$o"/config/gtk-4.0/gtk.css
  python3 -I "$root/tools/check_gtk.py" 3 "$o"/config/gtk-3.0/m3e-*.css "$o"/data/themes/M3E/gtk-3.0/m3e-*.css
  grep -q "success-bg-color: #" "$o/config/gtk-4.0/m3e-colors-dark.css"
  grep -qE "^mode=(dark|light)$" "$o/config/m3e/colors.conf"
  if grep -rlE '\{\{|<\*|@(MODE|Mode|VIEW|ROOT|OUT|DARKVARS)@' "$o/config" "$o/data"; then echo "unresolved template text in output"; exit 1; fi
}
for seed in '#6750A4' '#0B6E4F' '#C2410C'; do
  for type in scheme-tonal-spot scheme-expressive scheme-fidelity; do
    for mode in light dark; do
      "$root/scripts/generate.sh" --color "$seed" --type "$type" --mode "$mode" --out "$d/n" >/dev/null 2>&1 || { echo "native FAIL $seed $type $mode"; exit 1; }
      check "$d/n" || { echo "check FAIL (native) $seed $type $mode"; exit 1; }
    done
  done
done
for type in scheme-tonal-spot scheme-cmf; do
  "$root/scripts/generate.sh" --pinned --color '#155E85' --type "$type" --out "$d/p" >/dev/null 2>&1
  check "$d/p" || { echo "check FAIL (pinned) $type"; exit 1; }
done
[ "$(jq -r .spec "$d/p/palette.json")" = 2026 ] || { echo "cmf did not use spec 2026"; exit 1; }
nix build "$root#qt-style" --no-link >/dev/null 2>&1 || { echo "qt-style build FAIL"; exit 1; }
echo ok
