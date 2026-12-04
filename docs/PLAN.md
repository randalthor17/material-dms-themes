# Plan: Material 3 Expressive themes on top of matugen (clean rewrite)

Branch `m3e-rewrite` (orphan, no history). Nothing implemented yet.

## Goal
One matugen palette -> consistent M3E look across KDE/Plasma, Qt (qtengine), GTK3, GTK4/libadwaita.
Pure matugen templates + static theme assets; no Python generator, no patched Kirigami
(earlier "stock only" rule relaxed: custom QStyle shipped as Flatpak extension, see Decisions).

## Decisions (user)
- Always the latest Material spec (currently the 2025 color spec, M3E). matugen 4.2 only does the 2021 spec, so a small
  palette step computes roles with `@material/material-color-utilities` (pinned) and feeds `matugen json`; matugen stays
  the template renderer. Re-check for a matugen spec option on each upgrade.
  Implemented in phase 1: `--spec` defaults to 2026; the library applies it per scheme (cmf = 2026, tonal-spot/expressive/vibrant/neutral = 2025, rest 2021).
  matugen `--type` has no scheme-cmf, so `scripts/generate.sh` passes type to our palette step and never to matugen.
- Kvantum cannot express everything M3E needs (state-dependent shape morphing, switch with icon thumb, wavy progress,
  expressive sliders). The Qt Widgets/Quick look is therefore a custom Qt6 QStyle plugin (new code, not a Breeze fork
  if avoidable), colored from the generated KDE scheme. Kvantum is dropped from the plan.
- Default scheme is tonal-spot, and the scheme type is not our concern: the user picks it when running matugen
  (`--type`, `--contrast`, `-m`). Our palette step just forwards those options.
- Flatpak theming may ship as a Flatpak theme/extension built via NixOS if host-only theming is not enough.
  This relaxes "stock only": the compiled QStyle ships as a Flatpak extension (org.kde.Platform matching) from NixOS.
- Reference projects: see docs/research/reference-projects.md (m3e-gnome for GTK, DoodlebookOS for KDE).

