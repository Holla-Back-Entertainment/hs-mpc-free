# HS Bass Focus faceplate spec (executed by shared/hs_faceplate_skin.py, which supplies page, Canvas, rgb, mix ...).
# Source: kit hs_fx.c / hs_fx_faceplate.h (HS_BASS_FOCUS: title "HS BASS FOCUS", accent 0x48c8a0, one page of
# three knobs: CROSSOVER, BASS, MONO BASS). The faceplate's live response graph is dynamic and is not baked.
BF_GREEN = 0x48c8a0

SPEC = {
    "lcd": "HS BASS FOCUS",
    "sections": [("BASS", BF_GREEN)],
    "bipolar": set(),
    "pages": [
        page(0, "BASS FOCUS", "BASS FOCUS", (0, 0),
             [("Crossover", "CROSSOVER", "HZ"), ("Bass", "BASS", "DB"), ("Mono Bass", "MONO BASS", "")]),
    ],
}
