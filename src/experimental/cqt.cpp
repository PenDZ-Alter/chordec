#include "cqt.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <stdexcept>
#include <vector>
#include <limits>

namespace experimental
{

    namespace
    {

        constexpr double PI = 3.14159265358979323846;

        // Calculate the Hann window coefficient.
        double hannWindow(std::size_t index, std::size_t length)
        {
            if (length <= 1)
            {
                return 1.0;
            }

            return 0.5 * (1.0 - std::cos(
                                    2.0 * PI * static_cast<double>(index) /
                                    static_cast<double>(length - 1)));
        }

        // Calculate the number of samples required by a CQT kernel.
        std::size_t calculateKernelLength(
            double frequency,
            double sampleRate,
            double qualityFactor)
        {
            const double length =
                qualityFactor * sampleRate / frequency;

            return std::max<std::size_t>(
                2,
                static_cast<std::size_t>(std::ceil(length)));
        }

        void validateInput(
            const AudioBuffer &audio,
            const CQTConfig &config)
        {
            if (audio.channels == 0)
            {
                throw std::invalid_argument(
                    "CQT: audio channel count cannot be zero.");
            }

            if (audio.frameCount == 0)
            {
                throw std::invalid_argument(
                    "CQT: audio frame count cannot be zero.");
            }

            if (audio.frameCount >
                static_cast<uint64_t>(
                    std::numeric_limits<int64_t>::max()))
            {
                throw std::invalid_argument(
                    "CQT: audio frame count exceeds supported index range.");
            }

            if (audio.frameCount >
                std::numeric_limits<std::size_t>::max() / audio.channels)
            {
                throw std::invalid_argument(
                    "CQT: audio dimensions exceed supported size.");
            }

            const std::size_t expectedSamples =
                static_cast<std::size_t>(audio.frameCount) * audio.channels;

            if (audio.samples.size() != expectedSamples)
            {
                throw std::invalid_argument(
                    "CQT: audio buffer dimensions are inconsistent.");
            }

            if (audio.sampleRate == 0)
            {
                throw std::invalid_argument(
                    "CQT: sample rate cannot be zero.");
            }

            if (audio.samples.empty())
            {
                throw std::invalid_argument(
                    "CQT: audio buffer is empty.");
            }

            if (config.minFrequency <= 0.0f ||
                config.maxFrequency <= config.minFrequency)
            {
                throw std::invalid_argument(
                    "CQT: invalid frequency range.");
            }

            if (config.binsPerOctave == 0)
            {
                throw std::invalid_argument(
                    "CQT: binsPerOctave cannot be zero.");
            }

            if (config.hopSize == 0)
            {
                throw std::invalid_argument(
                    "CQT: hopSize cannot be zero.");
            }

            if (config.maxFrequency >=
                static_cast<float>(audio.sampleRate) / 2.0f)
            {
                throw std::invalid_argument(
                    "CQT: maxFrequency must be below Nyquist frequency.");
            }

            if (!std::isfinite(config.minFrequency) ||
                !std::isfinite(config.maxFrequency) ||
                !std::isfinite(config.tuningCents))
            {
                throw std::invalid_argument(
                    "CQT: configuration contains a non-finite value.");
            }
        }

    } // anonymous namespace

