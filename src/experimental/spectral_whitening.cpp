#include "spectral_whitening.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace experimental
{

    namespace
    {

        void validateInput(
            const CQTResult &input,
            const SpectralWhiteningConfig &config)
        {
            const std::size_t binCount = input.magnitude.size();

            if (binCount == 0)
            {
                throw std::invalid_argument(
                    "Spectral Whitening: input contains no frequency bins.");
            }

            if (input.frequencies.size() != binCount)
            {
                throw std::invalid_argument(
                    "Spectral Whitening: frequency count does not match magnitude bins.");
            }

            const std::size_t frameCount =
                input.magnitude.front().size();

            if (frameCount == 0)
            {
                throw std::invalid_argument(
                    "Spectral Whitening: input contains no time frames.");
            }

            if (input.frameTimes.size() != frameCount)
            {
                throw std::invalid_argument(
                    "Spectral Whitening: frame time count does not match magnitude frames.");
            }

            if (config.frequencyRadius == 0)
            {
                throw std::invalid_argument(
                    "Spectral Whitening: frequency radius must be greater than zero.");
            }

            if (!std::isfinite(config.relativeFloor) ||
                config.relativeFloor <= 0.0f ||
                config.relativeFloor > 1.0f)
            {
                throw std::invalid_argument(
                    "Spectral Whitening: relative floor must be in range (0, 1].");
            }

            if (!std::isfinite(config.maxGain) ||
                config.maxGain < 1.0f)
            {
                throw std::invalid_argument(
                    "Spectral Whitening: maximum gain must be at least 1.0.");
            }

            for (std::size_t k = 0; k < binCount; ++k)
            {
                if (!std::isfinite(input.frequencies[k]) ||
                    input.frequencies[k] <= 0.0f)
                {
                    throw std::invalid_argument(
                        "Spectral Whitening: invalid frequency value.");
                }

                if (input.magnitude[k].size() != frameCount)
                {
                    throw std::invalid_argument(
                        "Spectral Whitening: inconsistent magnitude dimensions.");
                }

                for (float value : input.magnitude[k])
                {
                    if (!std::isfinite(value) || value < 0.0f)
                    {
                        throw std::invalid_argument(
                            "Spectral Whitening: magnitude contains invalid values.");
                    }
                }
            }

            for (double time : input.frameTimes)
            {
                if (!std::isfinite(time))
                {
                    throw std::invalid_argument(
                        "Spectral Whitening: invalid frame timestamp.");
                }
            }
        }

    } // namespace

    CQTResult applySpectralWhitening(
        const CQTResult &input,
        const SpectralWhiteningConfig &config)
    {
        validateInput(input, config);

        const std::size_t binCount = input.magnitude.size();
        const std::size_t frameCount = input.magnitude.front().size();

        // Preserve the original CQT metadata.
        CQTResult output = input;

        // Prepare the output magnitude matrix.
        output.magnitude.assign(
            binCount,
            std::vector<float>(frameCount, 0.0f));

        // Process each time frame independently.
        for (std::size_t t = 0; t < frameCount; ++t)
        {
            double maxMagnitude = 0.0;

            // Find the maximum magnitude in this frame.
            for (std::size_t k = 0; k < binCount; ++k)
            {
                maxMagnitude = std::max(
                    maxMagnitude,
                    static_cast<double>(input.magnitude[k][t]));
            }

            // Skip silent frames.
            if (maxMagnitude == 0.0)
            {
                continue;
            }

            // Relative floor based on the frame's maximum magnitude.
            const double floorValue =
                maxMagnitude * config.relativeFloor;

            // Process each frequency bin.
            for (std::size_t k = 0; k < binCount; ++k)
            {
                // Determine the local frequency neighborhood.
                const std::size_t start =
                    (k > config.frequencyRadius)
                        ? k - config.frequencyRadius
                        : 0;

                const std::size_t end =
                    k + std::min(
                            config.frequencyRadius,
                            binCount - 1 - k);

                // Estimate the local spectral envelope.
                double envelopeSum = 0.0;

                for (std::size_t j = start; j <= end; ++j)
                {
                    envelopeSum += input.magnitude[j][t];
                }

                const std::size_t neighborhoodSize =
                    end - start + 1;

                const double localEnvelope =
                    envelopeSum / neighborhoodSize;

                // Prevent division by very small values.
                const double safeEnvelope =
                    std::max(localEnvelope, floorValue);

                // Calculate and limit the whitening gain.
                const double gain = std::min(
                    1.0 / safeEnvelope,
                    static_cast<double>(config.maxGain));

                // Apply whitening.
                const double whitenedMagnitude =
                    static_cast<double>(input.magnitude[k][t]) * gain;

                if (!std::isfinite(whitenedMagnitude) ||
                    whitenedMagnitude >
                        std::numeric_limits<float>::max())
                {
                    throw std::overflow_error(
                        "Spectral Whitening: output magnitude overflow.");
                }

                output.magnitude[k][t] =
                    static_cast<float>(whitenedMagnitude);
            }
        }

        return output;
    }

} // namespace experimental
