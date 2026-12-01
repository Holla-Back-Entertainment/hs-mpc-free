# HS HF Exciter faceplate: one page, three knobs, no shift bank (hs_fx.c has_shift_bank() is false for it).
# Executed by shared/hs_faceplate_skin.py with its globals (page, Canvas, GROUP, TAB_*, ...) in scope.

AIR_ACCENT = 0x71bfb3          # hs_fx.c accents[HS_AIR_EXCITER]


def draw_extra(c, spec, pi, fonts):
    """The faceplate has no section tabs, only a thin rule with an accent segment. Replace the tab row with it."""
    x0, y0, x1, y1 = GROUP
    c.rect(x0 + 3, y0 + 40, x1 - 3, y1 - 3, GROUP_FILL)
    ty = (TAB_Y0 + TAB_Y1) // 2 - 2
    xa, xb = TAB_X0, x1 - 16
    c.rect(xa, ty, xb, ty + 8, 0x343f45)
    c.rect(xa, ty, xa + int((xb - xa) * 34 / 304.0), ty + 8, AIR_ACCENT)
    fastener(c, xb - 8, ty - 1)


SPEC = {
    "lcd": "HS HF EXCITER",
    "sections": [("HF", AIR_ACCENT)],
    "bipolar": set(),
    "pages": [
        page(0, "HS HF EXCITER", "HF", (0, 0),
             [("Frequency", "FREQ", "HZ"), ("Drive", "DRIVE", "DB"), ("Amount", "AMOUNT", "")]),
    ],
    "draw_extra": draw_extra,
}
