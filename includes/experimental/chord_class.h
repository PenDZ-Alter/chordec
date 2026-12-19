#pragma once

#include <cstddef>
#include <string>
#include <vector>
#include <array>

#include "api.h"
#include "types.h"

namespace experimental
{
    inline constexpr std::size_t PITCH_CLASS_COUNT = 12;

    // constexpr std::array<const char *, PITCH_CLASS_COUNT> NOTE_NAMES = {
    //     "C", "C#", "D", "D#", "E", "F",
    //     "F#", "G", "G#", "A", "A#", "B"
    // };
    
    inline constexpr std::array<const char *, PITCH_CLASS_COUNT> NOTE_NAMES = {
        "C", "C#", "D", "Eb", "E", "F",
        "F#", "G", "Ab", "A", "Bb", "B"};

    /**
     * Templates of Chords
     */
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

        // Minimum difference in confidence between the best and second-best chord candidates.
        float minimumConfidenceDifference = 0.05f;
    };

    struct ChordCandidate
    {
        std::string name;
        float confidence = 0.0f;
    };

    struct ChordRanking
    {
        ChordCandidate best;
        ChordCandidate second;
    };

    /**
     * Struct representing a single chord classification frame. This struct holds the classified chord name, confidence score, and timestamp for a specific time frame in the audio signal.
     */
    struct ChordFrame
    {
        std::string chordName = "N/C";
        float confidence = 0.0f;
        double timestamp = 0.0;

        ChordCandidate bestCandidate;
        ChordCandidate secondCandidate;

        float confidenceDifference = 0.0f;
    };

    /**
     * Struct representing the result of chord classification. This struct holds a list of classified chord frames.
     */
    struct ChordClassificationResult
    {
        std::vector<ChordFrame> frames;
    };

    /**
     * Finds the best matching chord template for the given chroma features. The algorithm computes the cosine similarity between the input chroma vector and each chord template, returning the chord candidate with the highest confidence score.
     * @param chroma An array of 12 pitch-class activations representing the chroma features for a single time frame.
     * @return A ChordRanking containing the best and second-best chord candidates. If no suitable chord is found, both candidates will have empty names and zero confidences.
     */
    CHORDEC_API ChordRanking findBestChord(const std::array<float, PITCH_CLASS_COUNT> &chroma);

    /**
     * Classifies chords from the given chroma features. The chord classification algorithm analyzes the energy distribution across the 12 pitch classes for each time frame and identifies the most likely chord based on predefined chord templates.
     * @param input The input ChromaResult containing the extracted chroma features and corresponding frame times for the analyzed audio signal.
     * @param config The configuration parameters for the chord classification, including thresholds for active pitch classes, relative activation, confidence, and energy.
     * @return A ChordClassificationResult containing the classified chord frames for the analyzed audio signal.
     */
    CHORDEC_API ChordClassificationResult classifyChords(
        const ChromaResult &input,
        const ChordClassificationConfig &config);

    /**
     * Classifies chords from the given chroma features. The chord classification algorithm analyzes the energy distribution across the 12 pitch classes for each time frame and identifies the most likely chord based on predefined chord templates.
     * @param input The input ChromaResult containing the extracted chroma features and corresponding frame times for the analyzed audio signal.
     * @param config The configuration parameters for the chord classification, including thresholds for active pitch classes, relative activation, confidence, and energy.
     * @return A ChordClassificationResult containing the classified chord frames for the analyzed audio signal.
     */
    CHORDEC_API ChordClassificationResult classifyChords(
        const ChromaResult &input,
        const ChordClassificationConfig &config);

}
