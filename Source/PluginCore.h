#pragma once

#include "Core.h"
#include "OnePole.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

enum class ParamType {
    Continuous, // Smooth knob / fader (interval = 0.0f)
    Stepped,    // Discrete stepped knob / switch (uses numSteps, e.g., 3 or 4 positions)
    Toggle,     // 2-state On/Off button (0.0f or 1.0f)
    Choice      // Dropdown / selector menu (uses numSteps = number of options)
};

enum ParamID
{
    kGain = 0,
    kNumParams
};

// Basic information for each parameter in our plugin
struct ParamInfo
{
    std::string_view id;     // ParamID from our enum as a string
    std::string_view name;   // Human-readable name for the parameter
    std::string_view unit;   // Unit of measurement for the parameter. EG: "dB, Hz, Radians, Ms"
    ParamType type = ParamType::Continuous; // Type of the parameter
    float minVal = 0.0f;     // Minimum value
    float maxVal = 1.0f;     // Maximum value
    float defaultVal = 0.0f; // Default value
    float skew = 1.0f;       // for juce parameter skew. It's for logarithmic pots.
    int steps = 0;           // Number of steps for stepped parameters
};

// If we manually initialize each new parameter by giving it a Paramid (index) and defaults in this
// table, we can itterate through this array from the outside world and pass on all the information
// a plugin host or interface needs to render our controls and link them to our PluginCore's dsp.
inline constexpr std::array<ParamInfo, kNumParams> kParamInfo{
    {{"output_gain", "Output Gain", "dB", ParamType::Continuous, -24.0f, 12.0f, 0.0f, 1.0f}}};


struct PluginCore
{
    double sampleRate = 44100.0;
    std::array<float, kNumParams> params{};
    dcs::OnePoleBank<kNumParams> paramSmoothers;
    double smoothCoeff = 0.01;

    static constexpr bool isBusLayoutSupported(int inChannels, int outChannels) {
        const int maxCh = static_cast<int>(dcs::kMaxLanes);
        if (outChannels < 1 || outChannels > maxCh)
            return false;

        // Synth mode (0 audio inputs)
        if (inChannels == 0)
            return true;

        if (inChannels < 1 || inChannels > maxCh)
            return false;

        // Effect mode: matching channels (1->1, 2->2, 8->8) or mono->stereo (1->2)
        return (inChannels == outChannels) || (inChannels == 1 && outChannels == 2);
    }

    PluginCore();
    void prepare(double newSampleRate);
    void processBlock(float* const* channels, int numChannels, int numSamples);
};
