// Self-check for the talkbox DSP. Run: c++ -std=c++17 -O2 -I../src talkbox_check.cpp -o /tmp/tbc && /tmp/tbc
// Optional arg: path to write a 16-bit mono WAV of the synthetic "sung" vowel through the talkbox.
#include "talkbox_dsp.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace hstb;

// Glottal-ish pulse train at f0 through three vowel formants ("ah": 700/1220/2600 Hz).
static std::vector<float> vowel(float f0, float seconds, float sr = 44100)
{
    std::vector<float> out((size_t)(seconds * sr));
    const float F[3] = {700, 1220, 2600}, B[3] = {130, 70, 160};
    float z1[3] = {}, z2[3] = {}, ph = 0;
    for (float& o : out)
    {
        ph += f0 / sr;
        float x = 0;
        if (ph >= 1) { ph -= 1; x = 1; }
        for (int i = 0; i < 3; ++i)
        {
            const float r = std::exp(-3.14159265f * B[i] / sr), c = 2 * r * std::cos(6.2831853f * F[i] / sr);
            const float y = x + c * z1[i] - r * r * z2[i];
            z2[i] = z1[i]; z1[i] = y; x = y * (1 - r);
        }
        o = x;
    }
    float peak = 1e-9f;
    for (float o : out) peak = std::fmax(peak, std::fabs(o));
    for (float& o : out) o *= 0.5f / peak;   // sung at a healthy level
    return out;
}

static void writeWav(const char* path, const std::vector<float>& x, int sr = 44100)
{
    FILE* f = std::fopen(path, "wb");
    if (!f) return;
    const uint32_t n = (uint32_t)x.size(), bytes = n * 2, riff = 36 + bytes, fmt = 16, rate = sr, br = sr * 2;
    const uint16_t pcm = 1, ch = 1, ba = 2, bits = 16;
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f);
    std::fwrite(&fmt, 4, 1, f); std::fwrite(&pcm, 2, 1, f); std::fwrite(&ch, 2, 1, f); std::fwrite(&rate, 4, 1, f);
    std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f);
    std::fwrite("data", 1, 4, f); std::fwrite(&bytes, 4, 1, f);
    for (float v : x) { int16_t s = (int16_t)std::lround(std::fmax(-1.f, std::fmin(1.f, v)) * 32767); std::fwrite(&s, 2, 1, f); }
    std::fclose(f);
}

int main(int argc, char** argv)
{
    // scale snapping + harmony
    assert(snapNote(61.2f, 0, scaleMask(kMajor)) == 60 || snapNote(61.2f, 0, scaleMask(kMajor)) == 62);
    assert(snapNote(64.4f, 0, scaleMask(kMajor)) == 64);
    assert(snapNote(66.0f, 0, scaleMask(kMinorPent)) == 65 || snapNote(66.0f, 0, scaleMask(kMinorPent)) == 67);
    assert(degreeStep(60, 2, 0, scaleMask(kMajor)) == 64);   // C -> E
    assert(degreeStep(62, 2, 0, scaleMask(kMajor)) == 65);   // D -> F (diatonic minor third)
    assert(degreeStep(60, 4, 0, scaleMask(kMinor)) == 67);   // C -> G
    assert(degreeStep(60, 2, 0, scaleMask(kChromatic)) == 64);

    // lattice == direct-form all-pole for the same coefficients
    {
        const float r[kOrder + 1] = {1.0f, 0.8f, 0.5f, 0.2f};
        float k[kOrder + 1] = {};
        levinson(r, k, 3);
        // rebuild a[] from k[] (step-up) and compare impulse responses
        double a[4] = {1, 0, 0, 0}, t[4];
        for (int i = 1; i <= 3; ++i) { for (int j = 0; j < 4; ++j) t[j] = a[j]; for (int j = 1; j < i; ++j) a[j] = t[j] + k[i] * t[i - j]; a[i] = k[i]; }
        Lattice L; double y[64] = {};
        for (int n = 0; n < 64; ++n)
        {
            double d = n == 0 ? 1 : 0;
            for (int j = 1; j <= 3; ++j) if (n - j >= 0) d -= a[j] * y[n - j];
            y[n] = d;
            const float l = L.process(n == 0 ? 1.0f : 0.0f, k, 3);
            assert(std::fabs(l - y[n]) < 1e-4);
        }
    }

    // pitch: a 220 Hz vowel reads ~220 Hz and lands on A3 (57) in A minor
    Settings s; s.key = 9; s.scale = kMinor; s.mix = 1; s.heat = 0;
    Talkbox tb; tb.prepare(44100);
    auto v = vowel(220, 1.0f);
    std::vector<float> out(v.size());
    double inE = 0, outE = 0;
    for (size_t i = 0; i < v.size(); ++i)
    {
        float l, r; tb.processSample(v[i], s, l, r);
        assert(std::isfinite(l) && std::isfinite(r));
        out[i] = l;
        if (i > 22050) { inE += v[i] * v[i]; outE += l * l; }
    }
    std::printf("rms %.4f hz %.1f clarity %.2f note %d\n", tb.voiceRms, tb.lastHz, tb.lastClarity, tb.lastNote);
    assert(std::fabs(tb.lastHz - 220) < 3);
    assert(tb.lastNote == 57);
    const double ratioDb = 10 * std::log10(outE / inE);
    std::printf("out/in level %.1f dB\n", ratioDb);
    assert(ratioDb > -12 && ratioDb < 12);   // tracks the voice level

    // out-of-key pitch snaps: 233 Hz (A#3) in A minor -> A3 or B3
    tb.reset();
    for (float x : vowel(233.1f, 0.5f)) { float l, r; tb.processSample(x, s, l, r); }
    assert(tb.lastNote == 57 || tb.lastNote == 59);

    // silence in -> silence out (gate)
    tb.reset();
    for (int i = 0; i < 44100; ++i) { float l, r; tb.processSample(0, s, l, r); assert(l == 0 && r == 0); }

    // every synth x harmony stays finite and bounded
    for (int sy = 0; sy < kNumSynths; ++sy)
        for (int h = 0; h < kNumHarmonies; ++h)
        {
            Settings t = s; t.synth = sy; t.harmony = h; t.heat = 0.5f;
            tb.reset();
            float peak = 0;
            for (float x : vowel(180, 0.4f)) { float l, r; tb.processSample(x, t, l, r); peak = std::fmax(peak, std::fmax(std::fabs(l), std::fabs(r))); }
            assert(std::isfinite(peak) && peak < 4);
        }

    if (argc > 1) writeWav(argv[1], out);
    std::puts("talkbox_check: all passed");
}
