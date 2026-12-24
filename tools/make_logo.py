# Draws sm2port's logo, the game's name in letters of its own with a "PC PORT" tag, and saves its two pictures:
#   python -I tools/make_logo.py [folder for the svg files]        (from the repository's root; needs Microsoft Edge)
# res/title_logo.png  2048x256, transparent: laid over the top quarter of the game's title picture (512x256), whose own
#                     logo it covers letter by letter (renderer_game.cpp). Positions below are in that picture's texels.
# res/logo.png        the launcher's, the same letters closer together, twice as wide as it is drawn at 1600x900
# res/sm2.ico, docs/logo.png  the icon: "SM2" in the same letters over "PC PORT"; under 64 pixels, where that cannot be read,
#                     "SM2" alone and taller
# installer/wizard*.png  the installer's side picture and small icon, at 100, 150, 200 and 250 % scale
# The folder also gets icon-512.png, for the stores that want one.
import math, pathlib, struct, subprocess, sys, tempfile

TOP, MID, LOW = (0, .28), (.39, .65), (.76, 1)  # the three bars of a letter, in its height


def letter(c, w, stem):
    """The letter as boxes (x0, y0, x1, y1): x in the unit of `w` and `stem`, y from 0 (top) to 1."""
    bar = lambda b, x0=0, x1=None: (x0, b[0], w if x1 is None else x1, b[1])
    left = lambda a=0, b=1: (0, a, stem, b)
    right = lambda a=0, b=1: (w - stem, a, w, b)
    centre = lambda a=0: ((w - stem) / 2, a, (w + stem) / 2, 1)
    return {
        "S": [bar(TOP), left(0, MID[1]), bar(MID), right(MID[0]), bar(LOW)],
        "2": [bar(TOP), right(0, MID[1]), bar(MID), left(MID[0]), bar(LOW)],
        "P": [bar(TOP), left(), bar(MID), right(0, MID[1])],
        "I": [left()],
        "D": [bar(TOP), left(), right(), bar(LOW)],
        "O": [bar(TOP), left(), right(), bar(LOW)],
        "C": [bar(TOP), left(), bar(LOW)],
        "E": [bar(TOP), left(), bar(MID, 0, w * .8), bar(LOW, 0, w * .97)],
        "R": [bar(TOP), left(), bar(MID), right(0, MID[1]), (w - stem * 1.25, MID[0], w - stem * .25, 1)],
        "-": [(0, .38, w, .7)],
        "M": [bar(TOP), left(), centre(-.09), right()],
        "A": [bar(TOP), left(), bar(MID), right()],
        "N": [bar(TOP), left(), right()],
        "T": [bar(TOP), centre()],
    }[c]


def contours(boxes):
    """The outlines of the boxes taken together, as lists of corners: no seams where two of them meet."""
    xs, ys = sorted({v for b in boxes for v in (b[0], b[2])}), sorted({v for b in boxes for v in (b[1], b[3])})
    full = {(i, j) for i in range(len(xs) - 1) for j in range(len(ys) - 1)
            if any(b[0] <= xs[i] and xs[i + 1] <= b[2] and b[1] <= ys[j] and ys[j + 1] <= b[3] for b in boxes)}
    edges = {}
    for i, j in full:  # clockwise round every full cell, only the sides with nothing beyond
        for beyond, start, end in (((i, j - 1), (i, j), (i + 1, j)), ((i + 1, j), (i + 1, j), (i + 1, j + 1)),
                                   ((i, j + 1), (i + 1, j + 1), (i, j + 1)), ((i - 1, j), (i, j + 1), (i, j))):
            if beyond not in full:
                assert start not in edges, "two boxes meet only at a corner"
                edges[start] = end
    out = []
    while edges:
        points = [next(iter(edges))]
        while (end := edges.pop(points[-1])) != points[0]:
            points.append(end)
        n = len(points)
        out.append([(xs[x], ys[y]) for k, (x, y) in enumerate(points)
                    if not (points[k - 1][0] == x == points[(k + 1) % n][0] or points[k - 1][1] == y == points[(k + 1) % n][1])])
    return out


