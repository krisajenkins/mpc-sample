// Ringlet - port of the Mutable Instruments Rings resonator
// to an MPC Knob FX (MPC Sample) using the MPC Plugin Builder SDK.
//
// Rings DSP: (c) Emilie Gillet, MIT licence (see src/rings, src/stmlib).
// Changes from upstream: kSampleRate 48000 -> 44100 in rings/dsp/dsp.h.
//
// Signal flow: stereo in -> mono sum -> Rings noise gate -> onset-detecting
// strummer (internal strum) -> rings::Part (input is the exciter) -> stereo
// odd/even string outputs -> dry/wet mix.

// Use the portable (non-ARM-asm) code paths in stmlib.
#ifndef TEST
#define TEST
#endif

#include "mpc_plugin.h"

#include <cmath>
#include <cstring>

// Unity build: build.py only compiles src/*.cpp, so pull the Rings sources in.
#include "stmlib/utils/random.cc"
#include "stmlib/dsp/units.cc"
#include "rings/resources.cc"
#include "rings/dsp/fm_voice.cc"
#include "rings/dsp/resonator.cc"
#include "rings/dsp/string.cc"
#include "rings/dsp/part.cc"
#include "rings/dsp/strummer.h"

namespace {

enum ParamIndex
{
    kMix = 0,
    kPitch,
    kStructure,
    kBrightness,
    kDamping,
    kPosition,
    kModel,
    kPolyphony,
    kNumParams
};

} // namespace

class Ringlet : public mpc::Plugin
{
public:
    Ringlet() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("mix",       "Mix",       0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::floatParam("pitch",     "Pitch",     24.0f, 84.0f, 48.0f, "st", 1));
        addParam(mpc::floatParam("structure", "Structure", 0.0f, 100.0f, 40.0f, "%", 0));
        addParam(mpc::floatParam("bright",    "Bright",    0.0f, 100.0f, 50.0f, "%", 0));
        addParam(mpc::floatParam("damping",   "Damping",   0.0f, 100.0f, 50.0f, "%", 0));
        addParam(mpc::floatParam("position",  "Position",  0.0f, 100.0f, 50.0f, "%", 0));
        addParam(mpc::choiceParam("model", "Model",
                 {"Modal", "Sympath", "String", "FM", "SymQnt", "StrRev"}, 0));
        addParam(mpc::choiceParam("poly", "Poly", {"1", "2", "4"}, 1));

        //                  mix   pitch  str  bri  damp pos model poly
        addProgram("Bell",   {100, 48, 40, 50, 50, 50, 0, 1});
        addProgram("Strings",{100, 43, 30, 60, 70, 35, 2, 2});
        addProgram("Gong",   {80,  36, 80, 40, 75, 60, 3, 1});
    }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        (void)sampleRate; (void)maxBlockSize;   // MPC is fixed at 44.1 kHz
        reset();
    }

    void reset() override
    {
        std::memset(reverb_, 0, sizeof(reverb_));
        strummer_.Init(0.01f, rings::kSampleRate / rings::kMaxBlockSize);
        part_.Init(reverb_);
        lastModel_ = -1;
        lastPoly_ = -1;
        inLevel_ = 0.0f;
        mix_ = get(kMix) * 0.01f;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int numFrames = ctx.numFrames;
        if (ctx.numOutputs < 1) return;
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        const float* inL = (ctx.numInputs > 0 && ctx.inputs) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.numInputs > 1 && ctx.inputs) ? ctx.inputs[1] : nullptr;

        const int model = getInt(kModel);
        if (model != lastModel_) { part_.set_model(static_cast<rings::ResonatorModel>(model)); lastModel_ = model; }
        static const int kPolyValues[3] = {1, 2, 4};
        const int poly = kPolyValues[mpc::clamp(getInt(kPolyphony), 0, 2)];
        if (poly != lastPoly_) { part_.set_polyphony(poly); lastPoly_ = poly; }

        rings::Patch patch;
        patch.structure  = get(kStructure)  * 0.01f;
        patch.brightness = get(kBrightness) * 0.01f;
        patch.damping    = get(kDamping)    * 0.01f;
        patch.position   = get(kPosition)   * 0.01f;
        const float note   = get(kPitch);
        const float mixTarget = get(kMix) * 0.01f;

        constexpr float kNoiseGateThreshold = 0.00003f;
        int done = 0;
        while (done < numFrames)
        {
            const int n = std::min<int>(numFrames - done, (int)rings::kMaxBlockSize);
            float dryL[rings::kMaxBlockSize], dryR[rings::kMaxBlockSize];
            for (int i = 0; i < n; ++i)
            {
                // Read all input for this chunk before writing (in-place host).
                dryL[i] = inL ? inL[done + i] : 0.0f;
                dryR[i] = inR ? inR[done + i] : dryL[i];
                const float x = 0.5f * (dryL[i] + dryR[i]);
                const float error = x * x - inLevel_;
                inLevel_ += error * (error > 0.0f ? 0.1f : 0.0001f);
                const float gain = inLevel_ <= kNoiseGateThreshold
                                 ? (1.0f / kNoiseGateThreshold) * inLevel_ : 1.0f;
                in_[i] = gain * x;
            }

            rings::PerformanceState ps;
            ps.strum = false;
            ps.internal_exciter = false;   // audio input is the exciter
            ps.internal_strum = true;      // strum on input onsets
            ps.internal_note = true;       // no V/OCT: pitch from the knob
            ps.tonic = 0.0f;
            ps.note = note;
            ps.fm = 0.0f;
            ps.chord = 0;
            strummer_.Process(in_, n, &ps);
            part_.Process(ps, patch, in_, out_, aux_, n);

            for (int i = 0; i < n; ++i)
            {
                mix_ += 0.002f * (mixTarget - mix_);
                outL[done + i] = dryL[i] + (out_[i] - dryL[i]) * mix_;
                if (outR) outR[done + i] = dryR[i] + (aux_[i] - dryR[i]) * mix_;
            }
            done += n;
        }
    }

    void parameterChanged(int, float) override {}

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "Ringlet";
        info.vendor       = "Kris Jenkins";
        info.uniqueId     = MPC_FOURCC(kUid[0], kUid[1], kUid[2], kUid[3]);
        info.version      = 101;   // 0.1.1
        info.isInstrument = false;
        info.numInputs    = 2;
        info.numOutputs   = 2;
        info.tailSamples  = 44100 * 8;
        return info;
    }

    static constexpr char kUid[5] = "PKfB";

    uint16_t reverb_[32768];
    rings::Part part_;
    rings::Strummer strummer_;
    float in_[rings::kMaxBlockSize];
    float out_[rings::kMaxBlockSize];
    float aux_[rings::kMaxBlockSize];
    float inLevel_ = 0.0f;
    float mix_ = 1.0f;
    int lastModel_ = -1;
    int lastPoly_ = -1;
};

MPC_PLUGIN_ENTRY(Ringlet)
