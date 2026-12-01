// HS Tube Strip - HS Sample effect ported to the MPC plugin SDK (DSP unchanged, from the public kit
// henryskillz-mpc-sample-mod-kit; its Bass/Treble Hz step defaults are 1 (30 Hz / 15 kHz)).
// Ids are the auto slugs of the LADSPA port names and are saved in projects: never change them.
// The MOD ports use the HS key bus (hs_env.h). On the Sample all HS effects share one library and so one static
// bus; on the MPC each effect is its own .so, so the bus lives in a /dev/shm segment (shared/hs_env_mpc.c) that
// every HS plugin .so in the process maps. They were hidden in the first release; unhiding appends them after
// Bypass (they are the last LADSPA ports), so ids/indices of existing params are unchanged and old projects
// load them at their defaults (Mod Source Off).
#include "hs_ladspa_plugin.h"
#include "../../shared/hs_level_meter.h"

extern "C" float hs_tube_strip_gr(const void* handle);   // DSP accessor: gain reduction in dB

class HSTubeStrip : public hs::LadspaEffect
{
public:
    HSTubeStrip() : hs::LadspaEffect(0x48530D, "HS-Tube Strip", MPC_FOURCC('H','S','t','u'), {
        {"drive", "Drive"},
        {"hpf_hz_30_off", "HPF", {}, 0},
        {"output_db", "Output"},
        {"threshold_db", "Threshold"},
        {"ratio", "Ratio"},
        {"attack_ms", "Attack"},
        {"release_ms", "Release", {}, 0},
        {"eq_before_comp", "EQ First", {"Comp > EQ", "EQ > Comp"}},
        {"sc_eq", "SC EQ"},
        {"bass_hz_15_30_60_150", "Bass Freq", {"15 Hz", "30 Hz", "60 Hz", "150 Hz"}},
        {"bass_db", "Bass Gain"},
        {"low_mid_db", "LM Gain"},
        {"low_mid_hz", "LM Freq", {}, 0},
        {"high_mid_hz", "HM Freq", {}, 0},
        {"high_mid_db", "HM Gain"},
        {"treble_hz_10k_15k_20k_32k", "Treble Freq", {"10 kHz", "15 kHz", "20 kHz", "32 kHz"}},
        {"treble_db", "Treble Gain"},
        {"high_q", "High Q", {"Low", "High"}},
        {"bypass", "Bypass"},
        {"mod_source_off_a_b_c_d", "Mod Source", {"Off", "Bus A", "Bus B", "Bus C", "Bus D"}},
        // Mod Target = index of the effect's own control (hs_mod.h), in port order
        {"mod_target", "Mod Target", {"Drive",
                                      "HPF",
                                      "Output",
                                      "Threshold",
                                      "Ratio",
                                      "Attack",
                                      "Release",
                                      "EQ First",
                                      "SC EQ",
                                      "Bass Freq",
                                      "Bass Gain",
                                      "LM Gain",
                                      "LM Freq",
                                      "HM Freq",
                                      "HM Gain",
                                      "Treble Freq",
                                      "Treble Gain",
                                      "High Q",
                                      "Bypass"}},
        {"mod_depth", "Mod Depth", {}, 0},
        {"mod_attack_ms", "Mod Attack", {}, 0},
        {"mod_release_ms", "Mod Release", {}, 0},
    })
    {
        addMeter(hs_tube_strip_gr, "bypass");   // GR meter (shared/hs_ladspa_plugin.h)
    }
};

// Live top-panel meters, appended after every existing parameter (shared/hs_level_meter.h).
MPC_PLUGIN_ENTRY(hs::MeteredInOut<HSTubeStrip>)
