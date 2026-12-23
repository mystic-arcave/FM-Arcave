#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The winter page's pictures (docs/WINTER.md, "The site"): every picture of the site made again from the winter game.

    tools/winter_page.py [NAME ...]      all of them, or those whose name begins so (needs Pillow, a C and a C++ compiler)

The game runs on this computer (tests/host.c) and plays a script; its frames become web/site/home/*.png and *.gif and
web/site/machines/img/*.png, each in the place and size of main's. The art (the key art, the trail, the mark, the
shared link's picture, the lights) is drawn by tools/winter_art.c with the game's own functions."""
import glob, hashlib, os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parent.parent
W = ROOT / "build" / "winter-page"
HOME, MACH = ROOT / "web/site/home", ROOT / "web/site/machines/img"
INC = "-Ifirmware/hal -Ifirmware/src -Ifirmware/gen"
CC = ["cc", "-O2", "-w", "-DDINGHY_HOST", "-Dsection(x)=", '-DAPP_VER="dev"', *INC.split()]
MV = W / "mv.o"

S4 = "-DAC_TEST_STORY=4 -DAC_TEST_SCENE="
ROOM = S4 + "11"
LEDGE = S4 + "9 -DAC_TEST_X=736 -DAC_TEST_Y=316 -DAC_TEST_MOD=1 "
HAT = "600 btn 12\n" + "".join(f"{t} enc 2 8\n" for t in range(3800, 7301, 250))
POOL = "1500 btn 4\n2600 enc 2 -5\n2800 enc 5 3\n3000 enc 6 -6\n3600 btn 5\n"
# (as tests/scripts/launcher.txt: REC and the key of its first slot for each instrument, SELECT between; then each played)
SLABS = """1000 btn 8
9600 btn 13\n9900 keys 1\n10000 keys 0\n10300 enc 0 1
10500 btn 13\n10700 keys 128\n10800 keys 0\n11000 enc 0 1\n11200 enc 0 1
11400 btn 13\n11600 keys 16384\n11700 keys 0\n11900 enc 0 1
12100 btn 13\n12300 keys 2097152\n12400 keys 0
12900 keys 1\n13000 keys 0\n13100 keys 128\n13200 keys 0
13300 keys 16384\n13400 keys 0\n13500 keys 2097152\n13600 keys 0
"""

# a film: script (a name in tests/scripts, or its lines), settings, frames a second, and what is cut from it:
# (file, first ms, frames, ms a frame) for a moving one (a -strip.png: the cover's screen; a .gif), (file, ms) for a still
FILMS = {
    "title":  ("intro", "", 10, [("home/wake-strip.png", 9200, 28), ("home/wake.png", 10200)]),
    "course": ("story", "", 10, [("home/course-strip.png", 36800, 40)]),
    "hat":    (HAT, "-DAC_TEST_STORY=1", 20, [("home/hat-strip.png", 7600, 40), ("home/hat.gif", 7600, 79)]),
    "mend":   ("mend", "-DAC_TEST_STORY=2 -DAC_TEST_SCENE=1", 10, [("home/rings.png", 1000), ("home/dish-strip.png", 16800, 40),
               ("home/jukebox-strip.png", 39200, 40), ("home/jukebox.png", 40000)]),
    "road":   ("road", S4 + "3 -DAC_TEST_CATCH=1", 10, [("home/run-strip.png", 7000, 40), ("home/run.gif", 7000, 60), ("machines/img/crystal-road.png", 9000)]),
    "table":  ("juicerock", S4 + "4 -DAC_TEST_CATCH=1", 10, [("home/table-strip.png", 3000, 40), ("home/table.gif", 3000, 50), ("machines/img/juice-works.png", 4600)]),
    "bloom":  ("bloom4", S4 + "5 -DAC_TEST_CATCH=1", 10, [("home/bloom-strip.png", 40000, 40), ("home/bloom.gif", 40000, 70), ("machines/img/night-bloom.png", 41800)]),
    "well":   ("", S4 + "9 -DAC_TEST_X=246 -DAC_TEST_Y=380", 10, [("home/well-strip.png", 3000, 11), ("home/well.png", 3300)]),
    "room":   ("hall", ROOM, 10, [("home/room.png", 3500)]),
    "pool":   (POOL, ROOM, 10, [("home/pool.gif", 5000, 120)]),
    "four":   ("clockfour", ROOM, 10, [("home/allfour.gif", 5600, 65)]),
    "slabs":  (SLABS, ROOM, 10, [("home/slabs.png", 17600)]),
    "roots":  ("roots", ROOM, 10, [("home/roots-strip.png", 2600, 40), ("machines/img/roots.png", 4000)]),
    "geode":  ("room", ROOM, 10, [("home/geode-strip.png", 3000, 40), ("machines/img/the-geode.png", 3400)]),
    "rack":   ("rack", ROOM, 10, [("home/rack-strip.png", 3400, 40), ("machines/img/mushroom-rack.png", 6000)]),
    "seam":   ("seam", ROOM, 10, [("home/seam-strip.png", 2600, 40), ("machines/img/crystal-seam.png", 4400)]),
    "spring": ("spring", ROOM + " -DAC_TEST_INS=2", 10, [("machines/img/the-spring.png", 62800)]),
    "mill":   ("mill", ROOM + " -DAC_TEST_INS=2 -DAC_TEST_INSID=23", 10, [("machines/img/the-drum-mill.png", 34000)]),
    "cascade": ("cascade", ROOM + " -DAC_TEST_INS=2 -DAC_TEST_INSID=24", 10, [("machines/img/the-cascade.png", 72200)]),
    "moths":  ("moths", ROOM + " -DAC_TEST_INS=2 -DAC_TEST_INSID=25", 10, [("machines/img/moth-lantern.png", 91200)]),
    "glow":   ("glowplay", S4 + "5 -DAC_TEST_MOD=3 -DAC_TEST_GCPLAY=1", 10, [("machines/img/glow-caps.png", 30600)]),
    "serp":   ("serpfilm", LEDGE + "-DAC_TEST_MSN=1 -DAC_TEST_SNPLAY=3 -DAC_TEST_SNMODE=1", 10, [("machines/img/serpentine.png", 43500)]),
    "fall":   ("", S4 + "10", 10, [("home/fall-strip.png", 5800, 40), ("home/fall.png", 6500)]),
    "potion": ("duo", S4 + "10 -DAC_TEST_DUO=0 -DAC_TEST_CATCH=1", 10, [("home/potion-strip.png", 9000, 40), ("home/potion.png", 10000)]),
    "twinroad": ("duosong", S4 + "10 -DAC_TEST_DUO=4 -DAC_TEST_CATCH=1", 10, [("home/twinroad-strip.png", 12000, 40), ("home/twinroad.png", 14000)]),
    "sling":  ("slingfilm", LEDGE + "-DAC_TEST_MSB=1 -DAC_TEST_SBPLAY=3", 10, [("machines/img/sling-bells.png", 42500)]),
}


def compile_to(out, src, defs, *more):
    if not out.exists():
        subprocess.run([*CC, "-DAC_TEST_ARCAVE=1", *defs.split(), "-o", str(out), src, *map(str, more)], cwd=ROOT, check=True)
    return out


def binary(defs):
    return compile_to(W / ("game-" + hashlib.md5(defs.encode()).hexdigest()[:8]), "firmware/src/fm_arcave.c", defs, MV)


def indexed(im, most=256):
    """few colours, no dither: a pixel picture small and exact (the screen's own colours when there are 256 or fewer)"""
    c = im.getcolors(most)
    return im.quantize(most, method=Image.Quantize.MEDIANCUT, dither=0) if not c else im.convert("P", palette=Image.Palette.ADAPTIVE, colors=len(c))


def gif(path, ims, ms):
    """one palette for the whole film, so only what moves is written"""
    n = max(1, len(ims) // 16)
    some = ims[::n]
    sheet = Image.new("RGB", (some[0].width, some[0].height * len(some)))
    for i, im in enumerate(some):
        sheet.paste(im, (0, i * im.height))
    pal = indexed(sheet, 255)
    fr = [im.quantize(palette=pal, dither=0) for im in ims]
    out, last = [fr[0]], ims[0]                  # and of each picture only the pixels that changed (the rest see through)
    clear = Image.new("L", ims[0].size, 255)
    for im, p in zip(ims[1:], fr[1:]):
        r, g, b = ImageChops.difference(im, last).split()
        same = ImageChops.lighter(ImageChops.lighter(r, g), b).point(lambda v: 0 if v else 255)
        q = p.copy(); q.paste(clear, (0, 0), same)
        out.append(q); last = im
    for q in out:
        q.info["transparency"] = 255
    out[0].save(path, save_all=True, append_images=out[1:], duration=ms, loop=0, optimize=False, disposal=1, transparency=255)


def film(name):
    script, defs, fps, cuts = FILMS[name]
    d = W / name
    shutil.rmtree(d, ignore_errors=True); d.mkdir()
    lines = (ROOT / f"tests/scripts/{script}.txt").read_text() if script and "\n" not in script else script
    end = max(c[1] + (c[2] * 100 if len(c) > 2 else 0) for c in cuts) + 300
    keep = [l for l in lines.splitlines() if l[:1].isdigit() and int(l.split()[0]) < end and not l.split()[1] in ("shot", "end")]
    (d / "s.txt").write_text("\n".join(keep + [f"{end} end"]) + "\n")
    subprocess.run([str(binary(defs)), str(d / "f"), str(d / "s.txt"), str(fps)], stdout=open(d / "log.txt", "w"),
                   env={**os.environ, "IDLE": "0"}, cwd=ROOT)
    fr = sorted(glob.glob(str(d / "f-[0-9]*.ppm")))
    at = lambda ms: Image.open(fr[min(len(fr) - 1, ms * fps // 1000)]).convert("RGB")
    for c in cuts:
        out = ROOT / "web/site" / c[0]
        if len(c) == 2:
            indexed(at(c[1])).save(out, optimize=True)
        elif c[0].endswith(".gif"):
            step = 1000 // fps
            gif(out, [at(c[1] + i * step) for i in range(c[2])], step)
        else:
            s = Image.new("RGB", (240 * c[2], 240))
            for i in range(c[2]):
                s.paste(at(c[1] + i * 100), (240 * i, 0))
            indexed(s).save(out, optimize=True)
    for f in fr:
        os.remove(f)
    (d / "f.wav").unlink(missing_ok=True)
    return name


def art():
    b = W / "art"
    b.unlink(missing_ok=True)
    compile_to(b, "tools/winter_art.c", "-DAC_MX=160", MV)
    d = W / "art-out"
    shutil.rmtree(d, ignore_errors=True); d.mkdir()
    subprocess.run([str(b), str(d / "a")], check=True, cwd=ROOT, stdout=subprocess.DEVNULL)
    get = lambda n, k: [Image.open(f).convert("RGB").resize(tuple(k * v for v in Image.open(f).size), 0) for f in sorted(glob.glob(str(d / f"a-{n}-*.ppm")))]
    gif(HOME / "keyart.gif", get("keyart", 3), 100)
    gif(HOME / "og-title.gif", get("og", 3), 100)
    indexed(get("trail", 3)[0]).save(HOME / "trail.png", optimize=True)
    indexed(get("mark", 4)[0]).save(HOME / "mark-big.png", optimize=True)
    gif(HOME / "lights.gif", get("lights", 2), 140)
    indexed(get("lights", 2)[0]).save(HOME / "lights.png", optimize=True)
    small()
    return "art"


def small():
    """the mark at 16 x 16 (the tab's icon, the header, the installed game's icon) with a red cap and snow on it, the
    snow that lies on buttons, and the name with snow on it (the name itself stays all white)"""
    red, snow, shade, spot, stem = (240, 68, 80), (244, 248, 255), (159, 196, 228), (255, 190, 196), (216, 222, 226)
    m = Image.new("RGB", (16, 16))
    rect = lambda x, y, w, h, c, im=m: im.paste(c, (x, y, x + w, y + h))
    rect(8, 9, 1, 5, stem)
    rect(2, 6, 13, 3, red); rect(3, 5, 11, 1, red); rect(4, 4, 9, 1, red)
    for x, y in ((4, 7), (12, 7), (8, 7)):
        rect(x, y, 1, 1, spot)
    rect(5, 3, 7, 1, snow); rect(4, 4, 9, 1, snow); rect(3, 5, 3, 1, snow); rect(8, 5, 2, 1, snow); rect(12, 5, 2, 1, snow)
    rect(2, 14, 13, 1, snow); rect(4, 15, 4, 1, shade); rect(11, 15, 3, 1, shade)
    m.convert("P", palette=Image.Palette.ADAPTIVE, colors=8).save(HOME / "mark.png", optimize=True)
    m.resize((192, 192), 0).convert("P", palette=Image.Palette.ADAPTIVE, colors=8).save(HOME / "icon.png", optimize=True)
    app = ROOT / "web/emu/app"
    for f in ("icon-192.png", "icon-512.png", "icon-maskable-512.png", "apple-touch-icon.png"):
        n = Image.open(app / f).width
        k = n * 7 // 10 // 16
        im = Image.new("RGB", (n, n))
        im.paste(m.resize((16 * k, 16 * k), 0), ((n - 17 * k) // 2, (n - 17 * k) // 2))
        im.convert("P", palette=Image.Palette.ADAPTIVE, colors=8).save(app / f, optimize=True)
    # snow to lie along an edge: a tile, repeated
    n = Image.new("RGBA", (64, 5))
    hs = [2] * 64
    for x, w, h in ((3, 9, 3), (5, 5, 4), (17, 6, 3), (29, 12, 3), (32, 6, 4), (34, 2, 5), (47, 7, 3), (57, 5, 4)):
        for i in range(x, x + w):
            hs[i % 64] = max(hs[i % 64], h)
    for x, h in enumerate(hs):
        for y in range(h):
            n.putpixel((x, 4 - y), (*(shade if y == 0 else snow), 255))
    n.resize((128, 10), 0).save(HOME / "snow.png", optimize=True)
    # the name, seven dots a pixel, a cap of snow on each letter's top
    w = Image.open(HOME / "word.png").convert("RGBA")
    w = w.crop(w.convert("RGB").getbbox())
    k, top = 7, 10
    big = Image.new("RGBA", (w.width * k + 4, w.height * k + top))
    big.alpha_composite(w.resize((w.width * k, w.height * k), 0), (2, top))
    lit = lambda x, y: 0 <= x < w.width and w.getpixel((x, y))[3] > 128 and w.getpixel((x, y))[0] > 128
    for x in range(w.width):
        if lit(x, 0):
            l, r = (0 if lit(x - 1, 0) else 2), (0 if lit(x + 1, 0) else 2)
            X = 2 + x * k
            rect(X - l, top - 2, k + l + r, 2, (*shade, 255), big)
            rect(X - l, top - 5, k + l + r, 3, (*snow, 255), big)
            rect(X, top - 7, k, 2, (*snow, 255), big)
            if not l and not r and x % 2:
                rect(X + 1, top - 9, k - 2, 2, (*snow, 255), big)
    big.save(HOME / "word-snow.png", optimize=True)


def main():
    want = sys.argv[1:]
    pick = [n for n in [*FILMS, "art"] if not want or any(n.startswith(w) for w in want)]
    W.mkdir(parents=True, exist_ok=True)
    for b in W.glob("game-*"):
        if b.stat().st_mtime < max(p.stat().st_mtime for p in (ROOT / "firmware").rglob("*") if p.is_file()):
            b.unlink()
    if not MV.exists():
        subprocess.run("c++ -O2 -std=c++11 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffp-contract=off -DTEST -w -Ifirmware/mutable/compat "
                       "-Ifirmware/mutable/third_party -Ifirmware/mutable -c firmware/mutable/mv_unity.cpp -o".split() + [str(MV)], cwd=ROOT, check=True)
    with ThreadPoolExecutor(4) as p:
        list(p.map(binary, sorted({FILMS[n][1] for n in pick if n != "art"})))
        for n in p.map(lambda n: art() if n == "art" else film(n), pick):
            print("made", n, flush=True)


if __name__ == "__main__":
    main()
