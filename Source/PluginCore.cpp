#include "PluginCore.h"
#include <algorithm>

PluginCore::PluginCore()
{
    for (int i = 0; i < kNumParams; ++i)
        params[i] = kParamInfo[i].defaultVal;

    paramSmoothers.reset(dcs::dbToLinear(static_cast<double>(params[kGain])));
}

void PluginCore::prepare(double newSampleRate)
{
    sampleRate = newSampleRate;
    smoothCoeff = dcs::coeffFromMs(15.0, sampleRate, 0.90);
    paramSmoothers.reset(dcs::dbToLinear(static_cast<double>(params[kGain])));
}

void PluginCore::processBlock(float* const* channels, int numChannels, int numSamples)
{
    const size_t activeChannels = std::min<size_t>(std::max(numChannels, 0), dcs::kMaxLanes);
    if (activeChannels == 0)
        return;

    // Set up some memory to pack all inputs into something we can process in parallel with SIMD
    // dcs::frame = std::span -- a size variable wrapper over a fixed size array with garanteed
    // alignment.
    // Each frame consists of "lanes" which are all our active channels. This is so we can process 
    // Channels and/or voices in parallel with SIMD later. (if we want) 
    alignas(64) std::array<double, dcs::kMaxLanes> frameStorage{}; 
    dcs::Frame sig(frameStorage.data(), activeChannels);

    std::array<double, kNumParams> paramStorage{};
    dcs::Frame paramFrame(paramStorage.data(), kNumParams);

    for (int s = 0; s < numSamples; ++s)
    {
        // 1. Smooth all parameters in parallel, if implemented. (Default serial) 
        paramStorage[kGain] = dcs::dbToLinear(static_cast<double>(params[kGain]));
        paramSmoothers.tickLowpassFrame(paramFrame, smoothCoeff); 

        // 2. Load active channels (1..32) -> process -> write back
        for (size_t ch = 0; ch < activeChannels; ++ch)
            sig[ch] = static_cast<double>(channels[ch][s]);

        for (size_t ch = 0; ch < activeChannels; ++ch)
            channels[ch][s] = static_cast<float>(sig[ch] * paramStorage[kGain]);
    }
}
