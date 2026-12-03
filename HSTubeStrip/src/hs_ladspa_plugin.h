// Hosts one HS LADSPA effect (kit/hs-sample-mods/src/fx) as an MPC SDK plugin.
// The DSP is linked unchanged; parameters come from the LADSPA port names and hints.
// ponytail: one generic adapter for all six effects, per-plugin polish goes in the plugin's .cpp.
#pragma once

#include "mpc_plugin.h"
#include "ladspa.h"

#include <algorithm>
#include <cctype>
#include <atomic>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

extern "C" const LADSPA_Descriptor* ladspa_descriptor(unsigned long index);

namespace hs {

inline const LADSPA_Descriptor* findDescriptor(unsigned long uid)
{
    for (unsigned long i = 0;; ++i)
    {
        const LADSPA_Descriptor* d = ladspa_descriptor(i);
        if (!d) return nullptr;
        if (d->UniqueID == uid) return d;
    }
}

// Plain LADSPA default for a control port (LADSPA 1.1 rules).
inline float ladspaDefault(const LADSPA_PortRangeHint& h)
{
    const int hd = h.HintDescriptor;
    const float lo = h.LowerBound, hi = h.UpperBound;
    const bool lg = LADSPA_IS_HINT_LOGARITHMIC(hd) && lo > 0 && hi > 0;
    auto mix = [&](float t) { return lg ? std::exp(std::log(lo) * (1 - t) + std::log(hi) * t) : lo * (1 - t) + hi * t; };
    switch (hd & LADSPA_HINT_DEFAULT_MASK)
    {
        case LADSPA_HINT_DEFAULT_MINIMUM: return lo;
        case LADSPA_HINT_DEFAULT_LOW:     return mix(0.25f);
        case LADSPA_HINT_DEFAULT_MIDDLE:  return mix(0.5f);
        case LADSPA_HINT_DEFAULT_HIGH:    return mix(0.75f);
        case LADSPA_HINT_DEFAULT_MAXIMUM: return hi;
        case LADSPA_HINT_DEFAULT_0:       return 0;
        case LADSPA_HINT_DEFAULT_1:       return 1;
        case LADSPA_HINT_DEFAULT_100:     return 100;
        case LADSPA_HINT_DEFAULT_440:     return 440;
        default:                          return LADSPA_IS_HINT_BOUNDED_BELOW(hd) ? lo : 0;
    }
}

// "Threshold (dB)" -> name "Threshold", unit "dB"; id = lowercase slug of the full port name.
inline void splitPortName(const char* port, std::string& name, std::string& unit, std::string& id)
{
    name = port;
    unit.clear();
    size_t open = name.find(" (");
    if (open != std::string::npos && name.back() == ')')
    {
        unit = name.substr(open + 2, name.size() - open - 3);
        name.resize(open);
    }
    id.clear();
    for (const char* c = port; *c; ++c)
        if (std::isalnum((unsigned char)*c)) id += (char)std::tolower((unsigned char)*c);
        else if (!id.empty() && id.back() != '_') id += '_';
    while (!id.empty() && id.back() == '_') id.pop_back();
}

inline mpc::PluginInfo makeInfo(const char* name, uint32_t fourcc)
{
    mpc::PluginInfo info;
    info.name = name;
    info.vendor = "Henry Skillz";       // must match plugin.json "manufacturer"
    info.uniqueId = fourcc;              // must match plugin.json "uid"
    info.version = 1000;
    info.isInstrument = false;
    info.numInputs = 2;
    info.numOutputs = 2;
    info.tailSamples = 1;
    return info;
}

// Per-port polish, matched by the auto id (slug of the LADSPA port name, "__2" for repeats).
// The id is what projects save: never change an id once released; change name/choices freely.
struct Override
{
    const char* id;
    const char* name = nullptr;              // MPC label (~12 chars); nullptr keeps the port name
    std::vector<std::string> choices = {};   // integer port -> named steps (index 0 = port lower bound)
    int decimals = -1;                       // -1 keeps 1
    bool hide = false;                       // not exposed: port stays at its LADSPA default
    float def = NAN;                         // start value override (port units); NAN keeps the LADSPA default
};

class LadspaEffect : public mpc::Plugin
{
public:
    LadspaEffect(unsigned long ladspaId, const char* name, uint32_t fourcc, std::vector<Override> overrides = {})
        : mpc::Plugin(makeInfo(name, fourcc)), desc_(findDescriptor(ladspaId))
    {
        if (!desc_) return;  // process() then passes audio through
        for (unsigned long p = 0; p < desc_->PortCount; ++p)
        {
            const LADSPA_PortDescriptor pd = desc_->PortDescriptors[p];
            if (LADSPA_IS_PORT_AUDIO(pd))
            {
                (LADSPA_IS_PORT_INPUT(pd) ? audioIn_ : audioOut_).push_back(p);
                continue;
            }
            if (!LADSPA_IS_PORT_INPUT(pd)) { outPorts_.push_back(p); continue; }  // meters etc.
            const LADSPA_PortRangeHint& h = desc_->PortRangeHints[p];
            std::string n, u, id;
            splitPortName(desc_->PortNames[p], n, u, id);
            for (int k = 2; std::find(ids_.begin(), ids_.end(), id) != ids_.end(); ++k)  // duplicate port names
                id = id.substr(0, id.find("__")) + "__" + std::to_string(k);
            ids_.push_back(id);
            const int hd = h.HintDescriptor;
            const Override* ov = nullptr;
            for (const Override& o : overrides) if (id == o.id) ov = &o;
            const float def = (ov && !std::isnan(ov->def)) ? ov->def : ladspaDefault(h);
            controlPort_.push_back(p);
            fixed_.push_back(def);
            if (ov && ov->hide) { paramIndex_.push_back(-1); offset_.push_back(0); continue; }
            if (ov && ov->name) n = ov->name;
            mpc::Param prm;
            offset_.push_back(0);
            if (ov && !ov->choices.empty())
            {
                prm = mpc::choiceParam(id.c_str(), n.c_str(), ov->choices, (int)std::lround(def - h.LowerBound));
                offset_.back() = h.LowerBound;
            }
            else if (LADSPA_IS_HINT_TOGGLED(hd))
                prm = mpc::boolParam(id.c_str(), n.c_str(), def >= 0.5f);
            else if (LADSPA_IS_HINT_INTEGER(hd))
                prm = mpc::intParam(id.c_str(), n.c_str(), (int)h.LowerBound, (int)h.UpperBound, (int)std::lround(def), u.c_str());
            else if (LADSPA_IS_HINT_LOGARITHMIC(hd) && h.LowerBound > 0)
                prm = mpc::logParam(id.c_str(), n.c_str(), h.LowerBound, h.UpperBound, def, u.c_str(), 1);
            else
                prm = mpc::floatParam(id.c_str(), n.c_str(), h.LowerBound, h.UpperBound, def, u.c_str(), 1);
            if (ov && ov->decimals >= 0) prm.decimals = ov->decimals;
            paramIndex_.push_back(addParam(prm));
        }
        controls_.assign(controlPort_.size(), 0.0f);
        outValues_.assign(outPorts_.size(), 0.0f);
    }

