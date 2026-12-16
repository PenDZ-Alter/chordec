#pragma once

#include "types.h"
#include "api.h"

#include <cstddef>
#include <vector>

namespace experimental
{
    /**
     * Harmonic dictionary is a matrix that represents the harmonic structure of musical notes in the frequency domain. Each row corresponds to a frequency bin, and each column corresponds to a musical note. The values in the matrix represent the amplitude of each harmonic for each note.
     */
    struct HarmonicDictionary
    {
        // [frequency_bin][note]
        std::vector<std::vector<float>> matrix;

        // Fundamental frequency for each note.
        std::vector<float> noteFrequencies;
    };

    /**
     * Configuration for harmonic processing, including the number of harmonics to consider and the decay factor for harmonic amplitudes.
     */
    struct HarmonicProcessingConfig
    {
        std::size_t harmonicCount = 12;
        float harmonicDecay = 1.0f;
    };

    /**
     * Builds a harmonic dictionary from the given CQT result and configuration. The resulting dictionary captures the harmonic structure of musical notes based on the input frequency data.
     * @param input The CQT result containing frequency bins and magnitudes.
     * @param config The configuration for harmonic processing, specifying the number of harmonics and decay factor.
     * @return A HarmonicDictionary representing the harmonic structure of musical notes.
     */
    CHORDEC_API HarmonicDictionary buildHarmonicDictionary(
        const CQTResult& input,
        const HarmonicProcessingConfig& config
    );
}
