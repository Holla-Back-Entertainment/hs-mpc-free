/* Registers the one LADSPA descriptor this plugin hosts (kit hs_ladspa.c would drag in every HS effect). */
#include "ladspa.h"

extern const LADSPA_Descriptor hs_heat_descriptor;

const LADSPA_Descriptor *ladspa_descriptor(unsigned long index)
{
    return index == 0 ? &hs_heat_descriptor : 0;
}