    ~LadspaEffect() override { release(); }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        (void)maxBlockSize;
        if (!desc_ || audioIn_.size() < 2 || audioOut_.size() < 2) return;
        if (handle_ && sampleRate == rate_) return;
        release();
        rate_ = sampleRate;
        handle_ = desc_->instantiate(desc_, (unsigned long)std::lround(sampleRate));
        if (!handle_) return;
        for (size_t i = 0; i < controlPort_.size(); ++i)
        {
            controls_[i] = value(i);
            desc_->connect_port(handle_, controlPort_[i], &controls_[i]);
        }
        for (size_t i = 0; i < outPorts_.size(); ++i)
            desc_->connect_port(handle_, outPorts_[i], &outValues_[i]);
        if (desc_->activate) desc_->activate(handle_);
    }

    void reset() override
    {
        if (handle_ && desc_->activate) desc_->activate(handle_);
        clearMeter();
    }

    // Insert OFF on the MPC: with soft bypass the host keeps calling process(), so the meter can fall to 0.
    // Without it the MPC stops calling process() and the meter freezes (probed on a standalone MPC, 19 Nov 2026).
    bool canBypass() const override { return meterFn_ != nullptr; }
    void setBypass(bool on) override { bypassed_.store(on, std::memory_order_relaxed); }

