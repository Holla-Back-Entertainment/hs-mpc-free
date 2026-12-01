# HS Scratch faceplate spec (executed by shared/hs_faceplate_skin.py, which supplies page, Canvas, rgb, ...).
# Source: card hs_fx_faceplate.h (HS_SCRATCH: "HS SCRATCH", accent scratch_amber 0xf0a030).
# Page 1 SCRATCH: the Scrub knob (Q-Link 1) plus one wide touch strip over slots 2-3, bound to the same Scrub
# parameter. The strip's plate and empty track are baked here; scrub_slider.py adds the live ColourBar Slider
# to TUI.json at SCRUB_STRIP (run it after the generator). Page 2 FEEL: Travel, Release, Smooth.
SCRATCH_AMBER = 0xf0a030

STRIP_PLATE = (panel_x(1), PANEL_Y, panel_x(2) + PANEL_W, PANEL_Y + PANEL_H)
SCRUB_STRIP = (STRIP_PLATE[0] + 28, PANEL_Y + 92, STRIP_PLATE[2] - 28, PANEL_Y + 236)   # x0 y0 x1 y1, tab px
STRIP_BG, STRIP_EDGE = 0x1a1206, 0x6a5232


def scratch_extra(c, spec, pi, fonts):
    if pi != 0:
        return
    x0, y0, x1, y1 = STRIP_PLATE
    c.rect(x0, y0, x1, y1, PANEL_EDGE)
    c.rect(x0 + 3, y0 + 3, x1 - 3, y1 - 3, PANEL_FILL)
    c.rect(x0 + 3, y0 + 3, x1 - 3, y0 + 7, METAL_RULE)
    c.text((x0 + x1) / 2.0, y0 + 60, "DRAG TO SCRATCH", fonts["label"], PANEL_INK, "ms", tracking=2)
    sx0, sy0, sx1, sy1 = SCRUB_STRIP
    c.rect(sx0 - 2, sy0 - 2, sx1 + 2, sy1 + 2, STRIP_EDGE)     # what the live ColourBar draws at Scrub 0
    c.rect(sx0, sy0, sx1, sy1, STRIP_BG)
    for i in range(11):                                       # throw marks under the strip
        x = sx0 + (sx1 - sx0) * i / 10.0
        c.rect(x - 1, sy1 + 8, x + 1, sy1 + (18 if i % 5 == 0 else 13), UNIT_INK)
    c.text(sx0, sy1 + 40, "LIVE", fonts["unit"], UNIT_INK, "ls", tracking=1)
    c.text(sx1, sy1 + 40, "FULL THROW", fonts["unit"], UNIT_INK, "rs", tracking=1)


SPEC = {
    "lcd": "HS SCRATCH",
    "sections": [("SCRATCH", SCRATCH_AMBER), ("FEEL", SCRATCH_AMBER)],
    "bipolar": set(),
    "pages": [
        page(0, "SCRATCH", "SCRATCH", (0, 0), [("Scrub", "SCRUB", "")]),
        page(1, "FEEL", "FEEL", (1, 0),
             [("Travel", "TRAVEL", "S"), ("Release", "RELEASE", "MS"), ("Smooth", "SMOOTH", "MS")]),
    ],
    "draw_extra": scratch_extra,
}
