#!/usr/bin/env python3
"""Generates Velo's original neon artwork (SVG). Run from the repo root: python3 tools/gen_assets.py
Only plain <path>/<circle> elements, solid colours and opacity are used so JUCE's SVG parser renders them."""
import os

OUT = os.path.join(os.path.dirname(__file__), "..", "assets")
CYAN, PINK, VIOLET, AMBER, LIME, ORANGE = "#00f0ff", "#ff2bd6", "#a970ff", "#ffc233", "#7dff6b", "#ff7a1a"
DARK = "#120d24"


def neon(d, color, w=3.0, fill="none", glow=True, core=True):
    s = ""
    if glow:
        s += f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{w*3.6:.2f}" stroke-opacity="0.10" stroke-linecap="round" stroke-linejoin="round"/>'
        s += f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{w*2.2:.2f}" stroke-opacity="0.22" stroke-linecap="round" stroke-linejoin="round"/>'
    s += f'<path d="{d}" fill="{fill}" stroke="{color}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
    if core:
        s += f'<path d="{d}" fill="none" stroke="#ffffff" stroke-width="{w*0.32:.2f}" stroke-opacity="0.75" stroke-linecap="round" stroke-linejoin="round"/>'
    return s


def circle(cx, cy, r, color, fill="none", w=3.0, glow=True):
    d = f"M{cx-r} {cy} A{r} {r} 0 1 0 {cx+r} {cy} A{r} {r} 0 1 0 {cx-r} {cy} Z"
    return neon(d, color, w, fill, glow)


def svg(w, h, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">'
            f'{body}</svg>\n')


def save(name, content):
    with open(os.path.join(OUT, name), "w") as f:
        f.write(content)


# ---------------------------------------------------------------- logo
def logo():
    letters = [
        "M12 14 L40 66 L68 14",                                   # V
        "M126 14 L90 14 L90 66 L126 66 M90 40 L118 40",           # E
        "M148 14 L148 66 L186 66",                                # L
        "M214 14 L240 14 L252 26 L252 54 L240 66 L214 66 L202 54 L202 26 Z",  # O
    ]
    b = ""
    for d in letters:
        b += f'<path d="{d}" fill="none" stroke="{PINK}" stroke-width="22" stroke-opacity="0.10" stroke-linecap="round" stroke-linejoin="round"/>'
        b += f'<path d="{d}" fill="none" stroke="{PINK}" stroke-width="14" stroke-opacity="0.25" stroke-linecap="round" stroke-linejoin="round"/>'
        b += f'<path d="{d}" fill="none" stroke="{CYAN}" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/>'
        b += f'<path d="{d}" fill="none" stroke="#ffffff" stroke-width="2" stroke-opacity="0.8" stroke-linecap="round" stroke-linejoin="round"/>'
    b += neon("M12 77 L252 77", PINK, 2.0, core=False)
    return svg(264, 84, b)


# ---------------------------------------------------------------- reel symbols (100x100)
def sym_chip():
    b = neon("M50 8 L86 29 L86 71 L50 92 L14 71 L14 29 Z", CYAN, 3, DARK)
    b += neon("M30 34 L50 68 L70 34", PINK, 5)
    for x in (30, 50, 70):
        b += neon(f"M{x} 8 L{x} 1", CYAN, 2, glow=False, core=False) if x == 50 else ""
    b += neon("M14 50 L4 50 M86 50 L96 50", CYAN, 2, glow=False, core=False)
    return svg(100, 100, b)


def sym_bolt():
    return svg(100, 100, neon("M60 5 L22 56 L46 56 L36 95 L78 40 L52 40 Z", AMBER, 3.2, DARK))


def sym_skull():
    b = neon("M50 9 C26 9 13 27 13 46 C13 58 20 64 28 68 L28 83 L40 83 L40 76 L46 76 L46 83 "
             "L54 83 L54 76 L60 76 L60 83 L72 83 L72 68 C80 64 87 58 87 46 C87 27 74 9 50 9 Z", PINK, 3, DARK)
    b += neon("M27 44 L45 50 L40 61 L25 56 Z", CYAN, 2.4, CYAN, core=False)
    b += neon("M73 44 L55 50 L60 61 L75 56 Z", CYAN, 2.4, CYAN, core=False)
    b += neon("M50 58 L45 69 L55 69 Z", PINK, 2, PINK, core=False)
    return svg(100, 100, b)


