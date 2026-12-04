# NixOS module: puts the Qt style plugin on QT_PLUGIN_PATH (via the system profile), built against the system's Qt.
self: { config, lib, pkgs, ... }:
let cfg = config.programs.m3e-themes;
in {
  options.programs.m3e-themes.enable = lib.mkEnableOption "the M3E Qt Widgets style plugin";
  config = lib.mkIf cfg.enable {
    environment.systemPackages = [ (pkgs.callPackage ./qt-style.nix { }) ];
  };
}
