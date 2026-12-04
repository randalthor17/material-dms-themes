#!/usr/bin/env bash
# Generate every theme into OUT (default ./out).
#   generate.sh (--color '#RRGGBB' | --image FILE) [--type scheme-tonal-spot] [--contrast 0] [--mode light|dark] [--out DIR]
# The palette comes from material-color-utilities (newest spec, see palette/); matugen only renders the templates.
# With --image, the seed is picked by matugen (same extraction as `matugen image`).
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
color= image= type=scheme-tonal-spot contrast=0 mode=dark out=$root/out
while [ $# -gt 0 ]; do
  case $1 in
    --color) color=$2;; --image) image=$2;; --type) type=$2;; --contrast) contrast=$2;;
    --mode) mode=$2;; --out) out=$2;; *) echo "unknown option $1" >&2; exit 2;;
  esac; shift 2
done
[ -n "$color$image" ] || { echo "need --color or --image" >&2; exit 2; }
if [ -z "$color" ]; then
  color=$(matugen image "$image" --dry-run --json hex -t "$type" 2>/dev/null | jq -r '.colors.source_color.default.color // .colors.source_color.dark.color')
fi
out=$(realpath -m "$out"); mkdir -p "$out"
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
python3 -I "$root/tools/tokens.py" "$root/tokens/m3e.toml" > "$tmp/tokens.json"
m3e-palette --color "$color" --type "$type" --contrast "$contrast" --mode "$mode" --tokens "$tmp/tokens.json" > "$out/palette.json"
sed -e "s|@ROOT@|$root|g" -e "s|@OUT@|$out|g" "$root/matugen/config.toml" > "$tmp/config.toml"
# KDE schemes are single-mode files: ship both (M3E-light, M3E-dark); templates use the explicit light/dark roles.
for m in light dark; do
  M=$(printf '%s' "${m:0:1}" | tr a-z A-Z)${m:1}
  sed -e "s/\.default\.csv/.$m.csv/g" -e "s/@MODE@/$m/g" -e "s/@Mode@/$M/g" "$root/templates/kde/color-scheme.colors" > "$tmp/kde-$m.colors"
  printf '\n[templates.kde-%s]\ninput_path = "%s"\noutput_path = "%s/kde/color-schemes/M3E-%s.colors"\n' "$m" "$tmp/kde-$m.colors" "$out" "$m" >> "$tmp/config.toml"
done
matugen -c "$tmp/config.toml" json "$out/palette.json" >/dev/null
echo "generated into $out (seed $color, $type, $mode)"
