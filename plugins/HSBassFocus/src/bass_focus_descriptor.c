/* Registers the one LADSPA descriptor this plugin hosts (kit hs_ladspa.c would drag in every HS effect). */
#include "ladspa.h"

extern LADSPA_Descriptor hs_bass_focus_descriptor;

const LADSPA_Descriptor *ladspa_descriptor(unsigned long index)
{
    return index == 0 ? &hs_bass_focus_descriptor : 0;
}
