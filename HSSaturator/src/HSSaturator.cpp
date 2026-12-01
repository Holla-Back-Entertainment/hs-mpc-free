// HS Saturator - HS Sample effect ported to the MPC plugin SDK (DSP unchanged, from kit/henryskillz-mpc-sample-mod-kit;
// the wrapper is kit hs_ladspa.c, see sat_exciter_descriptor.c).
#include "hs_ladspa_plugin.h"
#include "../../shared/hs_level_meter.h"

class HSSaturator : public hs::LadspaEffect
{
public:
    HSSaturator() : hs::LadspaEffect(0x485301, "HS-Saturator", MPC_FOURCC('H','S','s','a')) {}
};

// Live top-panel meters, appended after every existing parameter (shared/hs_level_meter.h).
MPC_PLUGIN_ENTRY(hs::Metered<HSSaturator>)
