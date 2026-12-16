
#include "harmonic_processing.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace experimental
{

namespace
{
    void validateInput(
        const CQTResult& input,
        const HarmonicProcessingConfig& config)
    {
        if (input.frequencies.empty())
        {
            throw std::invalid_argument(
                "CQT frequency array is empty.");
        }

        if (input.magnitude.size() != input.frequencies.size())
        {
            throw std::invalid_argument(
                "CQT magnitude and frequency dimensions do not match.");
        }

        if (config.harmonicCount == 0)
        {
            throw std::invalid_argument(
                "Harmonic count must be greater than zero.");
        }

        if (!std::isfinite(config.harmonicDecay) ||
            config.harmonicDecay < 0.0f)
        {
            throw std::invalid_argument(
                "Harmonic decay must be finite and non-negative.");
        }

        // Ensure frequencies are valid and strictly increasing.
        for (std::size_t i = 0; i < input.frequencies.size(); ++i)
        {
            const float frequency = input.frequencies[i];

            if (!std::isfinite(frequency) || frequency <= 0.0f)
            {
                throw std::invalid_argument(
                    "CQT frequencies must be finite and positive.");
            }

            if (i > 0 && frequency <= input.frequencies[i - 1])
            {
                throw std::invalid_argument(
                    "CQT frequencies must be strictly increasing.");
            }
        }
    }

    void addHarmonic(
        std::vector<std::vector<float>>& matrix,
        const std::vector<float>& frequencies,
        std::size_t noteIndex,
        float targetFrequency,
        float weight)
    {
        // Ignore harmonics outside the available CQT range.
        if (targetFrequency < frequencies.front() ||
            targetFrequency > frequencies.back())
        {
            return;
        }

        const auto upper = std::lower_bound(
            frequencies.begin(),
            frequencies.end(),
            targetFrequency
        );

        const std::size_t upperIndex =
            static_cast<std::size_t>(
                upper - frequencies.begin()
            );

        // Exact match or first frequency bin.
        if (upper == frequencies.begin() ||
            *upper == targetFrequency)
        {
            matrix[upperIndex][noteIndex] += weight;
            return;
        }

        const std::size_t lowerIndex = upperIndex - 1;

        const float lowerLog = std::log2(frequencies[lowerIndex]);
        const float upperLog = std::log2(frequencies[upperIndex]);
        const float targetLog = std::log2(targetFrequency);

        const float ratio =
            (targetLog - lowerLog) / (upperLog - lowerLog);

        // Distribute harmonic energy between neighboring bins.
        matrix[lowerIndex][noteIndex] += weight * (1.0f - ratio);
        matrix[upperIndex][noteIndex] += weight * ratio;
    }

    void normalizeColumns(
        std::vector<std::vector<float>>& matrix,
        std::size_t binCount,
        std::size_t noteCount)
    {
        for (std::size_t note = 0; note < noteCount; ++note)
        {
            float normSquared = 0.0f;

            for (std::size_t bin = 0; bin < binCount; ++bin)
            {
                const float value = matrix[bin][note];
                normSquared += value * value;
            }

            const float norm = std::sqrt(normSquared);

            if (norm <= 0.0f)
            {
                continue;
            }

            for (std::size_t bin = 0; bin < binCount; ++bin)
            {
                matrix[bin][note] /= norm;
            }
        }
    }
}

HarmonicDictionary buildHarmonicDictionary(
    const CQTResult& input,
    const HarmonicProcessingConfig& config)
{
    validateInput(input, config);

    const std::size_t binCount = input.frequencies.size();

    // One candidate note for each CQT frequency bin.
    const std::size_t noteCount = binCount;

    HarmonicDictionary output;

    output.matrix.assign(
        binCount,
        std::vector<float>(noteCount, 0.0f)
    );

    output.noteFrequencies = input.frequencies;

    for (std::size_t note = 0; note < noteCount; ++note)
    {
        const float fundamental = input.frequencies[note];

        for (std::size_t h = 1; h <= config.harmonicCount; ++h)
        {
            const float harmonicFrequency =
                fundamental * static_cast<float>(h);

            const float harmonicWeight =
                1.0f / std::pow(
                    static_cast<float>(h),
                    config.harmonicDecay
                );

            addHarmonic(
                output.matrix,
                input.frequencies,
                note,
                harmonicFrequency,
                harmonicWeight
            );
        }
    }

    // Normalize each note's dictionary column.
    normalizeColumns(
        output.matrix,
        binCount,
        noteCount
    );

    return output;
}

}
