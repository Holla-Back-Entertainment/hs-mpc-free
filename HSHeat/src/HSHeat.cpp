// HS Heat - HS Sample effect ported to the MPC plugin SDK (DSP unchanged, from kit/henryskillz-mpc-sample-mod-kit,
// which includes f798b3c "HS Heat EQ low and high were swapped": the RBJ shelf sign fix).
// Ids are the auto slugs of the LADSPA port names and are saved in projects: never change them.
// The MOD ports use the HS key bus (hs_env.h). On the Sample all HS effects share one library and so one static
// bus; on the MPC each effect is its own .so, so the bus lives in a /dev/shm segment (shared/hs_env_mpc.c) that
// every HS plugin .so in the process maps. They were hidden in the first release; unhiding appends them after
// Volume (they are the last LADSPA ports), so ids/indices of existing params are unchanged and old projects
// load them at their defaults (Mod Source Off).
#include "hs_ladspa_plugin.h"
#include "../../shared/hs_level_meter.h"

class HSHeat : public hs::LadspaEffect
{
public:
    HSHeat() : hs::LadspaEffect(0x485309, "HS-Heat", MPC_FOURCC('H','S','h','t'), {
        {"circuit", "Circuit", {"Clean Boost", "Saturation", "Enhancement", "Mid Drive", "Rough Crunch",
                                "Classic Dist", "Round Fuzz", "High Gain"}, -1, false, 1},
        {"drive", "Drive", {}, 0, false, 2},   // 2, not the LOW hint (32): -12 dBFS at 1 kHz then lands within 0.1 dB
        {"wet_db", "Wet"},
        {"filter_type", "Filter", {"Off", "LP2 12 dB", "LP1 6 dB", "Band Pass", "HP1 6 dB", "HP2 12 dB",
                                   "Notch", "Peak"}, -1, false, 0},
        {"filter_freq", "Freq", {}, 0},
        {"resonance", "Reso", {}, 0},
        {"dirt", "Dirt", {}, 0},
        {"eq_low", "EQ Low", {}, 0},
        {"eq_high", "EQ High", {}, 0},
        {"env_freq", "Env Depth", {}, 0},
        {"env_attack", "Env Attack", {}, 0},
        {"env_release", "Env Release", {}, 0},
        {"lfo_freq", "LFO Depth", {}, 0},
        {"lfo_speed", "LFO Speed", {}, 0},
        {"lfo_wave", "LFO Wave", {"TRI", "SINE", "SQR", "SAW", "EXP", "RAMP", "RND"}, -1, false, 0},
        {"freq_pan", "Freq Pan", {}, 0},
        {"mix", "Mix", {}, 0},
        {"volume_db", "Volume"},
        {"mod_source_off_a_b_c_d", "Mod Source", {"Off", "Bus A", "Bus B", "Bus C", "Bus D"}},
        // Mod Target = index of the effect's own control (hs_mod.h), in port order
        {"mod_target", "Mod Target", {"Circuit",
                                      "Drive",
                                      "Wet",
                                      "Filter",
                                      "Freq",
                                      "Reso",
                                      "Dirt",
                                      "EQ Low",
                                      "EQ High",
                                      "Env Depth",
                                      "Env Attack",
                                      "Env Release",
                                      "LFO Depth",
                                      "LFO Speed",
                                      "LFO Wave",
                                      "Freq Pan",
                                      "Mix",
                                      "Volume"}},
        {"mod_depth", "Mod Depth", {}, 0},
        {"mod_attack_ms", "Mod Attack", {}, 0},
        {"mod_release_ms", "Mod Release", {}, 0},
    }) {}
};

// Live top-panel meters, appended after every existing parameter (shared/hs_level_meter.h).
MPC_PLUGIN_ENTRY(hs::Metered<HSHeat>)
