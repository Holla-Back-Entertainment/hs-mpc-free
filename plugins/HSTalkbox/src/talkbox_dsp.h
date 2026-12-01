// HS Talkbox DSP - framework-free so tests/talkbox_check.cpp can drive it natively.
//
// Signal path (mono voice in, stereo out):
//   voice -> YIN pitch (decimated x4) -> snap to key/scale -> glide -> synth carrier (+ harmony voices)
//   voice -> pre-emphasis -> LPC (Hann frame, Levinson) -> reflection coeffs + residual gain
//   carrier (+ breath noise when unvoiced) -> all-pole lattice 1/A(z) * gain -> heat -> mix/level
//
// Effects get no MIDI on the MPC, so this is the "sing in key" mode only: the pitch you sing picks the note.
// All buffers are fixed-size members: nothing allocates after construction.
#pragma once
#include <algorithm>

#include <cmath>
#include <cstdint>
#include <cstring>

namespace hstb {

constexpr int kOrder = 20;       // LPC order at 44.1k: ~10 formant pairs
constexpr int kFrame = 1024;     // LPC analysis window (23 ms)
constexpr int kHop = 256;        // analysis every 256 samples (5.8 ms)
constexpr int kDec = 4;          // pitch detector runs at sr/4
constexpr int kYinW = 384;       // YIN integration window (decimated samples, ~35 ms)
constexpr int kYinBuf = 1024;    // decimated ring (power of 2)
constexpr int kMaxVoices = 4;

enum Synth { kSaw, kSquare, kStack, kPulse, kFm, kNumSynths };
enum Scale { kChromatic, kMajor, kMinor, kMinorPent, kDorian, kNumScales };
enum Harmony { kHarmOff, kThird, kFifth, kOctDown, kChoir, kPower, kNumHarmonies };

// Bit n = semitone n above the key is in the scale.
inline uint16_t scaleMask(int s)
{
    switch (s)
    {
        case kMajor:     return 0b101010110101;  // 0 2 4 5 7 9 11
        case kMinor:     return 0b010110101101;  // 0 2 3 5 7 8 10
        case kMinorPent: return 0b010010101001;  // 0 3 5 7 10
        case kDorian:    return 0b011010101101;  // 0 2 3 5 7 9 10
        default:         return 0b111111111111;
    }
}

inline bool inScale(int note, int key, uint16_t mask) { return (mask >> (((note - key) % 12 + 12) % 12)) & 1; }

// Nearest in-scale MIDI note to a fractional MIDI pitch (ties go down).
inline int snapNote(float midi, int key, uint16_t mask)
{
    const int base = (int)std::lround(midi);
    for (int d = 0; d <= 6; ++d)
    {
        const int lo = base - d, hi = base + d;
        const bool okLo = inScale(lo, key, mask), okHi = inScale(hi, key, mask);
        if (okLo && okHi) return (midi - lo <= hi - midi) ? lo : hi;
        if (okLo) return lo;
        if (okHi) return hi;
    }
    return base;
}

// Move `steps` scale degrees up (or down) from an in-scale note.
inline int degreeStep(int note, int steps, int key, uint16_t mask)
{
    if (mask == 0xFFF)  // chromatic has no degrees: use major intervals
        return note + (steps == 2 ? 4 : steps == 4 ? 7 : steps);
    int n = note, dir = steps > 0 ? 1 : -1;
    for (int s = 0; s != steps; s += dir)
        do n += dir; while (!inScale(n, key, mask));
    return n;
}

// Notes (offsets from the sung note) and pans for each harmony mode. Returns the voice count.
inline int harmonyNotes(int mode, int root, int key, uint16_t mask, int* notes, float* pans)
{
    notes[0] = root; pans[0] = 0.0f;
    switch (mode)
    {
        case kThird:   notes[1] = degreeStep(root, 2, key, mask); pans[1] = 0.35f; return 2;
        case kFifth:   notes[1] = degreeStep(root, 4, key, mask); pans[1] = 0.35f; return 2;
        case kOctDown: notes[1] = root - 12; pans[1] = 0.0f; return 2;
        case kChoir:   notes[1] = degreeStep(root, 2, key, mask); pans[1] = -0.6f;
                       notes[2] = degreeStep(root, 4, key, mask); pans[2] = 0.6f; return 3;
        case kPower:   notes[1] = root + 7; pans[1] = 0.4f; notes[2] = root - 12; pans[2] = -0.4f; return 3;
        default:       return 1;
    }
}

// ---------------------------------------------------------------------------
// Pitch: YIN (de Cheveigne & Kawahara 2002) on a 4x-decimated copy of the voice.
// ---------------------------------------------------------------------------
struct PitchDetector
{
    float ring[kYinBuf] = {};
    int pos = 0;
    float lp1 = 0, lp2 = 0, a = 0;
    int decCount = 0;
    float rate = 11025.0f;

