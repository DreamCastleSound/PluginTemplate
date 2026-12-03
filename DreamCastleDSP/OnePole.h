/*========================================================
A one pole filter. We'll use this same structure for audio filtering, DC blocking, AND parameter
smoothing. As well as synthesizer concepts, like positive and negative slews, attack and release
envelopes, and envelope followers.

Methods are available for processing a single onepole filter where you bring your own state. Or,
methods that use a "frame" (std::span<> over an array of pre-allocated memory) of however many
channels wide for "dynamic runtime componant polyphony" as I call it. It should encourage the
designer to think in multi-channel terms -- ask the CPU to process each channel all at the same time
-- whilst still allowing one to write scaler single sample math.
==========================================================
*/

#pragma once
#include "Core.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <span>

namespace dcs {

// Coefficient Calculators
// targetPct: 0.6321 = 1-tau RC (63.2%), 0.90 = studio 90% settling, 0.99 = 99% settling
inline double coeffFromMs(double timeMs, double sampleRate, double targetPct = 0.6321205588)
{
    if (timeMs <= 0.0 || sampleRate <= 0.0)
        return 1.0;
    const double p = std::clamp(targetPct, 0.001, 0.999999);
    return 1.0 - std::exp(std::log(1.0 - p) / (sampleRate * (timeMs * 0.001)));
}

inline double coeffFromHz(double cutoffHz, double sampleRate)
{
    if (sampleRate <= 0.0)
        return 1.0;
    const double wc = 2.0 * 3.14159265358979323846 * cutoffHz / sampleRate;
    return wc / (1.0 + wc);
}

template <size_t Lanes> struct OnePoleBank
{
    std::array<double, Lanes> z{};

    void reset(double value = 0.0) { z.fill(value); }

    // --- Single-Sample Scalar Math for a lowpass filter ---
    static double tickSample(double& state, double x, double coeff)
    {
        state += coeff * (x - state);
        return state;
    }

    static double tickEnvelopeSample(double& state, double x, double attackCoeff,
                                     double releaseCoeff)
    {
        const double rect = std::abs(x);
        const double c = (rect > state) ? attackCoeff : releaseCoeff;
        state += c * (rect - state);
        return state;
    }

    // Analog RC Envelope Segment (ADSR / AR):
    // Scales virtual target by 1 / targetPct so the RC curve hits `target` right at `timeMs`
    // (e.g., targetPct = 0.25 -> punchy linear feel, 0.90 -> classic curved analog envelope)
    static double tickSegmentSample(double& state, double target, double coeff,
                                    double targetPct = 0.90)
    {
        const double p = std::clamp(targetPct, 0.01, 0.999999);
        const double virtualTarget = state + (target - state) / p;
        state += coeff * (virtualTarget - state);

        if ((virtualTarget >= target && state >= target) ||
            (virtualTarget <= target && state <= target))
        {
            state = target;
        }
        return state;
    }

    // --- Multi-Lane Frame Processors (Component Polyphony: 1..Lanes) ---
    void tickLowpassFrame(Frame sig, double coeff)
    {
        const size_t count = std::min(sig.size(), Lanes);
        for (size_t i = 0; i < count; ++i)
            sig[i] = tickSample(z[i], sig[i], coeff);
    }

    void tickHighpassFrame(Frame sig, double coeff)
    {
        const size_t count = std::min(sig.size(), Lanes);
        for (size_t i = 0; i < count; ++i)
            sig[i] = sig[i] - tickSample(z[i], sig[i], coeff);
    }

    void tickPerLaneFrame(Frame sig, std::span<const double> coeffs)
    {
        const size_t count = std::min({sig.size(), Lanes, coeffs.size()});
        for (size_t i = 0; i < count; ++i)
            sig[i] = tickSample(z[i], sig[i], coeffs[i]);
    }

    void tickEnvelopeFrame(Frame sig, double attackCoeff, double releaseCoeff)
    {
        const size_t count = std::min(sig.size(), Lanes);
        for (size_t i = 0; i < count; ++i)
            sig[i] = tickEnvelopeSample(z[i], sig[i], attackCoeff, releaseCoeff);
    }

    void tickSegmentFrame(Frame sig, double coeff, double targetPct = 0.90)
    {
        const size_t count = std::min(sig.size(), Lanes);
        for (size_t i = 0; i < count; ++i)
            sig[i] = tickSegmentSample(z[i], sig[i], coeff, targetPct);
    }
};

// Default 32-lane alias (zero <> angle brackets needed in normal DSP code, for template luddites!
// (me)) 32 lanes for easy power of 2 vectorizing. Might be a bit wasteful.
using OnePole = OnePoleBank<kMaxLanes>;

} // namespace dcs
