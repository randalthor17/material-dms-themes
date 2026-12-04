#!/usr/bin/env python3 -I
"""tokens/m3e.toml -> JSON {"m3e": {...}} for the palette step (--tokens)."""
import json, sys, tomllib
def derive(d):
    """Add `half` (pill radius) next to every `height`: GTK cannot interpolate a 9999px radius."""
    for v in list(d.values()):
        if isinstance(v, dict):
            derive(v)
    if "height" in d and isinstance(d["height"], (int, float)):
        d["half"] = d["height"] // 2
    return d
with open(sys.argv[1] if len(sys.argv) > 1 else "tokens/m3e.toml", "rb") as f:
    print(json.dumps({"m3e": derive(tomllib.load(f))}, indent=1))