    void prepare(double sr)
    {
        rate = (float)sr / kDec;
        a = 1.0f - std::exp(-2.0f * 3.14159265f * 1200.0f / (float)sr);  // 2-pole anti-alias at ~1.2 kHz
        reset();
    }
    void reset() { std::memset(ring, 0, sizeof ring); pos = 0; lp1 = lp2 = 0; decCount = 0; }

    void push(float x)
    {
        lp1 += a * (x - lp1);
        lp2 += a * (lp1 - lp2);
        if (++decCount == kDec) { decCount = 0; ring[pos] = lp2; pos = (pos + 1) & (kYinBuf - 1); }
    }

    // Hz of the latest window, 0 if unvoiced. `clarity` = 1 - CMND minimum (1 = perfectly periodic).
    float detect(float& clarity)
    {
        // tauMax capped to the buffers: rate/65 is 369 at 96 kHz (sr/4); was a stack overrun above 78 kHz.
        constexpr int kTauCap = 399;
        const int tauMin = (int)(rate / 1000.0f), tauMax = std::min((int)(rate / 65.0f), kTauCap);
        static_assert(kYinW + kTauCap + 1 < kYinBuf, "ring too small for tauMax");
        float x[kYinW + kTauCap + 1];
        const int n = kYinW + tauMax;
        for (int i = 0; i < n; ++i) x[i] = ring[(pos - n + i + kYinBuf) & (kYinBuf - 1)];
        float d[kTauCap + 1];
        float run = 0;
        int best = -1;
        clarity = 0;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float s = 0;
            for (int j = 0; j < kYinW; ++j) { const float e = x[j] - x[j + tau]; s += e * e; }
            run += s;
            d[tau] = run > 0 ? s * tau / run : 1.0f;  // cumulative mean normalised difference
        }
        for (int tau = tauMin; tau < tauMax; ++tau)
            if (d[tau] < 0.15f)
            {
                while (tau + 1 < tauMax && d[tau + 1] < d[tau]) ++tau;
                best = tau;
                break;
            }
        if (best < 0) return 0.0f;
        const float y0 = d[best - 1], y1 = d[best], y2 = d[best + 1];
        const float den = y0 - 2 * y1 + y2;
        const float t = best + (std::fabs(den) > 1e-9f ? 0.5f * (y0 - y2) / den : 0.0f);
        clarity = 1.0f - y1;
        return rate / t;
    }
};

// ---------------------------------------------------------------------------
// LPC: autocorrelation + Levinson-Durbin. Returns prediction error power; k[1..p] reflection coeffs.
// ---------------------------------------------------------------------------
inline float levinson(const float* r, float* k, int p)
{
    double a[kOrder + 1] = {1.0}, tmp[kOrder + 1];
    double err = r[0];
    for (int i = 1; i <= p; ++i)
    {
        if (err <= 1e-12) { for (int j = i; j <= p; ++j) k[j] = 0; break; }
        double acc = r[i];
        for (int j = 1; j < i; ++j) acc += a[j] * r[i - j];
        const double ki = -acc / err;
        k[i] = (float)ki;
        for (int j = 0; j <= i; ++j) tmp[j] = a[j];
        for (int j = 1; j < i; ++j) a[j] = tmp[j] + ki * tmp[i - j];
        a[i] = ki;
        err *= (1.0 - ki * ki);
    }
    return (float)err;
}

