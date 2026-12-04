# Home-manager module: renders the M3E themes (GTK 3/4, KDE color schemes, Qt style colors) through matugen.
self: { config, lib, pkgs, ... }:
let
  cfg = config.programs.m3e-themes;
  manifest = (builtins.fromJSON (builtins.readFile ../templates/manifest.json)).templates;
  baked = pkgs.callPackage ./baked.nix { };
  resolve = lib.replaceStrings [ "@CONFIG@" "@DATA@" ] [ config.xdg.configHome config.xdg.dataHome ];
  key = n: "m3e-" + lib.replaceStrings [ "/" "." ] [ "-" "-" ] n;
  entries = lib.concatMap (e:
    if e.kind == "modal" then map (m: { name = "${e.src}.${m}"; out = lib.replaceStrings [ "MODE" ] [ m ] e.out; }) [ "light" "dark" ]
    else if e.kind == "auto" then [ { name = e.name or "${e.src}.auto"; inherit (e) out; } ]
    else [ { name = e.src; inherit (e) out; } ]) manifest;
in {
  imports = [ ./matugen-templates-module.nix ];

  options.programs.m3e-themes = {
    enable = lib.mkEnableOption "Material 3 Expressive themes rendered through matugen";
    gtkTheme = lib.mkOption { type = lib.types.bool; default = true; description = "Select the generated GTK 3 theme (M3E) in settings.ini."; };
    qtStyle = lib.mkOption { type = lib.types.str; default = "m3e"; readOnly = true; description = "Qt style name (plugin from the NixOS module)."; };
    colorScheme = lib.mkOption {
      type = lib.types.str; readOnly = true; default = "${config.xdg.dataHome}/color-schemes/M3E.colors";
      description = "KDE color scheme following the running mode: point qtengine/kdeglobals at it.";
    };
  };

  options.programs.m3e-themes.qtQuickConf = lib.mkOption {
    type = lib.types.str; readOnly = true; default = "${config.xdg.configHome}/m3e/qtquickcontrols2.conf";
    description = "Set QT_QUICK_CONTROLS_CONF to this: Material-style QML apps get the M3 palette (other QML styles follow the Qt palette).";
  };

  options.programs.m3e-themes.flatpak = {
    extensions = lib.mkOption {
      type = lib.types.listOf lib.types.str; default = [ ]; example = [ "6.10" "6.11" ];
      description = ''
        KDE runtime branches to install the Qt style extension (org.kde.KStyle.M3E) for, into the user Flatpak installation, from the
        prebuilt repo in this flake. Branches missing from the repo are reported and skipped. Build new ones with flatpak/build.sh.
      '';
    };
    filesystems = lib.mkOption { type = lib.types.listOf lib.types.str; readOnly = true; default = [ "xdg-config/m3e:ro" ];
      description = "Flatpak filesystem permissions the style needs (merge into your global override)."; };
    environment = lib.mkOption { type = lib.types.attrsOf lib.types.str; readOnly = true;
      default = { M3E_COLORS = "${config.xdg.configHome}/m3e/colors.conf"; };
      description = "Flatpak environment for the style: the sandbox's XDG_CONFIG_HOME differs, so the colors file is given explicitly."; };
  };

  config = lib.mkIf cfg.enable {
    matugen.templates = lib.listToAttrs (map (e: lib.nameValuePair (key e.name) {
      input_path = "${baked}/templates/${e.name}";
      output_path = resolve e.out;
    }) entries);
    # Declarative like services.flatpak.packages: (re)point the local remote at the current store path, then install or update each ref.
    home.activation.m3eFlatpakStyle = lib.mkIf (cfg.flatpak.extensions != [ ]) (lib.hm.dag.entryAfter [ "writeBoundary" ] (
      let
        repo = self.packages.${pkgs.stdenv.hostPlatform.system}.flatpak-repo;
        fp = "${pkgs.flatpak}/bin/flatpak --user";
      in ''
        if ${fp} remotes | ${pkgs.gnugrep}/bin/grep -q '^m3e-local'; then
          run ${fp} remote-modify --no-gpg-verify --url=file://${repo} m3e-local
        else
          run ${fp} remote-add --no-gpg-verify m3e-local file://${repo}
        fi
        ${lib.concatMapStringsSep "
" (b: ''
          run ${fp} install --noninteractive --or-update m3e-local runtime/org.kde.KStyle.M3E/x86_64/${b}             || echo "m3e: could not install org.kde.KStyle.M3E//${b} (not in the repo? build it with flatpak/build.sh ${b} --repo flatpak/repo)"
        '') cfg.flatpak.extensions}
      ''));

    gtk.theme = lib.mkIf cfg.gtkTheme { name = lib.mkDefault "M3E"; package = lib.mkDefault null; };
  };
}
