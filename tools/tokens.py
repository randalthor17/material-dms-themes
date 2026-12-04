#!/usr/bin/env python3 -I
"""tokens/m3e.toml -> JSON {"m3e": {...}} for the palette step (--tokens)."""
import json, sys, tomllib
with open(sys.argv[1] if len(sys.argv) > 1 else "tokens/m3e.toml", "rb") as f:
    print(json.dumps({"m3e": tomllib.load(f)}, indent=1))