// All-pole synthesis 1/A(z) as a lattice: stable for any |k| < 1, so coefficients can be ramped.
struct Lattice
{
    float g[kOrder + 1] = {};
    void reset() { std::memset(g, 0, sizeof g); }
    float process(float x, const float* k, int p)
    {
        float f = x;
        for (int m = p; m >= 1; --m)
        {
            f -= k[m] * g[m - 1];
            g[m] = g[m - 1] + k[m] * f;
        }
        g[0] = f;
        return f;
    }
};

// ---------------------------------------------------------------------------
// Carrier oscillator: PolyBLEP saw/square/pulse, 3-saw stack, 2-op FM.
// ---------------------------------------------------------------------------
inline float blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
inline float wrap(float p) { return p - std::floor(p); }
inline float saw(float p, float dt) { return 2.0f * p - 1.0f - blep(p, dt); }

struct Osc
{
    float ph[3] = {0.0f, 0.31f, 0.67f};
    float fmPh = 0;
    float process(int type, float hz, float sr)
    {
        const float dt = hz / sr;
        float y;
        switch (type)
        {
            case kSquare: y = saw(ph[0], dt) - saw(wrap(ph[0] + 0.5f), dt); break;
            case kPulse:  y = saw(ph[0], dt) - saw(wrap(ph[0] + 0.25f), dt) - 0.5f; break;
            case kStack:
            {
                const float dt1 = dt * 1.0069f, dt2 = dt * 0.9931f;  // +-12 cents
                y = (saw(ph[0], dt) + saw(ph[1], dt1) + saw(ph[2], dt2)) * 0.6f;
                ph[1] = wrap(ph[1] + dt1); ph[2] = wrap(ph[2] + dt2);
                break;
            }
            case kFm:
            {
                // 2-op: modulator at 2x, index 2.5 -> bright reedy spectrum, every harmonic present
                const float mod = std::sin(6.2831853f * fmPh) * 2.5f;
                fmPh = wrap(fmPh + 2.0f * dt);
                y = std::sin(6.2831853f * ph[0] + mod) * 1.3f;
                break;
            }
            default: y = saw(ph[0], dt); break;
        }
        ph[0] = wrap(ph[0] + dt);
        return y;
    }
};

inline float midiToHz(float m) { return 440.0f * std::exp2((m - 69.0f) / 12.0f); }
inline float hzToMidi(float f) { return 69.0f + 12.0f * std::log2(f / 440.0f); }

struct Settings
{
    int key = 0, scale = kMinor, synth = kSaw, octave = 0, harmony = kHarmOff;
    float glideMs = 40.0f;
    float bright = 0.6f;      // 0..1 -> pre-emphasis 0.0..0.97
    float air = 0.3f;         // 0..1 breath noise on unvoiced sounds
    float heat = 0.2f;        // 0..1 tanh drive
    float gateDb = -50.0f;
    float mix = 1.0f;         // 0..1
    float levelDb = 0.0f;
    float vibrato = 0.0f;     // 0..1 -> 0..60 cents at 5.5 Hz, fades in after each new note (mod-wheel style)
};