def sym_cat():
    b = neon("M14 14 L36 33 C44 30 56 30 64 33 L86 14 L88 52 C88 76 71 91 50 91 C29 91 12 76 12 52 Z", CYAN, 3, DARK)
    b += neon("M22 49 L45 55 L43 64 L24 60 Z", PINK, 2.4, PINK, core=False)
    b += neon("M78 49 L55 55 L57 64 L76 60 Z", PINK, 2.4, PINK, core=False)
    b += neon("M46 72 L54 72 L50 78 Z", LIME, 2, LIME, core=False)
    b += neon("M50 78 L50 84 M42 86 Q46 89 50 84 Q54 89 58 86", LIME, 2, core=False)
    b += neon("M20 70 L2 66 M20 76 L4 82 M80 70 L98 66 M80 76 L96 82", CYAN, 1.6, glow=False, core=False)
    return svg(100, 100, b)


def sym_robot():
    b = neon("M22 24 L78 24 L86 32 L86 76 L77 86 L23 86 L14 76 L14 32 Z", VIOLET, 3, DARK)
    b += neon("M50 24 L50 10", VIOLET, 3)
    b += circle(50, 8, 4.5, PINK, PINK, 2, glow=False)
    b += neon("M22 40 L78 40 L78 60 L22 60 Z", CYAN, 2.4, "#06121a")
    b += neon("M30 46 L44 46 L44 54 L30 54 Z M56 46 L70 46 L70 54 L56 54 Z", PINK, 2, PINK, core=False)
    b += neon("M32 71 L68 71 M36 78 L64 78", VIOLET, 2.4, core=False)
    return svg(100, 100, b)


def sym_gem():
    b = neon("M30 15 L70 15 L91 38 L50 90 L9 38 Z", LIME, 3, DARK)
    b += neon("M9 38 L91 38 M30 15 L40 38 L50 90 M70 15 L60 38 L50 90 M40 38 L60 38", CYAN, 1.8, glow=False, core=False)
    return svg(100, 100, b)


# ---------------------------------------------------------------- mascot (200x200)
def mascot(state):
    b = ""
    # shoulders
    b += neon("M30 200 L40 176 Q100 156 160 176 L170 200 Z", VIOLET, 3, "#140f2b")
    b += neon("M82 184 L100 198 L118 184", PINK, 3.2, core=False)
    # head
    head = "M40 98 L46 50 L76 74 Q100 66 124 74 L154 50 L160 98 Q164 152 100 166 Q36 152 40 98 Z"
    b += neon(head, CYAN, 3.4, "#1a1233")
    b += neon("M54 66 L59 86 L73 77 Z", PINK, 2, PINK, core=False)
    b += neon("M146 66 L141 86 L127 77 Z", PINK, 2, PINK, core=False)
    # headphones
    b += neon("M44 104 Q44 34 100 34 Q156 34 156 104", VIOLET, 4.5)
    b += neon("M28 92 L46 92 L46 128 L28 128 Z", PINK, 3, "#2a0f33")
    b += neon("M154 92 L172 92 L172 128 L154 128 Z", PINK, 3, "#2a0f33")
    # eyes
    if state == "idle":
        b += neon("M60 104 Q76 90 93 105 L90 114 Q76 107 63 114 Z", PINK, 2.6, PINK, core=False)
        b += neon("M140 104 Q124 90 107 105 L110 114 Q124 107 137 114 Z", PINK, 2.6, PINK, core=False)
        b += neon("M88 138 Q94 147 100 139 Q106 147 112 138", PINK, 2.6, core=False)
    elif state == "blink":
        b += neon("M60 110 L93 110 M107 110 L140 110", PINK, 3, core=False)
        b += neon("M88 138 Q94 147 100 139 Q106 147 112 138", PINK, 2.6, core=False)
    else:  # wow
        for cx in (76, 124):
            b += circle(cx, 106, 15, CYAN, "#0a0716", 3)
            b += circle(cx + (2 if cx < 100 else -2), 106, 6.5, PINK, PINK, 2, glow=False)
            b += circle(cx - 3, 102, 2, "#ffffff", "#ffffff", 1, glow=False)
        b += neon("M86 136 Q100 166 114 136 Z", PINK, 2.6, "#ff2bd6", core=False)
        b += neon("M92 140 L108 140", "#ffffff", 2, glow=False, core=False)
    b += neon("M95 124 L105 124 L100 130 Z", PINK, 2, PINK, glow=False, core=False)
    b += neon("M62 126 L24 120 M62 132 L26 138 M138 126 L176 120 M138 132 L174 138", CYAN, 1.8, glow=False, core=False)
    return svg(200, 200, b)


os.makedirs(OUT, exist_ok=True)
save("logo.svg", logo())
save("sym_chip.svg", sym_chip())
save("sym_bolt.svg", sym_bolt())
save("sym_skull.svg", sym_skull())
save("sym_cat.svg", sym_cat())
save("sym_robot.svg", sym_robot())
save("sym_gem.svg", sym_gem())
save("mascot_idle.svg", mascot("idle"))
save("mascot_blink.svg", mascot("blink"))
save("mascot_wow.svg", mascot("wow"))
print("assets written to", os.path.abspath(OUT))
