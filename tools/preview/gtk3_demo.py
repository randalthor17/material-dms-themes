#!/usr/bin/env python3
"""GTK 3 widget gallery. Usage: gtk3_demo.py [popover]"""
import os, sys, gi
gi.require_version("Gtk", "3.0")
from gi.repository import Gtk, GLib
mode = sys.argv[1] if len(sys.argv) > 1 else ""
def row(t, *ws):
    b = Gtk.Box(spacing=12); l = Gtk.Label(label=t, xalign=0, width_chars=12); b.pack_start(l, False, False, 0)
    for w in ws: b.pack_start(w, w.get_hexpand(), True, 0)
    return b
def btn(l, *c):
    b = Gtk.Button(label=l)
    for x in c: b.get_style_context().add_class(x)
    return b
win = Gtk.Window(default_width=900, default_height=640)
hb = Gtk.HeaderBar(show_close_button=True, title="m3e preview", subtitle="GTK 3"); win.set_titlebar(hb)
hb.pack_start(Gtk.Button.new_from_icon_name("list-add-symbolic", Gtk.IconSize.BUTTON))
mb = Gtk.MenuButton(); mb.add(Gtk.Image.new_from_icon_name("open-menu-symbolic", Gtk.IconSize.BUTTON))
menu = Gtk.Menu(); [menu.append(Gtk.MenuItem(label=x)) for x in ("New window", "Preferences", "About", "Quit")]; menu.show_all(); mb.set_popup(menu); hb.pack_end(mb)
page = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=14, margin=24)
dflt = btn("Default"); dflt.set_tooltip_text("A tooltip on hover")
page.add(row("Buttons", dflt, btn("Suggested", "suggested-action"), btn("Destructive", "destructive-action"), btn("Flat", "flat"), Gtk.Button.new_from_icon_name("emblem-favorite-symbolic", Gtk.IconSize.BUTTON)))
d = btn("Disabled"); d.set_sensitive(False); tg = Gtk.ToggleButton(label="Toggle", active=True)
lk = Gtk.Box(); lk.get_style_context().add_class("linked"); [lk.add(Gtk.ToggleButton(label=x)) for x in ("Day", "Week", "Month")]
page.add(row("States", d, tg, lk))
page.add(row("Fields", Gtk.Entry(placeholder_text="Outlined field", hexpand=True), Gtk.Entry(text="With text", hexpand=True)))
page.add(row("Search", Gtk.SearchEntry(hexpand=True), Gtk.SpinButton.new_with_range(0, 10, 1)))
page.add(row("Controls", Gtk.Switch(active=True, halign=Gtk.Align.START), Gtk.Switch(halign=Gtk.Align.START), Gtk.CheckButton(label="Checked", active=True), Gtk.CheckButton(label="Unchecked")))
r1 = Gtk.RadioButton(label="Radio on"); r2 = Gtk.RadioButton.new_with_label_from_widget(r1, "Radio off"); page.add(row("Radios", r1, r2))
sc = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 100, 1); sc.set_value(60); sc.set_hexpand(True); sc.set_draw_value(False)
page.add(row("Slider", sc)); page.add(row("Progress", Gtk.ProgressBar(fraction=0.6, hexpand=True, valign=Gtk.Align.CENTER)))
lb = Gtk.ListBox(); [lb.add(Gtk.Label(label=t, xalign=0, margin=10)) for t in ("Wi-Fi", "Bluetooth", "Dark style")]; lb.select_row(lb.get_row_at_index(1)); page.add(lb)
nb = Gtk.Notebook(); nb.append_page(Gtk.Label(label="Page one", margin=12), Gtk.Label(label="General")); nb.append_page(Gtk.Label(label="Two"), Gtk.Label(label="Advanced")); page.add(nb)
win.add(page); win.connect("destroy", Gtk.main_quit); win.show_all()
if mode == "popover": GLib.timeout_add(1500, lambda: (mb.clicked(), False)[1])
Gtk.main()
