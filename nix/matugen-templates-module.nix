# Home-manager module: one ~/.config/matugen/config.toml assembled from every `matugen.templates.<name>` any module sets.
# (DankMaterialShell/Dux "Run user templates" renders it with its own palette on every theme change.)
{ config, lib, pkgs, ... }:
let cfg = config.matugen; toml = pkgs.formats.toml { };
in {
  options.matugen = {
    templates = lib.mkOption {
      type = lib.types.attrsOf toml.type; default = { };
      description = "Templates: name -> { input_path, output_path, post_hook?, ... }.";
    };
    settings = lib.mkOption { type = toml.type; default = { }; description = "The [config] table."; };
  };
  config = lib.mkIf (cfg.templates != { }) {
    xdg.configFile."matugen/config.toml".source = toml.generate "matugen-config.toml" { config = cfg.settings; inherit (cfg) templates; };
  };
}
