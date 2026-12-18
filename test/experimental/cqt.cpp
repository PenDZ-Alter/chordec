#include <cmath>
#include <iostream>

#include "cqt.h"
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

    const auto result = calculateCQT(audio, config);

    constexpr std::size_t targetBin = 48;
    constexpr std::size_t targetFrame = 10;

    std::cout << "Frequency: " << result.frequencies[targetBin] << " Hz\n";

    std::cout << "Magnitude: " << result.magnitude[targetBin][targetFrame]
              << '\n';
}
