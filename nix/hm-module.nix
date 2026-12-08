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
    remote = {
      name = lib.mkOption { type = lib.types.str; default = "flats"; description = "User-installation remote name."; };
      url = lib.mkOption { type = lib.types.str; default = "https://randalthor17.github.io/flats/repo"; description = "OSTree repo URL (unsigned, served over HTTPS)."; };
    };
    gtk3Apps = lib.mkOption {
      type = lib.types.listOf lib.types.str; default = [ ]; example = [ "org.jp_minerals.VESTA" ];
      description = "Flatpak app IDs that use GTK 3: they get a per-app override selecting the generated M3E theme (GTK_THEME=M3E).";
    };
    extensions = lib.mkOption {
      type = lib.types.listOf lib.types.str; default = [ ]; example = [ "6.10" "6.11" ];
      description = ''
        KDE runtime branches to install the Qt style extension (org.kde.KStyle.M3E) for, into the user Flatpak installation, from the
        `remote` below (built and published by CI in the flats repo). Branches not published yet are reported and skipped.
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
    # Declarative like services.flatpak.packages: make sure the remote exists, then install or update each ref (user installation).
    home.activation.m3eFlatpakStyle = lib.mkIf (cfg.flatpak.extensions != [ ]) (lib.hm.dag.entryAfter [ "writeBoundary" ] (
      let fp = "${pkgs.flatpak}/bin/flatpak --user";
      in ''
        if ${fp} remotes | ${pkgs.gnugrep}/bin/grep -q '^${cfg.flatpak.remote.name}'; then
          run ${fp} remote-modify --no-gpg-verify --url=${cfg.flatpak.remote.url} ${cfg.flatpak.remote.name} || true
        else
          run ${fp} remote-add --no-gpg-verify ${cfg.flatpak.remote.name} ${cfg.flatpak.remote.url} || true
        fi
        ${lib.concatMapStringsSep "\n" (b: ''
          run ${fp} install --noninteractive --or-update ${cfg.flatpak.remote.name} runtime/org.kde.KStyle.M3E/x86_64/${b} \
            || echo "m3e: could not install org.kde.KStyle.M3E//${b} (offline, or not published for this branch yet: see the flats repo)"
        '') cfg.flatpak.extensions}
      ''));

    gtk.theme = lib.mkIf cfg.gtkTheme { name = lib.mkDefault "M3E"; package = lib.mkDefault null; };
    # Flatpak sandboxes cannot read settings.ini (a store symlink) and the settings portal does not carry gtk-theme, so GTK 3 apps in
    # them fall back to Adwaita: select the generated theme per app. (Not global: libadwaita apps ignore it, plain GTK 4 apps do not need it.)
    xdg.dataFile = lib.listToAttrs (map (id: lib.nameValuePair "flatpak/overrides/${id}" {
      text = "[Environment]\nGTK_THEME=M3E\n";
    }) cfg.flatpak.gtk3Apps);
  };
}
