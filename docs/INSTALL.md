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
(`org.kde.KStyle.M3E`, one per runtime branch: Qt plugins only load into the Qt they were built for). No binaries live in this repo:
the `flats` repo (github.com/randalthor17/flats) builds the extension for every listed KDE branch in CI whenever this repo's
`master` head changes, and publishes an OSTree remote (https://randalthor17.github.io/flats/repo). The home-manager module installs from it
into the user installation on every switch: `programs.m3e-themes.flatpak.extensions = [ "6.10" "6.11" ];`. nix-flatpak is not used for this: it
has no branch option, and two branches of one ID are ambiguous. To support a new KDE runtime branch, add it to `flats/packages.json`.
Home-manager exposes `programs.m3e-themes.flatpak.{filesystems,environment}` (xdg-config/m3e and M3E_COLORS, because the sandbox
has its own XDG_CONFIG_HOME); merge them into the global override, as done in `home/theming.nix`.

### GTK apps in Flatpak sandboxes
Sandboxes differ from the host in two ways that matter here (checked with `gsettings` inside the Riff and VESTA sandboxes):
- `org.gnome.desktop.interface color-scheme` is always `'default'`, so `prefers-color-scheme` reports light whatever the desktop uses.
  The GTK 4 `gtk.css` therefore imports the dark or light colors chosen when matugen renders it, not a media query.
- `gtk-theme` is `'Adwaita'`: settings.ini is a store symlink the sandbox cannot read, and the settings portal does not carry `gtk-theme`
  (a dconf value does not reach the sandbox). GTK 3 apps fall back to Adwaita, and our user rules would sit on the wrong base. List the GTK 3
  Flatpak IDs in `programs.m3e-themes.flatpak.gtk3Apps` (for example `org.jp_minerals.VESTA`): each gets an override `GTK_THEME=M3E`, which
  loads the generated theme dir (exposed through `xdg-data/themes`). GTK 4 / libadwaita apps need nothing.
Symptoms of getting this wrong: light rows with light text (GTK 4, media query), black bars and invisible text (GTK 3 on a mismatched base).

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
- Qt Widgets apps with the m3e style follow theme changes live: the style watches `~/.config/m3e/colors.conf` (it carries the running mode) and rebuilds the app palette itself, independent of the platform theme. GTK and Qt Quick/Kirigami apps follow whatever their toolkit reloads (GTK 4 live, GTK 3 on restart).

## Apps to try (host, via qtengine style m3e + generated colors)
Qt Widgets (full style): `nix shell nixpkgs#kdePackages.dolphin nixpkgs#kdePackages.kate nixpkgs#kdePackages.kcalc nixpkgs#kdePackages.ark`
 - look for: pill buttons, outlined fields, thick sliders, wavy busy progress (Dolphin copy/extract), grouped context menus, tabs (Kate).
GTK 4 / libadwaita: Loupe (already installed), `nixpkgs#gnome-text-editor`, `nixpkgs#nautilus`, `nixpkgs#gnome-calculator`.
 - dialogs (close Text Editor with unsaved text), boxed lists (Nautilus preferences), switches with the check icon (Settings-like apps).
GTK 3: pavucontrol (already installed), `nixpkgs#file-roller`, `nixpkgs#gnome-disk-utility` (GTK 4), Helium/Chromium (reads GTK).
Qt Quick / Kirigami: KDE Connect (kdeconnect-app), `nixpkgs#kdePackages.kirigami-gallery`: colors only (no custom Kirigami styling by design).
Flatpak: qBittorrent, Spotify: colors only (see limits).
