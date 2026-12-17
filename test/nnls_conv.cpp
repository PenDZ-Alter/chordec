#include <cmath>
#include <iostream>
#include <string>

#include "cqt.h"
#include "spectral_whitening.h"
#include "harmonic_processing.h"
#include "parser_exp.h"
#include "nnls.h"

using namespace experimental;

constexpr std::size_t targetBin = 48;
constexpr std::size_t targetFrame = 10;
constexpr std::size_t targetNote = 48;

void nnlsTest(CQTResult cqtResult, HarmonicDictionary dictionary, NNLSConfig &nnlsConfig, const std::string &testName)
{
    // Calculate note activations
    const auto nnlsResult = calculateNNLS(
        cqtResult,
        dictionary,
        nnlsConfig);

    std::cout << "\n=== NNLS ACTIVATION (" << testName << ") ===\n";

    std::cout << "Note frequency: "
              << nnlsResult.noteFrequencies[targetNote]
              << " Hz\n";

    std::cout << "Activation: "
              << nnlsResult.activations[targetNote][targetFrame]
              << '\n';

    std::cout << "\n=== TOP NOTE ACTIVATIONS (" << testName << ") ===\n";

    for (std::size_t note = 0;
         note < nnlsResult.noteFrequencies.size();
         ++note)
    {
        const float activation =
            nnlsResult.activations[note][targetFrame];

        if (activation > 0.001f)
        {
            std::cout << nnlsResult.noteFrequencies[note]
                      << " Hz | "
                      << activation << '\n';
        }
    }

    std::cout << "\n=== NNLS DIAGNOSTICS ===\n";

    std::cout << "Residual norm: "
              << nnlsResult.residualNorms[targetFrame]
              << '\n';

    std::cout << "Objective value: "
              << nnlsResult.objectiveValues[targetFrame]
              << '\n';

    std::cout << "Iterations used: "
              << nnlsResult.iterationsUsed[targetFrame]
              << '\n';
}

int main()
{
    AudioBuffer audio;

    audio.sampleRate = 48000;
    audio.channels = 1;
    audio.frameCount = 48000;
    audio.samples.resize(audio.frameCount);

    constexpr double PI = 3.14159265358979323846;

    for (std::size_t i = 0; i < audio.frameCount; ++i)
    {
        audio.samples[i] =
            std::sin(2.0 * PI * 440.0 * static_cast<double>(i) / audio.sampleRate);
    }

    CQTConfig config;

    const auto cqtResult = calculateCQT(audio, config);

    SpectralWhiteningConfig whiteningConfig;
    whiteningConfig.frequencyRadius = 5;
    whiteningConfig.relativeFloor = 0.1f;
    whiteningConfig.maxGain = 10.0f;

    const auto whitenedResult = applySpectralWhitening(cqtResult, whiteningConfig);

    HarmonicProcessingConfig harmonicConfig;
    harmonicConfig.harmonicCount = 12;
    harmonicConfig.harmonicDecay = 1.0f;

    const auto dictionary = buildHarmonicDictionary(cqtResult, harmonicConfig);

    double normSquared = 0.0;

    for (std::size_t bin = 0;
         bin < dictionary.matrix.size();
         ++bin)
    {
        const double weight =
            dictionary.matrix[bin][targetBin];

        normSquared += weight * weight;
    }

    NNLSConfig nnlsBaseline;
    nnlsBaseline.maxIterations = 500;
    nnlsBaseline.tolerance = 1e-5f;
    nnlsBaseline.regularization = 0.0f;

    nnlsTest(cqtResult, dictionary, nnlsBaseline, "Test A: Baseline");

    NNLSConfig nnlsTest1;
    nnlsTest1.maxIterations = 5000;
    nnlsTest1.tolerance = 1e-5f;
    nnlsTest1.regularization = 0.01f;

    nnlsTest(cqtResult, dictionary, nnlsTest1, "Test B: Baseline + 0.01 Regularization");

    NNLSConfig nnlsTest4;
    nnlsTest4.maxIterations = 500;
    nnlsTest4.tolerance = 1e-5f;
    nnlsTest4.regularization = 0.05f;

    nnlsTest(cqtResult, dictionary, nnlsTest4, "Test C: Baseline + 0.05 Regularization");
}