def path(c, x, y, w, h, stem, slant, corner=.09):
    """The letter as an SVG path, its foot at `x`, leaning right by `slant` times the height, its corners rounded."""
    out = ""
    for points in contours(letter(c, w, stem)):
        points = [(x + px + slant * h * (1 - py), y + py * h) for px, py in points]
        for k, (px, py) in enumerate(points):
            near = []
            for qx, qy in (points[k - 1], points[(k + 1) % len(points)]):
                away = ((qx - px) ** 2 + (qy - py) ** 2) ** .5
                cut = min(corner * h, away / 2) / away
                near.append(f"{px + (qx - px) * cut:.3f} {py + (qy - py) * cut:.3f}")
            out += f"{'L' if k else 'M'}{near[0]}Q{px:.3f} {py:.3f} {near[1]}"
        out += "Z"
    return out


def word(text, x, y, h, stem, slant, gap, widths, usual, corner=.09):
    """A word's letters one after the other; returns the path and where it ends."""
    out = ""
    for c in text:
        w = widths.get(c, usual)
        if c != " ":
            out += path(c, x, y, w, h, stem, slant, corner)
        x += w + gap
    return out, x - gap


def gold(name, d, y, h, line, glow):
    """Gold letters: a soft red glow, a dark outline, the face with its light edge."""
    return f"""
<defs>
 <linearGradient id="{name}f" gradientUnits="userSpaceOnUse" x1="0" x2="0" y1="{y}" y2="{y + h}">
  <stop offset="0" stop-color="#ffcf6a"/><stop offset=".12" stop-color="#e39a2c"/><stop offset=".3" stop-color="#c9791b"/>
  <stop offset=".4" stop-color="#ffd21f"/><stop offset=".6" stop-color="#ffe92e"/><stop offset=".74" stop-color="#ffdf52"/>
  <stop offset=".84" stop-color="#fff3b8"/><stop offset="1" stop-color="#ffe27a"/></linearGradient>
 <linearGradient id="{name}e" gradientUnits="userSpaceOnUse" x1="0" x2="0" y1="{y}" y2="{y + h}">
  <stop offset="0" stop-color="#fff6d8"/><stop offset=".5" stop-color="#fff08a"/><stop offset="1" stop-color="#ffffff"/></linearGradient>
 <clipPath id="{name}c"><path d="{d}"/></clipPath>
 <filter id="{name}g" x="-20%" y="-200%" width="140%" height="500%"><feGaussianBlur stdDeviation="{glow}"/></filter>
</defs>
<path d="{d}" fill="#ff1a10" stroke="#ff1a10" stroke-width="{line * 2.6}" stroke-linejoin="round" filter="url(#{name}g)" opacity=".75"/>
<path d="{d}" fill="#3a0508" stroke="#3a0508" stroke-width="{line * 2}" stroke-linejoin="round"/>
<path d="{d}" fill="#a3121a" stroke="#a3121a" stroke-width="{line * .9}" stroke-linejoin="round"/>
<path d="{d}" fill="url(#{name}f)"/>
<g clip-path="url(#{name}c)"><path d="{d}" fill="none" stroke="url(#{name}e)" stroke-width="{line * .55}" opacity=".9"/></g>"""


def tag(x, y, w, h, slant):
    """The "PC PORT" plate, as mc3port's under its logo: black with a bright rim, white letters that glow a little."""
    lean = slant * h
    box = lambda i: (f"M{x + lean + i * 1.3:.3f} {y + i:.3f}L{x + w + lean - i * .8:.3f} {y + i:.3f}"
                     f"L{x + w - i * 1.3:.3f} {y + h - i:.3f}L{x + i * .8:.3f} {y + h - i:.3f}Z")
    size = h * .5
    unit = size * .92
    widths = {" ": unit * .45}
    _, length = word("PC PORT", 0, 0, size, unit * .3, slant, unit * .26, widths, unit * 1.12)
    d, _ = word("PC PORT", x + (w - length + lean - slant * size) / 2, y + (h - size) / 2, size, unit * .3, slant, unit * .26,
                widths, unit * 1.12)
    return f"""
<defs>
 <linearGradient id="rim" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#ffe9a8"/><stop offset=".45" stop-color="#d98a22"/>
  <stop offset=".55" stop-color="#9c5210"/><stop offset="1" stop-color="#ffd76a"/></linearGradient>
 <linearGradient id="plate" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#2b2b33"/><stop offset=".48" stop-color="#101014"/>
  <stop offset=".5" stop-color="#050507"/><stop offset="1" stop-color="#17171c"/></linearGradient>
 <filter id="soft" x="-20%" y="-60%" width="140%" height="220%"><feGaussianBlur stdDeviation="{h * .06}"/></filter>
</defs>
<path d="{box(-h * .05)}" fill="#1a0304" stroke="#1a0304" stroke-width="{h * .08}" stroke-linejoin="round"/>
<path d="{box(0)}" fill="url(#rim)" stroke="url(#rim)" stroke-width="{h * .04}" stroke-linejoin="round"/>
<path d="{box(h * .075)}" fill="url(#plate)"/>
<path d="{d}" fill="#ffffff" filter="url(#soft)" opacity=".7"/>
<path d="{d}" fill="#ffffff"/>"""


