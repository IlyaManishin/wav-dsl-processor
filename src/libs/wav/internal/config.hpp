#pragma once

#include <cstddef>

namespace wav_lib::config
{
    inline constexpr std::size_t FILE_BUFFER_SIZE = 1024 * 1024;
    inline constexpr std::size_t SAMPLE_BUFFER_SIZE = 1000;
}
