#!/usr/bin/env bash
# Bake the templates and render them once, into OUT (default ./out): OUT/config (~/.config layout), OUT/data (~/.local/share).
#   generate.sh (--color '#RRGGBB' | --image FILE) [--type scheme-tonal-spot] [--contrast 0] [--mode light|dark] [--pinned] [--out DIR]
# Normal operation does not use this script: DankMaterialShell renders the baked templates itself (see tools/bake.py). This is
# the fallback / development path: plain matugen on a color or image. --pinned computes the palette with our own step
# (material-color-utilities, newest spec) and renders it through `matugen json` instead of matugen's built-in 2021 spec.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
color= image= type=scheme-tonal-spot contrast=0 mode=dark out=$root/out pinned=
while [ $# -gt 0 ]; do
  case $1 in
    --pinned) pinned=1; shift; continue;;
    --color) color=$2;; --image) image=$2;; --type) type=$2;; --contrast) contrast=$2;;
    --mode) mode=$2;; --out) out=$2;; *) echo "unknown option $1" >&2; exit 2;;
  esac; shift 2
done
[ -n "$color$image" ] || { echo "need --color or --image" >&2; exit 2; }
out=$(realpath -m "$out"); mkdir -p "$out"
python3 -I "$root/tools/bake.py" "$out/baked" --config-dir "$out/config" --data-dir "$out/data"
if [ -n "$pinned" ]; then
  if [ -z "$color" ]; then
    color=$(matugen image "$image" --dry-run --json hex 2>/dev/null | jq -r '.colors.source_color.default.color // .colors.source_color.dark.color')
  fi
  m3e-palette --color "$color" --type "$type" --contrast "$contrast" --mode "$mode" > "$out/palette.json"
  matugen -c "$out/baked/matugen.toml" json "$out/palette.json" >/dev/null
else
  src=(color hex "$color"); [ -z "$image" ] || src=(image "$image")
  matugen -c "$out/baked/matugen.toml" "${src[@]}" -t "$type" -m "$mode" --contrast "$contrast" >/dev/null
fi
echo "generated into $out ($type, $mode)"
