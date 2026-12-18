#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "parser_exp.h"

namespace experimental {

/**
 * Struct representing the result of a Constant-Q Transform (CQT) analysis. This struct holds the magnitude spectrum, frequencies, and frame times for the analyzed audio signal, along with additional metadata such as sample rate, hop size, and bins per octave.
 */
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

/**
 * Struct representing the result of a chroma feature extraction. This struct holds the chroma features for each pitch class across time frames, along with the corresponding frame times.
 */
struct ChromaResult
{
    // [pitch_class][time_frame]
    std::vector<std::vector<float>> chroma;

    std::vector<double> frameTimes;
};

}