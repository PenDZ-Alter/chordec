#include "chord_class.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace experimental
{

    namespace
    {

        constexpr std::size_t PITCH_CLASS_COUNT = 12;

        constexpr std::array<const char *, PITCH_CLASS_COUNT> NOTE_NAMES = {
            "C", "C#", "D", "D#", "E", "F",
            "F#", "G", "G#", "A", "A#", "B"};

        struct ChordTemplate
        {
            const char *suffix;
            std::array<int, 3> intervals;
        };

        // Triad templates.
        // Intervals are measured in semitones from the root.
        constexpr std::array<ChordTemplate, 6> CHORD_TEMPLATES = {{
            {"", {0, 4, 7}},     // Major
            {"m", {0, 3, 7}},    // Minor
            {"dim", {0, 3, 6}},  // Diminished
            {"aug", {0, 4, 8}},  // Augmented
            {"sus2", {0, 2, 7}}, // Suspended 2
            {"sus4", {0, 5, 7}}  // Suspended 4
        }};

        struct Candidate
        {
            std::string name;
            float confidence = 0.0f;
        };

        Candidate findBestChord(
            const std::array<float, PITCH_CLASS_COUNT> &chroma)
        {
            double chromaNormSquared = 0.0;

            for (float value : chroma)
                chromaNormSquared += static_cast<double>(value) * value;

            if (chromaNormSquared <= 0.0)
                return {};

            const double chromaNorm = std::sqrt(chromaNormSquared);

            Candidate bestCandidate;

            for (std::size_t root = 0; root < PITCH_CLASS_COUNT; ++root)
            {
                for (const auto &chordTemplate : CHORD_TEMPLATES)
                {
                    double dotProduct = 0.0;
                    double templateNormSquared = 0.0;

                    for (int interval : chordTemplate.intervals)
                    {
                        const std::size_t pitch =
                            (root + interval) % PITCH_CLASS_COUNT;

                        dotProduct += chroma[pitch];
                        templateNormSquared += 1.0;
                    }

                    const double templateNorm =
                        std::sqrt(templateNormSquared);

                    const double similarity =
                        dotProduct / (chromaNorm * templateNorm);

                    const float confidence =
                        static_cast<float>(similarity);

                    if (confidence > bestCandidate.confidence)
                    {
                        bestCandidate.name =
                            std::string(NOTE_NAMES[root]) +
                            chordTemplate.suffix;

                        bestCandidate.confidence = confidence;
                    }
                }
            }

            return bestCandidate;
        }

    } // namespace

    ChordClassificationResult classifyChords(
        const ChromaResult &input,
        const ChordClassificationConfig &config)
    {
        if (input.chroma.size() != PITCH_CLASS_COUNT)
            throw std::invalid_argument(
                "Chroma input must contain exactly 12 pitch classes.");

        if (config.minimumActivePitchClasses == 0 ||
            config.minimumActivePitchClasses > PITCH_CLASS_COUNT)
        {
            throw std::invalid_argument(
                "minimumActivePitchClasses must be between 1 and 12.");
        }

        if (!std::isfinite(config.relativeActivationThreshold) ||
            config.relativeActivationThreshold < 0.0f ||
            config.relativeActivationThreshold > 1.0f)
        {
            throw std::invalid_argument(
                "relativeActivationThreshold must be between 0 and 1.");
        }

        if (!std::isfinite(config.minimumConfidence) ||
            config.minimumConfidence < 0.0f ||
            config.minimumConfidence > 1.0f)
        {
            throw std::invalid_argument(
                "minimumConfidence must be between 0 and 1.");
        }

        if (!std::isfinite(config.minimumEnergy) ||
            config.minimumEnergy < 0.0f)
        {
            throw std::invalid_argument(
                "minimumEnergy must be finite and non-negative.");
        }

        const std::size_t frameCount = input.frameTimes.size();

        // Validate chroma dimensions and values.
        for (const auto &pitchActivation : input.chroma)
        {
            if (pitchActivation.size() != frameCount)
                throw std::invalid_argument(
                    "Chroma rows have inconsistent frame counts.");

            for (float value : pitchActivation)
            {
                if (!std::isfinite(value) || value < 0.0f)
                    throw std::invalid_argument(
                        "Chroma values must be finite and non-negative.");
            }
        }

        // Validate timestamps.
        for (double timestamp : input.frameTimes)
        {
            if (!std::isfinite(timestamp))
                throw std::invalid_argument(
                    "Frame timestamps must be finite.");
        }

        ChordClassificationResult output;
        output.frames.reserve(frameCount);

        for (std::size_t frame = 0; frame < frameCount; ++frame)
        {
            std::array<float, PITCH_CLASS_COUNT> frameChroma{};

            float maxActivation = 0.0f;
            double totalEnergy = 0.0;

            // Collect the 12 pitch-class activations.
            for (std::size_t pitch = 0;
                 pitch < PITCH_CLASS_COUNT;
                 ++pitch)
            {
                const float value = input.chroma[pitch][frame];

                frameChroma[pitch] = value;

                maxActivation = std::max(maxActivation, value);
                totalEnergy += value;
            }

            ChordFrame result;
            result.timestamp = input.frameTimes[frame];

            // Reject silent or very weak frames.
            if (totalEnergy <= config.minimumEnergy ||
                maxActivation <= 0.0f)
            {
                output.frames.push_back(std::move(result));
                continue;
            }

            // Count active pitch classes.
            const float activationThreshold =
                maxActivation * config.relativeActivationThreshold;

            std::size_t activePitchCount = 0;

            // for (float value : frameChroma)
            // {
            //     if (value >= activationThreshold)
            //         ++activePitchCount;
            // }

            for (float value : frameChroma)
            {
                if (value > 0.0f &&
                    value >= activationThreshold)
                {
                    ++activePitchCount;
                }
            }

            if (activePitchCount <
                config.minimumActivePitchClasses)
            {
                output.frames.push_back(std::move(result));
                continue;
            }

            // Find the best matching chord template.
            const Candidate best = findBestChord(frameChroma);

            if (!best.name.empty() && best.confidence >= config.minimumConfidence)
            {
                result.chordName = best.name;
                result.confidence = best.confidence;
            }

            output.frames.push_back(std::move(result));
        }

        return output;
    }

} // namespace experimental
