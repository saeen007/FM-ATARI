#!/usr/bin/env python3
"""The site in docs/ (GitHub Pages): play/ is fm1-base's browser emulator with this firmware in it
(tools/build.py arcade --web, in arcade/build/emu), and the pictures, the wordmark and the hub's card are drawn from
captures of the FM-1's screen. index.html and cheatsheet.html are written by hand.
Usage, from the repository's root: python3 arcade/tools/make_site.py [path/to/fm1-base] [--screen: the big screen only]"""
import re, shutil, sys
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
FM1 = Path(sys.argv[1]) if len(sys.argv) > 1 else Path.home() / "fm1-base"
EMU, OUT, IMG = FM1 / "arcade" / "build" / "emu", ROOT / "docs" / "play", ROOT / "arcade" / "docs" / "img"
INK = ["#FFC83C", "#FFC83C", "#787887", "#FF823C", "#FF5A5A", "#CD78FF", "#6EAAFF", "#78EBE1"]
BLOCK = dict(zip("FMATRI-", ["74644", "57755", "25755", "72222", "65655", "72227", "00700"]))   # app.c's letters

CSS = """
:root, :root[data-theme], :root:not([data-theme="light"]) { --ground: #0B0C14; --ink: #F1EFE6; --muted: #A5A6B8; --rule: #2A2C3C;
        --accent: #FFC83C; --teal: #78EBE1; --card: #141622; --bad: #FF5A5A; --focus: #FFC83C; color-scheme: dark; }
header nav { display: flex; flex-wrap: wrap; gap: 6px 18px; margin-top: 6px; }
header nav a, .how a { color: var(--teal); }
.how { max-width: 62ch; margin: 18px 0; } .how h2 { font-size: 1.1rem; } .how li { margin: 4px 0; }
"""
HEADER = """<header>
  <h1>FM-ATARI</h1>
  <p>Twenty-three arcade games for the M-VAVE FM-1, in your browser. Press Switch on, turn SELECT to choose a game, then press PLAY.</p>
  <nav><a href="../">About</a><a href="../screen/">Big screen</a><a href="../cheatsheet.html">Cheat sheet</a><a href="https://github.com/saeen007/FM-ATARI">Source</a></nav>
</header>"""
HOW = """<section class="how"><h2>Playing here</h2><ul>
  <li>Drag a knob up or down, or scroll over it. The up and down arrow keys turn SELECT.</li>
  <li>The keys that do something in a game are lit while you play.</li>
  <li>PLAY starts and pauses. HOME goes back to the title page.</li>
</ul></section>
</main>"""

if not (EMU / "app.wasm").exists():
    raise SystemExit(f"no emulator build in {EMU}: run tools/build.py arcade --web in fm1-base first")
# the big screen (docs/screen, its page written by hand): the same firmware, its pictures sent as soon as they are drawn
w = (EMU / "worklet.js").read_text()
assert w.count(">= 1 / 30") == 1
(ROOT / "docs" / "screen" / "worklet.js").write_text(w.replace(">= 1 / 30", ">= 1 / 120"))
shutil.copyfile(EMU / "app.wasm", ROOT / "docs" / "screen" / "app.wasm")
if "--screen" in sys.argv:
    raise SystemExit(print("docs/screen"))
(OUT / "fonts").mkdir(parents=True, exist_ok=True)
for f in ["app.js", "app.wasm", "app_worklet.js", "worklet.js"]:
    shutil.copyfile(EMU / f, OUT / f)
shutil.copytree(EMU / "parts", OUT / "parts", dirs_exist_ok=True)
for f in (FM1 / "web" / "fonts").glob("*"):
    shutil.copyfile(f, OUT / "fonts" / f.name)
s = (EMU / "index.html").read_text()
s = s.replace("</style>", CSS + "</style>", 1).replace('href="../fonts/fonts.css"', 'href="fonts/fonts.css"')
s = re.sub(r"<title>[^<]*</title>", "<title>FM-ATARI - play in your browser</title>", s, count=1)
s, n = re.subn(r"<header>\s*<h1>[^<]*</h1>\s*</header>", HEADER, s, count=1)
assert n == 1 and s.count("</main>") == 1
(OUT / "index.html").write_text(s.replace("</main>", HOW).replace("ARCADE", "FM-ATARI"))

svg, x = [], 0
for ch, ink in zip("FM-ATARI", INK):
    svg += [f'<rect x="{x + c}" y="{r}" width="1.02" height="1.02" fill="{ink}"/>' for r, o in enumerate(BLOCK[ch]) for c in range(3) if int(o) >> (2 - c) & 1]
    x += 4
(ROOT / "docs" / "wordmark.svg").write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {x - 1} 5" shape-rendering="crispEdges">{"".join(svg)}</svg>\n')

(ROOT / "docs" / "img").mkdir(exist_ok=True)
card = Image.new("RGB", (240, 240), "#0B0C14")
d = ImageDraw.Draw(card)
for k, (ch, ink) in enumerate(zip("FM-ATARI", INK)):
    for r, o in enumerate(BLOCK[ch]):
        for c in range(3):
            if int(o) >> (2 - c) & 1:
                d.rectangle([12 + k * 28 + c * 7, 16 + r * 7, 18 + k * 28 + c * 7, 22 + r * 7], fill=ink)
for f in IMG.glob("*_play.png"):
    Image.open(f).convert("RGB").quantize(256).save(ROOT / "docs" / "img" / f.name.replace("_play", ""))
AT = {"puck": (96, 96), "tank": (110, 70), "reel": (30, 40), "forge": (22, 30), "slugger": (56, 26), "brood": (56, 106)}
for i, (name, at) in enumerate(AT.items()):
    im = Image.open(IMG / f"{name}_play.png").convert("RGB")
    x, y = 5 + i % 3 * 78, 68 + i // 3 * 86
    card.paste(im.crop((at[0], at[1], at[0] + 74, at[1] + 82)), (x, y))
card.quantize(256).save(ROOT / "docs" / "card.png", optimize=True)
print("docs/play, docs/img, docs/wordmark.svg, docs/card.png")
