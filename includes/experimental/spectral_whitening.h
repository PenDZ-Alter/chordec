#pragma once

#include <cstddef>

#include "types.h"
#include "api.h"

namespace experimental
{

    /**
     * Spectral whitening is a technique used to flatten the frequency spectrum of a signal. It can be useful for enhancing certain features in audio analysis, such as pitch detection or timbre analysis. The `SpectralWhiteningConfig` struct defines the parameters for the spectral whitening process, including the frequency radius for smoothing, the relative floor to avoid division by zero, and the maximum gain to limit amplification of certain frequencies.
     * @param frequencyRadius The radius of the frequency bins to consider for smoothing. A larger radius results in more aggressive smoothing.
     * @param relativeFloor A small value added to the magnitude spectrum to prevent division by zero during normalization. This helps to avoid numerical instability in the whitening process.
     * @param maxGain Maximum power factor applied to the whitened spectrum. This parameter limits the amplification of certain frequencies, preventing excessive boosting of low-magnitude components.
     */
    struct SpectralWhiteningConfig
    {
        std::size_t frequencyRadius = 6;
        float relativeFloor = 0.001f;
        float maxGain = 10.0f;
    };

    /**
     * Applies spectral whitening to the input CQT result based on the provided configuration. The function processes each frequency bin and time frame, normalizing the magnitude spectrum to achieve a flatter frequency response. The resulting CQT result contains the whitened magnitude spectrum, along with the original frequency and time information.
     * @param input The input CQT result containing the magnitude spectrum, frequencies, and frame times.
     * @param config The configuration parameters for the spectral whitening process.
     * @return A new CQT result containing the whitened magnitude spectrum, along with the original
     */
    CHORDEC_API CQTResult applySpectralWhitening(
        const CQTResult &input,
        const SpectralWhiteningConfig &config);

}