    void process(mpc::ProcessContext& ctx) override
    {
        if (!handle_ || ctx.numOutputs < 2 || ctx.numInputs < 2) return;  // in-place: input already in output
        if (bypassed_.load(std::memory_order_relaxed))
        {
            for (int c = 0; c < 2; ++c)
                if (ctx.outputs[c] != ctx.inputs[c])
                    std::memcpy(ctx.outputs[c], ctx.inputs[c], sizeof(float) * (size_t)ctx.numFrames);
            if (meterFn_) updateMeter(ctx.numFrames);
            return;
        }
        for (size_t i = 0; i < controlPort_.size(); ++i) controls_[i] = value(i);
        desc_->connect_port(handle_, audioIn_[0], const_cast<float*>(ctx.inputs[0]));
        desc_->connect_port(handle_, audioIn_[1], const_cast<float*>(ctx.inputs[1]));
        desc_->connect_port(handle_, audioOut_[0], ctx.outputs[0]);
        desc_->connect_port(handle_, audioOut_[1], ctx.outputs[1]);
        desc_->run(handle_, (unsigned long)ctx.numFrames);
        if (meterFn_) updateMeter(ctx.numFrames);
        // ponytail: output safety only. Untouched up to 0 dBFS, then a tanh knee that never passes
        // +6 dBFS (stacked Input/Output/Make-Up reached +47..+50 dBFS). Per-plugin limiters if needed.
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < (int)ctx.numFrames; ++i)
            {
                float& x = ctx.outputs[c][i];
                if (x > 1.0f) x = 1.0f + std::tanh(x - 1.0f);
                else if (x < -1.0f) x = -1.0f - std::tanh(-x - 1.0f);
            }
    }

protected:
    LADSPA_Handle handle() const { return handle_; }   // for a plugin that reads DSP state (meters)

    // Gain-reduction meter for the skin's Meter widget. The MPC has no level feed from a VST and never polls,
    // so the plugin writes a read-only "GR" param and tells the host it moved (audioMasterAutomate, 30 Hz;
    // without that the Meter stays at 0, checked on a standalone MPC, 19 Nov 2026). Call once in the
    // derived constructor: the param is appended after every LADSPA port, so no saved index moves.
    // bypassId: a port id whose On means the DSP stopped updating its GR (meter then shows 0).
    void addMeter(float (*grDb)(const void*), const char* bypassId = nullptr, float fullDb = 24.0f)
    {
        mpc::Param gr = mpc::floatParam("gr_meter", "GR", 0.0f, fullDb, 0.0f, "dB", 1);
        gr.automatable = false;
        meterIndex_ = addParam(gr);
        meterFn_ = grDb;
        meterFull_ = fullDb;
        for (size_t k = 0; bypassId && k < ids_.size(); ++k)
            if (ids_[k] == bypassId) bypassParam_ = paramIndex_[k];
    }

private:
    void clearMeter()
    {
        if (!meterFn_) return;
        meter_ = sent_ = 0.0f;
        set(meterIndex_, 0.0f);
        notifyHostParameterChanged(meterIndex_);
    }

    void updateMeter(int frames)
    {
        const bool off = bypassed_.load(std::memory_order_relaxed) || (bypassParam_ >= 0 && get(bypassParam_) >= 0.5f);
        const float gr = off ? 0.0f : std::max(0.0f, meterFn_(handle_));
        const float block = (float)frames / (float)sampleRate();
        meter_ = gr >= meter_ ? gr : std::max(gr, meter_ - 30.0f * block);   // instant up, LED-style fall 30 dB/s
        set(meterIndex_, std::min(meter_, meterFull_));
        // Notify at most 30 Hz, and only when the shown value moved (a quarter segment) or reached 0:
        // an idle meter costs the host nothing.
        const float shown = std::min(meter_, meterFull_);
        const bool moved = std::fabs(shown - sent_) >= 0.25f || (shown == 0.0f && sent_ != 0.0f);
        if ((sinceNotify_ += block) >= 1.0f / 30.0f && moved)
        {
            sinceNotify_ = 0;
            sent_ = shown;
            notifyHostParameterChanged(meterIndex_);
        }
    }

    float value(size_t i) { return paramIndex_[i] < 0 ? fixed_[i] : get(paramIndex_[i]) + offset_[i]; }

    void release()
    {
        if (handle_ && desc_->cleanup) desc_->cleanup(handle_);
        handle_ = nullptr;
    }

    const LADSPA_Descriptor* desc_ = nullptr;
    LADSPA_Handle handle_ = nullptr;
    double rate_ = 0;
    std::vector<unsigned long> audioIn_, audioOut_, controlPort_, outPorts_;
    std::vector<float> controls_, outValues_;
    std::vector<std::string> ids_;
    std::vector<int> paramIndex_;
    std::vector<float> fixed_, offset_;
    float (*meterFn_)(const void*) = nullptr;
    std::atomic<bool> bypassed_{false};
    int meterIndex_ = -1, bypassParam_ = -1;
    float meterFull_ = 24.0f, meter_ = 0.0f, sinceNotify_ = 0.0f, sent_ = 0.0f;
};

} // namespace hs
