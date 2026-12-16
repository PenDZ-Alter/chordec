#pragma once

#include "types.h"
#include "parser_exp.h"

namespace experimental {

/**
 * Configuration for the Constant-Q Transform (CQT) calculation. This struct defines the parameters for the CQT, including the minimum and maximum frequencies to analyze, the number of bins per octave, the hop size between frames, and any tuning correction in cents.
 */
struct CQTConfig {
    float minFrequency = 27.5f;
    float maxFrequency = 4186.0f;

    std::size_t binsPerOctave = 12;

    uint32_t hopSize = 512;

    // Tuning correction in cents. Positive values shift the frequency range upwards, while negative values shift it downwards.
    float tuningCents = 0.0f; // Default is 440 Hz standard tuning
};

/**
 * Calculates the Constant-Q Transform (CQT) of the given audio buffer based on the specified configuration. The CQT provides a time-frequency representation of the audio signal, where frequency bins are logarithmically spaced, making it suitable for musical analysis.
 * @param audio The input audio buffer containing the audio samples and metadata.
 * @param config The configuration parameters for the CQT calculation, including frequency range, bins per octave, hop size, and tuning correction.
 * @return A CQTResult containing the magnitude spectrum, frequencies, and frame times for the analyzed audio signal.
 */
CHORDEC_API CQTResult calculateCQT(
    const AudioBuffer& audio,
    const CQTConfig& config
);

}