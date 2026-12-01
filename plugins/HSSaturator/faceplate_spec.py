# HS Saturator faceplate spec (executed by shared/hs_faceplate_skin.py, which supplies page, Canvas, rgb, mix ...).
# Source: kit hs_fx.c (HS_SATURATOR: title "HS SATURATOR", accent 0xc99054, no shift bank, stock Drive/Tone/Mix).
# The kit faceplate draws the title in the LCD and a stock progress bar under it; the three knobs carry no units.
SAT_ACCENT = 0xc99054


def _draw_extra(c, spec, pi, fonts):
    # The faceplate's bar track under the LCD, redrawn as a static rail inside the section group
    # (the lit portion is a live value on the faceplate, so only the empty track is baked here).
    x0, x1, y = 214, 1232, 277
    c.rect(x0, y - 3, x1, y + 3, 0x344147)
    c.rect(x1 - 3, y - 8, x1, y + 8, 0x929da2)


SPEC = {
    "lcd": "HS SATURATOR",
    "sections": [("SAT", SAT_ACCENT)],
    "bipolar": set(),
    "pages": [
        page(0, "HARMONIC SATURATION", "SATURATOR", (0, 0),
             [("Drive", "DRIVE", ""), ("Tone", "TONE", ""), ("Mix", "MIX", "")]),
    ],
    "draw_extra": _draw_extra,
}
