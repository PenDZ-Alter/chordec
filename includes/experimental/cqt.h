#pragma once

#include "types.h"
#include "parser_exp.h"

namespace experimental {

struct CQTConfig {
    float minFrequency = 27.5f;
    float maxFrequency = 4186.0f;

    std::size_t binsPerOctave = 12;

    uint32_t hopSize = 512;

    float tuningCents = 0.0f;
};

CHORDEC_API CQTResult calculateCQT(
    const AudioBuffer& audio,
    const CQTConfig& config
);

}