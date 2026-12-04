# m3e themes

Material 3 Expressive for KDE/Plasma, Qt (qtengine), GTK 3 and GTK 4, as matugen templates.
Status: rewrite in progress, see docs/PLAN.md.

- `tools/bake.py OUT --config-dir ~/.config --data-dir ~/.local/share` bakes `templates/` into self-contained matugen
  templates and writes `OUT/matugen.toml`. Add its `[templates.*]` tables to `~/.config/matugen/config.toml` and enable
  DankMaterialShell's "Run user templates": DMS then renders them with its own palette on every change.
- Without DMS: `scripts/generate.sh --color '#6750A4'` (or `--image FILE`), output in `./out`.
- Checks: `nix develop -c ./scripts/test.sh`.
