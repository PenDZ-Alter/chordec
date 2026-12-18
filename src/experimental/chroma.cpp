#include "chroma.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace experimental
{

namespace
{
    constexpr float A4_FREQUENCY = 440.0f;
    constexpr int PITCH_CLASS_COUNT = 12;

    int frequencyToPitchClass(float frequency)
    {
        const float midiNote = 69.0f +
            12.0f * std::log2(frequency / A4_FREQUENCY);

        const int midi = static_cast<int>(std::round(midiNote));

        // Handle negative modulo safely.
        return ((midi % PITCH_CLASS_COUNT) + PITCH_CLASS_COUNT)
            % PITCH_CLASS_COUNT;
    }
}

ChromaResult extractChroma(
    const NNLSResult& input,
    const ChromaConfig& config
)
{
    const std::size_t noteCount = input.activations.size();

    if (noteCount == 0)
        throw std::invalid_argument("NNLS activations are empty.");

    if (input.noteFrequencies.size() != noteCount)
        throw std::invalid_argument(
            "NNLS activation and frequency dimensions do not match."
        );

    const std::size_t frameCount = input.frameTimes.size();

    // Validate activation dimensions and values.
    for (const auto& noteActivation : input.activations)
    {
        if (noteActivation.size() != frameCount)
            throw std::invalid_argument(
                "NNLS activation rows have inconsistent frame counts."
            );

        for (float value : noteActivation)
        {
            if (!std::isfinite(value) || value < 0.0f)
                throw std::invalid_argument(
                    "NNLS activations must be finite and non-negative."
                );
        }
    }

    // Validate note frequencies.
    for (float frequency : input.noteFrequencies)
    {
        if (!std::isfinite(frequency) || frequency <= 0.0f)
            throw std::invalid_argument(
                "Note frequencies must be finite and positive."
            );
    }

    // Validate timestamps.
    for (double time : input.frameTimes)
    {
        if (!std::isfinite(time))
            throw std::invalid_argument(
                "Frame timestamps must be finite."
            );
    }

    ChromaResult output;

    output.chroma.assign(
        PITCH_CLASS_COUNT,
        std::vector<float>(frameCount, 0.0f)
    );

    output.frameTimes = input.frameTimes;

    // Fold note activations into 12 pitch classes.
    for (std::size_t note = 0; note < noteCount; ++note)
    {
        const int pitchClass = frequencyToPitchClass(
            input.noteFrequencies[note]
        );

        for (std::size_t frame = 0; frame < frameCount; ++frame)
        {
            output.chroma[pitchClass][frame] +=
                input.activations[note][frame];
        }
    }

    // Optional per-frame normalization.
    if (config.normalizeFrames)
    {
        for (std::size_t frame = 0; frame < frameCount; ++frame)
        {
            float total = 0.0f;

            for (int pitch = 0; pitch < PITCH_CLASS_COUNT; ++pitch)
                total += output.chroma[pitch][frame];

            // Keep silent frames as zero.
            if (total <= 0.0f)
                continue;

            for (int pitch = 0; pitch < PITCH_CLASS_COUNT; ++pitch)
                output.chroma[pitch][frame] /= total;
        }
    }

    return output;
}

}