// ---------------------------------------------------------------------------
// The whole talkbox. processSample() is the hot path; analyse() runs every kHop samples.
// ---------------------------------------------------------------------------
struct Talkbox
{
    float sr = 44100.0f;
    PitchDetector pitch;
    Lattice lattice[2];
    Osc osc[kMaxVoices];
    float frame[kFrame] = {};
    float window[kFrame] = {};
    float winPower = 1.0f;
    int framePos = 0, hopCount = 0;
    float preX = 0;
    float kCur[kOrder + 1] = {}, kStep[kOrder + 1] = {};
    float gainTarget = 0, gain = 0, gainCoef = 0;
    float voiceRms = 0;
    float noteMidi = -1;      // held note (snapped)
    float glideMidi = 57;     // smoothed pitch the oscillators follow
    float glideCoef = 0;
    float unvoiced = 1.0f, unvoicedTarget = 1.0f;
    uint32_t noise = 22222;
    // last analysis results, for tests / metering
    float lastHz = 0, lastClarity = 0;
    int lastNote = -1;
    // Chord override: when forcedCount > 0 the carrier plays these MIDI notes instead of the sung pitch.
    // ponytail: only the offline demo sets it today; a transport-synced chord mode would drive it per bar.
    int forced[kMaxVoices] = {};
    int forcedCount = 0;
    float vibPh = 0;
    int sinceNote = 0;        // samples since the held note last changed

    void prepare(double sampleRate)
    {
        sr = (float)sampleRate;
        pitch.prepare(sampleRate);
        double p = 0;
        for (int i = 0; i < kFrame; ++i)
        {
            window[i] = 0.5f - 0.5f * std::cos(6.2831853f * (i + 0.5f) / kFrame);
            p += (double)window[i] * window[i];
        }
        winPower = (float)p;
        gainCoef = 1.0f - std::exp(-1.0f / (0.004f * sr));  // 4 ms gain smoothing
        reset();
    }

    void reset()
    {
        pitch.reset();
        lattice[0].reset(); lattice[1].reset();
        std::memset(frame, 0, sizeof frame);
        std::memset(kCur, 0, sizeof kCur); std::memset(kStep, 0, sizeof kStep);
        framePos = hopCount = 0; preX = 0;
        gain = gainTarget = 0; voiceRms = 0;
        noteMidi = -1; glideMidi = 57; unvoiced = unvoicedTarget = 1.0f;
        vibPh = 0; sinceNote = 0;
    }

    void analyse(const Settings& s)
    {
        // LPC on the windowed, pre-emphasised frame
        float w[kFrame];
        double e = 0;
        for (int i = 0; i < kFrame; ++i)
        {
            const float v = frame[(framePos + i) & (kFrame - 1)];
            w[i] = v * window[i];
            e += (double)v * v;
        }
        voiceRms = (float)std::sqrt(e / kFrame);
        float r[kOrder + 1];
        for (int lag = 0; lag <= kOrder; ++lag)
        {
            double acc = 0;
            for (int i = lag; i < kFrame; ++i) acc += (double)w[i] * w[i - lag];
            r[lag] = (float)acc;
        }
        r[0] *= 1.0001f;  // white-noise floor keeps Levinson well conditioned
        for (int lag = 1; lag <= kOrder; ++lag)  // gaussian lag window: ~40 Hz bandwidth expansion
        {
            const float t = 2.0f * 3.14159265f * 40.0f * lag / sr;
            r[lag] *= std::exp(-0.5f * t * t);
        }
        float kNew[kOrder + 1] = {};
        float err = r[0] > 1e-10f ? levinson(r, kNew, kOrder) : 0.0f;
        for (int m = 1; m <= kOrder; ++m)
        {
            kNew[m] = std::fmax(-0.995f, std::fmin(0.995f, kNew[m]));
            kStep[m] = (kNew[m] - kCur[m]) / kHop;
        }
        const float gate = std::pow(10.0f, s.gateDb / 20.0f);
        gainTarget = voiceRms > gate ? std::sqrt(std::fmax(err, 0.0f) / winPower) : 0.0f;

        // pitch
        float clarity = 0;
        const float hz = voiceRms > gate ? pitch.detect(clarity) : 0.0f;
        lastHz = hz; lastClarity = clarity;
        const bool voiced = hz > 0 && clarity > 0.75f;
        unvoicedTarget = voiced ? 0.0f : 1.0f;
        if (voiced)
        {
            const float m = hzToMidi(hz);
            if (noteMidi < 0 || std::fabs(m - noteMidi) > 0.65f)  // hysteresis: no flicker between notes
            {
                const float nn = (float)snapNote(m, s.key, scaleMask(s.scale));
                if (nn != noteMidi) sinceNote = 0;
                noteMidi = nn;
            }
            lastNote = (int)noteMidi;
        }
    }

