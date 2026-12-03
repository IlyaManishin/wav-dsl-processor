#pragma once

#include "../types.hpp"
#include "wav/wav.hpp"

namespace wav_lib
{
    void apply_effect(ByteVector &buffer, WavEffects effect, uint32_t channels,
                      uint32_t bytesPerSample, float volume);
}
