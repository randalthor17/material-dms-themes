#!/usr/bin/env python3 -I
"""Validate a generated KDE color scheme: required groups/keys, r,g,b triplets, WCAG contrast of Foreground/Background pairs."""
import configparser, sys
cp = configparser.RawConfigParser(strict=False); cp.optionxform = str
cp.read(sys.argv[1])
KEYS = "BackgroundAlternate BackgroundNormal DecorationFocus DecorationHover ForegroundActive ForegroundInactive ForegroundLink ForegroundNegative ForegroundNeutral ForegroundNormal ForegroundPositive ForegroundVisited".split()
GROUPS = "View Window Button Selection Tooltip Complementary Header".split()
def rgb(v):
    p = [int(x) for x in v.split(",")]
    assert len(p) == 3 and all(0 <= x <= 255 for x in p), v
    return p
def lum(c):
    f = lambda x: (x/255/12.92) if x/255 <= .03928 else ((x/255+.055)/1.055)**2.4
    r, g, b = map(f, c); return .2126*r + .7152*g + .0722*b
def contrast(a, b):
    la, lb = sorted((lum(a), lum(b)), reverse=True); return (la+.05)/(lb+.05)
bad = []
for g in GROUPS + ["Header][Inactive"]:
    sec = f"Colors:{g}" if "]" not in g else f"Colors:{g}"
    assert cp.has_section(sec), f"missing [{sec}]"
    for k in KEYS: rgb(cp.get(sec, k))
    bg = rgb(cp.get(sec, "BackgroundNormal"))
    for fk, need in (("ForegroundNormal", 4.5), ("ForegroundActive", 3.0), ("ForegroundNegative", 3.0)):
        c = contrast(rgb(cp.get(sec, fk)), bg)
        if c < need: bad.append(f"[{sec}] {fk} {c:.2f} < {need}")
for k in ("AccentColor",): rgb(cp.get("General", k))
for k in ("activeBackground","activeForeground","inactiveBackground","inactiveForeground","activeBlend","inactiveBlend"): rgb(cp.get("WM", k))
if bad: print("\n".join(bad)); sys.exit(1)
