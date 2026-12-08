# m3e themes

Material 3 Expressive for Linux desktops: **GTK 4 / libadwaita, GTK 3, a Qt Widgets style, KDE color schemes, qtengine, Qt Quick** and an
experimental **Plasma theme and window decoration**, all coloured by [matugen](https://github.com/InioX/matugen) so one palette drives
everything. Shapes, sizes, state layers and motion come from Google's own component tokens, not from guesses.

<p align="center">
  <img src="docs/screenshots/qt-widgets-dark-light.png" width="900" alt="Qt Widgets with the m3e style, dark and light">
</p>
<p align="center">
  <img src="docs/screenshots/gtk4-dms-palette.png" width="440" alt="GTK 4 / libadwaita, dark"> <img src="docs/screenshots/kcalc-m3e-dark-light.png" width="440" alt="KCalc, dark and light">
</p>

## What you get

| Target | How |
|---|---|
| GTK 4 / libadwaita (and plain GTK 4 apps) | `~/.config/gtk-4.0/gtk.css`: libadwaita variables plus component CSS (tonal pill buttons with shape morph, outlined fields, 52x32 switch with check icon, expressive slider, menus, dialogs, lists, tabs). The running mode is baked in at render time (Flatpak sandboxes always report a light color scheme) |
| GTK 3 | A user stylesheet that imports the Adwaita base for the running mode, the colors and the components, plus a ready-made theme dir `M3E` |
| Qt Widgets | A real QStyle plugin (`m3e`): animated pill/pressed/selected button shapes, outlined fields, check/radio with state layers, the M3E slider (gaps, stop dot), wavy busy progress, grouped menus, flat headers. Follows theme changes **live** |
| Qt Quick | Kirigami / `org.kde.desktop` controls draw through the QStyle; Material-style apps get the palette through `qtquickcontrols2.conf` |
| KDE | Color schemes `M3E` (follows the running mode), `M3E-light`, `M3E-dark` |
| qtengine | Points at the scheme and the `m3e` style |
| Flatpak | The Qt style as a Flatpak extension (`org.kde.KStyle.M3E`), built in CI by the [flats](https://github.com/randalthor17/flats) repo |
| Plasma desktop theme, Aurorae decoration | Generated and artwork-checked, **not verified in a running Plasma/KWin** |

How close it is to the spec, component by component, including every deliberate deviation: [docs/FIDELITY.md](docs/FIDELITY.md).

## How it works

```
 palette (DankMaterialShell / matugen)          templates/ + tokens/m3e.toml
              |                                         |
              |                  tools/bake.py  (tokens -> numbers, modes expanded)
              v                                         v
   matugen renders the baked templates  --->  ~/.config/gtk-*/ , ~/.local/share/color-schemes/ ,
   (every theme change)                       ~/.config/m3e/colors.conf , themes, ...
```

- **Colors** come from your running palette. With [DankMaterialShell](https://github.com/AvengeMedia/DankMaterialShell) (Dux) enable
  *Settings -> Theme -> Run user templates*: it renders the templates registered in `~/.config/matugen/config.toml` with its own palette
  (scheme type, contrast, spec and mode are DMS's) on every change. Without DMS, `scripts/generate.sh` runs plain matugen on a color or image;
  `--pinned` uses the newest Material color spec (2026) through `material-color-utilities`.
- **Design values** (corner scale, sizes, state-layer opacities, motion) live in [`tokens/m3e.toml`](tokens/m3e.toml), taken from Google's
  Compose Material 3 tokens, and are baked into the templates and compiled into the Qt style.
- **One source of truth for outputs:** [`templates/manifest.json`](templates/manifest.json) maps every template to its output file; the baker
  and the Nix modules both read it.

## Install

### NixOS + home-manager (recommended)

```nix
# flake.nix
inputs.m3e = { url = "github:randalthor17/material-dms-themes"; inputs.nixpkgs.follows = "nixpkgs"; };
# NixOS configuration:   modules = [ inputs.m3e.nixosModules.default ];          # Qt style plugin, built against your Qt
# home-manager (shared): sharedModules = [ inputs.m3e.homeManagerModules.default ];
```

```nix
# NixOS:  programs.m3e-themes.enable = true;
# home-manager:
programs.m3e-themes = {
  enable = true;
  flatpak.extensions = [ "6.10" "6.11" ];   # install the Qt style extension for these KDE runtimes (from the flats remote)
};
# other modules can add matugen templates too:  matugen.templates.<name> = { input_path = ...; output_path = ...; };
```

Then, in Dux: keep *Run user templates* on and turn **off** its own GTK colors and Qt/qtengine templates (they write the same files). Change the
wallpaper once so the templates render, and restart GTK 3 apps. Full guide, back-out steps and the Flatpak details: [docs/INSTALL.md](docs/INSTALL.md).

### Without Nix

```sh
python3 tools/bake.py out/baked --config-dir ~/.config --data-dir ~/.local/share   # bake the templates
# append out/baked/matugen.toml to ~/.config/matugen/config.toml, then render with DMS or:  matugen image <file> -c ~/.config/matugen/config.toml
cmake -S qt-style -B build -G Ninja && cmake --build build && sudo cmake --install build   # Qt style (needs Qt 6 Widgets)
```

Quick try without installing anything: `nix develop -c ./scripts/generate.sh --color '#6750A4' --out out` renders every file into `./out`.

## Development

- `nix develop` gives matugen, node, Qt/GTK dev tools and the palette step. `./scripts/test.sh` renders a matrix of seeds, scheme types and
  modes through plain matugen and the pinned palette, then checks KDE schemes (structure and WCAG contrast), parses every GTK stylesheet with the
  real GTK parsers, and builds the Qt style.
- Previews: `tools/preview/` has GTK 3/4 and Qt galleries; the screenshots in `docs/screenshots/` come from them under a virtual display.
- Spec research (m3.material.io text, Compose token sources, reference projects) is in `docs/research/`; `tools/spec-capture/` re-captures the site.

## Known limits

- The QML *Switch* of KDE's desktop style keeps Qt's default look (restyling it means patching `qqc2-desktop-style`; deliberately not done).
- GTK 3 applies theme changes on app restart; GTK has no wavy progress or grouped menus (CSS cannot draw them); text fields are 40 dp, not 56.
- Window corners at the bottom stay square in the Aurorae decoration (it cannot clip the client).
- Plasma theme and Aurorae decoration are unverified in a live KWin.

## License

MIT, Copyright (c) 2026 S. M. A Kahar Auhon: see [LICENSE](LICENSE). Material under `docs/research/` keeps its own terms (see [NOTICE.md](NOTICE.md)).

## Credits and notices

Spec data: Google Material Design (CC BY 4.0 text, Apache-2.0 tokens), see [NOTICE.md](NOTICE.md). Studied, not copied: m3e-gnome (MIT),
DoodlebookOS (GPLv3). The previous version of this project lives on the `old` branch.
