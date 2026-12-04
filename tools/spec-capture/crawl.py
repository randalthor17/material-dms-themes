"""Crawl m3.material.io (client-rendered) into text + screenshots. Usage: crawl.py OUT_DIR [CONCURRENCY]
Needs playwright + PLAYWRIGHT_BROWSERS_PATH (see tools/spec-capture/run.sh)."""
import asyncio, pathlib, re, sys
from playwright.async_api import async_playwright
BASE = "https://m3.material.io"
ALLOWED = re.compile(r"^/(components|styles|foundations|blog)(/|$)")
out = pathlib.Path(sys.argv[1]); conc = int(sys.argv[2]) if len(sys.argv) > 2 else 4
(out / "text").mkdir(parents=True, exist_ok=True); (out / "shots").mkdir(exist_ok=True)
seen, queue = set(), asyncio.Queue()
def norm(p): return p.split("#")[0].split("?")[0].rstrip("/") or "/"
async def worker(ctx):
    while True:
        path = await queue.get()
        name = path.strip("/").replace("/", "__")
        pg = await ctx.new_page()
        try:
            await pg.goto(BASE + path, wait_until="networkidle", timeout=60000)
            await pg.wait_for_timeout(2000)
            (out / "text" / f"{name}.txt").write_text(await pg.inner_text("body"))
            await pg.screenshot(path=str(out / "shots" / f"{name}.png"), full_page=True)
            for h in await pg.eval_on_selector_all("a[href]", "e=>e.map(a=>a.getAttribute('href'))"):
                if h and h.startswith("/"):
                    n = norm(h)
                    if ALLOWED.match(n) and n not in seen:
                        seen.add(n); queue.put_nowait(n)
            print("ok", path, flush=True)
        except Exception as e:
            print("FAIL", path, e, flush=True)
        finally:
            await pg.close(); queue.task_done()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch()
        ctx = await b.new_context(viewport={"width": 1400, "height": 1000})
        for s in ("/components", "/styles", "/foundations", "/blog"):
            seen.add(s); queue.put_nowait(s)
        ws = [asyncio.create_task(worker(ctx)) for _ in range(conc)]
        await queue.join()
        for w in ws: w.cancel()
        await b.close()
asyncio.run(main())
