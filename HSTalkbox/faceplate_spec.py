# HS Talkbox faceplate spec. Executed by shared/hs_faceplate_skin.py (its globals are in scope).
# Four pages of three knobs (the MPC faceplate limit): PITCH (+ shift page), MOUTH, OUT.
# Choice params (Key, Scale, Synth, Harmony) show their value text via the live labels from params.json.
TALK_ROSE = 0xe0507a

SPEC = {
    "lcd": "HS TALKBOX",
    "sections": [("PITCH", TALK_ROSE), ("MOUTH", TALK_ROSE), ("OUT", TALK_ROSE)],
    "bipolar": {"Octave", "Level"},
    "pages": [
        page(0, "PITCH", "PITCH", (0, 0),
             [("Key", "KEY", ""), ("Scale", "SCALE", ""), ("Octave", "OCTAVE", "")], shift=False),
        page(0, "PITCH", "PITCH SHIFT", (0, 1),
             [("Harmony", "HARMONY", ""), ("Glide", "GLIDE", "MS"), ("Vibrato", "VIBRATO", "%")], shift=True),
        page(1, "MOUTH", "MOUTH", (1, 0),
             [("Synth", "SYNTH", ""), ("Bright", "BRIGHT", "%"), ("Heat", "HEAT", "%")], shift=False),
        page(1, "MOUTH", "MOUTH SHIFT", (1, 1),
             [("Air", "AIR", "%")], shift=True),
        page(2, "OUTPUT", "OUT", (2, 0),
             [("Gate", "GATE", "DB"), ("Mix", "MIX", "%"), ("Level", "LEVEL", "DB")]),
    ],
}
