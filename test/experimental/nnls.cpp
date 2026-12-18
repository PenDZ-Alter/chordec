#include <cmath>
#include <iostream>

#include "cqt.h"
#include "spectral_whitening.h"
#include "harmonic_processing.h"
#include "parser_exp.h"
#include "nnls.h"

using namespace experimental;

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

    constexpr std::size_t targetBin = 48;
    constexpr std::size_t targetFrame = 10;
    constexpr std::size_t targetNote = 48;

    std::cout << "=== RAW CQT ====\n";
    std::cout << "Frequency: " << cqtResult.frequencies[targetBin] << " Hz\n";

    std::cout << "Magnitude: " << cqtResult.magnitude[targetBin][targetFrame]
              << "\n\n";

    SpectralWhiteningConfig whiteningConfig;
    whiteningConfig.frequencyRadius = 5;
    whiteningConfig.relativeFloor = 0.1f;
    whiteningConfig.maxGain = 10.0f;

    const auto whitenedResult = applySpectralWhitening(cqtResult, whiteningConfig);

    std::cout << "=== WHITENED CQT ====\n";
    std::cout << "Frequency: " << whitenedResult.frequencies[targetBin] << " Hz\n";
    std::cout << "Magnitude: " << whitenedResult.magnitude[targetBin][targetFrame]
              << '\n';

    HarmonicProcessingConfig harmonicConfig;
    harmonicConfig.harmonicCount = 12;
    harmonicConfig.harmonicDecay = 1.0f;

    const auto dictionary = buildHarmonicDictionary(cqtResult, harmonicConfig);

    std::cout << "\n=== HARMONIC DICTIONARY ====\n";
    std::cout << "Dictionary bins: "
              << dictionary.matrix.size() << '\n';

    std::cout << "Dictionary notes: "
              << dictionary.matrix[0].size() << '\n';

    std::cout << "Candidate notes: "
              << dictionary.noteFrequencies.size() << '\n';

    std::cout << "A4 candidate frequency: "
              << dictionary.noteFrequencies[targetBin] << '\n';

    std::cout << "\n=== A4 HARMONIC PROFILE ===\n";

    for (std::size_t bin = 0;
         bin < dictionary.matrix.size();
         ++bin)
    {
        const float weight =
            dictionary.matrix[bin][targetBin];

        if (weight > 0.0001f)
        {
            std::cout << "Frequency: "
                      << dictionary.noteFrequencies[bin]
                      << " Hz | Weight: "
                      << weight << '\n';
        }
    }

    double normSquared = 0.0;

    for (std::size_t bin = 0;
         bin < dictionary.matrix.size();
         ++bin)
    {
        const double weight =
            dictionary.matrix[bin][targetBin];

        normSquared += weight * weight;
    }

    std::cout << "\nA4 L2 Norm: "
              << std::sqrt(normSquared) << '\n';

    NNLSConfig nnlsConfig;
    nnlsConfig.maxIterations = 500;
    nnlsConfig.tolerance = 1e-5f;
    nnlsConfig.regularization = 0.0f;

    // Calculate note activations
    const auto nnlsResult = calculateNNLS(
        cqtResult,
        dictionary,
        nnlsConfig);

    std::cout << "\n=== NNLS ACTIVATION ===\n";

    std::cout << "Note frequency: "
              << nnlsResult.noteFrequencies[targetNote]
              << " Hz\n";

    std::cout << "Activation: "
              << nnlsResult.activations[targetNote][targetFrame]
              << '\n';

    std::cout << "\n=== TOP NOTE ACTIVATIONS ===\n";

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
}
