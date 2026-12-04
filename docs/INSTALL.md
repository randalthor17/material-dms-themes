# Installing (NixOS + home-manager + Dux/DMS)

## What the modules do
- `nixosModules.default` (`programs.m3e-themes.enable`): installs the Qt Widgets style plugin, built against the system Qt,
  into the system profile (found through QT_PLUGIN_PATH).
- `homeManagerModules.default` (`programs.m3e-themes.enable`): registers every baked template in
  `~/.config/matugen/config.toml` through a shared `matugen.templates.<name>` option (other modules, e.g. spicetify, add theirs),
  and selects the generated GTK 3 theme `M3E`. Read-only options: `qtStyle` ("m3e"), `colorScheme` (`~/.local/share/color-schemes/M3E.colors`).
- Dux/DMS renders the templates with its own palette on every theme change ("Run user templates"), writing real files:
  `~/.config/gtk-4.0/{gtk.css,m3e-*.css}`, `~/.config/gtk-3.0/{gtk.css,m3e-components.css}`, `~/.local/share/themes/M3E/`,
  `~/.local/share/color-schemes/M3E{,-light,-dark}.colors`, `~/.config/m3e/colors.conf` (all roles, for the Qt style).

## Switching on
1. In Dux settings (Theme & Apps) turn OFF its own GTK colors and Qt colors / qtengine / KDE color scheme templates:
   they write the same files (`gtk.css`, qtengine `config.json`) and would fight ours. Keep "Run user templates" ON.
2. `sudo nixos-rebuild switch --flake ~/nixos-config#nixos`
3. Trigger a Dux theme change (change wallpaper, or toggle light/dark): the files above appear. Restart apps.
   Until that first run, `M3E.colors` does not exist: Qt apps fall back to the style's own palette.

## Plasma theme and window decoration (KDE Plasma sessions only; not part of the niri setup)
Rendered with the other templates into `~/.local/share/plasma/desktoptheme/M3E/` (colors, dialog/panel/plasmoid/tooltip frames)
and `~/.local/share/aurorae/themes/M3E/` (Aurorae SVG decoration: 40 dp title bar, rounded top corners, circular state-layer buttons,
close hover in error_container). Select them in System Settings -> Appearance -> Plasma Style / Window Decorations
(Aurorae section). KWin reads the decoration at startup: run `qdbus6 org.kde.KWin /KWin reconfigure` or log out and in.
Status: **not verified in a running Plasma/KWin** (headless KWin screenshots did not work out); only checked as valid XML, with the
Aurorae config keys cross-checked against the plugin binary and the artwork rendered in a browser. Treat as experimental.

## Flatpak (Qt apps)
Flatpak KDE-runtime apps get the colors through the exposed `kdeglobals`; the m3e Qt style reaches them as a Flatpak extension
(`org.kde.KStyle.M3E`, one per runtime branch: Qt plugins only load into the Qt they were built for). A prebuilt, unsigned OSTree
repo for 6.10 and 6.11 lives in `flatpak/repo` (flake package `flatpak-repo`); the home-manager module installs from it into the user
installation on every switch: `programs.m3e-themes.flatpak.extensions = [ "6.10" "6.11" ];` (it re-points the `m3e-local` remote at the
current store path and runs `flatpak install --or-update`). nix-flatpak is not used: it has no branch option, and two branches of one ID are ambiguous.

For a new runtime branch (or after style changes), rebuild into the repo and commit it; needs the KDE SDK for that branch (~3 GB, remove after;
use `--no-related` when uninstalling so unrelated refs stay):

    flatpak --user install flathub org.kde.Sdk//6.12
    nix shell nixpkgs#flatpak-builder -c flatpak/build.sh 6.12 --repo flatpak/repo
    flatpak --user uninstall --no-related org.kde.Sdk//6.12 org.kde.Sdk.Locale//6.12

Rebuild 6.10/6.11 the same way after changing anything under `qt-style/`: the repo holds binaries, not sources.
Verified: qBittorrent on 6.11 draws the style; Ladybird on 6.10 loads but ships its own dark palette.
Home-manager exposes `programs.m3e-themes.flatpak.{filesystems,environment}` (xdg-config/m3e and M3E_COLORS, because the sandbox
has its own XDG_CONFIG_HOME); merge them into the global override, as done in `home/theming.nix`.

## QML apps (not DMS)
- Kirigami / org.kde.desktop apps: shapes come from the m3e QStyle (QQC2 desktop controls draw through it; verified with Kirigami
  Gallery: pill buttons, outlined fields/combo boxes) and colors from the color scheme. No Kirigami patching.
- Material-style Qt Quick apps ignore the palette: `~/.config/m3e/qtquickcontrols2.conf` (set `QT_QUICK_CONTROLS_CONF` to it) gives them
  the M3 roles in the running mode (`programs.m3e-themes.qtQuickConf`). Other styles (Fusion/Basic) follow the Qt palette.
- Known gap: the QML Switch of org.kde.desktop keeps Qt's thin default look (QStyle has no switch element, and replacing it would mean
  patching qqc2-desktop-style).

## Back out
Set `programs.m3e-themes.enable = false` (or `sudo nixos-rebuild switch --rollback`), switch Dux's GTK/Qt toggles back on and
change the wallpaper once to rewrite `gtk.css`.

## Limits
- Flatpak apps get the colors (kdeglobals / gtk dirs are exposed) but not the Qt style: the style would have to ship as a Flatpak
  extension per KDE runtime (not done yet).
- GTK 3 follows the running mode through the generated theme (Adwaita base chosen at render time), but only re-reads it when an app starts.
- Colors in running Qt apps are read at startup; restart apps after a theme change.

## Apps to try (host, via qtengine style m3e + generated colors)
Qt Widgets (full style): `nix shell nixpkgs#kdePackages.dolphin nixpkgs#kdePackages.kate nixpkgs#kdePackages.kcalc nixpkgs#kdePackages.ark`
 - look for: pill buttons, outlined fields, thick sliders, wavy busy progress (Dolphin copy/extract), grouped context menus, tabs (Kate).
GTK 4 / libadwaita: Loupe (already installed), `nixpkgs#gnome-text-editor`, `nixpkgs#nautilus`, `nixpkgs#gnome-calculator`.
 - dialogs (close Text Editor with unsaved text), boxed lists (Nautilus preferences), switches with the check icon (Settings-like apps).
GTK 3: pavucontrol (already installed), `nixpkgs#file-roller`, `nixpkgs#gnome-disk-utility` (GTK 4), Helium/Chromium (reads GTK).
Qt Quick / Kirigami: KDE Connect (kdeconnect-app), `nixpkgs#kdePackages.kirigami-gallery`: colors only (no custom Kirigami styling by design).
Flatpak: qBittorrent, Spotify: colors only (see limits).
