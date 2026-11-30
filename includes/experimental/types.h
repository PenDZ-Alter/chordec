#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "parser_exp.h"

namespace experimental {

struct CQTResult {
    // [frequency_bin][time_frame]
    std::vector<std::vector<float>> magnitude;

    // Frequency represented by each bin, in Hz.
    std::vector<float> frequencies;

    // Timestamp of each frame, in seconds.
    std::vector<double> frameTimes;

    uint32_t sampleRate = 0;
    uint32_t hopSize = 0;

    std::size_t binsPerOctave = 0;
};

}