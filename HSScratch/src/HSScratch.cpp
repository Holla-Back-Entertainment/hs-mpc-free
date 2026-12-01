// HS Scratch - HS Sample card effect (hs-qol/mpc-sample-card src/fx/hs_scratch.c) ported to the MPC plugin SDK.
// DSP unchanged. scratch_descriptor.c wraps it with a "Scrub" knob that stands in for the Sample's fader.
// Ids are the auto slugs of the LADSPA port names and are saved in projects: never change them.
// Defaults: Scrub 0 (idle = straight pass-through), Travel 0.54 s per full turn, Release 238 ms, Smooth 11 ms.
#include "hs_ladspa_plugin.h"
#include "../../shared/hs_level_meter.h"

class HSScratch : public hs::LadspaEffect
{
public:
    HSScratch() : hs::LadspaEffect(0x48530A, "HS-Scratch", MPC_FOURCC('H','S','s','c'), {
        {"scrub", "Scrub", {}, 2},
        {"travel_s", "Travel", {}, 2},
        {"release_ms", "Release", {}, 0},
        {"smooth_ms", "Smooth"},
    }) {}
};

// Live top-panel meters, appended after every existing parameter (shared/hs_level_meter.h).
MPC_PLUGIN_ENTRY(hs::MeteredOut<HSScratch>)
