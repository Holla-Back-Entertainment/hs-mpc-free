// HS Bass Focus - HS Sample effect ported to the MPC plugin SDK (DSP unchanged, from kit/henryskillz-mpc-sample-mod-kit).
// Ids are the auto slugs of the LADSPA port names and are saved in projects: never change them.
// All three ports are exposed. LADSPA defaults already load it flat: crossover 122 Hz (log middle of 30-500),
// Bass 0 dB (DEFAULT_HIGH of -24..+8), Mono on.
#include "hs_ladspa_plugin.h"
#include "../../shared/hs_level_meter.h"

class HSBassFocus : public hs::LadspaEffect
{
public:
    HSBassFocus() : hs::LadspaEffect(0x48530C, "HS-Bass Focus", MPC_FOURCC('H','s','B','f'), {
        {"crossover_hz", "Crossover"},
        {"bass_db", "Bass"},
        {"mono_bass", "Mono Bass"},
    }) {}
};

// Live top-panel meters, appended after every existing parameter (shared/hs_level_meter.h).
MPC_PLUGIN_ENTRY(hs::Metered<HSBassFocus>)