def title():
    """Over the game's letters: where each one's foot starts and how wide it is there."""
    d = "".join(path(c, x, 28.3, w, 9.6, 6.3 if c != "I" else 7, .5) for c, x, w in (
        ("S", 40.7, 28), ("P", 84.4, 28.2), ("I", 127.6, 7), ("D", 149.9, 31), ("E", 195, 29), ("R", 236.7, 27.6), ("-", 275, 15.5),
        ("M", 300, 34.4), ("A", 347.8, 27), ("N", 388.2, 27), ("2", 438.2, 29.4)))
    return 512, 64, gold("t", d, 28.3, 9.6, 1.05, 1.5) + tag(457, 40.6, 34, 7.4, .5)


def launcher():
    h, unit = 36, 44
    d, end = word("SPIDER-MAN 2", 10, 12, h, unit * .27, .36, unit * .2, {"I": unit * .27, "-": unit * .5, " ": unit * .1, "M": unit * 1.25},
                  unit * .92, .055)
    width = round(end + .32 * h + 10)
    return width, 92, gold("l", d, 12, h, 2.6, 3.4) + tag(end - 122, 58, 124, 26, .36)


def icon(small):
    """1024 units a side: the letters on a dark blue tile with a spider's web and a red bar."""
    web = [[(51 + 1024 * r * math.cos(i * math.pi / 14), 51 + 1024 * r * math.sin(i * math.pi / 14)) for i in range(8)]
           for r in (.22, .4, .6, .82, 1.06, 1.6)]
    threads = "".join(f"M51 51L{x:.0f} {y:.0f}" for x, y in web[-1])
    for ring in web[:-1]:
        threads += f"M{ring[0][0]:.0f} {ring[0][1]:.0f}" + "".join(
            f"Q{(a[0] + b[0]) / 2 - 26:.0f} {(a[1] + b[1]) / 2 - 26:.0f} {b[0]:.0f} {b[1]:.0f}" for a, b in zip(ring, ring[1:]))

    h, y, stem, line = (450, 190, 84, 24) if small else (350, 250, 74, 17)
    d, _ = word("SM2", 78 if small else 84, y, h, stem, .19 if small else .23, 34, {"M": 292}, 212, .05)
    port, length = word("PC PORT", 0, 0, 82, 26, .3, 23, {" ": 34}, 92, .06)
    port, _ = word("PC PORT", (1024 - length - 25) / 2, 822, 82, 26, .3, 23, {" ": 34}, 92, .06)
    top, foot = (717, 860) if small else (778, 908)
    return 1024, 1024, f"""
<defs>
 <linearGradient id="tile" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#1e2856"/><stop offset="1" stop-color="#060814"/></linearGradient>
 <radialGradient id="blue" gradientUnits="userSpaceOnUse" cx="790" cy="900" r="640"><stop offset="0" stop-color="#1e50d2" stop-opacity=".75"/>
  <stop offset="1" stop-color="#1e50d2" stop-opacity="0"/></radialGradient>
 <linearGradient id="band" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#e6323c"/><stop offset=".76" stop-color="#be101a"/>
  <stop offset=".77" stop-color="#960810"/><stop offset="1" stop-color="#78040a"/></linearGradient>
 <filter id="shade" x="-30%" y="-30%" width="170%" height="170%"><feDropShadow dx="12" dy="20" stdDeviation="12" flood-color="#000" flood-opacity=".75"/></filter>
 <clipPath id="round"><rect width="1024" height="1024" rx="205"/></clipPath>
</defs>
<g clip-path="url(#round)"><rect width="1024" height="1024" fill="url(#tile)"/><rect width="1024" height="1024" fill="url(#blue)"/>
 <path d="{threads}" fill="none" stroke="#fff" stroke-opacity=".11" stroke-width="6"/>
 <path d="M-80 {top}H1200V{foot}H-120Z" fill="url(#band)"/></g>
<rect x="6" y="6" width="1012" height="1012" rx="200" fill="none" stroke="#fff" stroke-opacity=".17" stroke-width="8"/>
<g filter="url(#shade)">{gold("i", d, y, h, line, 20)}</g>
""" + ("" if small else f'<g filter="url(#shade)"><path d="{port}" fill="#fff"/></g>')


