/* HS Scratch: the fader scrubs the track's own last few seconds, like a hand on a record.
 * Idle, the track passes through untouched. Moving the fader "grabs" the record at that moment:
 * the playhead follows the fader (pulling back plays the audio backwards), and Release ms after the
 * fader stops it lets go and crossfades back to the live track.
 * The fader is CC20 on the panel. ctrl-hook.so (preloaded into the app) publishes its value in
 * hs_fader_value; without the hook this is a straight pass-through. hs-fx.so's hs_scratch_editing()
 * limits grabs to while the Scratch editor is on screen; without hs-fx the fader works everywhere. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "ladspa.h"
#include "hs_scratch.h"

extern volatile int hs_fader_value __attribute__((weak));
extern int hs_scratch_editing(void) __attribute__((weak));

enum { IL, IR, OL, OR, FIRST, PORTS = FIRST + SC_COUNT };
enum { SECONDS = 8 };                     /* how far back a grab can reach */

struct scratch {
    float *port[PORTS];
    unsigned long rate;
    float *buf[2];
    long size, w;                          /* w: samples written so far */
    double anchor, s1, s2, pos;            /* grab point, two smoothing stages, playhead */
    float gain, xf;                        /* needle gain, live->scratch crossfade */
    int f0, last, held;                    /* fader at the grab, last fader value, scratching */
    long quiet;                            /* samples since the fader last moved */
};

static const LADSPA_PortRangeHint hints[PORTS] = {
    [FIRST+SC_TRAVEL] = {LADSPA_HINT_BOUNDED_BELOW|LADSPA_HINT_BOUNDED_ABOVE|LADSPA_HINT_DEFAULT_LOW, .05f, 2},
    [FIRST+SC_RELEASE] = {LADSPA_HINT_BOUNDED_BELOW|LADSPA_HINT_BOUNDED_ABOVE|LADSPA_HINT_DEFAULT_LOW, 50, 800},
    [FIRST+SC_SMOOTH] = {LADSPA_HINT_BOUNDED_BELOW|LADSPA_HINT_BOUNDED_ABOVE|LADSPA_HINT_DEFAULT_MIDDLE, 2, 20},
};

static LADSPA_Handle instantiate(const LADSPA_Descriptor *d, unsigned long rate)
{
    (void)d;
    if (!rate) return NULL;
    struct scratch *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->rate = rate;
    s->size = (long)rate*SECONDS;
    for (int c = 0; c < 2; ++c)
        if (!(s->buf[c] = calloc((size_t)s->size, sizeof(float)))) { free(s->buf[0]); free(s); return NULL; }
    return s;
}

static void cleanup(LADSPA_Handle h)
{
    struct scratch *s = h;
    free(s->buf[0]); free(s->buf[1]); free(s);
}

static void activate(LADSPA_Handle h)
{
    struct scratch *s = h;
    memset(s->buf[0], 0, (size_t)s->size*sizeof(float));
    memset(s->buf[1], 0, (size_t)s->size*sizeof(float));
    s->w = 0; s->held = 0; s->xf = s->gain = 0;
    s->last = &hs_fader_value ? hs_fader_value : -1;
}

static void connect(LADSPA_Handle h, unsigned long port, LADSPA_Data *p)
{
    struct scratch *s = h;
    if (port < PORTS) s->port[port] = p;
}

/* 4-point Hermite read at absolute sample position p (must be inside the buffer). */
static inline float read(const struct scratch *s, int c, double p)
{
    long i = (long)floor(p);
    float t = (float)(p - i), y[4];
    for (int k = 0; k < 4; ++k) y[k] = s->buf[c][((i - 1 + k) % s->size + s->size) % s->size];
    float c1 = .5f*(y[2] - y[0]), c2 = y[0] - 2.5f*y[1] + 2*y[2] - .5f*y[3], c3 = .5f*(y[3] - y[0]) + 1.5f*(y[1] - y[2]);
    return ((c3*t + c2)*t + c1)*t + y[1];
}

