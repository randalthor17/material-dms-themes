#!/usr/bin/env python3
"""Widget gallery for checking the GTK4/libadwaita theme. Usage: gtk4_demo.py [popover|dialog]"""
import sys, gi
gi.require_version("Gtk", "4.0"); gi.require_version("Adw", "1")
from gi.repository import Adw, Gtk, GLib
mode = sys.argv[1] if len(sys.argv) > 1 else ""

def row(title, *widgets):
    b = Gtk.Box(spacing=12); b.append(Gtk.Label(label=title, xalign=0, width_chars=14))
    for w in widgets: b.append(w)
    return b
def btn(label, *css):
    b = Gtk.Button(label=label)
    for c in css: b.add_css_class(c)
    return b

def build(app):
    win = Adw.ApplicationWindow(application=app, default_width=980, default_height=720)
    tv = Adw.ToolbarView()
    hb = Adw.HeaderBar(); hb.set_title_widget(Adw.WindowTitle(title="m3e preview", subtitle="GTK 4 / libadwaita"))
    hb.pack_start(Gtk.Button(icon_name="list-add-symbolic")); 
    mb = Gtk.MenuButton(icon_name="open-menu-symbolic"); pop = Gtk.PopoverMenu.new_from_model(None)
    from gi.repository import Gio
    m = Gio.Menu(); s1 = Gio.Menu(); s1.append("New window", "app.x"); s1.append("Preferences", "app.y"); s2 = Gio.Menu(); s2.append("About", "app.z"); s2.append("Quit", "app.q")
    m.append_section(None, s1); m.append_section(None, s2); mb.set_menu_model(m); hb.pack_end(mb)
    tv.add_top_bar(hb)
    split = Adw.OverlaySplitView(sidebar_width_fraction=0.22, show_sidebar=True)
    sl = Gtk.ListBox(css_classes=["navigation-sidebar"])
    for n in ("Buttons", "Inputs", "Lists", "Network", "Appearance"): sl.append(Gtk.Label(label=n, xalign=0))
    sl.select_row(sl.get_row_at_index(1)); split.set_sidebar(sl)
    page = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=14, margin_top=18, margin_bottom=18, margin_start=24, margin_end=24)
    page.append(row("Buttons", btn("Default"), btn("Suggested", "suggested-action"), btn("Destructive", "destructive-action"), btn("Flat", "flat"), btn("Pill", "pill"),
                    Gtk.Button(icon_name="emblem-favorite-symbolic", css_classes=["circular"])))
    d = btn("Disabled"); d.set_sensitive(False); tg = Gtk.ToggleButton(label="Toggle"); tg.set_active(True)
    lk = Gtk.Box(css_classes=["linked"]); [lk.append(Gtk.ToggleButton(label=x)) for x in ("Day", "Week", "Month")]; lk.get_first_child().set_active(True)
    page.append(row("States", d, tg, lk))
    e = Gtk.Entry(placeholder_text="Outlined field", hexpand=True); e2 = Gtk.Entry(text="With text", hexpand=True)
    page.append(row("Fields", e, e2)); page.append(row("Search", Gtk.SearchEntry(hexpand=True), Gtk.SpinButton.new_with_range(0, 10, 1)))
    s_on = Gtk.Switch(active=True, valign=Gtk.Align.CENTER); s_off = Gtk.Switch(valign=Gtk.Align.CENTER)
    c1 = Gtk.CheckButton(label="Checked", active=True); c2 = Gtk.CheckButton(label="Unchecked")
    r1 = Gtk.CheckButton(label="Radio on", active=True); r2 = Gtk.CheckButton(label="Radio off", group=r1)
    page.append(row("Controls", s_on, s_off, c1, c2, r1, r2))
    sc = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 100, 1); sc.set_value(60); sc.set_hexpand(True)
    pb = Gtk.ProgressBar(fraction=0.6, hexpand=True, valign=Gtk.Align.CENTER)
    page.append(row("Slider", sc)); page.append(row("Progress", pb, Gtk.DropDown.new_from_strings(["Option A", "Option B"])))
    lb = Gtk.ListBox(css_classes=["boxed-list"], selection_mode=Gtk.SelectionMode.NONE)
    for t, st in (("Wi-Fi", "Connected"), ("Bluetooth", "Off"), ("Dark style", "Follows system")):
        ar = Adw.ActionRow(title=t, subtitle=st); ar.add_suffix(Gtk.Switch(valign=Gtk.Align.CENTER)); lb.append(ar)
    page.append(lb)
    sw = Gtk.ScrolledWindow(vexpand=True); sw.set_child(page)
    split.set_content(sw); tv.set_content(split); win.set_content(tv); win.present()
    if mode == "popover": GLib.timeout_add(1500, lambda: (mb.popup(), False)[1])
    if mode == "dialog":
        def dlg():
            d = Adw.AlertDialog(heading="Discard changes?", body="Unsaved changes will be lost.")
            d.add_response("cancel", "Cancel"); d.add_response("discard", "Discard"); d.set_response_appearance("discard", Adw.ResponseAppearance.DESTRUCTIVE)
            d.present(win); return False
        GLib.timeout_add(1500, dlg)

import os
if os.environ.get("M3E_DARK"): Adw.StyleManager.get_default().set_color_scheme(Adw.ColorScheme.FORCE_DARK)
app = Adw.Application(application_id="local.m3e.Preview"); app.connect("activate", build); app.run([])
