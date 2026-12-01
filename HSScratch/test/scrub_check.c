/* Checks the built HS Scratch plugin through its VST2 entry point (same binary the MPC loads).
 *   scrub_check <hs-scratch .so|.dylib>     exit 0 = PASS
 * 1 idle: Scrub never touched -> output is bit-identical to input
 * 2 restore: Scrub at 0.7 before resume (a project load) -> still bit-identical, no phantom grab
 * 3 scrub: turning Scrub up then back changes the output (forward then reversed), and once Scrub stops
 *   for Release (238 ms default) + the 5 ms crossfade, output is bit-identical to input again
 * 4 two instances in one process: one scrubbing never disturbs an idle one (shared hs_fader_value)
 * Build: native  cc -O2 -I <sdk>/framework -o scrub_check scrub_check.c -ldl -lm
 *        armv7   zig cc -target arm-linux-gnueabihf.2.31 -mcpu=cortex_a17 -O2 -I <sdk>/framework ... -ldl -lm */
#include "mpc_vst2_abi.h"
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { RATE = 44100, N = 128 };
typedef struct AEffect *(*entry_fn)(audioMasterCallback);

static VstIntPtr host(struct AEffect *e, VstInt32 op, VstInt32 i, VstIntPtr v, void *p, float o)
{
    (void)e; (void)i; (void)v; (void)p; (void)o;
    return op == 1 ? 2400 : op == 16 ? RATE : op == 17 ? N : 0;
}

static entry_fn entry;

static struct AEffect *open_fx(float scrub_before_resume)
{
    struct AEffect *e = entry(host);
    if (!e || e->magic != kEffectMagic) return 0;
    e->dispatcher(e, effOpen, 0, 0, 0, 0);
    e->dispatcher(e, effSetSampleRate, 0, 0, 0, RATE);
    e->dispatcher(e, effSetBlockSize, 0, N, 0, 0);
    e->setParameter(e, 0, scrub_before_resume);
    e->dispatcher(e, effMainsChanged, 0, 1, 0, 0);
    return e;
}

static long t_in;                                      /* running sample clock for the test signal */
static void signal_block(float *l, float *r)
{
    for (int i = 0; i < N; ++i, ++t_in) {
        double t = (double)t_in / RATE;                 /* rising chirp with a slow wobble: reversed != forward */
        l[i] = (float)(0.25 * sin(2 * M_PI * (110 * t + 40 * t * t)) * (0.6 + 0.4 * sin(2 * M_PI * 1.3 * t)));
        r[i] = (float)(0.25 * sin(2 * M_PI * (165 * t + 30 * t * t)));
    }
}

/* runs one block; returns the largest |out - in| */
static float block(struct AEffect *e)
{
    float il[N], ir[N], ol[N], or_[N];
    signal_block(il, ir);
    float *in[2] = {il, ir}, *out[2] = {ol, or_};
    e->processReplacing(e, in, out, N);
    float d = 0;
    for (int i = 0; i < N; ++i) d = fmaxf(d, fmaxf(fabsf(ol[i] - il[i]), fabsf(or_[i] - ir[i])));
    return d;
}

static int blocks(double s) { return (int)(s * RATE / N); }

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: scrub_check <plugin>\n"); return 1; }
    void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!lib) { printf("FAIL dlopen: %s\n", dlerror()); return 1; }
    entry = (entry_fn)dlsym(lib, "VSTPluginMain");
    if (!entry) { printf("FAIL no VSTPluginMain\n"); return 1; }
    char name[64] = {0};
    int fails = 0;

    struct AEffect *a = open_fx(0);
    if (!a) { printf("FAIL no plugin\n"); return 1; }
    a->dispatcher(a, effGetParamName, 0, 0, name, 0);
    printf("param 0 = %s, %d params\n", name, a->numParams);
    if (strcmp(name, "Scrub")) { printf("FAIL param 0 is not Scrub\n"); fails++; }

    /* 1 idle */
    float d = 0;
    for (int b = 0; b < blocks(2); ++b) d = fmaxf(d, block(a));
    printf("%s idle: max |out-in| = %g over 2 s\n", d == 0 ? "PASS" : "FAIL", d); fails += d != 0;

    /* 2 restore */
    struct AEffect *r = open_fx(0.7f);
    d = 0;
    for (int b = 0; b < blocks(1); ++b) d = fmaxf(d, block(r));
    printf("%s restore at Scrub 0.7: max |out-in| = %g over 1 s\n", d == 0 ? "PASS" : "FAIL", d); fails += d != 0;

    /* 3 + 4: scrub a while instance i (idle) runs interleaved on the same thread */
    struct AEffect *idle = open_fx(0);
    float fwd = 0, rev = 0, idle_d = 0;
    int nb = blocks(0.3);
    for (int b = 0; b < nb; ++b) {                       /* turn up 0 -> 0.6 in 0.3 s: forward, faster than live */
        a->setParameter(a, 0, 0.6f * (b + 1) / nb);
        fwd = fmaxf(fwd, block(a));
        idle_d = fmaxf(idle_d, block(idle));
    }
    for (int b = 0; b < nb; ++b) {                       /* back 0.6 -> 0.1 in 0.3 s: reversed */
        a->setParameter(a, 0, 0.6f - 0.5f * (b + 1) / nb);
        rev = fmaxf(rev, block(a));
        idle_d = fmaxf(idle_d, block(idle));
    }
    printf("%s scrub forward: max |out-in| = %g\n", fwd > 0.05f ? "PASS" : "FAIL", fwd); fails += !(fwd > 0.05f);
    printf("%s scrub reversed: max |out-in| = %g\n", rev > 0.05f ? "PASS" : "FAIL", rev); fails += !(rev > 0.05f);
    /* hands off: Release 238 ms + 5 ms crossfade, then bit-exact live */
    int back = -1;
    for (int b = 0; b < blocks(1); ++b) {
        float x = block(a);
        idle_d = fmaxf(idle_d, block(idle));
        if (x != 0 && back >= 0) back = -1;
        if (x == 0 && back < 0) back = b;
    }
    double ms = back < 0 ? -1 : 1000.0 * back * N / RATE;
    int ok = back >= 0 && ms >= 200 && ms <= 300;
    printf("%s release: live again (bit-exact) %.0f ms after Scrub stopped\n", ok ? "PASS" : "FAIL", ms); fails += !ok;
    printf("%s second idle instance during scrub: max |out-in| = %g\n", idle_d == 0 ? "PASS" : "FAIL", idle_d);
    fails += idle_d != 0;

    for (struct AEffect **e = (struct AEffect *[]){a, r, idle, 0}; *e; ++e) (*e)->dispatcher(*e, effClose, 0, 0, 0, 0);
    printf("%s\n", fails ? "FAIL" : "PASS");
    return fails != 0;
}
