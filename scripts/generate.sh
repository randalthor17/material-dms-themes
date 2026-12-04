#!/usr/bin/env bash
# Generate every theme into OUT (default ./out).
#   generate.sh (--color '#RRGGBB' | --image FILE) [--type scheme-tonal-spot] [--contrast 0] [--mode light|dark] [--out DIR]
# Palette source, in order: DankMaterialShell's palette (~/.cache/dms/dms-colors.json, or --dms FILE): DMS then controls
# scheme type, contrast, spec and mode; otherwise --color/--image through our palette step (material-color-utilities, newest
# spec). matugen only renders the templates. With --image the seed is picked by matugen.
# --source dms|own forces one of them.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
dms=${XDG_CACHE_HOME:-$HOME/.cache}/dms/dms-colors.json source=auto color= image= type=scheme-tonal-spot contrast=0 mode=dark out=$root/out
while [ $# -gt 0 ]; do
  case $1 in
    --color) color=$2;; --image) image=$2;; --type) type=$2;; --contrast) contrast=$2;;
    --mode) mode=$2;; --dms) dms=$2;; --source) source=$2;; --out) out=$2;; *) echo "unknown option $1" >&2; exit 2;;
  esac; shift 2
done
if [ "$source" = auto ]; then
  if [ -n "$color$image" ]; then source=own; elif [ -r "$dms" ]; then source=dms; else source=own; fi
fi
if [ "$source" = own ] && [ -z "$color$image" ]; then echo "no DMS palette at $dms: need --color or --image" >&2; exit 2; fi
if [ "$source" = own ] && [ -z "$color" ]; then
  color=$(matugen image "$image" --dry-run --json hex -t "$type" 2>/dev/null | jq -r '.colors.source_color.default.color // .colors.source_color.dark.color')
fi
out=$(realpath -m "$out"); mkdir -p "$out"
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
python3 -I "$root/tools/tokens.py" "$root/tokens/m3e.toml" > "$tmp/tokens.json"
if [ "$source" = dms ]; then
  m3e-palette --dms "$dms" --tokens "$tmp/tokens.json" > "$out/palette.json"; color=dms
else
  m3e-palette --color "$color" --type "$type" --contrast "$contrast" --mode "$mode" --tokens "$tmp/tokens.json" > "$out/palette.json"
fi
sed -e "s|@ROOT@|$root|g" -e "s|@OUT@|$out|g" "$root/matugen/config.toml" > "$tmp/config.toml"
# Mode-specific outputs (KDE scheme, GTK colors): one rendered file per mode from a single template.
# Explicit light/dark roles replace `default`; @MODE@/@Mode@ name the output; @VIEW@ is the content surface per mode.
modal() { # template output-pattern (with MODE)
  local src=$1 dstpat=$2 name=$3
  for m in light dark; do
    local M view
    M=$(printf '%s' "${m:0:1}" | tr a-z A-Z)${m:1}
    if [ "$m" = dark ]; then view=surface_container_low; else view=surface_container_lowest; fi
    sed -e "s/\.default\./.$m./g" -e "s/@MODE@/$m/g" -e "s/@Mode@/$M/g" -e "s/@VIEW@/$view/g" "$root/templates/$src" > "$tmp/$name-$m"
    printf '\n[templates.%s-%s]\ninput_path = "%s"\noutput_path = "%s/%s"\n' "$name" "$m" "$tmp/$name-$m" "$out" "${dstpat//MODE/$m}" >> "$tmp/config.toml"
  done
}
modal kde/color-scheme.colors kde/color-schemes/M3E-MODE.colors kde
modal gtk4/colors.css gtk-4.0/m3e-colors-MODE.css gtk4colors
modal gtk3/colors.css themes/M3E/gtk-3.0/m3e-colors-MODE.css gtk3colors
# GTK picks gtk-dark.css unreliably under libadwaita, so gtk.css also carries the dark variables behind a media query
# (media-qualified @import is not supported, and @define-color is not allowed inside @media: only the variables move).
{ echo '@media (prefers-color-scheme: dark) {'; sed '/\/\*@DEFINES@\*\//,$d' "$tmp/gtk4colors-dark"; echo '}'; } > "$tmp/gtk4-dark-media.css"
printf '\n[templates.gtk4-dark-media]\ninput_path = "%s"\noutput_path = "%s/gtk-4.0/m3e-colors-dark-media.css"\n' "$tmp/gtk4-dark-media.css" "$out" >> "$tmp/config.toml"
matugen -c "$tmp/config.toml" json "$out/palette.json" >/dev/null
echo "generated into $out (source $source: $color, $type, $mode)"
