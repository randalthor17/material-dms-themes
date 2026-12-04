# Self-contained matugen templates (tokens substituted, modes expanded). Output paths stay @CONFIG@/@DATA@ placeholders,
# resolved by the home-manager module, so this derivation does not depend on the user.
{ lib, runCommand, python3 }:
let src = lib.fileset.toSource { root = ../.; fileset = lib.fileset.unions [ ../templates ../tokens ../tools/bake.py ]; };
in runCommand "m3e-baked" { nativeBuildInputs = [ python3 ]; } ''
  python3 -I ${src}/tools/bake.py $out --config-dir @CONFIG@ --data-dir @DATA@
''
