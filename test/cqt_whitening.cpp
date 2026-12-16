#include <cmath>
#include <iostream>

#include "cqt.h"
#include "spectral_whitening.h"
#include "parser_exp.h"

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

    constexpr std::size_t radius = 5;

    double envelopeSum = 0.0;

    const std::size_t start =
        targetBin > radius ? targetBin - radius : 0;

    const std::size_t end =
        targetBin + std::min(
                        radius,
                        cqtResult.magnitude.size() - 1 - targetBin);

    std::cout << "\n=== LOCAL ENVELOPE DEBUG ===\n";

    for (std::size_t k = start; k <= end; ++k)
    {
        const double magnitude =
            cqtResult.magnitude[k][targetFrame];

        envelopeSum += magnitude;

        std::cout
            << "Bin " << k
            << " | " << cqtResult.frequencies[k] << " Hz"
            << " | Magnitude: " << magnitude
            << '\n';
    }

    const double envelope =
        envelopeSum / (end - start + 1);

    std::cout << "\nLocal Envelope: " << envelope << '\n';
}
