#!/usr/bin/env python3 -I
"""tokens/m3e.toml -> C++ constexpr header (numbers only; names joined with '_': button_sm_height)."""
import sys, tomllib
t = tomllib.load(open(sys.argv[1], "rb"))
out = ["// generated from tokens/m3e.toml by gen_tokens.py: do not edit", "#pragma once", "namespace tok {"]
def walk(prefix, d):
    for k, v in d.items():
        n = f"{prefix}_{k}" if prefix else k
        if isinstance(v, dict): walk(n, v)
        elif isinstance(v, bool): continue
        elif isinstance(v, int): out.append(f"constexpr int {n} = {v};")
        elif isinstance(v, float): out.append(f"constexpr double {n} = {v};")
def derive(d):
    for v in list(d.values()):
        if isinstance(v, dict): derive(v)
    if isinstance(d.get("height"), int): d["half"] = d["height"] // 2
derive(t)
walk("", t); out.append("}")
open(sys.argv[2], "w").write("\n".join(out) + "\n")
