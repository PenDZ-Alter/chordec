#ifndef PARSER_EXP_H
#define PARSER_EXP_H

#include <cstdint>
#include <string>
#include <vector>

#include "api.h"

namespace experimental {

enum class AudioFormat {
    WAV,
    FLAC,
    MP3,
    UNKNOWN
};

struct CHORDEC_API AudioBuffer {
    uint32_t sampleRate = 0;
    uint32_t channels = 0;
    uint64_t frameCount = 0;

    std::vector<double> samples;

    AudioFormat format = AudioFormat::UNKNOWN;
};

CHORDEC_API AudioBuffer loadAudioFile(const std::string& filePath);

}

#endif