static float param(const struct scratch *s, int k, float lo, float hi, float def)
{
    const float *p = s->port[FIRST + k];
    return p && isfinite(*p) ? fminf(hi, fmaxf(lo, *p)) : def;
}

static void run(LADSPA_Handle h, unsigned long n)
{
    struct scratch *s = h;
    float travel = param(s, SC_TRAVEL, .05f, 2, .5f)*s->rate;
    long release = (long)(param(s, SC_RELEASE, 50, 800, 237.5f)*.001f*s->rate);
    double smooth = 1 - exp(-1000.0/(s->rate*param(s, SC_SMOOTH, 2, 20, 11)));
    float xstep = 1000.0f/(5*s->rate), gstep = 1 - expf(-1000.0f/(2*s->rate));    /* 5 ms, 2 ms */

    int f = &hs_fader_value ? hs_fader_value : -1;
    int live = !&hs_scratch_editing || hs_scratch_editing();   /* off screen: follow the fader, don't grab */
    if (live && f >= 0 && s->last >= 0 && f != s->last) {
        if (!s->held) {                              /* grab: the record stops where it is */
            s->held = 1; s->f0 = s->last;
            s->anchor = s->s1 = s->s2 = s->pos = (double)s->w;
        }
        s->quiet = 0;
    }
    if (f >= 0) s->last = f;
    double target = s->held ? s->anchor + (f - s->f0)*(double)travel/127 : 0;

    for (unsigned long i = 0; i < n; ++i) {
        float in[2] = {s->port[IL][i], s->port[IR][i]};
        for (int c = 0; c < 2; ++c) s->buf[c][s->w % s->size] = isfinite(in[c]) ? in[c] : 0;
        s->w++;
        if (!s->held && s->xf <= 0) { s->port[OL][i] = in[0]; s->port[OR][i] = in[1]; continue; }

        if (s->held && ++s->quiet > release) s->held = 0;          /* let go: fade back to live */
        double newest = s->w - 3, oldest = s->w - s->size + 3;
        if (target > newest) target = newest;
        if (target < oldest) target = oldest;
        s->s1 += smooth*(target - s->s1);
        s->s2 += smooth*(s->s1 - s->s2);
        double prev = s->pos;
        s->pos = fmin(newest, fmax(oldest, s->s2));
        /* a needle's output follows the record's speed: still = silent, half speed and up = full */
        float speed = (float)fabs(s->pos - prev), g = fminf(1, speed*2);
        s->gain += gstep*(g - s->gain);
        s->xf = s->held ? fminf(1, s->xf + xstep) : fmaxf(0, s->xf - xstep);
        for (int c = 0; c < 2; ++c) {
            float wet = s->gain*read(s, c, s->pos);
            s->port[c ? OR : OL][i] = in[c] + s->xf*(wet - in[c]);
        }
    }
    if (!isfinite(s->gain)) s->gain = 0;
    if (!isfinite(s->s1) || !isfinite(s->s2)) s->s1 = s->s2 = s->pos = (double)s->w;
}

#define AI (LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO)
#define AO (LADSPA_PORT_OUTPUT | LADSPA_PORT_AUDIO)
#define C (LADSPA_PORT_INPUT | LADSPA_PORT_CONTROL)
static const LADSPA_PortDescriptor types[] = {AI,AI,AO,AO,C,C,C};
static const char *const names[] = {"Input L", "Input R", "Output L", "Output R",
                                    "Travel (s per fader throw)", "Release (ms)", "Smooth (ms)"};
_Static_assert(sizeof names / sizeof *names == PORTS && sizeof types / sizeof *types == PORTS, "Scratch port count");

const LADSPA_Descriptor hs_scratch_descriptor = {
    .UniqueID = HS_SCRATCH_ID, .Label = "hs_scratch", .Name = "HS Scratch",
    .Maker = "SampQOL Lab", .Copyright = "Prototype",
    .Properties = LADSPA_PROPERTY_HARD_RT_CAPABLE,
    .PortCount = PORTS, .PortDescriptors = types, .PortNames = names, .PortRangeHints = hints,
    .instantiate = instantiate, .connect_port = connect, .activate = activate, .run = run, .cleanup = cleanup
};
