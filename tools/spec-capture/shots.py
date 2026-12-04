"""Tall screenshots of m3.material.io pages (the site scrolls inside a container, so use a tall viewport).
Usage: shots.py OUT_DIR PATH... (e.g. /components/buttons/specs)"""
import pathlib, sys
from playwright.sync_api import sync_playwright
out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
with sync_playwright() as p:
    b = p.chromium.launch(); ctx = b.new_context(viewport={"width": 1300, "height": 9000})
    for path in sys.argv[2:]:
        pg = ctx.new_page()
        try:
            pg.goto("https://m3.material.io" + path, wait_until="networkidle", timeout=90000); pg.wait_for_timeout(5000)
            f = out / (path.strip("/").replace("/", "__") + ".png"); pg.screenshot(path=str(f)); print("ok", f)
        except Exception as e: print("FAIL", path, e)
        pg.close()
    b.close()
