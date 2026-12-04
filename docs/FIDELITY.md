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
| Menu | Expressive vertical menu: container radius 16, standard color, groups separated by 2 dp, selected item tertiary_container | Radius 16, item radius 12 on hover, checked item tertiary_container, no group gaps | Mostly OK; grouped layout missing |
| State layers | hover .08, focus/pressed .10 | Same | OK |
| Progress | Wavy active indicator optional; 4 dp thickness | Flat 4 dp with gap and stop dot (Qt); flat (GTK) | Deviation: no wave |
| Typography | Roboto Flex, label weight 500 | GTK buttons weight 500; fonts otherwise the user's | Deviation by design (user font stays) |
| Elevation | Filled hover elevation 1 | No shadows on buttons | Deviation |
