#include "chord_class.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace experimental;

bool nearlyEqual(float a, float b, float epsilon = 1e-4f)
{
    return std::abs(a - b) < epsilon;
}

// Helper: create a single-frame ChromaResult.
ChromaResult makeChroma(
    const std::vector<std::pair<int, float>>& notes
)
{
    ChromaResult result;

    result.chroma.assign(12, std::vector<float>(1, 0.0f));
    result.frameTimes = {0.0};

    for (const auto& [pitch, activation] : notes)
        result.chroma[pitch][0] = activation;

    return result;
}

// Test 1: C major.
void testCMajor()
{
    ChromaResult input = makeChroma({
        {0, 0.8f}, // C
        {4, 0.8f}, // E
        {7, 0.8f}  // G
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames.size() == 1);
    assert(result.frames[0].chordName == "C");
    assert(result.frames[0].confidence > 0.99f);

    std::cout << "[PASS] C major\n";
}

// Test 2: A minor.
void testAMinor()
{
    ChromaResult input = makeChroma({
        {9, 0.8f},  // A
        {0, 0.8f},  // C
        {4, 0.8f}   // E
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames[0].chordName == "Am");
    assert(result.frames[0].confidence > 0.99f);

    std::cout << "[PASS] A minor\n";
}

// Test 3: Single note should not be classified as a chord.
void testSingleNote()
{
    ChromaResult input = makeChroma({
        {9, 0.8f} // A
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames[0].chordName == "N/C");
    assert(nearlyEqual(result.frames[0].confidence, 0.0f));

    std::cout << "[PASS] Single note rejection\n";
}

// Test 4: Silent frame.
void testSilentFrame()
{
    ChromaResult input = makeChroma({});

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames[0].chordName == "N/C");
    assert(nearlyEqual(result.frames[0].confidence, 0.0f));

    std::cout << "[PASS] Silent frame\n";
}

void ambiguousCGTest()
{
    ChromaResult input = makeChroma({
        {0, 0.8f}, // C
        {7, 0.8f}  // G
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames.size() == 1);

    std::cout << "[Ambiguous C-G]\n";
    std::cout << "Chord: "
              << result.frames[0].chordName << '\n';
    std::cout << "Confidence: "
              << result.frames[0].confidence << '\n';
}

void ambiguousMajorMinorTest()
{
    ChromaResult input = makeChroma({
        {0, 0.8f},  // C
        {3, 0.65f}, // Eb
        {4, 0.65f}, // E
        {7, 0.8f}   // G
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames.size() == 1);

    std::cout << "[Ambiguous C Major-Minor]\n";
    std::cout << "Chord: "
              << result.frames[0].chordName << '\n';
    std::cout << "Confidence: "
              << result.frames[0].confidence << '\n';
}

void ambiguousCEGDTest()
{
    ChromaResult input = makeChroma({
        {0, 0.8f},  // C
        {2, 0.65f}, // D
        {4, 0.8f},  // E
        {7, 0.8f}   // G
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames.size() == 1);

    std::cout << "[Ambiguous C-E-G-D]\n";
    std::cout << "Chord: "
              << result.frames[0].chordName << '\n';
    std::cout << "Confidence: "
              << result.frames[0].confidence << '\n';
}

void additionalTest()
{
    ChromaResult input = makeChroma({
        {0, 0.8f}, // C
        {4, 0.8f}, // E
        {7, 0.8f}, // G
        {9, 0.62f}, // A
        {11, 0.55f} // B
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames.size() == 1);
    assert(result.frames[0].chordName == "C");
    // assert(result.frames[0].confidence > 0.80f);

    std::cout << "[PASS] Additional notes test\n";
}

void noiseActivationTest()
{
    ChromaResult input = makeChroma({
        {0, 0.8f}, // C
        {4, 0.8f}, // E
        {7, 0.8f}, // G
        {8, 0.4f}, // G#
        {9, 0.12f}, // A
        {11, 0.25f} // B
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames.size() == 1);
    assert(result.frames[0].chordName == "C");
    // assert(result.frames[0].confidence > 0.80f);

    std::cout << "[PASS] Noise activation test\n";
}

void missingNotesTest()
{
    ChromaResult input = makeChroma({
        {0, 0.8f}, // C
        {7, 0.8f}, // G
    });

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    // assert(result.frames.size() == 1);
    assert(result.frames[0].chordName == "N/C");
    // assert(result.frames[0].confidence > 0.80f);

    std::cout << "[PASS] Missing notes test\n";
}

// Test 5: Timestamp preservation.
void testTimestamp()
{
    ChromaResult input = makeChroma({
        {0, 0.8f},
        {4, 0.8f},
        {7, 0.8f}
    });

    input.frameTimes[0] = 2.5;

    ChordClassificationConfig config;

    ChordClassificationResult result =
        classifyChords(input, config);

    assert(result.frames[0].timestamp == 2.5);

    std::cout << "[PASS] Timestamp preservation\n";
}

int main()
{
    std::cout << "=== CHORD CLASSIFICATION TEST ===\n";

    testCMajor();
    testAMinor();
    testSingleNote();
    testSilentFrame();
    additionalTest();
    missingNotesTest();
    noiseActivationTest();
    testTimestamp();
    ambiguousCGTest();
    ambiguousCEGDTest();
    ambiguousMajorMinorTest();
    std::cout << "\nAll tests passed!\n";

    return 0;
}
