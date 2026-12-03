// Live level meters for the DSB rack skins' top panel (skin Meter widget, SDK ui-reference 6.15).
// The MPC has no level feed from a VST and never polls, so, like the GR meter in hs_ladspa_plugin.h, each meter
// is a read-only parameter the audio thread writes, and the host is told only when the shown value moves.
//
//   In Meter   in_meter   peak of the plugin's input, dBFS
//   Out Meter  out_meter  peak of the plugin's output, dBFS
//   FX Meter   fx_meter   peak of (output - input), dBFS: how much the plugin changed the signal. A measurement,
//                         not DSP: input is delayed by the declared latency so a clean pass-through reads 0.
//
// Use by wrapping the finished plugin class at the entry point, nothing else changes:
//   MPC_PLUGIN_ENTRY(hs::Metered<HSFoo>)        in + out + fx
//   MPC_PLUGIN_ENTRY(hs::MeteredInOut<HSFoo>)   in + out (plugins whose third box is the GR meter)
//   MPC_PLUGIN_ENTRY(hs::MeteredOut<HSFoo>)     out only (HS Scratch: the top plate is its scrub strip)
// The wrapper's constructor runs after the plugin's, so the meters are appended after every existing
// parameter (GR included): no saved index or id moves. Like GR they are saved in the chunk but harmless:
// reset() (run after every state load) clears them to the floor.
//
// It also gives every plugin host soft bypass: with an insert OFF the MPC keeps calling process(), the audio
// passes dry and the meters fall to the floor. Without it the MPC stops calling process() and the meters freeze
// (the GR meter probe on a standalone MPC, 19 Nov 2026). A base that already soft-bypasses (LadspaEffect with a GR meter)
// keeps doing its own pass-through so its GR meter falls too.
#pragma once

#include "mpc_plugin.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <vector>

namespace hs {

enum : unsigned { kMeterIn = 1, kMeterOut = 2, kMeterFx = 4, kMeterInOut = 3, kMeterAll = 7 };

template <class Base, unsigned Mask = kMeterAll>
class Metered : public Base
{
public:
    static constexpr float kFloorDb = -48.0f;   // bottom of the skin's 24-segment ladder (2 dB a segment)
    static constexpr float kFallDbPerSec = 30.0f;   // LED-style fall, as the GR meter
    static constexpr float kNotifyHz = 30.0f;
    static constexpr float kStepDb = 0.5f;   // a quarter segment: smaller moves are not sent to the host

    Metered()
    {
        static const char* const ids[3] = {"in_meter", "out_meter", "fx_meter"};
        static const char* const names[3] = {"In Meter", "Out Meter", "FX Meter"};
        for (int k = 0; k < 3; ++k)
        {
            if (!(Mask & (1u << k))) continue;
            mpc::Param m = mpc::floatParam(ids[k], names[k], kFloorDb, 0.0f, kFloorDb, "dB", 1);
            m.automatable = false;
            index_[k] = this->addParam(m);
        }
    }

    bool canBypass() const override { return true; }
    void setBypass(bool on) override
    {
        if (Base::canBypass()) Base::setBypass(on);
        bypassed_.store(on, std::memory_order_relaxed);
    }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        Base::prepare(sampleRate, maxBlockSize);
        // Only ever grows: some plugins call prepare(rate, 0) from their own reset() (HS 30 Delay), which must not
        // shrink the copy (no FX reading) or allocate on the audio thread.
        latency_ = std::max(0, this->info().latencySamples);
        const size_t cap = (size_t)std::max({1, maxBlockSize, this->maxBlockSize()});
        for (int c = 0; c < 2; ++c)
        {
            if (dry_[c].size() < cap) dry_[c].assign(cap, 0.0f);
            if (delayed_[c].size() != (size_t)latency_) delayed_[c].assign((size_t)latency_, 0.0f);
        }
    }