    CQTResult calculateCQT(
        const AudioBuffer &audio,
        const CQTConfig &config)
    {
        validateInput(audio, config);

        const double sampleRate =
            static_cast<double>(audio.sampleRate);

        const double binsPerOctave =
            static_cast<double>(config.binsPerOctave);

        // Q = 1 / (2^(1/B) - 1)
        const double qualityFactor =
            1.0 / (std::pow(2.0, 1.0 / binsPerOctave) - 1.0);

        // Apply tuning correction.
        const double tuningRatio =
            std::pow(2.0, static_cast<double>(config.tuningCents) / 1200.0);

        const double minFrequency =
            static_cast<double>(config.minFrequency) * tuningRatio;

        const double maxFrequency =
            static_cast<double>(config.maxFrequency);

        if (minFrequency >= maxFrequency)
        {
            throw std::invalid_argument(
                "CQT: tuning correction exceeds the frequency range.");
        }

        // Determine the number of logarithmically spaced bins.
        const double binRange =
            binsPerOctave * std::log2(maxFrequency / minFrequency);

        const std::size_t binCount =
            static_cast<std::size_t>(std::floor(binRange)) + 1;

        // Generate frequency and kernel-length information.
        std::vector<double> frequencies(binCount);
        std::vector<std::size_t> kernelLengths(binCount);

        for (std::size_t k = 0; k < binCount; ++k)
        {
            const double frequency =
                minFrequency *
                std::pow(2.0, static_cast<double>(k) / binsPerOctave);

            frequencies[k] = frequency;

            kernelLengths[k] = calculateKernelLength(
                frequency,
                sampleRate,
                qualityFactor);
        }

        // Use centered frames with zero-padding at signal boundaries.
        const std::size_t frameCount =
            static_cast<std::size_t>(
                1 + (audio.frameCount - 1) / config.hopSize);

        CQTResult result;

        result.sampleRate = audio.sampleRate;
        result.hopSize = config.hopSize;
        result.binsPerOctave = config.binsPerOctave;

        result.magnitude.assign(
            binCount,
            std::vector<float>(frameCount, 0.0f));

        result.frequencies.reserve(binCount);
        result.frameTimes.reserve(frameCount);

        for (double frequency : frequencies)
        {
            result.frequencies.push_back(
                static_cast<float>(frequency));
        }

        // Process each time frame.
        for (std::size_t frame = 0; frame < frameCount; ++frame)
        {

            const std::int64_t center =
                static_cast<std::int64_t>(frame) *
                static_cast<std::int64_t>(config.hopSize);

            result.frameTimes.push_back(
                static_cast<double>(center) / sampleRate);

            // Process each frequency bin.
            for (std::size_t bin = 0; bin < binCount; ++bin)
            {

                const double frequency = frequencies[bin];
                const std::size_t kernelLength = kernelLengths[bin];

                const std::int64_t halfLength =
                    static_cast<std::int64_t>(kernelLength / 2);

                // std::complex<double> coefficient(0.0, 0.0);

                double totalMagnitude = 0.0;

                // Process each channel independently.
                for (uint32_t channel = 0;
                     channel < audio.channels;
                     ++channel)
                {
                    std::complex<double> coefficient(0.0, 0.0);
                    double windowSum = 0.0;

                    for (std::size_t n = 0; n < kernelLength; ++n)
                    {
                        const double window =
                            hannWindow(n, kernelLength);

                        const std::int64_t offset =
                            static_cast<std::int64_t>(n) - halfLength;

                        const std::int64_t sampleIndex =
                            center + offset;

                        double sample = 0.0;

                        if (sampleIndex >= 0 &&
                            static_cast<uint64_t>(sampleIndex) < audio.frameCount)
                        {
                            const std::size_t index =
                                static_cast<std::size_t>(sampleIndex) *
                                    audio.channels +
                                channel;

                            sample = audio.samples[index];
                        }

                        const double phase =
                            -2.0 * PI * frequency *
                            static_cast<double>(offset) / sampleRate;

                        const std::complex<double> kernel(
                            std::cos(phase),
                            std::sin(phase));

                        coefficient += sample * window * kernel;
                        windowSum += window;
                    }

                    if (windowSum > 0.0)
                    {
                        totalMagnitude +=
                            2.0 * std::abs(coefficient) / windowSum;
                    }
                }

                const double magnitude =
                    totalMagnitude / audio.channels;

                result.magnitude[bin][frame] =
                    static_cast<float>(magnitude);

                // double windowSum = 0.0;

                // // Evaluate the complex CQT kernel.
                // for (std::size_t n = 0; n < kernelLength; ++n)
                // {

                //     const double window =
                //         hannWindow(n, kernelLength);

                //     const std::int64_t offset =
                //         static_cast<std::int64_t>(n) - halfLength;

                //     const std::int64_t sampleIndex =
                //         center + offset;

                //     double sample = 0.0;

                //     // Zero-padding outside the audio signal.
                //     if (sampleIndex >= 0 &&
                //         sampleIndex <
                //             static_cast<std::int64_t>(audio.samples.size()))
                //     {

                //         sample = static_cast<double>(
                //             audio.samples[static_cast<std::size_t>(sampleIndex)]);
                //     }

                //     const double phase =
                //         -2.0 * PI * frequency *
                //         static_cast<double>(offset) / sampleRate;

                //     const std::complex<double> kernel(
                //         std::cos(phase),
                //         std::sin(phase));

                //     coefficient += sample * window * kernel;

                //     windowSum += window;
                // }

                // // Normalize the magnitude.
                // // Factor 2 compensates for the negative-frequency
                // // component of a real-valued sinusoidal signal.
                // double magnitude = 0.0;

                // if (windowSum > 0.0)
                // {
                //     magnitude =
                //         2.0 * std::abs(coefficient) / windowSum;
                // }

                // result.magnitude[bin][frame] =
                //     static_cast<float>(magnitude);
            }
        }

        return result;
    }

} // namespace experimental
