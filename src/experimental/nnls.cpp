
#include "nnls.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace experimental
{

    namespace
    {
        using Matrix = std::vector<std::vector<float>>;

        void validateInput(
            const CQTResult &input,
            const HarmonicDictionary &dictionary,
            const NNLSConfig &config)
        {
            const std::size_t binCount = input.magnitude.size();

            if (binCount == 0)
            {
                throw std::invalid_argument(
                    "CQT magnitude is empty.");
            }

            if (input.frequencies.size() != binCount)
            {
                throw std::invalid_argument(
                    "CQT frequency and magnitude dimensions do not match.");
            }

            const std::size_t frameCount =
                input.magnitude.front().size();

            if (frameCount == 0)
            {
                throw std::invalid_argument(
                    "CQT contains no frames.");
            }

            if (input.frameTimes.size() != frameCount)
            {
                throw std::invalid_argument(
                    "CQT frame times and magnitude dimensions do not match.");
            }

            if (dictionary.matrix.size() != binCount)
            {
                throw std::invalid_argument(
                    "Dictionary and CQT frequency dimensions do not match.");
            }

            const std::size_t noteCount =
                dictionary.noteFrequencies.size();

            if (noteCount == 0)
            {
                throw std::invalid_argument(
                    "Dictionary contains no candidate notes.");
            }

            for (const auto &row : dictionary.matrix)
            {
                if (row.size() != noteCount)
                {
                    throw std::invalid_argument(
                        "Dictionary matrix is not rectangular.");
                }
            }

            if (config.maxIterations == 0)
            {
                throw std::invalid_argument(
                    "Maximum iterations must be greater than zero.");
            }

            if (!std::isfinite(config.tolerance) ||
                config.tolerance <= 0.0f)
            {
                throw std::invalid_argument(
                    "Tolerance must be finite and positive.");
            }

            if (!std::isfinite(config.regularization) ||
                config.regularization < 0.0f)
            {
                throw std::invalid_argument(
                    "Regularization must be finite and non-negative.");
            }

            for (const auto &row : input.magnitude)
            {
                if (row.size() != frameCount)
                {
                    throw std::invalid_argument(
                        "CQT magnitude matrix is not rectangular.");
                }

                for (float value : row)
                {
                    if (!std::isfinite(value) || value < 0.0f)
                    {
                        throw std::invalid_argument(
                            "CQT magnitudes must be finite and non-negative.");
                    }
                }
            }

            for (const auto &row : dictionary.matrix)
            {
                for (float value : row)
                {
                    if (!std::isfinite(value) || value < 0.0f)
                    {
                        throw std::invalid_argument(
                            "Dictionary values must be finite and non-negative.");
                    }
                }
            }

            for (float frequency : dictionary.noteFrequencies)
            {
                if (!std::isfinite(frequency) || frequency <= 0.0f)
                {
                    throw std::invalid_argument(
                        "Candidate note frequencies must be finite and positive.");
                }
            }

            for (double time : input.frameTimes)
            {
                if (!std::isfinite(time))
                {
                    throw std::invalid_argument(
                        "Frame timestamps must be finite.");
                }
            }
        }

        Matrix calculateGramMatrix(
            const Matrix &dictionary,
            std::size_t binCount,
            std::size_t noteCount)
        {
            Matrix gram(
                noteCount,
                std::vector<float>(noteCount, 0.0f));

            for (std::size_t i = 0; i < noteCount; ++i)
            {
                for (std::size_t j = i; j < noteCount; ++j)
                {
                    double sum = 0.0;

                    for (std::size_t bin = 0;
                         bin < binCount;
                         ++bin)
                    {
                        sum +=
                            static_cast<double>(dictionary[bin][i]) *
                            dictionary[bin][j];
                    }

                    if (!std::isfinite(sum) ||
                        sum > std::numeric_limits<float>::max())
                    {
                        throw std::overflow_error(
                            "Gram matrix calculation overflowed.");
                    }

                    const float value = static_cast<float>(sum);

                    gram[i][j] = value;
                    gram[j][i] = value;
                }
            }

            return gram;
        }

        float calculateStepSize(
            const Matrix &gram,
            std::size_t noteCount)
        {
            // Gershgorin upper bound for the largest eigenvalue.
            double lipschitz = 0.0;

            for (std::size_t i = 0; i < noteCount; ++i)
            {
                double rowSum = 0.0;

                for (std::size_t j = 0; j < noteCount; ++j)
                {
                    rowSum += std::abs(
                        static_cast<double>(gram[i][j]));
                }

                lipschitz = std::max(lipschitz, rowSum);
            }

            // A zero dictionary has no meaningful gradient.
            if (lipschitz <= 0.0)
            {
                return 0.0f;
            }

            const double stepSize = 1.0 / lipschitz;

            return static_cast<float>(stepSize);
        }

        std::vector<float> calculateProjection(
            const Matrix &dictionary,
            const std::vector<float> &target,
            std::size_t binCount,
            std::size_t noteCount)
        {
            std::vector<float> projection(noteCount, 0.0f);

            for (std::size_t note = 0; note < noteCount; ++note)
            {
                double sum = 0.0;

                for (std::size_t bin = 0; bin < binCount; ++bin)
                {
                    sum +=
                        static_cast<double>(dictionary[bin][note]) *
                        target[bin];
                }

                if (!std::isfinite(sum) ||
                    sum > std::numeric_limits<float>::max())
                {
                    throw std::overflow_error(
                        "NNLS projection calculation overflowed.");
                }

                projection[note] = static_cast<float>(sum);
            }

            return projection;
        }

        FrameSolveResult solveFrame(
            const Matrix &gram,
            const std::vector<float> &projection,
            const std::vector<float> &target,
            const Matrix &dictionary,
            const NNLSConfig &config,
            float stepSize)
        {
            const std::size_t noteCount = projection.size();

            std::vector<float> activations(
                noteCount,
                0.0f);

            if (stepSize <= 0.0f)
            {
                return FrameSolveResult{
                    std::move(activations),
                    0.0f,
                    0.0f,
                    0};
            }

            std::vector<float> nextActivations(noteCount, 0.0f);

            std::size_t iterationsUsed = 0;

            for (std::size_t iteration = 0;
                 iteration < config.maxIterations;
                 ++iteration)
            {
                double changeSquared = 0.0;
                double activationSquared = 0.0;

                for (std::size_t i = 0; i < noteCount; ++i)
                {
                    double gradient = -projection[i];

                    for (std::size_t j = 0; j < noteCount; ++j)
                    {
                        gradient +=
                            static_cast<double>(gram[i][j]) *
                            activations[j];
                    }

                    // L1 regularization.
                    gradient += config.regularization;

                    const double updated =
                        static_cast<double>(activations[i]) -
                        stepSize * gradient;

                    const float value = static_cast<float>(
                        std::max(0.0, updated));

                    if (!std::isfinite(value))
                    {
                        throw std::overflow_error(
                            "NNLS activation became non-finite.");
                    }

                    nextActivations[i] = value;

                    const double difference =
                        static_cast<double>(value) - activations[i];

                    changeSquared += difference * difference;
                    activationSquared +=
                        static_cast<double>(activations[i]) *
                        activations[i];
                }

                activations.swap(nextActivations);

                const double relativeChange =
                    std::sqrt(changeSquared) /
                    std::max(
                        std::sqrt(activationSquared),
                        1e-12);

                iterationsUsed = iteration + 1;

                if (relativeChange <= config.tolerance)
                {
                    break;
                }
            }

            double residualSquared = 0.0;

            for (std::size_t bin = 0;
                 bin < dictionary.size();
                 ++bin)
            {
                double reconstructed = 0.0;

                for (std::size_t note = 0;
                     note < activations.size();
                     ++note)
                {
                    reconstructed +=
                        static_cast<double>(dictionary[bin][note]) *
                        activations[note];
                }

                const double difference =
                    reconstructed - target[bin];

                residualSquared += difference * difference;
            }

            const double residualNorm =
                std::sqrt(residualSquared);

            double activationSum = 0.0;

            for (float activation : activations)
            {
                activationSum += activation;
            }

            const double objectiveValue =
                0.5 * residualSquared +
                config.regularization * activationSum;

            FrameSolveResult result;

            result.activations = std::move(activations);
            result.residualNorm = static_cast<float>(residualNorm);
            result.objectiveValue = static_cast<float>(objectiveValue);
            result.iterationsUsed = iterationsUsed;

            return result;
        }
    }

    NNLSResult calculateNNLS(
        const CQTResult &input,
        const HarmonicDictionary &dictionary,
        const NNLSConfig &config)
    {
        validateInput(input, dictionary, config);

        const std::size_t binCount =
            input.magnitude.size();

        const std::size_t frameCount =
            input.magnitude.front().size();

        const std::size_t noteCount =
            dictionary.noteFrequencies.size();

        // Precompute A^T * A.
        const Matrix gram = calculateGramMatrix(
            dictionary.matrix,
            binCount,
            noteCount);

        // Calculate a safe gradient step size.
        const float stepSize = calculateStepSize(
            gram,
            noteCount);

        NNLSResult output;

        output.activations.assign(
            noteCount,
            std::vector<float>(frameCount, 0.0f));

        output.noteFrequencies = dictionary.noteFrequencies;
        output.frameTimes = input.frameTimes;
        output.residualNorms.resize(frameCount);
        output.objectiveValues.resize(frameCount);
        output.iterationsUsed.resize(frameCount);

        std::vector<float> target(binCount, 0.0f);

        // Solve each time frame independently.
        for (std::size_t frame = 0;
             frame < frameCount;
             ++frame)
        {
            for (std::size_t bin = 0;
                 bin < binCount;
                 ++bin)
            {
                target[bin] = input.magnitude[bin][frame];
            }

            // Calculate A^T * y.
            const auto projection = calculateProjection(
                dictionary.matrix,
                target,
                binCount,
                noteCount);

            // Solve for non-negative note activations.
            const auto frameResult = solveFrame(
                gram,
                projection,
                target,
                dictionary.matrix,
                config,
                stepSize);

            for (std::size_t note = 0;
                 note < noteCount;
                 ++note)
            {
                output.activations[note][frame] =
                    frameResult.activations[note];
            }

            output.residualNorms[frame] =
                frameResult.residualNorm;

            output.objectiveValues[frame] =
                frameResult.objectiveValue;

            output.iterationsUsed[frame] =
                frameResult.iterationsUsed;
        }

        return output;
    }

}
