// HS Squash - HS Sample effect ported to the MPC plugin SDK (DSP unchanged, from kit/henryskillz-mpc-sample-mod-kit).
// Ids are the auto slugs of the LADSPA port names and are saved in projects: never change them.
// Every port is exposed. Key In / Key Send and the MOD ports use the HS key bus (hs_env.h). On the Sample all
// HS effects share one library and so one static bus; on the MPC each effect is its own .so, so the bus lives in
// a /dev/shm segment (shared/hs_env_mpc.c) that every HS plugin .so in the process maps. They were hidden in
// the first release; unhiding appends them after Bypass (they are the last LADSPA ports), so the indices and
// ids of the existing params are unchanged and old projects load them at their defaults (Own / Off / Off).
#include "hs_ladspa_plugin.h"
#include "../../shared/hs_level_meter.h"

extern "C" float hs_squash_gr(const void* handle);   // hs_squash.c

// GR meter: shared/hs_ladspa_plugin.h addMeter(). hs_squash_gr returns 0 when bypassed.

class HSSquash : public hs::LadspaEffect
{
public:
    HSSquash() : hs::LadspaEffect(0x485308, "HS-Squash", MPC_FOURCC('H','s','S','q'), {
        {"input_db", "Input"},
        {"ratio_1_2_3_4_6_8_10_12_20", "Ratio", {"1:1", "2:1", "3:1", "4:1", "6:1", "8:1", "10:1", "12:1", "20:1"}, -1, false, 3},
        {"attack_2_1_3_6_10_20_30_40_ms", "Attack", {"0.2 ms", "1 ms", "3 ms", "6 ms", "10 ms", "20 ms", "30 ms", "40 ms"}, -1, false, 3},
        {"release_05_1_15_2_25_3_5_s_opto", "Release", {"0.05 s", "0.1 s", "0.15 s", "0.2 s", "0.25 s", "0.3 s", "0.5 s", "Opto"}, -1, false, 3},
        {"atmod", "AtMod", {}, 0},
        {"detector_hp_110_hz", "Det HP 110"},
        {"sat", "Sat"},
        {"output_db", "Output", {}, -1, false, 3.7f},   // makeup: 4:1 at defaults takes 3.7 dB off a -12 dBFS signal
        {"mix", "Mix", {}, 0},
        {"bypass", "Bypass"},
        {"key_in_own_a_b_c_d", "Key In", {"Own", "Bus A", "Bus B", "Bus C", "Bus D"}},
        {"key_send_off_a_b_c_d", "Key Send", {"Off", "Bus A", "Bus B", "Bus C", "Bus D"}},
        {"mod_source_off_a_b_c_d", "Mod Source", {"Off", "Bus A", "Bus B", "Bus C", "Bus D"}},
        // Mod Target = index of the effect's own control (hs_mod.h), in port order
        {"mod_target", "Mod Target", {"Input", "Ratio", "Attack", "Release", "AtMod", "Det HP 110", "Sat",
                                      "Output", "Mix", "Bypass"}},
        {"mod_depth", "Mod Depth", {}, 0},
        {"mod_attack_ms", "Mod Attack", {}, 0},
        {"mod_release_ms", "Mod Release", {}, 0},
    })
    {
        addMeter(hs_squash_gr);
    }
};

// Live top-panel meters, appended after every existing parameter (shared/hs_level_meter.h).
MPC_PLUGIN_ENTRY(hs::MeteredInOut<HSSquash>)
