# HS Heat faceplate spec. Executed by shared/hs_faceplate_skin.py (its globals are in scope).
# Source: kit hs_fx_faceplate.h heat_panel() + bank_tables.inc heat_banks[]; colours from the Sample renders
# (black face, light-grey knobs, yellow-green LCD 0xd8f040, amber lamps 0xf2a23a).
# MOD + MOD TIME (HS_MOD_BANKS) share the OUT F-key as sub-tabs 2 and 3 (all 6 F-keys are taken); the key bus
# works on the MPC through shared/hs_env_mpc.c.
HEAT_LCD = 0xd8f040
HEAT_AMBER = 0xf2a23a

KEY_AMBER = 0xf2a23a                      # the faceplate's KEY / bus lamp colour
LCD_RIGHT = (600, 139)                    # free black LCD band right of the title box


def hint(c, fonts, lines, accent):
    """One or two lines of guidance in the LCD band (the faceplate's own MOD help text)."""
    x0, cy = LCD_RIGHT
    c.rect(x0, cy - 26, x0 + 4, cy + 26, accent)
    for i, s in enumerate(lines):
        c.text(x0 + 20, cy + (i - (len(lines) - 1) / 2.0) * 26, s, fonts["unit"], PANEL_INK, "lm", tracking=2)


def mod_hint(c, title, fonts):
    if title in ("MOD", "MOD TIME"):
        hint(c, fonts, ["ENV FOLLOW: TARGET FOLLOWS THE SOURCE BUS ENVELOPE",
                        "SEND THE BUS FROM HS PUMP OR CRUSH KEY PAGE"], KEY_AMBER)
CIRCUITS = ["CLEAN BOOST", "SATURATION", "ENHANCEMENT", "MID DRIVE", "ROUGH CRUNCH", "CLASSIC DIST", "ROUND FUZZ", "HIGH GAIN"]
CIRCUIT_SHORT = ["CLN", "SAT", "ENH", "MID", "CRN", "DST", "FUZ", "HG"]
FILTERS = ["LP2", "LP1", "BP", "HP1", "HP2", "NOTCH", "PEAK"]


def _icon(c, x, y, kind, col):
    """The seven filter pictograms from the hardware (9x5 in faceplate units), drawn as 3 px strokes."""
    u = 1.5
    pts = {
        0: [(0, 0), (5, 0), (8, 4)], 1: [(0, 0), (3, 0), (8, 4)], 2: [(0, 4), (4, 0), (8, 4)],
        3: [(0, 4), (5, 0), (8, 0)], 4: [(0, 4), (3, 0), (8, 0)],
        5: [(0, 0), (3, 0), (4, 4), (5, 0), (8, 0)], 6: [(0, 3), (3, 3), (4, 0), (5, 3), (8, 3)],
    }[kind]
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        c.poly([(x + ax * u * 2 - 1.5, y + ay * u * 2 - 1.5), (x + bx * u * 2 - 1.5, y + by * u * 2 - 1.5),
                (x + bx * u * 2 + 1.5, y + by * u * 2 + 1.5), (x + ax * u * 2 + 1.5, y + ay * u * 2 + 1.5)], col)


def heat_extra(c, spec, pi, fonts):
    """Static legend in the group box's free area: circuit lamps on CHARACTER, filter pictograms on FILTER.
    All lamps are drawn unlit (the live value shows in the readout)."""
    mod_hint(c, spec["pages"][pi]["title"], fonts)
    x0, y0, x1, y1 = GROUP
    # ponytail: legend lives in the free LCD band right of the title (the tab row is full with 7 tabs)
    if pi == 0:
        for i in range(8):
            x = 940 + i * 40
            c.disc(x, 126, 8, 0x2a1408)
            c.disc(x, 126, 5, 0x6a3416)
            c.text(x, 154, CIRCUIT_SHORT[i], fonts["unit"], UNIT_INK, "mm", tracking=1)
    elif pi == 1:
        for i in range(7):
            x = 960 + i * 44
            _icon(c, x - 6, 114, i, 0xd6d6d2)
            c.disc(x, 152, 8, 0x2a1408)
            c.disc(x, 152, 5, 0x6a3416)


SPEC = {
    "lcd": "HS HEAT",
    "sections": [("CHR", HEAT_LCD), ("FLT", HEAT_LCD), ("DRT", HEAT_LCD), ("ENV", HEAT_LCD), ("LFO", HEAT_LCD), ("OUT", HEAT_LCD), ("MOD", HEAT_LCD)],
    "bipolar": {"Wet", "EQ Low", "EQ High", "Env Depth", "LFO Depth", "Freq Pan", "Volume", "Mod Depth"},
    "draw_extra": heat_extra,
    "pages": [
        page(0, "CHARACTER", "CHARACTER", (0, 0),
             [("Circuit", "CIRCUIT", ""), ("Drive", "DRIVE", ""), ("Wet", "WET", "DB")]),
        page(1, "FILTER", "FILTER", (1, 0),
             [("Filter", "FILTER TYPE", ""), ("Freq", "FREQUENCY", ""), ("Reso", "RESONANCE", "")]),
        page(2, "DIRT + EQ", "DIRT + EQ", (2, 0),
             [("Dirt", "DIRT", ""), ("EQ Low", "EQ LOW", ""), ("EQ High", "EQ HIGH", "")]),
        page(3, "ENVELOPE", "ENVELOPE", (3, 0),
             [("Env Depth", "ENV DEPTH", ""), ("Env Attack", "ATTACK", ""), ("Env Release", "RELEASE", "")]),
        page(4, "LFO", "LFO", (4, 0),
             [("LFO Depth", "LFO DEPTH", ""), ("LFO Speed", "SPEED", ""), ("LFO Wave", "WAVE", "")]),
        page(5, "OUTPUT", "OUTPUT", (5, 0),
             [("Freq Pan", "FREQ PAN", ""), ("Mix", "MIX", "%"), ("Volume", "VOLUME", "DB")]),
        page(6, "MOD", "MOD", (5, 1),
             [("Mod Source", "SOURCE", ""), ("Mod Target", "TARGET", ""), ("Mod Depth", "DEPTH", "%")]),
        page(6, "MOD TIME", "MOD TIME", (5, 2),
             [("Mod Attack", "ATTACK", "MS"), ("Mod Release", "RELEASE", "MS")]),
    ],
}
