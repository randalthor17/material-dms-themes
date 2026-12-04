#!/usr/bin/env python3
"""Parse generated GTK CSS with the real GTK parser. Usage: check_gtk.py 3|4 FILE..."""
import sys, gi
ver = sys.argv[1]
gi.require_version("Gtk", "4.0" if ver == "4" else "3.0")
from gi.repository import Gtk
bad = 0
for f in sys.argv[2:]:
    p = Gtk.CssProvider()
    def on_err(prov, section, err, f=f):
        global bad; bad += 1; print(f"{f}: {err.message}")
    p.connect("parsing-error", on_err)
    if ver == "4": p.load_from_path(f)
    else: p.load_from_path(f)
sys.exit(1 if bad else 0)
