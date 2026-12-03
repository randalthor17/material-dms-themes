# NixOS module: the system parts. With Flatpak enabled it also installs what sandboxed apps need and exposes the themes:
#  - the adw-gtk3 GTK theme extensions (org.gtk.Gtk3theme.adw-gtk3, -dark) and, for each installed KDE runtime, the
#    Kvantum extension (org.kde.KStyle.Kvantum//<runtime branch>), by a oneshot service after the flatpaks are installed
# The override that exposes the themes is not written here: an imperative `flatpak override --system` would outlive the
# module. The home-manager module writes it (flatpak.enable), as a managed file that goes when the module is disabled.
# On the host: adw-gtk3 and the Kvantum Qt 5 and Qt 6 plugins. The user-side look is the home-manager module.
self: { config, lib, options, pkgs, ... }:
let
  cfg = config.programs.material-dms-themes;
  withNixFlatpak = options.services.flatpak ? packages;
  flatpak = "${pkgs.flatpak}/bin/flatpak";
  script = pkgs.writeShellScript "material-dms-flatpak" ''
    set -u
    have() { ${flatpak} info --system "$1" >/dev/null 2>&1; }
    install() { have "$1" || ${flatpak} install --system --noninteractive flathub "$1" || echo "could not install $1" >&2; }

    install org.gtk.Gtk3theme.adw-gtk3
    install org.gtk.Gtk3theme.adw-gtk3-dark
    for branch in $(${flatpak} list --system --runtime --columns=application,branch \
        | ${pkgs.gawk}/bin/awk '$1 == "org.kde.Platform" { print $2 }' | sort -u); do
      install "org.kde.KStyle.Kvantum//$branch"
    done

  '';
in {
  options.programs.material-dms-themes = {
    enable = lib.mkEnableOption "the system side of material-dms-themes (adw-gtk3, Kvantum, Flatpak)";
    flatpak.enable = lib.mkOption {
      type = lib.types.bool;
      default = config.services.flatpak.enable;
      defaultText = lib.literalExpression "config.services.flatpak.enable";
      description = "Install the Flatpak theme extensions (adw-gtk3, Kvantum). On whenever Flatpak is.";
    };
  };

  config = lib.mkIf cfg.enable (lib.mkMerge [
    {
      environment.systemPackages = [ pkgs.adw-gtk3 pkgs.qt6Packages.qtstyleplugin-kvantum pkgs.libsForQt5.qtstyleplugin-kvantum ];
    }
    (lib.mkIf cfg.flatpak.enable {
      systemd.services.material-dms-flatpak = {
        description = "Flatpak theme extensions for material-dms-themes";
        wants = [ "network-online.target" ];
        after = [ "network-online.target" ] ++ lib.optional withNixFlatpak "flatpak-managed-install.service";
        # nix-flatpak's install unit runs after multi-user.target, so waiting for it from there is a cycle: hang off it instead
        wantedBy = if withNixFlatpak then [ "flatpak-managed-install.service" ] else [ "multi-user.target" ];
        serviceConfig = { Type = "oneshot"; RemainAfterExit = true; ExecStart = script; };
        restartTriggers = [ script ];
      };
    })
  ]);
}
