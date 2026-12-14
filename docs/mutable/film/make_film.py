# SPDX-License-Identifier: GPL-3.0-only
"""A film (film.sh, docs/mutable/film; from docs/room-advanced/film) as numbered PNG frames and a sound file from the same moment on, for make_mp4.swift.
The caption on top (Ben, 2026-12-06), the game's screen twice its size under it, the FM-1's panel from web/emu/panel.js
under that: the panel and fonts are docs/music-room-proposals/euclid/proto/make_gifs.py's, used as they stand.

   make_film.py NAME FRAMEDIR SCRIPT OUTDIR FPS PANEL_JS MAKE_GIFS_PY
       -> FRAMEDIR/png/NNNNN.png, FRAMEDIR/loud.wav (the film's sound, raised to a peak of -1.5 dB),
          OUTDIR/NAME-1.png, NAME-2.png (the script's "#! still MS" moments)"""
import sys, os, glob, wave, array
src = open(sys.argv[7], encoding="utf-8").read().split("\ndef main():")[0]
exec(compile(src, sys.argv[7], "exec"))           # NAME, SRC, SCRIPT, OUT, FPS, panel(), read_script(), font(), W, PH, CAPH, SC

def film():
    caps, start, stills, holds = read_script(SCRIPT)
    log = [[int(v) for v in l.split()] for l in open(os.path.join(SRC, "f-log.txt"))]
    files = sorted(glob.glob(os.path.join(SRC, "f-[0-9]*.ppm")))
    f_lab, f_cap = font(int(8 * SS), False), font(15)
    H = (240 * SC + PH + CAPH + 1) // 2 * 2       # (H.264 wants even sides)
    png = os.path.join(SRC, "png"); os.makedirs(png, exist_ok=True)
    for old in glob.glob(os.path.join(png, "*.png")): os.remove(old)
    n, times, prev_enc, turn_until, kept = 0, [], None, {}, {}
    for path, l in zip(files, log):
        ms, keys, klit, blit, enc = l[0], l[1], l[2], l[3], l[4:11]
        kdim = l[11] if len(l) > 11 else 0
        if prev_enc:
            for e in range(7):
                if enc[e] != prev_enc[e]: turn_until[e] = ms + 450
        prev_enc = enc
        if ms < start: continue
        bheld = 0
        for a, b, bid in holds:
            if a <= ms < b: bheld |= 1 << bid
        scr = Image.open(path).convert("RGB")
        im = Image.new("RGB", (W, H), (8, 10, 14))
        im.paste(scr.resize((W, W), Image.NEAREST), (0, CAPH))
        im.paste(panel(scr, keys, klit, kdim & ~klit, blit, bheld, enc, {e for e, t in turn_until.items() if t > ms}, f_lab), (0, CAPH + W))
        d = ImageDraw.Draw(im)
        cap = ""
        for t, text in caps:
            if t <= ms: cap = text
        lines = [""]
        for w in cap.split(" "):
            if lines[-1] and d.textlength(lines[-1] + " " + w, font=f_cap) > W - 20: lines.append(w)
            else: lines[-1] = (lines[-1] + " " + w).strip()
        y0 = CAPH // 2 - (len(lines) - 1) * 9
        for i, ln in enumerate(lines):
            d.text((W // 2, y0 + i * 18), ln, font=f_cap, fill=(226, 230, 234), anchor="mm")
        im.save(os.path.join(png, "%05d.png" % n), compress_level=1)
        for i, s in enumerate(stills):
            if i not in kept and ms >= s: kept[i] = True; im.save(os.path.join(OUT, "%s-%d.png" % (NAME, i + 1)))
        n += 1; times.append(ms)
    if not n: sys.exit("no frames after the start")
    w = wave.open(os.path.join(SRC, "f.wav"), "rb")
    w.setpos(min(w.getnframes(), int(start * w.getframerate() / 1000)))
    a = array.array("h"); a.frombytes(w.readframes(w.getnframes()))
    peak = max(1, max(abs(v) for v in a))
    gain = min(8.0, 27500.0 / peak)
    b = array.array("h", (int(v * gain) for v in a))
    o = wave.open(os.path.join(SRC, "loud.wav"), "wb")
    o.setnchannels(w.getnchannels()); o.setsampwidth(2); o.setframerate(w.getframerate()); o.writeframes(b.tobytes()); o.close()
    print("%s: %d frames, %.1f s of sound, its peak %d of 32767, raised %.1f times" % (NAME, n, len(a) / w.getnchannels() / w.getframerate(), peak, gain))

film()