- Palette source (user): DankMaterialShell controls the colors, and we plug into its matugen run instead of reading its
  output. DMS has a "Run user templates" setting (`runUserMatugenTemplates`) that renders the templates in
  `~/.config/matugen/config.toml` with its own palette on every theme build (type, contrast, `matugenSpec`, mode all DMS's).
  So the deliverable is a set of *baked*, self-contained matugen templates plus a config snippet (`tools/bake.py`):
  tokens substituted, light/dark outputs expanded, KDE r,g,b triplets, success/warning harmonized in-template. No trigger
  unit, no JSON adapter. Fallback without DMS: plain `matugen image|color -c baked/matugen.toml` (`scripts/generate.sh`);
  `--pinned` renders our own newest-spec palette (material-color-utilities) through `matugen json`.
  Collisions to settle in the installer: DMS also writes gtk.css (an `@import dank-colors.css`) and qtengine config.json.

## Principles
1. Single source of truth: `tokens/m3e.toml` (shape, spacing, type, state opacities, motion) mirrors docs/research/m3e-spec.md. Colors come only from matugen.
2. Static structure + dynamic color: static files (SVGs, CSS structure) are templates with `{{ colors.* }}`; matugen renders them.
3. Generated output is gitignored; repo ships templates, a `config.toml` snippet, and install/uninstall scripts + Nix/home-manager module.
4. Each backend has a golden screenshot check against the spec (see Verification).

## Layout
```
matugen/config.toml            template registrations (output paths, post_hooks)
templates/
  kde/color-scheme.colors      KDE color scheme (all groups from M3 roles)
  kde/plasma-theme/            Plasma desktop theme SVGs + metadata (optional phase)
  kde/aurorae/                 window decoration (optional phase)
  (qt-style/ is C++ source, not a template: QStyle plugin reading the generated .colors)
  qtengine/config.json         palette path, style=m3e, quickStyle=org.kde.desktop
  gtk3/gtk.css, gtk4/gtk.css   libadwaita vars + shape/state overrides
  gtk4/libadwaita-vars.css     --accent-bg-color etc mapped from roles
tokens/m3e.toml
scripts/  install.sh uninstall.sh verify.sh
nix/      module + home-manager (flatpak overrides there)
docs/
```

## Role mapping (core)
- window bg = surface · view bg = surface_container_lowest · card = surface_container
- headerbar/sidebar = surface_container_low · popover/menu = surface_container
- accent bg/fg = primary / on_primary · selected = secondary_container / on_secondary_container
- destructive/error = error · outline = outline_variant · focus ring = primary
- state layers: on_surface (or role-on color) at 0.08/0.12/0.12/0.16, composed in CSS with `set_alpha`.

## Backends
- **KDE**: `.colors` scheme maps all KColorScheme groups (View/Window/Button/Selection/Tooltip/Complementary/Header + WM) from roles; `Colors:*` DecorationFocus=primary. Plasma/Aurorae SVG later.
- **Qt Widgets**: custom QStyle plugin `m3e` (CMake, Qt6 only) draws the shape language from tokens (12/16/28 radii, 40dp buttons, pill switches, state-layer overlays, morphing corners). Replaces Kvantum; also removes the Flathub Kvantum 6.10 runtime limit because we build the Flatpak extension per runtime ourselves.
- **Qt Quick**: stock `org.kde.desktop` + our color scheme; no style patching.
- **qtengine** (kossLAN): `~/.config/qtengine/config.json` with colorScheme -> generated .colors, style=m3e, quickStyle, fonts (Roboto Flex fallback). Needs both Qt5+Qt6 builds.
- **GTK4/libadwaita**: override CSS custom properties (full list in research notes) + a small stylesheet for radii/state layers; `--window-radius` etc left alone.
- **GTK3**: `@define-color` set + widget CSS for buttons/entries/switch/scale/progress using token radii; settings.ini names theme.

## Status snapshot (end of phase 4)
Done: palette/DMS integration (baked matugen templates), KDE color schemes (light+dark), qtengine config, GTK 4/libadwaita, GTK 3,
Qt Widgets style plugin, fidelity audit (docs/FIDELITY.md). Installer: done (nix/ modules, docs/INSTALL.md; wired into ~/nixos-config, evaluates and assembles; not yet switched).
Plasma desktop theme + Aurorae decoration: generated and artwork-checked, NOT verified in a running Plasma/KWin (see INSTALL.md).
Not done: Qt Quick (QML) styling beyond colors, bottom-rounded window corners (Aurorae cannot clip the client), Flatpak extension for the style, hot reload
of colors in the Qt style.

## Phases
0. Done: research + branch.
1a. Done: flake (pinned mcu main), palette step, tokens/m3e.toml, scripts/generate.sh + test.sh, smoke template.
2a. Done: KDE color scheme + qtengine config templates, contrast-checked (tools/check_kde.py). Not yet applied on a live desktop.
2b. Done: both modes (M3E-light, M3E-dark); verified by rendering KCalc under Xvfb with plasma-integration + stock Breeze.
3a. Done: GTK 4/libadwaita (colors + components, media-query dark) and GTK 3 (theme dir M3E + user-priority components). Verified by rendering galleries (tools/preview, docs/screenshots). Gaps: wavy progress, switch icons, slider gap are approximations; entry height is 40 not 56.
4a. Done (v1): Qt Widgets QStyle plugin `m3e` (qt-style/, QProxyStyle over Fusion): tonal pill buttons with animated shape morph, outlined fields, checkbox/radio, M3E slider (gap + stop dot), thin progress, tabs, expressive menus, list selection, scrollbars. Colors from ~/.config/m3e/colors.conf (matugen template) or the palette. Verified by offscreen gallery (docs/screenshots/qt-widgets-*). TODO: toolbar/dock/header/statusbar polish, QML (Qt Quick) switch, real-app checks (Dolphin, Kate), Flatpak extension, hot reload of colors, spring animations beyond buttons.
1. Foundation: tokens file, matugen config, scheme generation script, role-mapping table, test palette fixtures (3 seeds x light/dark).
2. KDE color scheme + qtengine config (smallest end-to-end loop, visible in Plasma/Qt apps).
3. GTK4/libadwaita then GTK3.
4. QStyle plugin (largest work: buttons, fields, switches, sliders, progress, menus, tabs, scrollbars, lists) + Flatpak extension build.
5. Nix/home-manager module, Flatpak overrides, uninstall.
6. Plasma desktop theme (SVG) + window decoration (in scope, not optional).

## Verification
- `matugen --dry-run` over fixture seeds; validate outputs parse (KDE ini, JSON, CSS via gtk-builder/`gtk4-demo`).
- Screenshot a fixed set of apps (Dolphin, Kate, systemsettings, gtk4-demo, gtk3-demo, libadwaita demo) per seed; compare to spec renders.
- WCAG contrast check script on role pairs.

## Open questions
1. (resolved) default tonal-spot, user-selected via matugen; Kvantum dropped for a custom QStyle.
3. (resolved) browser automation comes from nix flakes (playwright + chromium), used to capture m3.material.io spec pages.
4. (resolved) everything is in scope: Plasma theme + Aurorae/KWin decoration included.

## Source material (all local under docs/research or reproducible)
- docs/research/m3e-site/*.txt: text of 207 m3.material.io pages (components, styles, foundations, blog), captured with
  `tools/spec-capture/run.sh` (playwright + chromium from nix). Screenshots are regenerated on demand, not committed.
  Not captured (timeouts): styles/color/choosing-a-scheme, blog/building-with-m3-expressive, blog/readability-consortium.
- docs/research/m3-compose-tokens + m3e-component-tokens.md: exact token values (androidx compose material3).
- To clone from GitHub use SSH (git@github.com:), e.g. material-components/material-components-android (docs + 400 images),
  material-components/material-web, material-foundation/material-color-utilities (has color_spec.ts / scheme_cmf.ts: the
  2025 spec, used for the palette step).
