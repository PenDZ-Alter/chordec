#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "api.h"
#include "types.h"

namespace experimental
{

/**
 * Configuration for chord classification. This struct defines the parameters for the chord classification algorithm, including thresholds for active pitch classes, relative activation, confidence, and energy.
 */
struct ChordClassificationConfig
{
    // Minimum number of active pitch classes in a frame.
    std::size_t minimumActivePitchClasses = 2;

    // A pitch class is considered active if:
    // activation >= maxActivation * relativeActivationThreshold
    float relativeActivationThreshold = 0.15f;

    // Minimum cosine similarity required to accept a chord.
    float minimumConfidence = 0.35f;

    // Minimum total chroma energy required to classify a frame.
    float minimumEnergy = 1e-8f;
};

/**
 * Struct representing a single chord classification frame. This struct holds the classified chord name, confidence score, and timestamp for a specific time frame in the audio signal.
 */
struct ChordFrame
{
    std::string chordName = "N/C";
    float confidence = 0.0f;
    double timestamp = 0.0;
};

/**
 * Struct representing the result of chord classification. This struct holds a list of classified chord frames.
 */
struct ChordClassificationResult
{
    std::vector<ChordFrame> frames;
};

/**
 * Classifies chords from the given chroma features. The chord classification algorithm analyzes the energy distribution across the 12 pitch classes for each time frame and identifies the most likely chord based on predefined chord templates.
 * @param input The input ChromaResult containing the extracted chroma features and corresponding frame times for the analyzed audio signal.
 * @param config The configuration parameters for the chord classification, including thresholds for active pitch classes, relative activation, confidence, and energy.
 * @return A ChordClassificationResult containing the classified chord frames for the analyzed audio signal.
 */
CHORDEC_API ChordClassificationResult classifyChords(
    const ChromaResult& input,
    const ChordClassificationConfig& config
);

}
