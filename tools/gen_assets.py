#!/usr/bin/env python3
"""Generates Velo's original flat-cartoon artwork (SVG). Run from the repo root: python3 tools/gen_assets.py
Only plain <path> elements with solid colours are used so JUCE's SVG parser renders them."""
import os

OUT = os.path.join(os.path.dirname(__file__), "..", "assets")
INK = "#15151c"
VIOLET, BLUE, PINK, ORANGE, YELLOW, CYAN, LIME, RED = "#7d5cff", "#5b6cff", "#ff8fd0", "#ff9a1f", "#ffc83d", "#36d6ff", "#7be35a", "#ff3b45"
BONE, STEEL = "#f1efe9", "#aab0c0"


def flat(d, fill="none", stroke=INK, w=4.0, opacity=None):
    op = f' fill-opacity="{opacity}"' if opacity is not None else ""
    return (f'<path d="{d}" fill="{fill}"{op} stroke="{stroke}" stroke-width="{w}" '
            f'stroke-linecap="round" stroke-linejoin="round"/>')


def nostroke(d, fill, opacity=1.0):
    return f'<path d="{d}" fill="{fill}" fill-opacity="{opacity}"/>'


def ellipse(cx, cy, rx, ry):
    return f"M{cx-rx} {cy} A{rx} {ry} 0 1 0 {cx+rx} {cy} A{rx} {ry} 0 1 0 {cx-rx} {cy} Z"


def svg(w, h, body):
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">{body}</svg>\n'


def save(name, content):
    with open(os.path.join(OUT, name), "w") as f:
        f.write(content)


# ---------------------------------------------------------------- logo (dark, for the light header bar)
def logo():
    letters = ["M12 14 L40 66 L68 14",
               "M126 14 L90 14 L90 66 L126 66 M90 40 L118 40",
               "M148 14 L148 66 L186 66",
               "M214 14 L240 14 L252 26 L252 54 L240 66 L214 66 L202 54 L202 26 Z"]
    b = ""
    for d in letters:   # violet offset shadow, then ink letters
        b += f'<path d="{d}" transform="translate(4 4)" fill="none" stroke="{VIOLET}" stroke-width="12" stroke-linecap="round" stroke-linejoin="round"/>'
    for d in letters:
        b += f'<path d="{d}" fill="none" stroke="{INK}" stroke-width="12" stroke-linecap="round" stroke-linejoin="round"/>'
    return svg(268, 84, b)


# ---------------------------------------------------------------- reel symbols (100x100)
def sym_chip():
    b = flat("M50 7 L87 28 L87 72 L50 93 L13 72 L13 28 Z", VIOLET, w=5)
    b += nostroke("M50 7 L87 28 L87 40 L50 20 L13 40 L13 28 Z", "#ffffff", 0.22)
    b += flat("M29 34 L50 70 L71 34", "none", INK, 17)
    b += flat("M29 34 L50 70 L71 34", "none", "#ffffff", 9)
    b += flat("M13 50 L3 50 M87 50 L97 50", "none", INK, 5)
    return svg(100, 100, b)


def sym_bolt():
    b = flat("M62 4 L20 57 L45 57 L35 96 L80 38 L53 38 Z", YELLOW, w=5)
    b += nostroke("M62 11 L33 49 L49 49 L56 22 Z", "#ffffff", 0.35)
    return svg(100, 100, b)


def sym_skull():
    b = flat("M50 8 C26 8 12 26 12 46 C12 58 19 64 28 68 L28 84 L72 84 L72 68 C81 64 88 58 88 46 C88 26 74 8 50 8 Z", BONE, w=5)
    b += flat("M26 44 L45 50 L41 63 L24 58 Z", INK, INK, 3)
    b += flat("M74 44 L55 50 L59 63 L76 58 Z", INK, INK, 3)
    b += flat("M50 58 L44 71 L56 71 Z", INK, INK, 3)
    b += flat("M38 84 L38 74 M50 84 L50 76 M62 84 L62 74", "none", INK, 4)
    b += nostroke("M30 20 Q44 12 56 14 L52 20 Q40 20 32 28 Z", "#ffffff", 0.7)
    return svg(100, 100, b)


def sym_cat():
    b = flat("M12 12 L36 33 C44 30 56 30 64 33 L88 12 L90 52 C90 76 72 92 50 92 C28 92 10 76 10 52 Z", BLUE, w=5)
    b += flat("M18 24 L30 36 L20 44 Z", PINK, INK, 3)
    b += flat("M82 24 L70 36 L80 44 Z", PINK, INK, 3)
    b += flat("M20 46 L46 54 L44 66 L22 62 Z", "#ffffff", INK, 4)
    b += flat("M80 46 L54 54 L56 66 L78 62 Z", "#ffffff", INK, 4)
    b += flat("M34 53 L45 57 L43 64 L34 62 Z", ORANGE, INK, 2)
    b += flat("M66 53 L55 57 L57 64 L66 62 Z", ORANGE, INK, 2)
    b += flat("M45 73 L55 73 L50 80 Z", PINK, INK, 3)
    b += flat("M50 80 L50 85 M42 87 Q46 90 50 85 Q54 90 58 87", "none", INK, 3)
    return svg(100, 100, b)


