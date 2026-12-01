# HS Tube Strip faceplate spec. Executed by shared/hs_faceplate_skin.py (its globals are in scope).
# Source: kit hs_fx_faceplate.h tube_panel() + bank_tables.inc tube_banks[]. All amber (tube_amber 0xf0a040).
# MOD + MOD TIME (HS_MOD_BANKS) are one F-key (6th), MOD TIME its sub-tab; the key bus works on the MPC through
# shared/hs_env_mpc.c. Bypass is exposed by the
# port but has no faceplate page, so it gets its own BYPASS page. High Q is one param shown on both mid pages.
TUBE_AMBER = 0xf0a040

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


def tube_extra(c, spec, pi, fonts):
    mod_hint(c, spec["pages"][pi]["title"], fonts)


SPEC = {
    "lcd": "HS TUBE STRIP",
    "sections": [("TUBE", TUBE_AMBER), ("COMP", TUBE_AMBER), ("BASS", TUBE_AMBER), ("LOW MID", TUBE_AMBER),
                 ("HIGH MID", TUBE_AMBER), ("TREBLE", TUBE_AMBER), ("BYPASS", 0xa1adb1),
                 ("MOD", TUBE_AMBER)],
    "bipolar": {"Output", "Bass Gain", "LM Gain", "HM Gain", "Treble Gain", "Mod Depth"},
    "draw_extra": tube_extra,
    "pages": [
        page(0, "TUBE", "TUBE", (0, 0),
             [("Drive", "DRIVE", ""), ("HPF", "HIGH-PASS", "HZ"), ("Output", "OUTPUT", "DB")]),
        page(1, "OPTO COMP", "COMP", (1, 0),
             [("Threshold", "THRESHOLD", "DB"), ("Ratio", "RATIO", ":1"), ("Attack", "ATTACK", "MS")], shift=False),
        page(1, "COMP TIME", "COMP SHIFT", (1, 1),
             [("Release", "RELEASE", "MS"), ("EQ First", "EQ FIRST", ""), ("SC EQ", "SIDECHAIN EQ", "")], shift=True),
        page(2, "BASS", "BASS", (2, 0),
             [("Bass Freq", "FREQUENCY", ""), ("Bass Gain", "GAIN", "DB")]),
        page(3, "LOW MID", "LOW MID", (2, 1),
             [("LM Freq", "FREQUENCY", "HZ"), ("LM Gain", "GAIN", "DB"), ("High Q", "HIGH Q", "")]),
        page(4, "HIGH MID", "HIGH MID", (3, 0),
             [("HM Freq", "FREQUENCY", "HZ"), ("HM Gain", "GAIN", "DB"), ("High Q", "HIGH Q", "")]),
        page(5, "TREBLE", "TREBLE", (3, 1),
             [("Treble Freq", "FREQUENCY", ""), ("Treble Gain", "GAIN", "DB")]),
        page(6, "BYPASS", "BYPASS", (4, 0), [("Bypass", "BYPASS", "")]),
        page(7, "MOD", "MOD", (5, 0),
             [("Mod Source", "SOURCE", ""), ("Mod Target", "TARGET", ""), ("Mod Depth", "DEPTH", "%")]),
        page(7, "MOD TIME", "MOD TIME", (5, 1),
             [("Mod Attack", "ATTACK", "MS"), ("Mod Release", "RELEASE", "MS")]),
    ],
}
