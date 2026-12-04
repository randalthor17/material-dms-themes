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

## Back out
Set `programs.m3e-themes.enable = false` (or `sudo nixos-rebuild switch --rollback`), switch Dux's GTK/Qt toggles back on and
change the wallpaper once to rewrite `gtk.css`.

## Limits
- Flatpak apps get the colors (kdeglobals / gtk dirs are exposed) but not the Qt style: the style would have to ship as a Flatpak
  extension per KDE runtime (not done yet).
- GTK 3 dark variant: `gtk-dark.css` is used when the app asks for a dark theme (`gtk-application-prefer-dark-theme`); GTK 3 does
  not follow the portal color-scheme by itself.
- Colors in running Qt apps are read at startup; restart apps after a theme change.

## Apps to try (host, via qtengine style m3e + generated colors)
Qt Widgets (full style): `nix shell nixpkgs#kdePackages.dolphin nixpkgs#kdePackages.kate nixpkgs#kdePackages.kcalc nixpkgs#kdePackages.ark`
 - look for: pill buttons, outlined fields, thick sliders, wavy busy progress (Dolphin copy/extract), grouped context menus, tabs (Kate).
GTK 4 / libadwaita: Loupe (already installed), `nixpkgs#gnome-text-editor`, `nixpkgs#nautilus`, `nixpkgs#gnome-calculator`.
 - dialogs (close Text Editor with unsaved text), boxed lists (Nautilus preferences), switches with the check icon (Settings-like apps).
GTK 3: pavucontrol (already installed), `nixpkgs#file-roller`, `nixpkgs#gnome-disk-utility` (GTK 4), Helium/Chromium (reads GTK).
Qt Quick / Kirigami: KDE Connect (kdeconnect-app), `nixpkgs#kdePackages.kirigami-gallery`: colors only (no custom Kirigami styling by design).
Flatpak: qBittorrent, Spotify: colors only (see limits).
