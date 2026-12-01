/* The Saturator / Air Exciter LADSPA wrapper lives in kit hs_ladspa.c (unchanged, included here as
   hs_ladspa_kit.inc), which also registers every other HS effect. This plugin links only the saturator and
   exciter DSP, so the kit's lookup is renamed and the other effects' descriptors are empty placeholders
   it references but this plugin never returns: ladspa_descriptor() below registers just the two. */
#define ladspa_descriptor hs_kit_ladspa_descriptor
#include "hs_ladspa_kit.inc"
#undef ladspa_descriptor

LADSPA_Descriptor hs_channel_descriptor, hs_xsat_descriptor, hs_bus_descriptor, hs_eq2_descriptor, hs_pump_descriptor,
    hs_heat_descriptor, hs_distressor_descriptor, hs_bass_focus_descriptor, hs_tube_strip_descriptor;

const LADSPA_Descriptor *ladspa_descriptor(unsigned long index)
{
    return index < sizeof effects / sizeof *effects ? &effects[index] : 0;
}