    // One voice sample in, stereo out.
    void processSample(float in, const Settings& s, float& outL, float& outR)
    {
        // analysis taps
        const float emph = 0.97f * s.bright;
        frame[framePos] = in - emph * preX;
        preX = in;
        framePos = (framePos + 1) & (kFrame - 1);
        pitch.push(in);
        if (++hopCount >= kHop) { hopCount = 0; analyse(s); }

        // carrier
        const float glideT = std::fmax(s.glideMs, 1.0f) * 0.001f * sr;
        glideCoef = 1.0f - std::exp(-1.0f / glideT);
        const float base = noteMidi < 0 ? 57.0f : noteMidi;  // A3 until the first sung note
        glideMidi += glideCoef * (base - glideMidi);
        int notes[kMaxVoices];
        float pans[kMaxVoices];
        const uint16_t mask = scaleMask(s.scale);
        const int root = (int)base;
        int nv = harmonyNotes(s.harmony, root, s.key, mask, notes, pans);
        float shift = 12.0f * s.octave + (glideMidi - base);  // glide offset applies to every voice
        if (forcedCount > 0)
        {
            static const float spread[kMaxVoices] = {0.0f, -0.5f, 0.5f, 0.0f};
            nv = forcedCount;
            for (int v = 0; v < nv; ++v) { notes[v] = forced[v]; pans[v] = spread[v]; }
            shift = 12.0f * s.octave;
        }
        // vibrato: held notes start straight, then wobble (150 ms delay, 300 ms fade-in)
        if (s.vibrato > 0.001f)
        {
            if (sinceNote < (1 << 30)) ++sinceNote;
            const float fade = std::fmin(1.0f, std::fmax(0.0f, (sinceNote - 0.15f * sr) / (0.3f * sr)));
            vibPh = wrap(vibPh + 5.5f / sr);
            shift += 0.6f * s.vibrato * fade * std::sin(6.2831853f * vibPh);
        }
        float cL = 0, cR = 0;
        for (int v = 0; v < nv; ++v)
        {
            const float hz = std::fmin(midiToHz(notes[v] + shift), sr * 0.45f);
            const float y = osc[v].process(s.synth, hz, sr);
            cL += y * (1.0f - pans[v]);
            cR += y * (1.0f + pans[v]);
        }
        const float norm = 1.7f / (nv == 1 ? 1.0f : std::sqrt((float)nv));  // saw RMS ~0.58 -> ~1
        cL *= norm; cR *= norm;
        // breath: white noise on unvoiced frames so S/T/K come through the mouth
        unvoiced += 0.01f * (unvoicedTarget - unvoiced);
        noise = noise * 1664525u + 1013904223u;
        const float n = ((int32_t)noise) * (1.0f / 2147483648.0f) * 1.7f * s.air * unvoiced;
        cL = cL * (1.0f - 0.7f * s.air * unvoiced) + n;
        cR = cR * (1.0f - 0.7f * s.air * unvoiced) + n;

        // mouth
        for (int m = 1; m <= kOrder; ++m) kCur[m] += kStep[m];
        gain += gainCoef * (gainTarget - gain);
        float wL = lattice[0].process(cL * gain, kCur, kOrder);
        float wR = lattice[1].process(cR * gain, kCur, kOrder);

        // heat: tanh drive, level-compensated
        if (s.heat > 0.001f)
        {
            const float d = 1.0f + 8.0f * s.heat;
            wL = std::tanh(wL * d) / d * (1.0f + 1.5f * s.heat);
            wR = std::tanh(wR * d) / d * (1.0f + 1.5f * s.heat);
        }
        const float lvl = std::pow(10.0f, s.levelDb / 20.0f);
        outL = (in + (wL - in) * s.mix) * lvl;
        outR = (in + (wR - in) * s.mix) * lvl;
    }
};

} // namespace hstb
