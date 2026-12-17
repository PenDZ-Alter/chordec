#pragma once

#include <cstddef>
#include <vector>

#include "types.h"
#include "harmonic_processing.h"
#include "api.h"

namespace experimental
{
    /**
     * Configuration for the Non-Negative Least Squares (NNLS) calculation. This struct defines the parameters for the NNLS algorithm, including the maximum number of iterations, tolerance for convergence, and regularization factor.
     */
    struct NNLSConfig
    {
        std::size_t maxIterations = 500;
        float tolerance = 1e-5f;
        float regularization = 0.0f;
    };

    /**
     * Result struct for the Non-Negative Least Squares (NNLS) calculation. This struct holds the output of the NNLS algorithm, including the calculated activations, note frequencies, and frame times.
     */
    struct NNLSResult
    {
        // [note][time_frame]
        std::vector<std::vector<float>> activations;

        std::vector<float> noteFrequencies;
        std::vector<double> frameTimes;

        // [time_frame]
        std::vector<float> residualNorms;
        std::vector<float> objectiveValues;
        std::vector<std::size_t> iterationsUsed;
    };

    /**
     * Result struct for the Non-Negative Least Squares (NNLS) calculation for a single frame. This struct holds the output of the NNLS algorithm for a specific time frame, including the calculated activations, residual norm, objective value, and the number of iterations used.
     */
    struct FrameSolveResult
    {
        std::vector<float> activations;

        float residualNorm = 0.0f;
        float objectiveValue = 0.0f;

        std::size_t iterationsUsed = 0;
    };

    /**
     * Calculates the Non-Negative Least Squares (NNLS) solution for the given input CQT result and harmonic dictionary. The NNLS algorithm finds the best non-negative activations that approximate the input data using the provided dictionary.
     * @param input The input CQT result containing the magnitude spectrum, frequencies, and frame times for the analyzed audio signal.
     * @param dictionary The harmonic dictionary containing the basis functions for the NNLS calculation.
     * @param config The configuration parameters for the NNLS calculation, including maximum iterations, tolerance, and regularization factor.
     * @return An NNLSResult containing the calculated activations, note frequencies, and frame times for the analyzed audio signal.
     */
    CHORDEC_API NNLSResult calculateNNLS(
        const CQTResult &input,
        const HarmonicDictionary &dictionary,
        const NNLSConfig &config);
}
