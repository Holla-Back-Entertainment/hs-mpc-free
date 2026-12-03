/* HS Scratch plugin wrapper. The plugin has no fader to read, so this wraps the card's hs_scratch descriptor
 * (unchanged) with one extra control port, "Scrub" (0..1), placed before the card's three knobs so it is
 * parameter 0 (Q-Link 1). Before every activate/run the wrapper writes Scrub, scaled to the card's 0..127
 * fader range, into hs_fader_value: the symbol the card's ctrl-hook exports on the MPC Sample card build. The DSP's
 * own "fader moved" test (value changed since the last block) then grabs on a Scrub change and lets go
 * Release ms after Scrub stops, exactly as with the fader.
 * hs_fader_value is one global for every instance in the process, so the write and the run that reads it
 * are done under a spinlock: two HS Scratch instances on two audio threads can't see each other's Scrub.
 * hs_scratch_editing() returns 1, so grabs are always live. */
#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>

#include "ladspa.h"
#include "hs_scratch.h"

volatile int hs_fader_value = 0;   /* hidden by -fvisibility=hidden: never clashes with another .so */
extern const LADSPA_Descriptor hs_scratch_descriptor;

/* No editor-on-screen gate in the plugin: grabs are always live. Defined (not left weak) because Mach-O
 * native builds reject undefined weak symbols. */
int hs_scratch_editing(void) { return 1; }

enum { SCRUB_PORT = 4, INNER_PORTS = 4 + SC_COUNT, PORTS = INNER_PORTS + 1 };

struct wrap {
    LADSPA_Handle inner;
    LADSPA_Data *scrub;
};

static atomic_flag fader_lock = ATOMIC_FLAG_INIT;

static void lock_fader(void) { while (atomic_flag_test_and_set_explicit(&fader_lock, memory_order_acquire)) {} }
static void unlock_fader(void) { atomic_flag_clear_explicit(&fader_lock, memory_order_release); }

static void publish(const struct wrap *w)
{
    float s = w->scrub && isfinite(*w->scrub) ? fminf(1, fmaxf(0, *w->scrub)) : 0;
    hs_fader_value = (int)lrintf(s * 127);
}

/* wrapper port -> inner port: audio 0..3 as is, Scrub is ours, the card's controls shift up by one */
static long inner_port(unsigned long p) { return p < SCRUB_PORT ? (long)p : p == SCRUB_PORT ? -1 : (long)p - 1; }

static LADSPA_Handle instantiate(const LADSPA_Descriptor *d, unsigned long rate)
{
    (void)d;
    struct wrap *w = calloc(1, sizeof *w);
    if (!w) return NULL;
    if (!(w->inner = hs_scratch_descriptor.instantiate(&hs_scratch_descriptor, rate))) { free(w); return NULL; }
    return w;
}

static void connect(LADSPA_Handle h, unsigned long port, LADSPA_Data *p)
{
    struct wrap *w = h;
    long q = inner_port(port);
    if (port >= PORTS) return;
    if (q < 0) w->scrub = p;
    else hs_scratch_descriptor.connect_port(w->inner, (unsigned long)q, p);
}

static void activate(LADSPA_Handle h)
{
    struct wrap *w = h;
    lock_fader();
    publish(w);                                  /* the DSP's "last fader" starts at the current Scrub */
    hs_scratch_descriptor.activate(w->inner);
    unlock_fader();
}

static void run(LADSPA_Handle h, unsigned long n)
{
    struct wrap *w = h;
    lock_fader();
    publish(w);
    hs_scratch_descriptor.run(w->inner, n);
    unlock_fader();
}

static void cleanup(LADSPA_Handle h)
{
    struct wrap *w = h;
    hs_scratch_descriptor.cleanup(w->inner);
    free(w);
}

static LADSPA_PortDescriptor types[PORTS];
static const char *names[PORTS];
static LADSPA_PortRangeHint hints[PORTS];
static LADSPA_Descriptor scratch_one;

/* Built on first call from the card descriptor, so the card's knobs keep their names, ranges and defaults. */
const LADSPA_Descriptor *ladspa_descriptor(unsigned long index)
{
    if (index) return 0;
    if (!scratch_one.PortCount) {
        const LADSPA_Descriptor *in = &hs_scratch_descriptor;
        for (unsigned long p = 0; p < PORTS; ++p) {
            long q = inner_port(p);
            if (q < 0) {
                types[p] = LADSPA_PORT_INPUT | LADSPA_PORT_CONTROL;
                names[p] = "Scrub";
                hints[p] = (LADSPA_PortRangeHint){LADSPA_HINT_BOUNDED_BELOW | LADSPA_HINT_BOUNDED_ABOVE |
                                                  LADSPA_HINT_DEFAULT_0, 0, 1};
            } else {
                types[p] = in->PortDescriptors[q];
                names[p] = q == 4 + SC_TRAVEL ? "Travel (s)" : in->PortNames[q];  /* no fader in the plugin */
                hints[p] = in->PortRangeHints[q];
            }
        }
        scratch_one = *in;
        scratch_one.PortDescriptors = types;
        scratch_one.PortNames = names;
        scratch_one.PortRangeHints = hints;
        scratch_one.instantiate = instantiate;
        scratch_one.connect_port = connect;
        scratch_one.activate = activate;
        scratch_one.run = run;
        scratch_one.cleanup = cleanup;
        scratch_one.PortCount = PORTS;
    }
    return &scratch_one;
}
