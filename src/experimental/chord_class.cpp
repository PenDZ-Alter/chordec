#include "chord_class.h"

#include <iostream>
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace experimental
{
    // ChordCandidate findBestChord(
    //     const std::array<float, PITCH_CLASS_COUNT> &chroma)
    // {
    //     double chromaNormSquared = 0.0;

    //     for (float value : chroma)
    //         chromaNormSquared += static_cast<double>(value) * value;

    //     if (chromaNormSquared <= 0.0)
    //         return {};

    //     const double chromaNorm = std::sqrt(chromaNormSquared);

    //     ChordCandidate bestCandidate;

    //     for (std::size_t root = 0; root < PITCH_CLASS_COUNT; ++root)
    //     {
    //         for (const auto &chordTemplate : CHORD_TEMPLATES)
    //         {
    //             double dotProduct = 0.0;
    //             double templateNormSquared = 0.0;

    //             for (int interval : chordTemplate.intervals)
    //             {
    //                 const std::size_t pitch =
    //                     (root + interval) % PITCH_CLASS_COUNT;

    //                 dotProduct += chroma[pitch];
    //                 templateNormSquared += 1.0;
    //             }

    //             const double templateNorm =
    //                 std::sqrt(templateNormSquared);

    //             const double similarity =
    //                 dotProduct / (chromaNorm * templateNorm);

    //             const float confidence =
    //                 static_cast<float>(similarity);

    //             if (confidence > bestCandidate.confidence)
    //             {
    //                 bestCandidate.name =
    //                     std::string(NOTE_NAMES[root]) +
    //                     chordTemplate.suffix;

    //                 bestCandidate.confidence = confidence;
    //             }
    //         }
    //     }

    //     return bestCandidate;
    // }

    ChordRanking findBestChord(
        const std::array<float, PITCH_CLASS_COUNT> &chroma)
    {
        double chromaNormSquared = 0.0;

        for (float value : chroma)
            chromaNormSquared += static_cast<double>(value) * value;

        if (chromaNormSquared <= 0.0)
            return {};

        const double chromaNorm = std::sqrt(chromaNormSquared);

        ChordRanking ranking;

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

                ChordCandidate candidate;

                candidate.name =
                    std::string(NOTE_NAMES[root]) +
                    chordTemplate.suffix;

                candidate.confidence = confidence;

                // Kandidat terbaik baru ditemukan.
                if (confidence > ranking.best.confidence)
                {
                    ranking.second = ranking.best;
                    ranking.best = candidate;
                }
                // Kandidat terbaik kedua.
                else if (confidence > ranking.second.confidence)
                {
                    ranking.second = candidate;
                }
            }
        }

        return ranking;
    }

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

        if (!std::isfinite(config.minimumConfidenceDifference) ||
            config.minimumConfidenceDifference < 0.0f ||
            config.minimumConfidenceDifference > 1.0f)
        {
            throw std::invalid_argument(
                "minimumConfidenceDifference must be between 0 and 1.");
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

            // Find the best matching chord templates.
            const ChordRanking rank = findBestChord(frameChroma);

            std::cout << "Best: "
                      << rank.best.name
                      << " (" << rank.best.confidence << ")\n";

            std::cout << "Second: "
                      << rank.second.name
                      << " (" << rank.second.confidence << ")\n";

            std::cout << "Difference: "
                      << rank.best.confidence - rank.second.confidence
                      << "\n";

            // Preserve candidate information for analysis.
            result.bestCandidate = rank.best;
            result.secondCandidate = rank.second;

            result.confidenceDifference =
                rank.best.confidence - rank.second.confidence;

            // Check classification confidence and ambiguity.
            if (!rank.best.name.empty() &&
                rank.best.confidence >= config.minimumConfidence &&
                result.confidenceDifference >= config.minimumConfidenceDifference)
            {
                result.chordName = rank.best.name;
                result.confidence = rank.best.confidence;
            }

            output.frames.push_back(std::move(result));
        }

        return output;
    }

} // namespace experimental
