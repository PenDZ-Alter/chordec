#pragma once

#include "nnls.h"
#include "types.h"
#include "api.h"

namespace experimental
{

/**
 * Configuration for the chroma feature extraction. This struct defines the parameters for the chroma calculation, including whether to normalize the frames.
 */
struct ChromaConfig
{
    bool normalizeFrames = false;
};

/**
 * Calculates the chroma features from the given NNLS result. The chroma features represent the energy distribution across the 12 pitch classes for each time frame, providing a compact representation of the harmonic content of the audio signal.
 * @param input The input NNLS result containing the calculated activations, note frequencies, and frame times for the analyzed audio signal.
 * @param config The configuration parameters for the chroma feature extraction, including whether to normalize the frames.
 * @return A ChromaResult containing the extracted chroma features and corresponding frame times for the analyzed audio signal.
 */
CHORDEC_API ChromaResult extractChroma(
    const NNLSResult& input,
    const ChromaConfig& config
);

}