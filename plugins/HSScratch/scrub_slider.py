#!/usr/bin/env python3
"""Regenerate the HS Scratch skin, then add the page-1 touch strip.

Usage (from hs-mpc-plugins/):  python3 HSScratch/scrub_slider.py
Runs shared/hs_faceplate_skin.py HSScratch, then appends one horizontal ColourBar Slider bound to Scrub
(Parameter 0) to tab 1 of skins/TUI.json, at SCRUB_STRIP from faceplate_spec.py. The generator only knows
knob panels; the strip's plate and empty track are already baked into bg_00.png by the spec's draw_extra.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "shared"))
import hs_faceplate_skin as g  # noqa: E402

g.main(["HSScratch"])

scope = dict(vars(g))
path = os.path.join(HERE, "faceplate_spec.py")
exec(compile(open(path).read(), path, "exec"), scope)
x0, y0, x1, y1 = scope["SCRUB_STRIP"]
params = g.load_params(HERE)
scrub = params["Scrub"]["index"]

slider = g.obj(("version", 2), ("sliderType", "ColourBar"), ("direction", "Horizontal"),
               ("backgroundColour", "ff%06x" % scope["STRIP_BG"]), ("outlineColour", "ff%06x" % scope["STRIP_EDGE"]),
               ("valueColour", "ff%06x" % scope["SCRATCH_AMBER"]), ("isBipolar", False), ("handleName", "Data"))
strip = g.entry("scrub strip", "Slider", slider, "%d %d %d %d" % (x0, y0, x1 - x0, y1 - y0), "Yes", "Hide", "Always",
                remap=[("Data", "Parameter %d" % scrub)])

tui_path = os.path.join(HERE, "skins", "TUI.json")
with open(tui_path) as f:
    tui = json.load(f)
children = tui["pageData"]["tabs"][0]["componentDefinition"]["componentsData"]
children.append(json.loads(g.dump_json(strip)))
with open(tui_path, "w") as f:
    f.write(json.dumps(tui, indent=4) + "\n")
print("added Scrub strip (Parameter %d) at %d %d %d %d to tab 1" % (scrub, x0, y0, x1 - x0, y1 - y0))
