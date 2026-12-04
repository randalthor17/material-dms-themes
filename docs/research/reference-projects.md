# Reference projects (read-only study, cloned to scratchpad, not vendored)

## maximeallanic/m3e-gnome (MIT) - closest model for our GTK side
- Pipeline: wallpaper -> palette JSON -> `matugen json` renders templates -> GTK3/4 colors.css, shell css, terminal palette.
  matugen is ONLY a template renderer there: matugen 4.2 implements the 2021 color spec (no spec flag); they compute roles
  with `@material/material-color-utilities` (2025 spec, phone platform) and feed `matugen json`.
  We must always use the latest spec, so we do the same (see PLAN.md).
- GTK structure: base theme (Material-Gnome) + M3E override CSS split per component
  (buttons, entries, lists, selection-controls, sliders-progress, scrollbars, tabs, menus-dialogs, sidebar, window-buttons),
  imported from ~/.config/gtk-{3,4}.0/gtk.css. Specificity trick: `:not(#m3e)`.
  Motion table generated separately (springs approximated).
- Every number in CSS is commented with its token name (e.g. `ButtonSmall.ContainerHeight`, `State.HoverStateLayerOpacity`).
  Worth copying: our CSS values come from tokens/m3e.toml and carry token-name comments.
- Concrete M3E choices seen: default button = filled tonal (secondary_container), 40px high, radius 20px (not 9999px: GTK
  can't interpolate huge radii, so pill = height/2), pressed radius 8, checked radius 12, hover = currentColor @ 8%,
  press @ 10%, focus ring 3px offset 2px, elevation-1 shadow on hover.
- Extras (out of scope): shell css, GDM, cursor, icons (Material Symbols), sounds, Google Sans Flex.
- Dev tooling worth borrowing: nested headless compositor screenshots per surface + expected-geometry tests.

## PanOptikuum/DoodlebookOS (GPLv3) - KDE side
- Static (non-matugen) light/dark KDE color schemes with semantic token comments.
- Plasma theme SVGs (Light/Dark, translucent/solid/opaque), custom QML plasmoids (dock, quick settings, calendar...),
  KWin window decoration (C++), and `app-style`: a C++ QStyle plugin forked from Breeze (~8.7k lines style.cpp).
- Look: dark, very rounded pills, floating dock, scalloped/cookie shapes, Google Sans Flex.
- GPLv3: study only, do not copy code into a differently licensed repo.
- Tension with earlier constraints: a compiled QStyle plugin is a Breeze fork to maintain. Now allowed if needed
  because we may ship it as a Flatpak extension built through NixOS (see PLAN.md); still prefer Kvantum first.
