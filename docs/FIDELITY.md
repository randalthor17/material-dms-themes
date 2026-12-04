# Fidelity audit against m3.material.io (checked 2026-12-04)

Method: compared our renders with the spec pages' own images and tables (tall screenshots via tools/spec-capture/shots.py;
pages: buttons, text-fields, switch, sliders, menus). Lists, checkbox/radio, tabs, chips, dialogs, progress not yet compared visually.

| Component | Spec says | We do | Status |
|---|---|---|---|
| Button colors | Filled = primary/on_primary (spec's "default"); Tonal = secondary_container; toggle selected: tonal -> secondary/on_secondary, filled -> primary; unselected filled -> surface_container/on_surface_variant | Normal button = tonal (secondary actions), suggested/default = filled primary, flat = text (primary), toggle on = secondary/on_secondary | Adapted: tonal as the everyday button because desktop apps have dozens of buttons; toggle colors match the tonal row. Elevated/outlined styles not mapped |
| Button shape | Round (pill) default, selected 12, pressed 8; toggle unselected round | Same, animated (Qt); GTK transitions border-radius | OK. Tall buttons cap at 28 dp (blob otherwise) |
| Switch | Track 52x32, off: surface_container_highest + outline, handle outline; on: primary, handle on_primary, check icon in on_primary_container | Same, incl. check icon (GTK, via symbolic icon) | OK in GTK. No switch in Qt Widgets (Qt has none) |
| Slider | Track 16 (XS default), handle 4x44 with gap, stop dot, segment ends facing the handle nearly square | Same incl. 2 dp inner corners (Qt). GTK: highlight right corners 4 dp, gap by ring hack, no stop dot | OK in Qt; GTK approximate |
| Text field | 56 dp, outlined radius 4, notched floating label | 40 dp outlined radius 4, focus 3 dp; no floating label | Deviation (toolkit entries have no label slot; 56 dp would bloat headerbars) |
| Menu | Expressive vertical menu: container radius 16, standard color, groups separated by 2 dp, selected item tertiary_container | Qt: grouped containers (large outer / small inner corners, gap between groups), checked item tertiary_container. GTK: radius 16, checked tertiary, no grouping (CSS cannot give menu sections their own container) | OK in Qt; GTK deviation |
| State layers | hover .08, focus/pressed .10 | Same | OK |
| Progress | Wavy active indicator optional (amp 3, wavelength 40 / 20 indeterminate); 4 dp thickness | Qt: flat with gap and stop dot; busy bars are an animated wave; any bar can opt in with property `m3eWavy`. GTK: flat | Qt OK; GTK has no wave (CSS cannot draw one without a scrolling SVG hack) |
| Typography | Roboto Flex, label weight 500 | GTK buttons weight 500; fonts otherwise the user's | Deviation by design (user font stays) |
| Elevation | Filled/tonal hover elevation 1 | GTK: level-1 shadow on hover. Qt: none (widgets cannot paint outside their bounds without extra layout margins) | GTK OK; Qt deviation |
