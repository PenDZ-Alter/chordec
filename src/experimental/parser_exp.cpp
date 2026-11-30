
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

// #include "dr_wav.h"
// #include "dr_flac.h"
// #include "dr_mp3.h"

#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"

#define DR_FLAC_IMPLEMENTATION
#include "dr_flac.h"

#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

#include "parser_exp.h"

namespace experimental {

AudioBuffer loadAudioFile(const std::string& filePath)
{
    AudioBuffer audio;

    float* pSampleData = nullptr;

    unsigned int channels = 0;
    unsigned int sampleRate = 0;

    uint64_t totalFrameCount = 0;

    // Get file extension
    const size_t dotPos = filePath.find_last_of('.');

    if (dotPos == std::string::npos) {
        throw std::runtime_error(
            "File has no extension: " + filePath
        );
    }

    std::string extension = filePath.substr(dotPos + 1);

    // Convert extension to lowercase
    std::transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        }
    );

    // Detect audio format and decode
    if (extension == "wav")
    {
        drwav_uint64 frameCount = 0;

        pSampleData = drwav_open_file_and_read_pcm_frames_f32(
            filePath.c_str(),
            &channels,
            &sampleRate,
            &frameCount,
            NULL
        );

        totalFrameCount = frameCount;
        audio.format = AudioFormat::WAV;
    }
    else if (extension == "flac")
    {
        drflac_uint64 frameCount = 0;

        pSampleData = drflac_open_file_and_read_pcm_frames_f32(
            filePath.c_str(),
            &channels,
            &sampleRate,
            &frameCount,
            NULL
        );

        totalFrameCount = frameCount;
        audio.format = AudioFormat::FLAC;
    }
    else if (extension == "mp3")
    {
        drmp3_config config;
        drmp3_uint64 frameCount = 0;

        pSampleData = drmp3_open_file_and_read_pcm_frames_f32(
            filePath.c_str(),
            &config,
            &frameCount,
            NULL
        );

        if (pSampleData != nullptr) {
            channels = config.channels;
            sampleRate = config.sampleRate;
            totalFrameCount = frameCount;

            audio.format = AudioFormat::MP3;
        }
    }
    else
    {
        throw std::runtime_error(
            "Unsupported file format: " + extension
        );
    }

    if (pSampleData == nullptr) {
        throw std::runtime_error(
            "Failed to load or decode audio file: " + filePath
        );
    }

    // Release decoder memory
    auto freeSampleData = [&]() {
        switch (audio.format)
        {
            case AudioFormat::WAV:
                drwav_free(pSampleData, nullptr);
                break;

            case AudioFormat::FLAC:
                drflac_free(pSampleData, nullptr);
                break;

            case AudioFormat::MP3:
                drmp3_free(pSampleData, nullptr);
                break;

            default:
                break;
        }

        pSampleData = nullptr;
    };

    try
    {
        if (channels == 0 || sampleRate == 0) {
            throw std::runtime_error(
                "Invalid audio metadata: " + filePath
            );
        }

        // Calculate total interleaved sample count
        if (totalFrameCount >
            std::numeric_limits<size_t>::max() / channels)
        {
            throw std::runtime_error(
                "Audio sample count exceeds supported size"
            );
        }

        const size_t totalSampleCount =
            static_cast<size_t>(totalFrameCount) * channels;

        // Store audio metadata
        audio.sampleRate = sampleRate;
        audio.channels = channels;
        audio.frameCount = totalFrameCount;

        // Preserve all channels (interleaved PCM)
        audio.samples.resize(totalSampleCount);

        std::copy_n(
            pSampleData,
            totalSampleCount,
            audio.samples.begin()
        );
    }
    catch (...)
    {
        freeSampleData();
        throw;
    }

    // Release decoder memory after copying
    freeSampleData();

    return audio;
}

} // namespace experimental
