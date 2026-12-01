// HS HF Exciter - HS Sample effect ported to the MPC plugin SDK (DSP unchanged, from kit/henryskillz-mpc-sample-mod-kit;
// the wrapper is kit hs_ladspa.c, see sat_exciter_descriptor.c).
#include "hs_ladspa_plugin.h"
#include "../../shared/hs_level_meter.h"

class HSAirExciter : public hs::LadspaEffect
{
public:
    HSAirExciter() : hs::LadspaEffect(0x485302, "HS-HF Exciter", MPC_FOURCC('H','S','a','e')) {}
};

// Live top-panel meters, appended after every existing parameter (shared/hs_level_meter.h).
MPC_PLUGIN_ENTRY(hs::Metered<HSAirExciter>)
