#ifndef HS_SQUASH_H
#define HS_SQUASH_H
#include "hs_mod.h"
enum { HS_SQUASH_ID = 0x485308 };
enum { PU_INPUT, PU_RATIO, PU_ATTACK, PU_RELEASE, PU_ATMOD, PU_DET_HP, PU_SAT,
       PU_OUTPUT, PU_MIX, PU_BYPASS,
       PU_KEY, PU_SEND, PU_MOD, PU_COUNT = PU_MOD + HS_MOD_PORTS };   /* Key In 0 Own, 1-4 bus A-D; Send 0 Off, 1-4 */
/* Gain reduction in dB of one instance, for the panel meter. */
float hs_squash_gr(const void *handle);
#endif