    void reset() override
    {
        Base::reset();
        for (auto& d : delayed_) std::fill(d.begin(), d.end(), 0.0f);
        for (int k = 0; k < 3; ++k)
        {
            if (index_[k] < 0) continue;
            level_[k] = sent_[k] = kFloorDb;
            this->set(index_[k], kFloorDb);
            this->notifyHostParameterChanged(index_[k]);
        }
        sinceNotify_ = 0.0f;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int n = ctx.numFrames;
        // Read the input before the plugin runs: the buffers are usually in place.
        const bool diff = (Mask & kMeterFx) && n <= (int)dry_[0].size();
        float peak[3] = {0.0f, 0.0f, 0.0f};
        for (int c = 0; c < 2; ++c)
        {
            const float* in = (ctx.inputs && c < ctx.numInputs) ? ctx.inputs[c] : nullptr;
            for (int i = 0; i < n; ++i)
            {
                const float x = in ? in[i] : 0.0f;
                peak[0] = std::max(peak[0], std::fabs(x));
                if (diff) dry_[c][(size_t)i] = x;
            }
        }
        if (bypassed_.load(std::memory_order_relaxed))
        {
            if (Base::canBypass()) Base::process(ctx);   // the base's own pass-through (and its GR fall)
            else passThrough(ctx);
            update(n, nullptr);   // insert off: every meter falls to the floor
            return;
        }
        Base::process(ctx);
        for (int c = 0; c < 2 && c < ctx.numOutputs; ++c)
        {
            const float* out = ctx.outputs[c];
            const std::vector<float>& d = dry_[c];
            std::vector<float>& z = delayed_[c];
            const int lat = latency_;
            for (int i = 0; i < n; ++i)
            {
                const float y = out[i];
                peak[1] = std::max(peak[1], std::fabs(y));
                if (diff)
                {
                    const float x = i < lat ? z[(size_t)i] : d[(size_t)(i - lat)];
                    peak[2] = std::max(peak[2], std::fabs(y - x));
                }
            }
            if (diff && lat > 0)   // keep the last `lat` input samples for the next block
            {
                if (n >= lat) std::memcpy(z.data(), d.data() + (n - lat), sizeof(float) * (size_t)lat);
                else
                {
                    std::memmove(z.data(), z.data() + n, sizeof(float) * (size_t)(lat - n));
                    std::memcpy(z.data() + (lat - n), d.data(), sizeof(float) * (size_t)n);
                }
            }
        }
        update(n, peak);
    }

private:
    static void passThrough(mpc::ProcessContext& ctx)
    {
        for (int c = 0; c < ctx.numOutputs; ++c)
        {
            const float* in = (ctx.inputs && c < ctx.numInputs) ? ctx.inputs[c] : nullptr;
            if (in && in != ctx.outputs[c]) std::memcpy(ctx.outputs[c], in, sizeof(float) * (size_t)ctx.numFrames);
        }
    }

    // peak == nullptr: no signal (insert off).
    void update(int frames, const float* peak)
    {
        const float block = (float)frames / (float)std::max(1.0, this->sampleRate());
        sinceNotify_ += block;
        const bool tick = sinceNotify_ >= 1.0f / kNotifyHz;
        if (tick) sinceNotify_ = 0.0f;
        for (int k = 0; k < 3; ++k)
        {
            if (index_[k] < 0) continue;
            const float p = peak ? peak[k] : 0.0f;
            float db = p > 1e-6f ? 20.0f * std::log10(p) : kFloorDb;
            db = std::isfinite(db) ? std::min(0.0f, std::max(kFloorDb, db)) : kFloorDb;
            // Instant up, LED-style fall.
            level_[k] = db >= level_[k] ? db : std::max(db, level_[k] - kFallDbPerSec * block);
            this->set(index_[k], level_[k]);
            // At most 30 Hz, and only when the shown value moved or reached the floor: an idle meter costs nothing.
            const bool moved = std::fabs(level_[k] - sent_[k]) >= kStepDb || (level_[k] == kFloorDb && sent_[k] != kFloorDb);
            if (tick && moved)
            {
                sent_[k] = level_[k];
                this->notifyHostParameterChanged(index_[k]);
            }
        }
    }

    int index_[3] = {-1, -1, -1};
    float level_[3] = {kFloorDb, kFloorDb, kFloorDb}, sent_[3] = {kFloorDb, kFloorDb, kFloorDb};
    float sinceNotify_ = 0.0f;
    int latency_ = 0;
    std::vector<float> dry_[2], delayed_[2];
    std::atomic<bool> bypassed_{false};
};

template <class Base> using MeteredInOut = Metered<Base, kMeterInOut>;
template <class Base> using MeteredOut = Metered<Base, kMeterOut>;

} // namespace hs
