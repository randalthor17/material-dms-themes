#!/usr/bin/env python3
"""Plain GTK 4 window (no libadwaita), like pavucontrol 6: checks that colors follow dark/light there too."""
import os, gi
gi.require_version("Gtk", "4.0")
from gi.repository import Gtk
if os.environ.get("M3E_DARK"): Gtk.Settings.get_default().set_property("gtk-application-prefer-dark-theme", True)
def on(app):
    w = Gtk.ApplicationWindow(application=app, default_width=640, default_height=360, title="plain gtk4")
    b = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=12, margin_top=16, margin_bottom=16, margin_start=16, margin_end=16)
    b.append(Gtk.Label(label="Playback / Output (plain GTK 4)", xalign=0))
    row = Gtk.Box(spacing=12); row.append(Gtk.Button(label="Default")); row.append(Gtk.ToggleButton(label="Toggle", active=True)); row.append(Gtk.Switch(active=True)); b.append(row)
    b.append((lambda s: (s.set_value(60), s)[1])(Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 100, 1))); b.append(Gtk.Entry(text="entry"))
    lb = Gtk.ListBox(); [lb.append(Gtk.Label(label=t, xalign=0, margin_top=8, margin_bottom=8)) for t in ("Speakers", "Headphones", "HDMI")]; b.append(lb)
    nb = Gtk.Notebook(); nb.append_page(Gtk.Label(label="Output"), Gtk.Label(label="Output Devices")); nb.append_page(Gtk.Label(label="x"), Gtk.Label(label="Input")); b.append(nb)
    w.set_child(b); w.present()
app = Gtk.Application(application_id="local.m3e.Plain"); app.connect("activate", on); app.run([])
