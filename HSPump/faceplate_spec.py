# HS Pump faceplate spec. Executed by shared/hs_faceplate_skin.py (its globals are in scope).
# Source: kit hs_fx_faceplate.h pump_panel() + bank_tables.inc pump_banks[]:
#   COMPRESS, TIMING, COLOUR, KEY, then HS_MOD_BANKS -> MOD and MOD TIME (one F-key, MOD TIME its sub-tab).
# The key bus works on the MPC through shared/hs_env_mpc.c, so KEY and the MOD pages are in.
# Bypass is exposed by the port but has no faceplate page, so it gets its own BYPASS page last
# (the generator requires every exposed param on a page).
PUMP_BLUE = 0x2fa8e8
KEY_AMBER = 0xf2a23a                      # the faceplate's KEY / bus lamp colour
RATIO_STEPS = [("1", 0x46c84a), ("2", 0x46c84a), ("3", 0x46c84a), ("4", 0x46c84a), ("6", 0xe2d23a),
               ("8", 0xe2d23a), ("10", 0xf08a2c), ("12", 0xf08a2c), ("20", 0xe8382c)]
LCD_RIGHT = (600, 139)                    # free black LCD band right of the title box


def ratio_legend(c, fonts, steps, accent):
    """Static ratio LED scale (all lamps unlit) in the LCD band."""
    x0, cy = LCD_RIGHT
    pitch = min(56, (1232 - (x0 + 80)) // len(steps))
    c.text(x0 + 52, cy - 10, "RATIO", fonts["unit"], PANEL_INK, "rm", tracking=2)
    for i, (lbl, col) in enumerate(steps):
        x = x0 + 96 + i * pitch
        c.disc(x, cy - 10, 13, 0x050506)
        c.disc(x, cy - 10, 10, mix(col, 0x000000, 0.72))
        c.text(x, cy + 22, lbl, fonts["unit"], UNIT_INK, "mm", tracking=1)


def hint(c, fonts, lines, accent):
    """One or two lines of guidance in the LCD band (the faceplate's own MOD/KEY help text)."""
    x0, cy = LCD_RIGHT
    c.rect(x0, cy - 26, x0 + 4, cy + 26, accent)
    for i, s in enumerate(lines):
        c.text(x0 + 20, cy + (i - (len(lines) - 1) / 2.0) * 26, s, fonts["unit"], PANEL_INK, "lm", tracking=2)


def key_mod_extra(c, pi, fonts, title):
    if title == "KEY":
        hint(c, fonts, ["KEY IN: DUCK FROM A BUS (OWN = NORMAL)",
                        "SEND: THIS TRACK'S INPUT LEVEL ONTO A BUS"], KEY_AMBER)
    elif title in ("MOD", "MOD TIME"):
        hint(c, fonts, ["ENV FOLLOW: TARGET FOLLOWS THE SOURCE BUS ENVELOPE",
                        "SEND THE BUS FROM HS PUMP OR CRUSH KEY PAGE"], KEY_AMBER)


def pump_extra(c, spec, pi, fonts):
    title = spec["pages"][pi]["title"]
    if pi == 0:
        ratio_legend(c, fonts, RATIO_STEPS, PUMP_BLUE)
    key_mod_extra(c, pi, fonts, title)


SPEC = {
    "lcd": "HS PUMP",
    "sections": [("COMP", PUMP_BLUE), ("TIME", PUMP_BLUE), ("COLOUR", PUMP_BLUE), ("KEY", PUMP_BLUE),
                 ("MOD", PUMP_BLUE), ("BYPASS", 0xa1adb1)],
    "bipolar": {"Input", "Output", "Mod Depth"},
    "draw_extra": pump_extra,
    "pages": [
        page(0, "COMPRESS", "COMP", (0, 0),
             [("Input", "INPUT", "DB"), ("Ratio", "RATIO", ""), ("Output", "OUTPUT", "DB")]),
        page(1, "TIMING", "TIME", (1, 0),
             [("Attack", "ATTACK", ""), ("Release", "RELEASE", ""), ("AtMod", "ATTACK MOD", "")]),
        page(2, "COLOUR", "COLOUR", (2, 0),
             [("Sat", "SATURATION", ""), ("Det HP 110", "DETECTOR HP", ""), ("Mix", "MIX", "%")]),
        page(3, "KEY", "KEY", (3, 0),
             [("Key In", "KEY IN", ""), ("Key Send", "SEND", "")]),
        page(4, "MOD", "MOD", (4, 0),
             [("Mod Source", "SOURCE", ""), ("Mod Target", "TARGET", ""), ("Mod Depth", "DEPTH", "%")]),
        page(4, "MOD TIME", "MOD TIME", (4, 1),
             [("Mod Attack", "ATTACK", "MS"), ("Mod Release", "RELEASE", "MS")]),
        page(5, "BYPASS", "BYPASS", (5, 0), [("Bypass", "BYPASS", "")]),
    ],
}