def sym_robot():
    b = flat("M22 24 L78 24 L87 33 L87 77 L77 87 L23 87 L13 77 L13 33 Z", STEEL, w=5)
    b += flat("M50 24 L50 9", "none", INK, 5)
    b += flat(ellipse(50, 8, 6, 6), RED, INK, 4)
    b += flat("M21 40 L79 40 L79 62 L21 62 Z", INK, INK, 3)
    b += nostroke("M29 46 L45 46 L45 56 L29 56 Z M55 46 L71 46 L71 56 L55 56 Z", ORANGE)
    b += flat("M32 72 L68 72 M36 79 L64 79", "none", INK, 4)
    b += nostroke("M24 28 L74 28 L80 34 L24 34 Z", "#ffffff", 0.35)
    return svg(100, 100, b)


def sym_gem():
    b = flat("M30 14 L70 14 L92 38 L50 91 L8 38 Z", CYAN, w=5)
    b += nostroke("M30 14 L70 14 L60 38 L40 38 Z", "#ffffff", 0.45)
    b += flat("M8 38 L92 38 M40 38 L50 91 M60 38 L50 91 M30 14 L40 38 M70 14 L60 38", "none", INK, 3)
    return svg(100, 100, b)


# ---------------------------------------------------------------- mascot (200x200)
def mascot(state):
    b = ""
    b += flat("M26 200 L38 172 Q100 150 162 172 L174 200 Z", "#3b3f58", w=5)
    b += flat("M80 182 L100 198 L120 182", "none", ORANGE, 8)
    head = "M38 100 L44 46 L76 72 Q100 64 124 72 L156 46 L162 100 Q166 156 100 168 Q34 156 38 100 Z"
    b += flat(head, BLUE, w=6)
    b += flat("M53 64 L58 88 L74 78 Z", PINK, INK, 3)
    b += flat("M147 64 L142 88 L126 78 Z", PINK, INK, 3)
    b += flat("M44 106 Q44 30 100 30 Q156 30 156 106", "none", INK, 13)
    b += flat("M44 106 Q44 30 100 30 Q156 30 156 106", "none", ORANGE, 7)
    b += flat("M26 92 L48 92 L48 132 L26 132 Z", ORANGE, w=5)
    b += flat("M152 92 L174 92 L174 132 L152 132 Z", ORANGE, w=5)
    if state == "idle":      # smug half-lidded eyes
        for cx, sgn in ((74, 1), (126, -1)):
            b += flat(ellipse(cx, 108, 17, 15), "#ffffff", INK, 4)
            b += flat(ellipse(cx + 3 * sgn, 111, 7, 7), ORANGE, INK, 3)
            b += flat(f"M{cx-19} 106 L{cx+19} 106 L{cx+19} 90 L{cx-19} 90 Z", BLUE, BLUE, 1)   # lid
            b += flat(f"M{cx-18} {100 + 4*sgn} L{cx+18} {100 - 4*sgn}", "none", INK, 5)
        b += flat("M86 138 Q93 148 100 140 Q107 148 114 138", "none", INK, 4)
    elif state == "blink":
        b += flat("M56 110 Q74 118 92 110 M108 110 Q126 118 144 110", "none", INK, 5)
        b += flat("M86 138 Q93 148 100 140 Q107 148 114 138", "none", INK, 4)
    else:                    # wow
        for cx in (74, 126):
            b += flat(ellipse(cx, 106, 18, 20), "#ffffff", INK, 4)
            b += flat(ellipse(cx, 108, 7, 9), INK, INK, 2)
            b += nostroke(ellipse(cx - 3, 103, 2.5, 3), "#ffffff")
        b += flat("M84 134 Q100 172 116 134 Z", INK, INK, 4)
        b += flat("M92 152 Q100 164 108 152 Q100 148 92 152 Z", PINK, PINK, 2)
    b += flat("M94 124 L106 124 L100 131 Z", PINK, INK, 3)
    b += flat("M62 128 L28 122 M62 134 L30 142 M138 128 L172 122 M138 134 L170 142", "none", INK, 3)
    return svg(200, 200, b)


os.makedirs(OUT, exist_ok=True)
save("logo.svg", logo())
for n, f in (("chip", sym_chip), ("bolt", sym_bolt), ("skull", sym_skull), ("cat", sym_cat), ("robot", sym_robot), ("gem", sym_gem)):
    save(f"sym_{n}.svg", f())
for st in ("idle", "blink", "wow"):
    save(f"mascot_{st}.svg", mascot(st))
print("assets written to", os.path.abspath(OUT))
