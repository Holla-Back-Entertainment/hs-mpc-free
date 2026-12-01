// HS Talkbox - sing into a mic track; your pitch picks an in-key note, your mouth shapes the synth.
// Effects get no MIDI on the MPC, so the note comes from the voice (see talkbox_dsp.h for the signal path).
#include "mpc_plugin.h"
#include "talkbox_dsp.h"
#include "../../shared/hs_level_meter.h"

class HSTalkbox : public mpc::Plugin
{
public:
    enum P { kKey, kScale, kSynth, kOctave, kHarmony, kGlide, kBright, kAir, kHeat, kGate, kMix, kLevel, kVibrato, kNum };

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "HS-Talkbox";
        i.vendor = "Henry Skillz";               // == plugin.json "manufacturer"
        i.uniqueId = MPC_FOURCC('H', 'S', 't', 'b');  // == plugin.json "uid"
        i.version = 1000;
        i.isInstrument = false;
        i.numInputs = 2;
        i.numOutputs = 2;
        i.tailSamples = 1024;
        return i;
    }

    HSTalkbox() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        // ids are saved in projects: never rename them
        addParam(choiceParam("key", "Key", {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 9));
        addParam(choiceParam("scale", "Scale", {"Chromatic", "Major", "Minor", "Min Pent", "Dorian"}, hstb::kMinor));
        addParam(choiceParam("synth", "Synth", {"Saw", "Square", "Stack", "Pulse", "FM Reed"}, hstb::kSaw));
        addParam(intParam("octave", "Octave", -2, 2, 0));
        addParam(choiceParam("harmony", "Harmony", {"Off", "3rd Up", "5th Up", "Oct Down", "Choir", "Power"}, hstb::kHarmOff));
        addParam(floatParam("glide", "Glide", 0.0f, 300.0f, 150.0f, "ms", 0));
        addParam(floatParam("bright", "Bright", 0.0f, 100.0f, 40.0f, "%", 0));
        addParam(floatParam("air", "Air", 0.0f, 100.0f, 30.0f, "%", 0));
        addParam(floatParam("heat", "Heat", 0.0f, 100.0f, 15.0f, "%", 0));
        addParam(floatParam("gate", "Gate", -80.0f, -20.0f, -50.0f, "dB", 0));
        addParam(floatParam("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0));
        addParam(floatParam("level", "Level", -24.0f, 12.0f, 0.0f, "dB", 1));
        addParam(floatParam("vibrato", "Vibrato", 0.0f, 100.0f, 40.0f, "%", 0));  // added after level: ids/order stay stable
        if (numParams() != kNum) mpc::log("HSTalkbox: parameter count mismatch");

        // Sources: GF Works (gfworks.jp/talkbox) Minimoog + DX100 pages, Wikipedia (Roger Troutman).
        // Roger: one oscillator, saw or 10-40% pulse, filter wide open, no detune/stacks, vibrato from the mod
        // wheel; Minimoog in the 70s-80s (Zapp), DX100 FM in the 90s (ratios 1.00/2.00, fast attack, short glide).
        // Octave is relative to the singer: 0 suits a male voice; drop it 1 for a high/female voice.
        //          key scale synth oct harm glide bright air heat gate  mix level vib
        addProgram("Talk Lead",   {9, 2, 0,  0, 0,  40, 60, 30, 20, -50, 100, 0,  15});
        addProgram("Zapp Saw",    {9, 2, 0,  0, 0,  60,100, 15, 25, -50, 100, 0,  35});
        addProgram("Zapp Pulse",  {9, 2, 3,  0, 0,  60,100, 15, 25, -50, 100, 0,  35});
        addProgram("West Coast",  {9, 2, 4,  0, 0,  30, 90, 15, 30, -50, 100, 0,  25});
        addProgram("WC Low Double",{9, 2, 1, -1, 3, 90, 85, 15, 45, -50, 100, 0,  20});
        addProgram("Robot Choir", {9, 2, 2,  0, 4,  10, 70, 20, 25, -50, 100, -3,  0});
        addProgram("Talk Bass",   {9, 2, 1, -1, 3,  60, 40, 15, 45, -50, 100, 0,   0});
        addProgram("Thirds",      {0, 1, 0,  0, 1,  40, 60, 30, 20, -50, 100, -2, 15});
        addProgram("Fifths",      {0, 1, 2,  0, 2,  40, 60, 30, 20, -50, 100, -2, 15});
        addProgram("FM Keys",     {0, 1, 4,  0, 0,  20, 75, 25, 10, -50, 100, 0,  10});
        addProgram("Power Robot", {9, 3, 3,  0, 5,   0, 50, 10, 60, -50, 100, -4,  0});
    }

    void prepare(double sampleRate, int) override { tb_.prepare(sampleRate); }
    void reset() override { tb_.reset(); }

    void process(mpc::ProcessContext& ctx) override
    {
        hstb::Settings s;
        s.key = getInt(kKey);
        s.scale = getInt(kScale);
        s.synth = getInt(kSynth);
        s.octave = getInt(kOctave);
        s.harmony = getInt(kHarmony);
        s.glideMs = get(kGlide);
        s.bright = get(kBright) * 0.01f;
        s.air = get(kAir) * 0.01f;
        s.heat = get(kHeat) * 0.01f;
        s.gateDb = get(kGate);
        s.mix = get(kMix) * 0.01f;
        s.levelDb = get(kLevel);
        s.vibrato = get(kVibrato) * 0.01f;

        const float* inL = ctx.inputs[0];
        const float* inR = ctx.numInputs > 1 ? ctx.inputs[1] : ctx.inputs[0];
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        for (int i = 0; i < ctx.numFrames; ++i)
        {
            const float voice = 0.5f * (inL[i] + inR[i]);  // read before writing: buffers are in place
            tb_.processSample(voice, s, outL[i], outR[i]);
            outL[i] = ceiling(outL[i]);
            outR[i] = ceiling(outR[i]);
        }
    }

private:
    // Same output safety as shared/hs_ladspa_plugin.h: untouched to 0 dBFS, tanh knee, never past +6 dBFS
    // (Level +12 with stacked harmony reached +20 dBFS).
    static float ceiling(float x)
    {
        if (x > 1.0f) return 1.0f + std::tanh(x - 1.0f);
        if (x < -1.0f) return -1.0f - std::tanh(-x - 1.0f);
        return x;
    }

    hstb::Talkbox tb_;
};

// Live top-panel meters, appended after every existing parameter (shared/hs_level_meter.h).
MPC_PLUGIN_ENTRY(hs::Metered<HSTalkbox>)