def save_icon(folder):
    frames = []
    for n in (256, 128, 64, 48, 40, 32, 24, 20, 16):
        frames.append((n, save(f"icon-{n}", icon(n < 64), n / 1024, folder, folder).read_bytes()))
    entries, at = b"", 6 + 16 * len(frames)
    for n, data in frames:
        entries += struct.pack("<4B2H2I", n % 256, n % 256, 0, 0, 1, 32, len(data), at)
        at += len(data)
    pathlib.Path("res/sm2.ico").write_bytes(struct.pack("<3H", 0, 1, len(frames)) + entries + b"".join(d for _, d in frames))
    pathlib.Path("docs/logo.png").write_bytes(frames[0][1])


def save_installer(folder):
    """The icon over a night skyline (one of the launcher's pictures), darker at the top; the small one on black."""
    save("icon-512", icon(False), .5, folder, folder)
    badge = lambda x, y, side: f'<image x="{x}" y="{y}" width="{side}" height="{side}" href="icon-512.png"/>'
    sky = pathlib.Path("res/launcher_bg_4.jpg").resolve().as_uri()
    side = (f'<defs><linearGradient id="g" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#08080e" stop-opacity=".9"/>'
            f'<stop offset=".6" stop-color="#08080e" stop-opacity=".45"/><stop offset="1" stop-color="#08080e" stop-opacity=".7"/>'
            f'</linearGradient></defs><image width="164" height="314" preserveAspectRatio="xMidYMid slice" href="{sky}"/>'
            f'<rect width="164" height="314" fill="url(#g)"/>' + badge(22, 24, 120))
    for percent, (w, h, n) in {100: (164, 314, 55), 150: (246, 471, 83), 200: (328, 628, 110), 250: (410, 785, 138)}.items():
        save(f"wizard-{percent}", (w, h, f'<svg width="{w}" height="{h}" viewBox="0 0 164 314" preserveAspectRatio="none">{side}</svg>'), 1,
             folder, "installer")
        save(f"wizard-small-{percent}", (n, n, f'<rect width="{n}" height="{n}" fill="#0e0e16"/>' + badge(0, 0, n)), 1, folder, "installer")


def save(name, size, scale, folder, to="res"):
    w, h, body = size
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w * scale}" height="{h * scale}" viewBox="0 0 {w} {h}" '
           f'style="position:absolute;left:0;top:0">{body}</svg>')
    file = pathlib.Path(folder, name + ".html").resolve()
    file.write_text(f'<body style="margin:0;background:transparent">{svg}', encoding="utf-8")
    out = pathlib.Path(to, name + ".png").resolve()
    subprocess.run([r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe", "--headless=new", "--disable-gpu", "--no-first-run",
                    f"--user-data-dir={folder}\\edge", "--hide-scrollbars", "--force-device-scale-factor=1",
                    "--default-background-color=00000000", f"--window-size={round(w * scale)},{round(h * scale)}",
                    f"--screenshot={out}", file.as_uri()], check=True, capture_output=True, timeout=60)
    print(name, round(w * scale), "x", round(h * scale))
    return out


if __name__ == "__main__":
    folder = sys.argv[1] if len(sys.argv) > 1 else tempfile.mkdtemp()
    save("title_logo", title(), 4, folder)
    logo = launcher()
    save("logo", logo, 1000 / logo[0], folder)
    save_icon(folder)
    save_installer(folder)
