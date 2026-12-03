#pragma once

#include <array>
#include <cmath> 
#include <algorithm>
#include <cstddef>
#include <span>

namespace dcs {
//Max synth voices or concurrent channels a plugin can process.     
inline constexpr size_t kMaxLanes = 32; 

// Component Polyphony:
// A Frame is a lightweight, zero-copy view (std::span) over 1..32 active lanes
// at a single instant in time—whether those lanes are audio channels (mono/stereo/surround),
// polyphonic synth voices, or parallel parameter smoothers.
using Frame = std::span<double>;

inline double dbToLinear(double db) {
    return std::pow(10.0, db * 0.05);
}

inline double linearToDb(double linear) {
    return 20.0 * std::log10(linear);
}

} // namespace dcs