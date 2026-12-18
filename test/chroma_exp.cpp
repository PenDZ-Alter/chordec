
#include "chroma.h"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace experimental;

bool nearlyEqual(float a, float b, float epsilon = 1e-4f)
{
    return std::abs(a - b) < epsilon;
}

// Test 1: Single note A4.
void testSingleNote()
{
    NNLSResult nnls;

    nnls.noteFrequencies = {440.0f};
    nnls.frameTimes = {0.0};
    nnls.activations = {
        {0.8f}
    };

    ChromaConfig config;
    config.normalizeFrames = false;

    ChromaResult result = extractChroma(nnls, config);

    assert(result.chroma.size() == 12);
    assert(result.chroma[9].size() == 1);

    assert(nearlyEqual(result.chroma[9][0], 0.8f));

    for (int pitch = 0; pitch < 12; ++pitch)
    {
        if (pitch == 9)
            continue;

        assert(nearlyEqual(result.chroma[pitch][0], 0.0f));
    }

    std::cout << "[PASS] Single note A4\n";
}

// Test 2: C major chord (C4 + E4 + G4).
void testCMajorChord()
{
    NNLSResult nnls;

    nnls.noteFrequencies = {
        261.6256f, // C4
        329.6276f, // E4
        391.9954f  // G4
    };

    nnls.frameTimes = {0.0};

    nnls.activations = {
        {0.5f}, // C
        {0.7f}, // E
        {0.9f}  // G
    };

    ChromaConfig config;
    config.normalizeFrames = false;

    ChromaResult result = extractChroma(nnls, config);

    assert(nearlyEqual(result.chroma[0][0], 0.5f));
    assert(nearlyEqual(result.chroma[4][0], 0.7f));
    assert(nearlyEqual(result.chroma[7][0], 0.9f));

    std::cout << "[PASS] C major chord\n";
}

// Test 3: Normalization and silent frames.
void testNormalization()
{
    NNLSResult nnls;

    nnls.noteFrequencies = {
        261.6256f, // C4
        329.6276f, // E4
        391.9954f  // G4
    };

    nnls.frameTimes = {
        0.0,
        0.1
    };

    nnls.activations = {
        {0.5f, 0.0f},
        {0.7f, 0.0f},
        {0.9f, 0.0f}
    };

    ChromaConfig config;
    config.normalizeFrames = true;

    ChromaResult result = extractChroma(nnls, config);

    // Total normalized activation should be approximately 1.
    float total = 0.0f;

    for (int pitch = 0; pitch < 12; ++pitch)
        total += result.chroma[pitch][0];

    assert(nearlyEqual(total, 1.0f));

    // C = 0.5 / 2.1
    assert(nearlyEqual(result.chroma[0][0], 0.5f / 2.1f));

    // E = 0.7 / 2.1
    assert(nearlyEqual(result.chroma[4][0], 0.7f / 2.1f));

    // G = 0.9 / 2.1
    assert(nearlyEqual(result.chroma[7][0], 0.9f / 2.1f));

    // Second frame is silent, so all values must remain zero.
    for (int pitch = 0; pitch < 12; ++pitch)
        assert(nearlyEqual(result.chroma[pitch][1], 0.0f));

    std::cout << "[PASS] Normalization and silent frame\n";
}

int main()
{
    std::cout << "=== CHROMA EXTRACTION TEST ===\n";

    testSingleNote();
    testCMajorChord();
    testNormalization();

    std::cout << "\nAll tests passed!\n";

    return 0;
}
